#include "dark_queen_campaign.h"
#include "archive_io.h"
#include "area_loading.h"
#include "script_money.h"
#include "opengold/path_text.h"
#include "opengold/diagnostic_log.h"
#include "opengold/authored_items.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/por_sound.h"
#include "opengold/rolf_tour.h"
#include "opengold/script_secrets.h"
#include <string_view>
#include <stdexcept>
#include <cctype>
#include <utility>
#include "opengold/exploration_view.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <span>

namespace opengold::por
{
std::string join_script_text(std::string shown, std::string_view added)
{
    const auto word = [](char c)
    {
        return std::isalnum(static_cast<unsigned char>(c)) != 0;
    };
    if (!shown.empty() && !added.empty() && word(shown.back()) && word(added.front()))
    {
        shown += ' ';
    }
    shown += added;
    std::string result;
    result.reserve(shown.size());
    for (std::size_t n = 0; n < shown.size(); ++n)
    {
        if (shown[n] == ' ' && n + 1 < shown.size() && shown[n + 1] == ' ' && !result.empty() &&
            word(result.back()))
        {
            continue;
        }
        result += shown[n];
    }
    return result;
}

namespace
{
using detail::read_archive;
using detail::resolve_archive;

// The original's closing story, told when Tyranthraxus falls (PROGRAM 8):
// GAME.OVR's Pascal strings at a fixed place in the release this engine reads,
// "FINAL" marking where its picture shows between the two pages. It is read
// from the player's copy, never stored here; another release yields no story.
std::vector<std::string> read_closing_story(std::span<const std::uint8_t> overlay)
{
    constexpr std::size_t release_size = 206105, story_offset = 0x207b1, story_lines = 12;
    if (overlay.size() != release_size)
    {
        return {};
    }
    std::vector<std::string> pages(1);
    std::size_t lines = 0;
    for (auto at = story_offset; lines < story_lines;)
    {
        const auto line = detail::read_printable_line(overlay, at);
        if (!line)
        {
            return {};
        }
        if (*line == "FINAL")
        {
            pages.emplace_back();
            continue;
        }
        pages.back() += (pages.back().empty() ? "" : " ") + *line;
        ++lines;
    }
    return pages;
}

namespace
{
// An obvious slip in one of Pool of Radiance's area scripts, mended by
// reading one operand anew where the player's script holds `original` there
// (ORIGINAL-RULES.md, Bugs).
struct ScriptFix
{
    unsigned bank{}, script{};
    std::uint16_t address{};
    std::uint8_t operand{};
    std::uint16_t original{}, fixed{};
};

void fix_pool_scripts(PhlanResources &town)
{
    static constexpr std::array<ScriptFix, 4> fixes{{
        // Sokal Keep's camp is safe once four patrols are beaten, the number
        // at which they stop coming on foot (ECL4:21 0x9D99), not five.
        {4, 21, 0x9A29, 1, 4, 3},
        // The western wilderness's roaming roll 15 meets the buccaneers' group
        // (0xAD76), which nothing else reaches, not the arrival at their base.
        {6, 25, 0xAB70, 17, 0x9D87, 0xAD76},
        // The lizard men's keep counts the giant lizards left from those
        // killed (0x4A5F), not from the pools' treasure flags (0x4A5E).
        {8, 16, 0x99AD, 0, 0x4A5E, 0x4A5F},
        // Stojanow Gate's alarm ends an hour after it rings: its end is the
        // hour (0x49C9) and one, not scratch memory at 0x9800 and one.
        {2, 9, 0x9C0C, 1, 0x9800, 0x49C9},
    }};
    for (const auto &fix : fixes)
    {
        const auto program = town.programs.find(fix.script);
        const auto bank = town.script_banks.find(fix.script);
        if (program == town.programs.end() || bank == town.script_banks.end() ||
            bank->second != fix.bank)
        {
            continue;
        }
        const auto instruction = program->second->instruction(fix.address);
        if (instruction.operands.size() <= fix.operand ||
            instruction.operands[fix.operand].value != fix.original)
        {
            continue;
        }
        program->second = std::make_shared<const EclProgram>(
            program->second->with_operand_overrides({{fix.address, fix.operand, fix.fixed}}));
    }
}
} // namespace

// The player's instruction at a site the encounter data names; `reject` throws
// for a site their scripts do not have.
template <typename Reject>
EclInstruction instruction_at(const PhlanResources &town, const EncounterSite &site,
                              const Reject &reject)
{
    const auto bank = town.script_banks.find(site.script);
    if (bank == town.script_banks.end() || bank->second != site.bank)
    {
        reject("no area script of bank " + std::to_string(site.bank));
    }
    std::optional<EclInstruction> instruction;
    try
    {
        instruction = town.programs.at(site.script)->instruction(site.address);
    }
    catch (const std::exception &)
    {
        reject("no instruction at this address");
    }
    return *instruction;
}

// The area scripts with data/encounters/chances.json's numbers read in place
// of the original's, each checked against the player's script: a RANDOM's
// range, a number a COMPARE tests, or a SAVE to the rest check's cells, written
// in the script as the chance's `original`.
void apply_chances(const EncounterData &encounters, PhlanResources &town)
{
    std::map<unsigned, std::vector<EclOperandOverride>> changes;
    for (const auto &chance : encounters.chances)
    {
        const auto reject = [&](const std::string &problem)
        {
            throw EclError("data/encounters/chances.json: " + site_name(chance.site) + ": " +
                           problem);
        };
        const auto &site = chance.site;
        const auto instruction = instruction_at(town, site, reject);
        if (!is_chance_operand(instruction, chance.operand))
        {
            reject("operand " + std::to_string(chance.operand) +
                   " is no RANDOM range, COMPARE number or SAVE of the rest check");
        }
        const auto &original = instruction.operands.at(chance.operand);
        if (!is_written(original) || original.value != chance.original)
        {
            reject("the player's script has no " + std::to_string(chance.original) + " here");
        }
        changes[site.script].push_back({site.address, static_cast<std::uint8_t>(chance.operand),
                                        static_cast<std::uint16_t>(chance.value)});
    }
    for (auto &[script, overrides] : changes)
    {
        auto &program = town.programs.at(script);
        program = std::make_shared<const EclProgram>(
            program->with_operand_overrides(std::move(overrides)));
    }
}

// Valjevo Castle's trap door (ECL5:7) turns the member who looks down to
// stone when its d20 is at or above the member's petrification save, so the
// better the save, the likelier the stoning: an obvious bug (DEVIATIONS.md).
// The roll is made one higher and compared the other way round, so the
// member is stoned when the d20 is below the save, a failed save.
void fix_trap_door_glance(PhlanResources &town)
{
    constexpr unsigned castle_script = 7, castle_bank = 5;
    constexpr std::uint16_t roll_raised = 0x9C54, roll_compared = 0x9C5D;
    constexpr std::uint16_t roll_cell = 0x6E82, petrification_save = 0x6B9B;
    const auto bank = town.script_banks.find(castle_script);
    if (bank == town.script_banks.end() || bank->second != castle_bank)
    {
        return;
    }
    auto &program = town.programs.at(castle_script);
    const auto add = program->instruction(roll_raised);
    const auto compare = program->instruction(roll_compared);
    const auto named = [](const EclInstruction &instruction, std::string_view name)
    {
        return ecl_opcode(instruction.opcode, GoldBoxGame::pool_of_radiance).name == name;
    };
    if (!named(add, "ADD") || add.operands.size() != 3 || !is_written(add.operands[0]) ||
        add.operands[0].value != 1 || !named(compare, "COMPARE") || compare.operands.size() != 2 ||
        compare.operands[0].value != roll_cell || compare.operands[1].value != petrification_save)
    {
        return;
    }
    program = std::make_shared<const EclProgram>(
        program->with_operand_overrides({{roll_raised, 0, 2},
                                         {roll_compared, 0, petrification_save},
                                         {roll_compared, 1, roll_cell}}));
}

// The overrides, each checked against the player's script: its site is a LOAD
// MONSTER of the original's record and count, both written in the script, and
// every map of that script converts the record it now loads.
std::map<EncounterSite, EncounterOverride> checked_overrides(const EncounterData &encounters,
                                                             const PhlanResources &town)
{
    std::map<EncounterSite, EncounterOverride> checked;
    for (const auto &change : encounters.overrides)
    {
        const auto reject = [&](const std::string &problem)
        {
            throw EclError("data/encounters/overrides.json: " + site_name(change.site) + ": " +
                           problem);
        };
        const auto &site = change.site;
        const auto instruction = instruction_at(town, site, reject);
        const auto loads = written_load_monster(instruction);
        if (!loads || loads->record != change.original_record ||
            loads->count != change.original_count)
        {
            reject("the player's script loads no " + std::to_string(change.original_count) +
                   " of record " + std::to_string(change.original_record) + " here");
        }
        const auto record = change.record.value_or(change.original_record);
        for (const auto &[map, district] : town.districts)
        {
            if (district->loaded_by(site.script) && !district->conversions.contains(record))
            {
                reject("map " + std::to_string(map) + " converts no record " +
                       std::to_string(record));
            }
        }
        checked.emplace(site, change);
    }
    return checked;
}
} // namespace

RolfTourSession RolfTourSession::load(const std::filesystem::path &directory,
                                      const EncounterData &encounters,
                                      const WallArtReplacements &new_wall_art,
                                      std::shared_ptr<const MonsterBundle> monsters)
{
    const auto catalog = EclCatalog::load(directory);
    const auto program = catalog.find({"ECL3.DAX", 0});
    if (!program)
    {
        throw EclError("Rolf tour requires ECL3.DAX record 0");
    }
    // Guard this explicit entry profile. No pattern search through embedded data,
    // no modification of original bytes, and no assumption that an event ID is PC.
    const auto first = program->instruction(0xB071);
    const auto intro = program->instruction(0xB0B9);
    const auto setup = program->instruction(0xB0AD);
    if (first.opcode != 9 || first.operands[0].value != 1 || first.operands[1].value != 0x4AC5 ||
        intro.opcode != 18 || intro.operands[0].tag != 128 || setup.opcode != 12 ||
        setup.operands[0].value != 12)
    {
        throw EclError("This ECL3:0 does not match the supported Rolf entry profile");
    }
    // Explicit, verified Phlan profile. This does not implement general 127
    // operand semantics or assume that every map shares its GEO/art record ID.
    // Checked before the maps are loaded: it needs only the program
    // (Effective C++ Item 26).
    const auto pieces = program->instruction(0x9B11);
    if (pieces.opcode != 55 || pieces.operands.size() != 3 ||
        std::any_of(pieces.operands.begin(), pieces.operands.end(),
                    [](const auto &a)
                    {
                        return a.tag != 0 || a.value != 127;
                    }))
    {
        throw EclError("Unsupported Phlan wall resource profile");
    }
    const auto maps = MapCatalog::load(directory);
    const auto map = maps.find({"GEO3.DAX", 0});
    if (!map)
    {
        throw EclError("Rolf tour requires GEO3.DAX record 0");
    }
    const auto archive = [&](const char *name)
    {
        auto records = detail::archive_loader().dax(resolve_archive(directory, name), read_archive);
        if (!*records)
        {
            throw EclError(std::string("Invalid wall archive ") + name);
        }
        return records;
    };
    const auto find_record = [](const DaxDecodeResult &records,
                                unsigned id) -> const std::vector<std::uint8_t> &
    {
        for (const auto &record : records.records)
        {
            if (record.id == id)
            {
                return record.bytes;
            }
        }
        throw EclError("Missing required Phlan wall/tile record " + std::to_string(id));
    };
    const auto definitions = archive("WALLDEF3.DAX");
    const auto shared = archive("8X8D1.DAX");
    const auto local = archive("8X8D3.DAX");
    WallTiles tiles(1); // Blank tile slot zero.
    const auto append = [&](const std::vector<std::uint8_t> &record, unsigned expected_count)
    {
        auto decoded = decode_wall_tiles(record);
        if (!decoded || decoded->size() != expected_count)
        {
            throw EclError("Unexpected Phlan wall tile layout");
        }
        tiles.insert(tiles.end(), decoded->begin(), decoded->end());
    };
    append(find_record(*shared, 203), 45);
    for (unsigned id : {101, 102, 103})
    {
        append(find_record(*local, id), 70);
    }
    auto wall_art = decode_wall_art(find_record(*definitions, 0), tiles);
    if (!wall_art || wall_art->appearances.size() != 15)
    {
        throw EclError("Invalid Phlan wall definitions");
    }
    const auto wall_keys = wall_appearance_keys("WALLDEF3.DAX", 0, 15);
    detail::classify_phlan_passages(*wall_art, wall_keys);
    wall_art = with_replacements(std::move(*wall_art), wall_keys, new_wall_art);
    auto bytes = read_archive(resolve_archive(directory, "SPRIT3.DAX"));
    std::array<opengold::Image, 3> sprites;
    for (std::uint8_t i = 0; i < sprites.size(); ++i)
    {
        auto result = decode_ega_sprite(bytes, 12, i);
        if (!result)
        {
            throw EclError("Cannot decode Rolf encounter distance image " + std::to_string(i));
        }
        sprites[i] = std::move(result.image);
    }
    auto town = std::make_shared<PhlanResources>();
    for (unsigned id : {0, 8, 11})
    {
        auto p = catalog.find({"ECL3.DAX", static_cast<std::uint8_t>(id)});
        if (!p)
        {
            throw EclError("Missing New Phlan building script");
        }
        town->programs.emplace(id, std::move(p));
    }
    const auto templates = decode_item_templates(read_archive(resolve_archive(directory, "ITEMS")));
    if (!templates)
    {
        throw EclError("Invalid item templates");
    }
    // Fixed lists name their magic items as the original does ("Long Sword +2
    // Flame Tongue"). START.EXE holds the words; without it they keep the
    // generic label and bonus.
    std::vector<std::string> item_words;
    std::optional<OverlandWorld> overland;
    std::optional<std::filesystem::path> start;
    try
    {
        start = resolve_archive(directory, "START.EXE");
    }
    catch (const EclError &)
    {
    }
    if (start)
    {
        const auto image = unpack_sound_executable(read_archive(*start));
        auto words = decode_item_words(image);
        if (!words)
        {
            throw EclError("START.EXE has no item name table");
        }
        item_words = std::move(*words);
        overland = read_overland_world(image);
    }
    std::vector<std::string> closing_story;
    try
    {
        closing_story = read_closing_story(read_archive(resolve_archive(directory, "GAME.OVR")));
    }
    catch (const EclError &)
    {
    }
    const detail::AreaFiles files(directory, *templates, item_words);
    town->treasure = files.item_lists("ITEM3.DAX");

    town->item_templates = *templates;
    town->item_words = item_words;
    town->monsters = std::move(monsters);
    town->sprite_archive = std::move(bytes);
    const auto pictures = [&](const char *name, auto &destination)
    {
        // Held for the loop: a range-for would not keep the shared records.
        const auto records = archive(name);
        for (const auto &record : records->records)
        {
            auto image = decode_ega_picture(record.bytes);
            if (image)
            {
                destination.emplace(record.id, std::move(image.image));
            }
        }
    };
    // The wilderness map (docs/PROJECT-REFERENCE.md): START.EXE's grid
    // drawn with SQRPACI's two sets of 128 tiles, the party as ICON 0, and its
    // fights on WILDCOM's ground with RANDCOM's debris.
    if (overland)
    {
        const auto tile_archive = read_archive(resolve_archive(directory, "SQRPACI.DAX"));
        for (std::uint8_t set = 1; set <= 2; ++set)
        {
            for (unsigned frame = 0; frame < 128; ++frame)
            {
                auto tile =
                    decode_ega_combat_icon(tile_archive, set, static_cast<std::uint8_t>(frame));
                if (!tile)
                {
                    throw EclError("Invalid overland tile " + std::to_string(frame));
                }
                town->overland_tiles.push_back(std::move(tile.image));
            }
        }
        auto icon =
            decode_ega_combat_icon(read_archive(resolve_archive(directory, "ICON.DAX")), 0, 0);
        if (!icon)
        {
            throw EclError("Invalid overland party icon");
        }
        town->party_icon = std::move(icon.image);
        const auto wild = read_archive(resolve_archive(directory, "WILDCOM.DAX")),
                   debris = read_archive(resolve_archive(directory, "RANDCOM.DAX"));
        for (const auto &[set, frames] : {std::pair{&wild, 34u}, std::pair{&debris, 6u}})
        {
            for (unsigned frame = 0; frame < frames; ++frame)
            {
                auto art = decode_ega_combat_icon(*set, 1, static_cast<std::uint8_t>(frame));
                if (!art || art.image.width != 24 || art.image.height != 24)
                {
                    throw EclError("Invalid wilderness battlefield tile " + std::to_string(frame));
                }
                town->wilderness_art.push_back(std::move(art.image));
            }
        }
        town->healed_overland_tiles = healed_overland_tiles(*overland, town->overland_tiles);
        town->overland = std::make_shared<const OverlandWorld>(std::move(*overland));
    }
    pictures("HEAD3.DAX", town->heads);
    pictures("BODY3.DAX", town->bodies);
    pictures("PIC3.DAX", town->pictures);
    // Scripts show these too, such as the harbor's boat (PIC3 41).
    const auto animated = archive("PIC3.DAX");
    for (const auto &record : animated->records)
    {
        if (auto animation = decode_ega_animation(record.bytes))
        {
            town->animations.emplace(record.id, std::move(animation.frames));
        }
    }
    town->map = map->get();
    town->wall_art = DistrictWalls{*wall_art};
    town->closing_story = std::move(closing_story);

    using detail::AreaSource;
    using detail::no_wall_bank;

    // The districts beyond New Phlan, one row per area: its script, its archive
    // bank (ECLn, GEOn, WALLDEFn, MONnCHA and so on) and the maps its script
    // loads with each map's three wall banks (`LOAD PIECES`). What its original
    // creature records fight as is in data/encounters/conversions.json.
    const std::array areas{
        AreaSource{20, 2, {{20, {2, 4, 1}}}},
        AreaSource{29, 8, {{29, {3, 20, 1}}, {32, {18, 17, 1}}}},
        // Podol Plaza (docs/PROJECT-REFERENCE.md): its
        // MON1CHA records 2-8 are the Slums' MON2CHA ones.
        AreaSource{18, 1, {{18, {1, 3, 5}}}},
        // Cadorna Textile House
        // (docs/PROJECT-REFERENCE.md, CADORNA-1):
        // its MON4CHA records 6-8 are the Slums' MON2CHA
        // ones; the Large Scorpion and the Wight keep their
        // stat blocks' XP with the original's Hit Points.
        AreaSource{2, 4, {{2, {1, 3, 20}}}},
        // Mendor's Library (docs/PROJECT-REFERENCE.md,
        // MENDOR-1): its MON2CHA kobold is the Slums' one.
        AreaSource{15, 2, {{15, {1, 19, 23}}}},
        // Sokal Keep (docs/PROJECT-REFERENCE.md, SOKAL-1),
        // by boat from New Phlan's docks: its MON4CHA orcs
        // and hobgoblins are the Slums' MON2CHA ones, and
        // Ferran Martinez has the Spectre's record.
        AreaSource{21, 4, {{21, {1, 5, 9}}}},
        // The Central Wilderness (docs/PROJECT-REFERENCE.md,
        // OVERLAND-1): the wilderness map, and the grove and
        // ruined huts on GEO7:26.
        AreaSource{26, 7, {{26, {7, 8, 23}}}},
        // Kovel Mansion (docs/PROJECT-REFERENCE.md,
        // KOVEL-1), the thieves' guild north of the city.
        AreaSource{14, 3, {{14, {1, 3, 5}}}},
        // The Temple of Bane (docs/PROJECT-REFERENCE.md,
        // BANE-1): the street east of the temple (map 31)
        // and the temple's block (map 24). Its MON1CHA
        // records 2-8 are Podol Plaza's.
        AreaSource{24, 1, {{24, {1, 3, 5}}, {31, {1, 3, 5}}}},
        // The nomad camp (docs/PROJECT-REFERENCE.md, NOMAD-1), north of the
        // city on the wilderness map.
        AreaSource{17, 7, {{17, {7, 8, 23}}}},
        // The Pyramid (docs/PROJECT-REFERENCE.md, PYRAMID-1): Yarash's prison of
        // souls (map 22) and his laboratories (map 23).
        AreaSource{22, 7, {{22, {1, 3, no_wall_bank}}}},
        AreaSource{23, 7, {{23, {1, 3, no_wall_bank}}}},
        // The western wilderness (docs/PROJECT-REFERENCE.md, WEST-1):
        // its window of the wilderness map, and the dark cave on GEO6:25.
        AreaSource{25, 6, {{25, {17, 17, 17}}}},
        // The eastern wilderness (docs/PROJECT-REFERENCE.md, EAST-1):
        // its window of the wilderness map, and the wyverns' cave on GEO8:27.
        AreaSource{27, 8, {{27, {17, 17, 17}}}},
        // The kobold caves (docs/PROJECT-REFERENCE.md, KOBOLD-1), by the
        // eastern wilderness.
        AreaSource{13, 8, {{13, {17, 18, no_wall_bank}}}},
        // The lizard men's keep (docs/PROJECT-REFERENCE.md, LIZARD-1): the
        // ruined castle in the eastern wilderness's quicksand (map 16) and
        // its lower level (map 30).
        AreaSource{16, 8, {{16, {9, 20, 23}}, {30, {9, 17, 23}}}},
        // Valhingen Graveyard (docs/PROJECT-REFERENCE.md, GRAVE-1).
        AreaSource{10, 4, {{10, {21, 22, 20}}}},
        // Stojanow Gate (docs/PROJECT-REFERENCE.md, GATE-1): its level-6
        // magic-user is the graveyard mystic's record.
        AreaSource{9, 2, {{9, {1, 9, 23}}}},
        // Valjevo's old town (docs/PROJECT-REFERENCE.md, TOWN-1): its
        // bank 24 is two blocks and fills two wall slots.
        AreaSource{6, 5, {{6, {24, 25, 1}, {5}}}},
        // Valjevo Castle (docs/PROJECT-REFERENCE.md, CASTLE-1): four
        // scripts share its quarters, maps 3 (northwest), 4 (northeast), 5
        // (southeast) and the old town's 6 (southwest); its tower is map 7.
        AreaSource{3, 5, {{3, {24, 25, 1}, {5, 7}}}}, AreaSource{4, 5, {{4, {24, 25, 1}, {5}}}},
        AreaSource{5, 5, {{5, {24, 25, 1}, {3}}}}, AreaSource{7, 5, {{7, {24, 25, 1}}}},
        // The western wilderness's sites (docs/PROJECT-REFERENCE.md,
        // SITES-1): the Buccaneers' base, the dragon's cave, which has no map
        // of its own, and the Zhentil outpost.
        AreaSource{1, 6, {{1, {2, 6, 6}}}}, AreaSource{19, 6, {}},
        AreaSource{28, 6, {{28, {1, 2, 9}}}}};
    // Every script the encounter data names is one of these areas, in its
    // bank, or New Phlan's own (ECL3:0).
    constexpr unsigned town_script = 0, town_bank = 3;
    for (const auto &entry : encounters.areas)
    {
        for (const auto script : entry.scripts)
        {
            if (script == town_script && entry.bank == town_bank)
            {
                continue;
            }
            const auto source = std::find_if(areas.begin(), areas.end(),
                                             [script](const AreaSource &area)
                                             {
                                                 return area.script == script;
                                             });
            if (source == areas.end() || source->bank != entry.bank)
            {
                throw EclError("data/encounters/conversions.json: " + entry.name + ": script " +
                               std::to_string(script) + " is no area of bank " +
                               std::to_string(entry.bank));
            }
        }
    }
    const decltype(AreaConversions::creatures) no_creatures;
    const auto creatures = CreatureCatalog::load(directory);
    const auto dungeon = read_archive(resolve_archive(directory, "DUNGCOM.DAX"));
    std::vector<Image> terrain_art;
    for (unsigned tile = 0; tile < 25; ++tile)
    {
        auto image = decode_ega_combat_icon(dungeon, 1, static_cast<std::uint8_t>(tile));
        if (!image || image.image.width != 24 || image.image.height != 24)
        {
            throw EclError("Invalid dungeon tactical tile");
        }
        terrain_art.push_back(std::move(image.image));
    }
    // Deferred district loads share one snapshot of the selected packs.
    const auto replacements = new_wall_art.sets.empty()
                                  ? nullptr
                                  : std::make_shared<const WallArtReplacements>(new_wall_art);
    for (const auto &area : areas)
    {
        const auto bank = std::to_string(area.bank);
        const auto area_program =
            catalog.find({"ECL" + bank + ".DAX", static_cast<std::uint8_t>(area.script)});
        if (!area_program)
        {
            throw EclError("Missing area script ECL" + bank + ":" + std::to_string(area.script));
        }
        town->programs.emplace(area.script, area_program);
        town->script_banks.emplace(area.script, area.bank);
        for (const auto &geo : area.maps)
        {
            auto district =
                detail::load_district(files, maps, area, geo, replacements, terrain_art);
            // The map's own script's creatures, then those of the scripts
            // that share it; a record keeps its first conversion.
            std::vector<const AreaConversions *> listed{encounters.area(area.script)};
            for (const auto sharing_script : geo.shared_with)
            {
                listed.push_back(encounters.area(sharing_script));
            }
            for (const auto *entry : listed)
            {
                for (const auto &[id, conversion] : entry ? entry->creatures : no_creatures)
                {
                    const auto creature = creatures.find(
                        {static_cast<std::uint8_t>(area.bank), static_cast<std::uint8_t>(id)});
                    if (!creature)
                    {
                        throw EclError("Missing original creature MON" + bank +
                                       "CHA:" + std::to_string(id));
                    }
                    district->encounter_creatures.emplace(id, creature->get());
                    district->conversions.emplace(id, conversion);
                }
            }
            town->districts.emplace(geo.id, std::move(district));
        }
    }
    // New Phlan's own fights (the city watch, Tempus's priests): its MON3CHA
    // creatures, as a district's.
    if (const auto *entry = encounters.area(town_script))
    {
        for (const auto &[id, conversion] : entry->creatures)
        {
            const auto creature = creatures.find(
                {static_cast<std::uint8_t>(town_bank), static_cast<std::uint8_t>(id)});
            if (!creature)
            {
                throw EclError("Missing original creature MON3CHA:" + std::to_string(id));
            }
            town->encounter_creatures.emplace(id, creature->get());
            town->conversions.emplace(id, conversion);
        }
    }
    town->creatures = std::make_shared<const CreatureCatalog>(creatures);
    town->script = town_script;
    town->bank = town_bank;
    town->combat_archive = read_archive(resolve_archive(directory, "CPIC3.DAX"));
    town->terrain_art = std::move(terrain_art);
    fix_pool_scripts(*town);
    fix_trap_door_glance(*town);
    apply_chances(encounters, *town);
    town->encounter_overrides = checked_overrides(encounters, *town);
    return RolfTourSession(map->get(), program, std::move(sprites), 0xB071, std::move(*wall_art),
                           std::move(town));
}

RolfTourSession::RolfTourSession(GeoMap map, std::shared_ptr<const EclProgram> program,
                                 std::array<opengold::Image, 3> sprites, std::uint32_t entry,
                                 WallArtSet wall_art, std::shared_ptr<const PhlanResources> town)
    // A town supplies its own map and wall art, as restart() reloads them.
    // The town's are named as copies so that the other choice, the argument,
    // is moved: a choice between the town's own object and the argument is a
    // reference to const, and copies whichever it picks.
    : map_(town && town->map ? GeoMap(*town->map) : std::move(map)), program_(std::move(program)),
      sprites_(std::move(sprites)),
      wall_art_(town && town->map ? WallArtSet(town->wall_art.get()) : std::move(wall_art)),
      machine_(program_), entry_(entry), town_(std::move(town))
{
    // The members above are initialized once; only the per-run state is reset
    // here (Effective C++ Item 4).
    reset_run();
}

RolfTourSession RolfTourSession::detached_copy() const
{
    RolfTourSession copy(*this);
    copy.campaign_.reset();
    return copy;
}

void RolfTourSession::shops(std::vector<opengold::ShopSite> sites, opengold::ShopStock kept)
{
    shop_service_.shops(town_.get(), std::move(sites), kept);
    doors_.apply_entrances(*this);
}

bool RolfTourSession::has_sanctuary() const
{
    return sanctuary_.has_value();
}

void RolfTourSession::set_auto_equip(std::optional<opengold::UnidentifiedMagic> auto_equip) noexcept
{
    auto_equip_ = auto_equip;
}

void RolfTourSession::keep_mines_safe(bool safe) noexcept
{
    mines_stay_safe_ = safe;
}

void RolfTourSession::train_after_win(bool on) noexcept
{
    trains_after_win_ = on;
}

void RolfTourSession::step_times(StepTimes times) noexcept
{
    step_times_ = times;
}

void RolfTourSession::keep_vaults(std::filesystem::path vault_folder)
{
    vault_folder_ = std::move(vault_folder);
}

bool RolfTourSession::can_select_member() const
{
    return can_leave() || snapshot_.phase == TourPhase::shopping ||
           snapshot_.phase == TourPhase::treasure || buck_rogers_menus_.selects_member();
}

void RolfTourSession::set_searching(bool searching) noexcept
{
    snapshot_.searching = searching;
}

void RolfTourSession::difficulty(opengold::DifficultySetting setting) noexcept
{
    difficulty_setting_ = setting;
    difficulty_ = opengold::played_difficulty(setting);
    if (opengold::is_buck_rogers(game()))
    {
        (void)machine_.refresh_bound_variable(EclAddress{0x4BB6},
                                              static_cast<std::uint16_t>(setting));
    }
}

void RolfTourSession::difficulty(opengold::Difficulty difficulty) noexcept
{
    this->difficulty(opengold::difficulty_setting(difficulty));
}

void RolfTourSession::companion_rules(std::shared_ptr<const rules::CharacterRules> creation,
                                      std::vector<CompanionDefinition> companions)
{
    companion_rules_ = std::move(creation);
    companions_ = std::make_shared<const std::vector<CompanionDefinition>>(std::move(companions));
}

void RolfTourSession::temples(std::vector<opengold::TempleSite> sites)
{
    temple_service_.temples(std::move(sites));
}

const std::vector<opengold::TempleSite> &RolfTourSession::temples() const noexcept
{
    return temple_service_.temples();
}

const std::vector<opengold::ShopSite> &RolfTourSession::shops() const noexcept
{
    return shop_service_.shops();
}

const std::vector<std::vector<Equipment>> &RolfTourSession::town_stock() const noexcept
{
    return shop_service_.town_stock();
}

const TourSnapshot &RolfTourSession::snapshot() const noexcept
{
    return snapshot_;
}

const GeoMap &RolfTourSession::map() const noexcept
{
    return map_;
}

// Some original scripts conceal a door by gating movement with a variable
// while the raw map already labels the edge as a door. Project the discovery
// state onto both faces for display and leave the map the scripts read intact.
std::optional<GeoMap> RolfTourSession::map_with_secret_door_art() const
{
    std::optional<GeoMap> display;
    if (game() != GoldBoxGame::pool_of_radiance || overland())
    {
        return display;
    }
    for (const auto &door : script_secret_doors)
    {
        if (door.map != current_area_)
        {
            continue;
        }
        const auto value = machine_.variable(game_cell(EclAddress{door.flag}));
        const bool discovered = (value & door.found) == door.found;
        if (discovered && !door.visible_wall)
        {
            continue;
        }
        if (!display)
        {
            display = map_;
        }
        const auto paint = [&](int x, int y, MapDirection side)
        {
            if (x < 0 || y < 0 || x >= static_cast<int>(display->width) ||
                y >= static_cast<int>(display->height))
            {
                return;
            }
            auto &cell =
                display
                    ->cells[static_cast<unsigned>(y) * display->width + static_cast<unsigned>(x)];
            if (discovered)
            {
                cell.walls[index(side)] = door.visible_wall;
            }
            else
            {
                cell.doors[index(side)] = 0;
            }
        };
        paint(static_cast<int>(door.x), static_cast<int>(door.y), door.side);
        paint(static_cast<int>(door.x) + step_x(door.side),
              static_cast<int>(door.y) + step_y(door.side), reversed(door.side));
    }
    return display;
}

const std::array<opengold::Image, 3> &RolfTourSession::sprites() const noexcept
{
    return sprites_;
}

void RolfTourSession::show_original_walls(bool original) noexcept
{
    original_walls_ = original;
}

const WallArtSet &RolfTourSession::wall_art() const noexcept
{
    return wall_art_;
}

const TownParty &RolfTourSession::party() const noexcept
{
    return party_;
}

const std::vector<Equipment> &RolfTourSession::shop_stock() const noexcept
{
    return shop_service_.shop_stock();
}

std::uint32_t RolfTourSession::shop_price(std::size_t item) const
{
    return shop_service_.price(shop_service_.shop_stock().at(item), campaign_.get());
}

CampCasting RolfTourSession::charm_shopkeeper_from_scroll(MemberId reader, std::uint64_t item,
                                                          std::string_view action)
{
    if (!campaign_ || snapshot_.phase != TourPhase::shopping || magic_barred())
    {
        throw std::runtime_error("Charm Person requires the current shopkeeper as a target.");
    }

    const auto outcome = campaign_->read_shopkeeper_scroll(reader, item, action);

    if (outcome.worked)
    {
        shop_service_.charm_keeper();
        ++snapshot_.revision;
    }

    return outcome;
}

const std::vector<Equipment> &RolfTourSession::treasure_pile() const noexcept
{
    return treasure_service_.treasure_pile();
}

const std::vector<std::string> &RolfTourSession::script_diagnostics() const noexcept
{
    return diagnostics_;
}

const std::optional<Image> &RolfTourSession::picture() const noexcept
{
    return picture_;
}

std::uint16_t RolfTourSession::script_variable(EclAddress address) const
{
    return machine_.variable(address);
}

bool RolfTourSession::position_hidden() const
{
    // The 256-color games keep it in their own cell 1Ah (areaRestricted,
    // mapHidden, STATE_MAP_RESTRICTED); the others where Pool of Radiance's
    // state zone moved.
    constexpr EclAddress pool_no_automap{0x49FB}, vga_map_restricted{0x1A};
    const auto cell =
        vga_engine(game()) ? vga_map_restricted : game_address(pool_no_automap, game());
    return machine_.variable(cell) != 0;
}

bool RolfTourSession::turns_on_party(MemberId id) const
{
    return campaign_ && turncoat(id);
}

const std::optional<opengold::CampaignEncounter> &RolfTourSession::pending_encounter() const
{
    return encounters_.pending_encounter();
}

void RolfTourSession::use_shop_data(const std::filesystem::path &shop_folder,
                                    opengold::ShopStock stock)
{
    auto data = opengold::load_shop_data(shop_folder);
    temples(std::move(data.temples));
    shops(std::move(data.shops), stock);
}

void RolfTourSession::restart()
{
    if (town_ && town_->map)
    {
        map_ = *town_->map;
        wall_art_ = town_->wall_art.get();
    }
    else if (town_ && town_->opening_script)
    {
        // A campaign whose opening loads its first map shows none before.
        map_ = {};
        wall_art_ = {};
    }
    machine_ = EclMachine(program_);
    reset_run();
    doors_.apply_entrances(*this);
}

void RolfTourSession::reset_run()
{
    current_area_ = 0;
    visited_areas_.clear();
    sanctuary_.reset();
    temple_square_.reset();
    seen_areas_.clear();
    camp_service_.restart();
    inn_rest_.reset();
    camp_rest_.reset();
    const auto revision = snapshot_.revision + 1;
    snapshot_ = {};
    snapshot_.revision = revision;
    menu_request_ = delayed_request_ = 0;
    remaining_delay_ = 0;
    party_ = {};
    shop_service_.close();
    picture_.reset();
    event_checkpoint_.reset();
    diagnostics_.clear();
    current_script_ = 0;
    event_stage_ = EventStage::none;
    selected_character_ = {};
    encounters_.reset();
    treasure_service_.restore_loot({});
    doors_.reset();
    who_request_ = damage_request_ = 0;
    damage_writes_.clear();
    snapshot_.choosing_member = false;
    victory_ = false;
    win_training_pending_ = false;
    who_slots_.clear();
    found_spell_.reset();
    vault_service_ = {};
    temple_service_.close();
    service_exit_.reset();
    appraisal_service_.close();
    hall_service_.close();
    answered_question_.reset();
    pending_movement_.reset();
    teleport_arrival_.reset();
    transition_ = message_only_ = false;
    // Rolf's tour of New Phlan shows his sprite; Curse's root sprites are the
    // wilderness's encounters.
    if (town_ && !town_->sprite_archive.empty() && game() == GoldBoxGame::pool_of_radiance)
    {
        for (unsigned n = 0; n < 3; ++n)
        {
            auto decoded =
                decode_ega_sprite(town_->sprite_archive, 12, static_cast<std::uint8_t>(n));
            if (!decoded)
            {
                throw EclError("Cannot restore Rolf sprite");
            }
            sprites_[n] = std::move(decoded.image);
        }
    }
    // Minimal explicit isolated state, not a fabricated whole party/world model.
    for (const std::uint16_t address : std::initializer_list<std::uint16_t>{
             0x03DE, 0x49C9, 0x49FD, 0x4AC5, 0x4A07, 0x4A0F, 0x4A10, 0x4A11, 0x6DE1, 0x6E79,
             0x6E7A, 0x6E7B, 0x6E7C, 0x6E7D, 0x9801, 0xC04B, 0xC04C, 0xC04D, 0xC04E, 0xC04F})
    {
        machine_.bind_variable(game_cell(EclAddress{address}), 0);
    }
    machine_.bind_variable(game_cell(ecl_clock_hour), 12); // Research fixture: midday.
    enable_encounter_commands();
    if (town_)
    {
        configure_town();
    }
    if (town_ && town_->opening_script)
    {
        start_opening();
        return;
    }
    if (!machine_.start_at_for_inspection(entry_))
    {
        fail("Invalid isolated tour entry");
    }
}

void RolfTourSession::enable_encounter_commands()
{
    for (const std::uint8_t opcode : std::initializer_list<std::uint8_t>{12, 13, 14, 45, 49, 58})
    {
        // Pools of Darkness's and the Buck Rogers games' 31h is ACTION MENU,
        // which the machine runs.
        if (opcode == 49 && (later_ecl_commands(game()) || is_buck_rogers(game())))
        {
            continue;
        }
        machine_.enable_host(opcode);
    }
}

// A campaign's opening runs its first script's load entry, as the original's
// game loop does for a new game: the party is already exploring, and its
// first step runs the script's other entries (eclvm.pas, the main loop).
void RolfTourSession::start_opening()
{
    snapshot_.tour_finished = true;
    current_script_ = *town_->opening_script;
    snapshot_.script_id = current_script_;
    // The original's script setup (EclInit): a 3D map is shown and no
    // portrait is up.
    machine_.bind_variable(game_cell(ecl_in_3d_area), 1);
    machine_.bind_variable(game_cell(EclAddress{0x6DE1}), 255);
    event_stage_ = EventStage::none;
    if (!machine_.start(4))
    {
        fail("The campaign's opening script cannot start");
    }
}

void RolfTourSession::fail(std::string diagnostic)
{
    inn_rest_.reset();
    camp_rest_.reset();
    if (snapshot_.tour_finished && event_checkpoint_ && !closed_way_.empty())
    {
        auto message = std::exchange(closed_way_, {});
        roll_back_event();
        notice(std::move(message));
        return;
    }
    closed_way_.clear();
    if (snapshot_.tour_finished && event_checkpoint_)
    {
        diagnostics_.push_back(diagnostic);
        log_diagnostic(LogPriority::error, "event", "rolled back: " + diagnostic);
        try
        {
            roll_back_event();
            notice("This event is not supported yet: " + diagnostic +
                   "\nThe event's changes were rolled back. You can continue exploring.");
            return;
        }
        catch (const std::exception &error)
        {
            // A rollback that cannot finish leaves the tour faulted rather than
            // half restored.
            diagnostic += "\nRolling the event back failed: " + std::string(error.what());
        }
    }
    log_diagnostic(LogPriority::error, "event", "stopped: " + diagnostic);
    snapshot_.phase = TourPhase::faulted;
    snapshot_.diagnostic = std::move(diagnostic);
    snapshot_.continue_ticket = 0;
    ++snapshot_.revision;
}

void RolfTourSession::roll_back_event()
{
    auto saved = std::move(*event_checkpoint_);
    event_checkpoint_.reset();
    teleport_arrival_.reset();
    // The steps that can throw come first: the party's restore checks before
    // it changes anything, and the area change needs the district's map.
    if (campaign_ && saved.campaign)
    {
        campaign_->restore(std::move(*saved.campaign));
    }
    change_area(saved.area);
    machine_ = std::move(saved.machine);
    party_ = std::move(saved.party);
    current_script_ = saved.script;
    map_ = std::move(saved.map);
    treasure_service_.restore_loot(std::move(saved.pending_loot));
    visited_areas_ = std::move(saved.visited_areas);
    seen_areas_ = std::move(saved.seen_areas);
    doors_.roll_back(std::move(saved.entrances), std::move(saved.wand_traps),
                     std::move(saved.opened_doors));
    camp_service_.roll_back(saved.rest_checks);
    travel_mode_ = saved.travel_mode;
    dark_queen_combat_set_ = saved.dark_queen_combat_set;
    vault_service_ = std::move(saved.vault);
    const auto revision = snapshot_.revision + 1;
    snapshot_ = std::move(saved.snapshot);
    snapshot_.revision = revision;
    who_request_ = damage_request_ = 0;
    damage_writes_.clear();
    snapshot_.choosing_member = false;
    snapshot_.game_won = victory_ = false;
    win_training_pending_ = false;
    who_slots_.clear();
    found_spell_.reset();
    vault_service_.close();
    temple_service_.close();
    service_exit_.reset();
    appraisal_service_.close();
    hall_service_.close();
    answered_question_.reset();
    selected_character_ = saved.selected_character;
    member_search_failed_ = saved.member_search_failed;
    pending_movement_.reset();
    transition_ = false;
    delayed_request_ = 0;
    shop_service_.close();
    encounters_.reset();
    snapshot_.sprite_frame = -1;
    picture_.reset();
    ++snapshot_.picture_revision;
    publish_pose();
    snapshot_.script_id = current_script_;
}

void RolfTourSession::publish_pose()
{
    if (is_buck_rogers(game()))
    {
        buck_rogers_.update_solar_map(*this);
        snapshot_.overland = false;
        if (game() == GoldBoxGame::matrix_cubed && machine_.variable(EclAddress{0x4BE6}) == 0x70)
        {
            // The orbit scene and its clinic/port portraits retain the
            // wilderness's eight-way C04D. Their rocket and pictures publish
            // separately from the previous3D district's pose.
            ++snapshot_.revision;
            return;
        }
        if (vga_area_map())
        {
            // These worlds use their native wilderness square, which may
            // lie beyond the retained 3D district. Publish before inspecting
            // that district's obsolete pose; the ordinary controls use this.
            snapshot_.overland = true;
            snapshot_.overland_x = machine_.variable(game_cell(ecl_overland_x));
            snapshot_.overland_y = machine_.variable(game_cell(ecl_overland_y));
            // Losangelorg checks its candidate terrain before moving,
            // using C04D. The other worlds read their coordinates afterwards.
            const auto heading = game() == GoldBoxGame::matrix_cubed && current_script_ == 32
                                     ? ecl_party_facing
                                     : ecl_overland_direction;
            snapshot_.overland_direction = machine_.variable(game_cell(heading)) % 8;
            ++snapshot_.revision;
            return;
        }
    }
    const auto facing = map_direction(machine_.variable(game_cell(ecl_party_facing)));
    const PartyPose next{machine_.variable(game_cell(ecl_party_x)),
                         machine_.variable(game_cell(ecl_party_y)),
                         facing.value_or(MapDirection::north)};
    // Treasures' overland scripts may put the party off the map, which its
    // original lets stand; the view keeps the square it showed last.
    if ((next.x >= map_.width || next.y >= map_.height) && facing &&
        (game() == GoldBoxGame::treasures_of_the_savage_frontier || is_buck_rogers(game())))
    {
        return;
    }
    if (next.x >= map_.width || next.y >= map_.height || !facing)
    {
        throw EclError("Tour wrote an invalid party pose");
    }
    snapshot_.pose = next;
    if (game() == GoldBoxGame::dark_queen_of_krynn &&
        (machine_.state() == EclState::idle || machine_.state() == EclState::completed))
    {
        machine_.bind_variable(EclAddress{0x3D}, native_cell_flags(next.x, next.y));
    }
    snapshot_.overland = overland();
    if (vga_.darkness_area_map(*this))
    {
        vga_.publish_darkness_area_square(*this);
    }
    else if (overland())
    {
        snapshot_.overland_x = machine_.variable(game_cell(ecl_overland_x));
        snapshot_.overland_y = machine_.variable(game_cell(ecl_overland_y));
        snapshot_.overland_direction = machine_.variable(game_cell(ecl_overland_direction)) % 8;
    }
    else
    {
        snapshot_.visited.set(next.y * map_.width + next.x);
        snapshot_.seen.set(next.y * map_.width + next.x);
    }
    ++snapshot_.revision;
}

Image RolfTourSession::observe_view()
{
    if (overland() && town_ && town_->overland)
    {
        // The landmarks the story has revealed or changed (the original's
        // DrawOverlandWindow): each shows its own tile while its condition holds.
        const auto variable = [&](std::uint16_t address)
        {
            return machine_.variable(game_cell(EclAddress{address}));
        };
        const OverlandView view{
            town_->overland->window_start[travel_mode_ - 2] + snapshot_.overland_x,
            snapshot_.overland_y, snapshot_.overland_direction, [&](unsigned landmark)
            {
                switch (landmark)
                {
                case 3:
                    return variable(0x4A8C) != 0xFF;
                case 4:
                    return variable(0x4AD2) != 0 || (variable(0x4A7C) & 8) != 0 ||
                           variable(0x4A9F) == 0;
                case 5:
                    return (variable(0x4AA0) & 2) == 0;
                case 6:
                    return true;
                case 7:
                    return (variable(0x4AA0) & 1) == 0;
                case 8:
                case 9:
                    return variable(0x4AB3) > 0xFD;
                default:
                    return false;
                }
            }};
        // The valley's colors heal once the pollution is stopped, as the
        // original recolors its tiles on the way back from the Pyramid, and
        // stay healed once its rivers open.
        const bool healed = variable(0x4AA2) != 0 || variable(0x4AB3) == 254;
        return render_overland_window(*town_->overland,
                                      healed ? town_->healed_overland_tiles : town_->overland_tiles,
                                      town_->party_icon, view);
    }
    if (vga_.darkness_area_map(*this))
    {
        return vga_.render_darkness_area_map(*this);
    }
    if (snapshot_.solar_map)
    {
        return buck_rogers_.render_solar_map(*this);
    }
    const auto pose = snapshot_.pose;
    if (gateway_overland())
    {
        return render_symbol_map(map_, overland_symbols_, town_->symbol_sets.at(gateway_marks),
                                 pose.x, pose.y, pose.facing);
    }
    if (vga_.treasures_overland(*this))
    {
        return vga_.treasures_overland_view(*this);
    }
    if (game() == GoldBoxGame::dark_queen_of_krynn && town_->dark_queen && !map_.raw.empty())
    {
        const auto square = std::size_t{pose.y} * map_.width + pose.x;
        const auto flags = map_.raw.at(8 + 3 * map_.cells.size() + square);
        const unsigned selector = ((flags & 8) >> 2) | ((flags & 2) >> 1);
        unsigned backdrop = 34;
        if (map_.cells[square].event_high_bit() || selector)
        {
            backdrop = !map_.cells[square].event_high_bit() ? map_.raw[7]
                       : selector < 3                       ? map_.raw[5 + selector]
                                                            : 255;
        }
        const auto hour = machine_.variable(EclAddress{8});
        if (backdrop >= 32 && backdrop != 255 && (hour < 6 || hour >= 20))
        {
            ++backdrop;
        }
        const auto found = town_->dark_queen->backdrops.find(backdrop);
        if (backdrop != 255 && found == town_->dark_queen->backdrops.end())
        {
            throw EclError("Missing Dark Queen backdrop " + std::to_string(backdrop));
        }
        wall_art_.indoor_backdrop = wall_art_.sky_backdrop =
            backdrop == 255 ? std::nullopt : std::optional{found->second};
    }
    const auto display = map_with_secret_door_art();
    auto view = render_exploration_view(display ? *display : map_, wall_art_, pose.x, pose.y,
                                        pose.facing, original_walls_);
    // Before the opening script publishes a pose, (0,0) is only a default
    // value. An early UI refresh must not record it as explored territory.
    if (snapshot_.visited.none())
    {
        return std::move(view.image);
    }
    remember_seen(view.visible);
    return std::move(view.image);
}

void RolfTourSession::remember_seen(const MapKnowledge &cells)
{
    const auto known = snapshot_.seen | cells;
    if (known != snapshot_.seen)
    {
        snapshot_.seen = known;
        ++snapshot_.revision;
    }
}

void RolfTourSession::handle_host(const EclRequest &request)
{
    if (town_ && snapshot_.tour_finished && handle_town_host(request))
    {
        return;
    }
    EclHostReply reply;
    const auto opcode = request.instruction->opcode;
    switch (opcode)
    {
    case 12:
        if (request.arguments[0].number() != 12 || request.arguments[1].number() != 2 ||
            request.arguments[2].number() != 9)
        {
            throw EclError("Unsupported encounter setup in Rolf tour");
        }
        snapshot_.sprite_frame = 2;
        break;
    case 13:
        if (snapshot_.sprite_frame > 0)
        {
            --snapshot_.sprite_frame;
        }
        encounters_.approach();
        break;
    case 14:
        if (request.arguments[0].number() != 255)
        {
            throw EclError("Tour requested an unsupported picture");
        }
        snapshot_.sprite_frame = -1;
        break;
    case 49:
        snapshot_.sprite_frame = -1;
        break;
    case 58:
        remaining_delay_ = 0.22;
        delayed_request_ = request.id;
        ++snapshot_.revision;
        return;
    case 45:
    {
        // The address of the original engine routine the script calls.
        const auto service = request.arguments[0].address();
        const auto routines = ecl_engine_routines(game());
        const auto refresh_gateway_barrier = [&](const MapCell &cell, std::size_t side)
        {
            if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
            {
                // RefreshCurrentMapCell also refreshes GetBarrierType. The
                // overland's next pre-step script reads this cache directly.
                const auto barrier = cell.walls[side] || gateway_overland() ? cell.doors[side] : 1;
                reply.writes.push_back({EclAddress{0x4CF6}, static_cast<std::uint16_t>(barrier)});
            }
        };
        if (service == EclAddress{routines.move_forward})
        {
            const auto facing = map_direction(machine_.variable(game_cell(ecl_party_facing)));
            PartyPose pose{machine_.variable(game_cell(ecl_party_x)),
                           machine_.variable(game_cell(ecl_party_y)),
                           facing.value_or(MapDirection::north)};
            if (pose.x >= map_.width || pose.y >= map_.height || !facing)
            {
                throw EclError("Invalid scripted movement pose");
            }
            pose.x = map_.wrapped_x(static_cast<int>(pose.x) + step_x(pose.facing));
            pose.y = map_.wrapped_y(static_cast<int>(pose.y) + step_y(pose.facing));
            const auto &cell = map_.at(pose.x, pose.y);
            reply.writes = {{game_cell(ecl_party_x), static_cast<std::uint16_t>(pose.x)},
                            {game_cell(ecl_party_y), static_cast<std::uint16_t>(pose.y)},
                            {game_cell(ecl_wall_ahead), cell.walls[index(pose.facing)]},
                            {game_cell(ecl_cell_event), cell.event_raw}};
            refresh_gateway_barrier(cell, index(pose.facing));
            if (game() == GoldBoxGame::dark_queen_of_krynn)
            {
                reply.writes.push_back({EclAddress{0x3D}, native_cell_flags(pose.x, pose.y)});
            }
        }
        else if (service == EclAddress{routines.redraw_view} ||
                 service == EclAddress{routines.refresh_wall_ahead})
        {
            auto x = machine_.variable(game_cell(ecl_party_x)),
                 y = machine_.variable(game_cell(ecl_party_y));
            const auto f = machine_.variable(game_cell(ecl_party_facing));
            // The Buck Rogers games' map wraps round a square off it, a
            // number past 15 to 0 and one below 0 to 15, but in script 80's
            // (view3d.pas GetWallType).
            constexpr unsigned unwrapped_map_script = 80;
            // So does Pool of Radiance's, but in scripts 0 and 10 (view3d.pas
            // GetMapEvent). Its training hall throws a beaten party out onto
            // one of four squares by a roll of five (ECL3:11 A11Fh): the fifth
            // reads a row off the map, which wraps to the street at row 0.
            const bool pool_wraps = game() == GoldBoxGame::pool_of_radiance &&
                                    current_script_ != 0 && current_script_ != 10;
            if ((is_buck_rogers(game()) && current_script_ != unwrapped_map_script) || pool_wraps)
            {
                const auto wrap = [](std::uint16_t cell) -> std::uint16_t
                {
                    return cell < 16 ? cell : static_cast<std::int8_t>(cell & 0xFF) < 0 ? 15 : 0;
                };
                x = wrap(x);
                y = wrap(y);
            }
            // Treasures' overland scripts may put the party off the map for
            // a moment, where its original finds no wall and no event.
            const bool off_map = x >= map_.width || y >= map_.height;
            if ((off_map && game() != GoldBoxGame::treasures_of_the_savage_frontier &&
                 !is_buck_rogers(game())) ||
                f >= 4)
            {
                throw EclError("Invalid redraw pose " + std::to_string(x) + "," +
                               std::to_string(y) + " facing " + std::to_string(f));
            }
            reply.writes = {{game_cell(ecl_wall_ahead),
                             static_cast<std::uint16_t>(off_map ? 0 : map_.at(x, y).walls[f])},
                            {game_cell(ecl_cell_event),
                             static_cast<std::uint16_t>(off_map ? 0 : map_.at(x, y).event_raw)}};
            // The original wraps only the look-up and keeps the square; the
            // tour has no pose off its map, so the party stands where it looked.
            if (pool_wraps && (x != machine_.variable(game_cell(ecl_party_x)) ||
                               y != machine_.variable(game_cell(ecl_party_y))))
            {
                reply.writes.push_back({game_cell(ecl_party_x), x});
                reply.writes.push_back({game_cell(ecl_party_y), y});
            }
            if (!off_map)
            {
                refresh_gateway_barrier(map_.at(x, y), f);
            }
            if (game() == GoldBoxGame::dark_queen_of_krynn)
            {
                reply.writes.push_back({EclAddress{0x3D}, native_cell_flags(x, y)});
            }
            ++snapshot_.redraws;
            // Curse's redraw draws the view over the picture a script showed.
            if (game() != GoldBoxGame::pool_of_radiance &&
                service == EclAddress{routines.redraw_view})
            {
                picture_.reset();
                picture_animation_id_.reset();
            }
        }
        else if (service == EclAddress{routines.duel})
        {
            // The original's one-on-one duel: the next COMBAT is the
            // selected member's alone (coab's isDuel).
            encounters_.duel(false);
        }
        else if (service == EclAddress{routines.mirror_duel})
        {
            // The training hall's arena duel (eclmenu.pas CharFightsAlone):
            // the selected member fights alone against a copy of itself.
            encounters_.duel(true);
        }
        else if (service == EclAddress{routines.sound})
        {
            // The original plays its footstep for selector 8 and its fireball
            // for 10, Valhingen Graveyard's thunder (coab CMD_Call). Curse
            // plays the footstep for any other selector too.
            auto selector = machine_.variable(game_cell(EclAddress{0x03DE}));
            if (game() != GoldBoxGame::pool_of_radiance && selector != 10)
            {
                selector = 8;
            }
            if (selector != 8 && selector != 10)
            {
                throw EclError("Unsupported tour sound selector");
            }
            if (selector == 8)
            {
                ++snapshot_.footsteps; // Presentation plays an original OpenGoldBox footstep cue.
            }
            else
            {
                ++snapshot_.thunder;
            }
            sound_effect_played();
        }
        else if (service == EclAddress{routines.portrait_animation_step})
        {
            // Curse steps the portrait animation a frame; the view shows it whole.
        }
        else if (service == EclAddress{0x0806} || service == EclAddress{0x2C4E} ||
                 service == EclAddress{0x2C51} || service == EclAddress{0xC003} ||
                 service == EclAddress{0xC009} || service == EclAddress{0xC01B})
        {
            // The original engine runs only its six known routines and does
            // nothing for any other address, such as the wilderness scripts'
            // map redraws and recolourings.
        }
        else
        {
            throw EclError("Unsupported native service in tour: " +
                           std::to_string(service.location));
        }
        break;
    }
    default:
        throw EclError("Unsupported tour host request: " +
                       std::string(ecl_opcode(opcode, game()).name));
    }
    if (!machine_.resume_host(request.id, reply))
    {
        throw EclError("Tour host reply rejected");
    }
    if (opcode == 45 &&
        (request.arguments[0].address() == EclAddress{ecl_engine_routines(game()).redraw_view} ||
         request.arguments[0].address() == EclAddress{ecl_engine_routines(game()).move_forward}))
    {
        publish_pose();
    }
    ++snapshot_.revision;
}

void RolfTourSession::pause_for_script_choice(std::uint64_t request)
{
    rune_scroll_.clear();
    menu_request_ = request;
    snapshot_.continue_ticket = ++next_ticket_;
    snapshot_.phase = TourPhase::awaiting_continue;
    ++snapshot_.prompts;
    ++snapshot_.revision;
}

bool RolfTourSession::automatic_encounter_continue() const
{
    // ECL2:20 uses the ordinary Continue subroutine here on the way from
    // surprise to combat. Its other callers retain their script choices.
    constexpr auto surprise_continue = 0x9C60;
    constexpr auto continue_menu = 0xB6BC;
    const auto &trace = machine_.trace();
    return game() == GoldBoxGame::pool_of_radiance && current_script_ == 20 &&
           snapshot_.phase == TourPhase::awaiting_continue && snapshot_.choices.size() == 1 &&
           trace.size() >= 2 && trace.back() == continue_menu &&
           trace[trace.size() - 2] == surprise_continue;
}

void RolfTourSession::advance(double seconds)
{
    if (snapshot_.phase != TourPhase::running)
    {
        return;
    }
    if (!std::isfinite(seconds) || seconds < 0)
    {
        return;
    }
    try
    {
        // A camp whose romance scene is told, or made from an open camp
        // menu, goes on.
        if (std::exchange(camp_resumes_, false))
        {
            finish_event();
            return;
        }
        // A camp waiting for its casters' spells ends once they are chosen.
        if (camp_service_.memorizing())
        {
            if (!campaign_ || !campaign_->state().spell_rest)
            {
                // The script's cells show the members as the camp left them,
                // so the event's end reads back no stale one.
                for (const auto &w : character_reply(selected_character_).writes)
                {
                    machine_.bind_variable(w.address, w.value);
                }
                finish_event();
            }
            return;
        }
        if (delayed_request_)
        {
            remaining_delay_ -= std::min(seconds, 1.0);
            if (remaining_delay_ > 0)
            {
                return;
            }
            if (!machine_.resume_host(delayed_request_, {}))
            {
                throw EclError("Delayed reply rejected");
            }
            delayed_request_ = 0;
        }
        for (unsigned requests = 0; requests < 64; ++requests)
        {
            auto result = machine_.run(256);
            if (result.state == EclState::faulted)
            {
                fail(std::move(result.diagnostic));
                return;
            }

            if (result.state == EclState::completed ||
                (result.request && (result.request->kind == EclRequestKind::menu ||
                                    result.request->kind == EclRequestKind::input_number ||
                                    result.request->kind == EclRequestKind::input_string)))
            {
                answered_question_.reset();
            }

            if (result.state == EclState::completed)
            {
                if (town_ && snapshot_.tour_finished)
                {
                    finish_event();
                    return;
                }
                snapshot_.phase = TourPhase::completed;
                snapshot_.tour_finished = true;
                publish_pose();
                return;
            }
            if (!result.request)
            {
                return; // Instruction budget yield.
            }
            auto &request = *result.request;
            if (request.kind == EclRequestKind::text)
            {
                if (const auto detour = full_party_detour(request))
                {
                    if (!machine_.resume(request.id, std::nullopt, detour))
                    {
                        throw EclError("Text detour rejected");
                    }

                    continue;
                }

                const auto original_text = request.text;
                if (game() == GoldBoxGame::gateway_to_the_savage_frontier && request.instruction)
                {
                    offer_inn_rest(request.instruction->address);
                }
                // Cleared text keeps a rune scroll on screen until the next
                // pause, as the original drew its runes above the text.
                if (campaign_ && request.instruction)
                {
                    request.text =
                        gold_script_text(game(), current_script_, request.instruction->address,
                                         std::move(request.text), campaign_->coin_rates());
                }

                if (campaign_ && game() == GoldBoxGame::pool_of_radiance)
                {
                    request.text =
                        HallService::greeting_classes(*campaign_, std::move(request.text));
                }

                if (request.clear)
                {
                    snapshot_.dialogue = rune_scroll_;
                    snapshot_.authored_dialogue.clear();
                    snapshot_.mark_authored_dialogue();
                }
                if (campaign_ && game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
                    current_script_ == 0 && request.instruction)
                {
                    // New Phlan's inn names one platinum in its authored script
                    // (ECL3:0). The transaction uses the same ruleset's rate.
                    const auto address = request.instruction->address;
                    // Inns and temples share the script that sends the party
                    // outside after it declines. Keep the entrance for after it runs.
                    if (address == 0xAA3B)
                    {
                        service_exit_ = service_entrance();
                    }
                    if (address == 0xA15C || address == 0xA20D)
                    {
                        const auto rates = campaign_->coin_rates();
                        const auto fee = rates.worth[static_cast<std::size_t>(Coin::platinum)] /
                                         rates.worth[rates.price_coin];
                        request.text =
                            address == 0xA15C
                                ? "A room costs the party " + std::to_string(fee) +
                                      " gp. Do you want to stay?"
                                : "The party needs " + std::to_string(fee) + " gp to stay here.";
                    }
                }
                const auto start = snapshot_.dialogue.size();
                snapshot_.dialogue = join_script_text(std::move(snapshot_.dialogue), request.text);
                if (request.text == original_text)
                {
                    snapshot_.mark_authored_dialogue(start);
                }
                if (snapshot_.dialogue.size() > 8192)
                {
                    throw EclError("Tour dialogue exceeds limit");
                }
                // Slums ECL2:20 prints Ohlo's dismissal, then jumps to another
                // PRINTCLEAR and moves the party outside in the same script run.
                constexpr std::uint16_t ohlo_empty_handed = 0xA2D4;
                if (game() == GoldBoxGame::pool_of_radiance && current_area_ == 20 &&
                    current_script_ == 20 && request.instruction &&
                    request.instruction->address == ohlo_empty_handed)
                {
                    snapshot_.choices = {"Continue"};
                    pause_for_script_choice(request.id);
                    return;
                }
                if (!machine_.resume(request.id))
                {
                    throw EclError("Text acknowledgement rejected");
                }
                ++snapshot_.revision;
            }
            else if (request.kind == EclRequestKind::menu)
            {
                // Pool's proclamation event calls the same Continue routine as
                // other dialogues. Acknowledge only the call from the wall notice.
                const auto &trace = machine_.trace();
                if (game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
                    current_script_ == 0 && request.choices.size() == 1 && request.instruction &&
                    request.instruction->address == 0xAF1F && trace.size() >= 2 &&
                    trace[trace.size() - 2] == 0xAC21)
                {
                    if (!machine_.resume(request.id, 0))
                    {
                        throw EclError("Proclamation notice acknowledgement rejected");
                    }
                    continue;
                }
                // Countdown has no engine WinGame call. Its final authored
                // continue prompt follows Wilma's "your mission is over"
                // (ECL6:98 9F2Dh), before the script returns to Salvation.
                if (game() == GoldBoxGame::countdown_to_doomsday && current_script_ == 98 &&
                    request.instruction && request.instruction->opcode == 0x29 &&
                    request.instruction->address == 0x9F2D)
                {
                    read_character();
                    snapshot_.game_won = true;
                }
                if (request.vertical && !request.text.empty())
                {
                    const auto start = snapshot_.dialogue.size();
                    snapshot_.dialogue += "\n" + request.text;
                    snapshot_.mark_authored_dialogue(start + 1);
                }
                // The later games' journal entries and action menus say their
                // words first, as Death Knights' and the Buck Rogers games'
                // log book does (eclvm.pas, EclJournalEntry, EclLogbookEntry);
                // a journal entry clears the box for them.
                else if (!request.text.empty())
                {
                    if (request.clear)
                    {
                        snapshot_.authored_dialogue.clear();
                    }
                    const auto start = request.clear ? 0 : snapshot_.dialogue.size() + 1;
                    snapshot_.dialogue =
                        request.clear ? request.text : snapshot_.dialogue + "\n" + request.text;
                    snapshot_.mark_authored_dialogue(start);
                }
                if (request.instruction && request.instruction->opcode == 44)
                {
                    announce_spokesman();
                }
                snapshot_.choices = std::move(request.choices);
                // Some shop rooms connect to other places. Keep that route open
                // when declining the shopkeeper's offer sends the party outside.
                if (snapshot_.choices.size() == 2 && shop_browse_offer() && shop_has_passage())
                {
                    snapshot_.choices.push_back("Pass through");
                }
                pause_for_script_choice(request.id);
                return;
            }
            else if (request.kind == EclRequestKind::host)
            {
                handle_host(request);
                if (delayed_request_ || snapshot_.phase != TourPhase::running)
                {
                    return;
                }
            }
            else if (request.kind == EclRequestKind::input_number ||
                     request.kind == EclRequestKind::input_string)
            {
                menu_request_ = request.id;
                snapshot_.continue_ticket = ++next_ticket_;
                snapshot_.number_input = request.kind == EclRequestKind::input_number;
                snapshot_.phase = TourPhase::awaiting_input;
                ++snapshot_.revision;
                return;
            }
            else
            {
                throw EclError("Unexpected input request");
            }
        }
    }
    catch (const std::exception &error)
    {
        fail(error.what());
    }
}

EclMachine &RolfTourSession::script_machine() noexcept
{
    return machine_;
}

const EclMachine &RolfTourSession::script_machine() const noexcept
{
    return machine_;
}

CampaignParty *RolfTourSession::campaign() const noexcept
{
    return campaign_.get();
}

TourSnapshot &RolfTourSession::screen() noexcept
{
    return snapshot_;
}

std::uint64_t RolfTourSession::new_ticket() noexcept
{
    return ++next_ticket_;
}

PartySlot RolfTourSession::selected_character() const noexcept
{
    if (selected_character_.index == ecl_scanned_slots && is_buck_rogers(game()) && campaign_)
    {
        return script_member_slot(machine_.variable(BuckRogersHost::character_place));
    }
    return selected_character_;
}

void RolfTourSession::select_character(PartySlot slot) noexcept
{
    selected_character_ = slot;
}

Difficulty RolfTourSession::played_difficulty() const noexcept
{
    return difficulty_;
}

const PhlanResources &RolfTourSession::town_resources() const
{
    return *town_;
}

TownParty &RolfTourSession::town_party() noexcept
{
    return party_;
}

const TourSnapshot &RolfTourSession::screen() const noexcept
{
    return snapshot_;
}

unsigned RolfTourSession::current_script() const noexcept
{
    return current_script_;
}

unsigned RolfTourSession::current_area() const noexcept
{
    return current_area_;
}

GeoMap &RolfTourSession::loaded_map() noexcept
{
    return map_;
}

const GeoMap &RolfTourSession::loaded_map() const noexcept
{
    return map_;
}

WallArtSet &RolfTourSession::loaded_wall_art() noexcept
{
    return wall_art_;
}

std::array<Image, 3> &RolfTourSession::encounter_sprites() noexcept
{
    return sprites_;
}

std::optional<Image> &RolfTourSession::shown_picture() noexcept
{
    return picture_;
}

std::optional<unsigned> &RolfTourSession::shown_animation() noexcept
{
    return picture_animation_id_;
}

std::vector<EclMemoryWrite> &RolfTourSession::damage_writes() noexcept
{
    return damage_writes_;
}

const std::optional<ExplorationCommand> &RolfTourSession::pending_movement() const noexcept
{
    return pending_movement_;
}

DifficultySetting RolfTourSession::difficulty_setting() const noexcept
{
    return difficulty_setting_;
}

unsigned RolfTourSession::encounter_challenge() const noexcept
{
    return encounter_challenge_;
}

unsigned RolfTourSession::dark_queen_combat_set() const noexcept
{
    return dark_queen_combat_set_;
}

unsigned RolfTourSession::travel_mode() const noexcept
{
    return travel_mode_;
}

TreasureService &RolfTourSession::treasure_service() noexcept
{
    return treasure_service_;
}

ShopService &RolfTourSession::shop_service() noexcept
{
    return shop_service_;
}

CampService &RolfTourSession::camp_service() noexcept
{
    return camp_service_;
}

BuckRogersMenuService &RolfTourSession::buck_rogers_menus() noexcept
{
    return buck_rogers_menus_;
}

ShipService &RolfTourSession::ship_service() noexcept
{
    return ship_service_;
}

bool RolfTourSession::party_resting() const noexcept
{
    return event_stage_ == EventStage::camp_interrupted;
}

bool RolfTourSession::event_searched() const noexcept
{
    return event_searched_;
}

std::optional<WandSign> RolfTourSession::point_wand_of_secrets(MemberId member, std::uint64_t item)
{
    return doors_.point_wand_of_secrets(*this, member, item);
}

void RolfTourSession::romance_told() noexcept
{
    romance_told_ = camp_resumes_ = true;
}

void RolfTourSession::keep_event() noexcept
{
    event_checkpoint_.reset();
}

bool RolfTourSession::turncoat(MemberId id) const
{
    return encounters_.turncoat(*this, id);
}

bool RolfTourSession::magic_barred() const
{
    return vga_.magic_barred(*this);
}

bool RolfTourSession::vga_area_map() const
{
    return vga_.vga_area_map(*this);
}

std::optional<rules::Romance> RolfTourSession::treasures_romance() const
{
    return vga_.treasures_romance(*this);
}

bool RolfTourSession::turn_colors(double seconds)
{
    return vga_.turn_colors(*this, seconds);
}

bool RolfTourSession::camp_offers_fix() const
{
    return vga_.camp_offers_fix(*this);
}

bool RolfTourSession::camp_offers_crown() const
{
    return vga_.camp_offers_crown(*this);
}

bool RolfTourSession::camp_crown()
{
    return vga_.camp_crown(*this);
}

unsigned RolfTourSession::camp_crystals() const
{
    return vga_.camp_crystals(*this);
}

std::optional<ItemPage> RolfTourSession::item_page(MemberId member, std::uint64_t item) const
{
    const auto &sources = campaign()->member(member).item_sources;
    const auto source = sources.find(item);
    return source == sources.end() ? std::nullopt : vga_.item_page(*this, source->second.stored);
}

GatewayCampQuest RolfTourSession::gateway_camp_quest() const
{
    return vga_.gateway_camp_quest(*this);
}

original::SolarMapState RolfTourSession::solar_map_state() const
{
    return buck_rogers_.solar_map_state(*this);
}

std::optional<std::size_t> RolfTourSession::orbited_body() const
{
    return buck_rogers_.orbited_body(*this);
}

TeamShip RolfTourSession::team_ship() const
{
    return buck_rogers_.team_ship(*this);
}

std::vector<CombatArt> RolfTourSession::buck_rogers_team_art() const
{
    return BuckRogersHost::buck_rogers_team_art(*this);
}

bool RolfTourSession::matrix_ending_completed() const
{
    return buck_rogers_.matrix_ending_completed(*this);
}

const std::vector<AnimationFrame> *RolfTourSession::monster_picture() const
{
    return encounters_.monster_picture(*this);
}

bool RolfTourSession::start_encounter()
{
    return encounters_.start_encounter(*this);
}

bool RolfTourSession::resolve_combat(const rules::Snapshot &result)
{
    return encounters_.resolve_combat(*this, result);
}

bool RolfTourSession::reject_combat(std::string diagnostic)
{
    return encounters_.reject_combat(*this, std::move(diagnostic));
}

void RolfTourSession::log_player(const std::string &action) const
{
    if (!diagnostic_log_enabled())
    {
        return;
    }
    static constexpr std::array<std::string_view, 4> facings{"north", "east", "south", "west"};
    const auto facing = static_cast<std::size_t>(snapshot_.pose.facing);
    log_diagnostic(LogPriority::info, "player",
                   action + " (area " + std::to_string(snapshot_.area_id) + " at " +
                       std::to_string(snapshot_.pose.x) + "," + std::to_string(snapshot_.pose.y) +
                       " facing " + std::string(facing < facings.size() ? facings[facing] : "?") +
                       ")");
}

bool RolfTourSession::continue_dialogue(std::uint64_t ticket)
{
    return choose(ticket, 0);
}

void RolfTourSession::encounter_challenge(unsigned challenge)
{
    encounter_challenge_ = std::min(challenge, max_encounter_challenge);
}

void RolfTourSession::reseed_dice(std::uint32_t seed)
{
    machine_.seed_random(seed);
}

bool RolfTourSession::camp(RestKind kind)
{
    return start_camp(kind, std::nullopt);
}

bool RolfTourSession::camp(std::chrono::minutes length, bool automatic_healing)
{
    return campaign_ && campaign_->rule_module().rests_any_length() &&
           start_camp(RestKind::long_rest, length, automatic_healing);
}

bool RolfTourSession::start_inn_rest(const InnRestRequest &request)
{
    if (!snapshot_.inn_rest_offered || !can_camp())
    {
        return false;
    }
    inn_rest_ = request;
    log_player("rests at an inn");
    snapshot_.dialogue.clear();
    if (game() == GoldBoxGame::pool_of_radiance && picture_)
    {
        picture_.reset();
        picture_animation_id_.reset();
        ++snapshot_.picture_revision;
    }
    begin_event(EventTrigger::camp);
    advance(0);
    return true;
}

bool RolfTourSession::camp_with_options(const InnRestRequest &request)
{
    if (!can_camp())
    {
        return false;
    }
    camp_rest_ = request;
    return start_camp(RestKind::long_rest, std::nullopt);
}

void RolfTourSession::decline_inn_rest()
{
    if (!snapshot_.inn_rest_offered)
    {
        return;
    }
    snapshot_.inn_rest_offered = false;
    snapshot_.inn_shop_open_minute.reset();
    service_exit_.reset();
    decline_camp();
    snapshot_.camp_offered = false;
    if (game() == GoldBoxGame::pool_of_radiance && picture_)
    {
        picture_.reset();
        picture_animation_id_.reset();
        ++snapshot_.picture_revision;
    }
    ++snapshot_.revision;
}

bool RolfTourSession::open_camp()
{
    if (game() != GoldBoxGame::treasures_of_the_savage_frontier || !can_camp())
    {
        return false;
    }
    log_player("opens the camp menu");
    snapshot_.dialogue.clear();
    begin_event(EventTrigger::camp);
    camp_opening_ = true;
    advance(0);
    return true;
}

bool RolfTourSession::can_camp() const
{
    return town_ && campaign_ && snapshot_.phase == TourPhase::completed &&
           !matrix_ending_completed() && !campaign_->in_combat() &&
           !campaign_->state().short_rest && !campaign_->state().spell_rest &&
           !campaign_->state().training_rest;
}

bool RolfTourSession::start_camp(RestKind kind, std::optional<std::chrono::minutes> length,
                                 bool automatic_healing)
{
    if (kind != RestKind::short_rest && kind != RestKind::long_rest)
    {
        return false;
    }
    if (!can_camp())
    {
        return false;
    }
    camp_service_.start(kind, length, automatic_healing);
    log_player(kind == RestKind::long_rest ? "camps for a Long Rest" : "camps for a Short Rest");
    // The camp's outcome is the news, not what the last event said.
    snapshot_.dialogue.clear();
    begin_event(EventTrigger::camp);
    advance(0);
    return true;
}

bool RolfTourSession::can_look() const
{
    return !snapshot_.solar_map && !(krynn_game(game()) && (overland() || vga_area_map()));
}

bool RolfTourSession::explore(ExplorationCommand command)
{
    if (matrix_ending_completed() || (command == ExplorationCommand::look && !can_look()))
    {
        return false;
    }
    if (command == ExplorationCommand::camp)
    {
        return camp(RestKind::long_rest);
    }
    if (snapshot_.phase != TourPhase::completed ||
        (campaign_ && (campaign_->in_combat() || campaign_->state().short_rest ||
                       campaign_->state().spell_rest || campaign_->state().training_rest)))
    {
        return false;
    }
    static constexpr std::array<std::string_view, 14> commands{
        "turns left", "turns right",    "turns around",   "steps forward", "looks",
        "camps",      "goes north",     "goes northeast", "goes east",     "goes southeast",
        "goes south", "goes southwest", "goes west",      "goes northwest"};
    log_player(std::string(commands.at(static_cast<std::size_t>(command))));
    if (town_)
    {
        // On the wilderness map the party steps in eight directions; in a 3D
        // area it walks forward and turns.
        const bool step = command >= ExplorationCommand::north;
        // So does Pools of Darkness's party on its area map, and the Buck
        // Rogers games' rocket on the solar map, which has no Look.
        const bool stepping_map = overland() || vga_area_map() || snapshot_.solar_map;
        if (step != stepping_map && command != ExplorationCommand::look)
        {
            return false;
        }
        if (step)
        {
            if (!snapshot_.solar_map)
            {
                const auto direction = static_cast<unsigned>(command) -
                                       static_cast<unsigned>(ExplorationCommand::north);
                machine_.bind_variable(game_cell(ecl_overland_direction),
                                       static_cast<std::uint16_t>(direction));
                if (game() == GoldBoxGame::matrix_cubed && current_script_ == 32 && vga_area_map())
                {
                    // Losangelorg's pre-step reads C04D directly for
                    // its eight-way terrain lookup, rather than the proxy.
                    machine_.bind_variable(game_cell(ecl_party_facing),
                                           static_cast<std::uint16_t>(direction));
                }
                snapshot_.overland_direction = direction;
            }
            pending_movement_ = command;
            begin_event(EventTrigger::step);
        }
        else if (command == ExplorationCommand::forward)
        {
            pending_movement_ = command;
            begin_event(EventTrigger::step);
        }
        else if (command == ExplorationCommand::look)
        {
            // Look takes ten minutes, as every game's map menu L does
            // (AdvanceTime(1, 2)): Gateway's party waits so for the Kraken's
            // Pearl Chest, as its cluebook bids.
            begin_event(EventTrigger::look, std::nullopt, std::chrono::minutes{10});
        }
        else
        {
            move_party(command);
            return true;
        } // Original map menu turns without running search_location.
        advance(0);
        return true;
    }
    auto pose = snapshot_.pose;
    if (command == ExplorationCommand::turn_left)
    {
        pose.facing = turned_left(pose.facing);
    }
    else if (command == ExplorationCommand::turn_right)
    {
        pose.facing = turned_right(pose.facing);
    }
    else if (command == ExplorationCommand::turn_around)
    {
        pose.facing = reversed(pose.facing);
    }
    else
    {
        const auto &edge = map_.at(pose.x, pose.y);
        const int x = static_cast<int>(pose.x) + step_x(pose.facing),
                  y = static_cast<int>(pose.y) + step_y(pose.facing);
        if (x < 0 || y < 0 || x >= static_cast<int>(map_.width) ||
            y >= static_cast<int>(map_.height) || edge.walls[index(pose.facing)] ||
            edge.doors[index(pose.facing)])
        {
            return false;
        }
        const auto &other = map_.at(x, y);
        const auto reverse = reversed(pose.facing);
        if (other.walls[index(reverse)] || other.doors[index(reverse)])
        {
            return false;
        }
        pose.x = x;
        pose.y = y;
    }
    machine_.bind_variable(game_cell(ecl_party_x), static_cast<std::uint16_t>(pose.x));
    machine_.bind_variable(game_cell(ecl_party_y), static_cast<std::uint16_t>(pose.y));
    machine_.bind_variable(game_cell(ecl_party_facing),
                           static_cast<std::uint16_t>(index(pose.facing)));
    const auto &cell = map_.at(pose.x, pose.y);
    machine_.bind_variable(game_cell(ecl_wall_ahead), cell.walls[index(pose.facing)]);
    machine_.bind_variable(game_cell(ecl_cell_event), cell.event_raw);
    publish_pose();
    return true;
}
} // namespace opengold::por
