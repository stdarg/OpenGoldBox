#include "opengold/ua_session.h"
#include "opengold/authored_items.h"

#include "archive_io.h"
#include "script_damage.h"
#include "ua_event_fields.h"
#include "opengold/little_endian.h"
#include "opengold/original_spells.h"
#include "opengold/directions.h"
#include "opengold/encounter_formation.h"
#include "opengold/npc_shares.h"
#include "opengold/path_text.h"
#include "opengold/ua_combat.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace opengold::ua
{
namespace
{

using detail::header_spots;
using detail::kit_facing;
using por::MapDirection;
using por::TourPhase;

constexpr std::size_t event_count = 100, event_size = 20;
// The area header's outdoor combat set and an overland area's sets by zone.
constexpr std::size_t header_outdoor_set = 0xD, header_zone_sets = 0x108;
// A fight's monsters take ids from here, as the DAX games' do.
constexpr rules::EntityId first_monster_id = 1000;

// The overhead map of a dungeon whose header allows it (bit 0 of +7), as
// the kit's map shows it (view3d.c, map_wall): a wall where a picture stops
// a step or hides a secret door, a door where one opens or looks as if it
// would (a false door); the 16 by 16 squares from (left, top).
[[nodiscard]] std::optional<por::GeoMap> overhead_map(const DesignArea &area, unsigned left,
                                                      unsigned top)
{
    constexpr std::size_t header_flags = 7;
    if (area.overland() || (area.area.header[header_flags] & 1) == 0)
    {
        return std::nullopt;
    }
    por::GeoMap map;
    const unsigned columns = std::min<unsigned>(area.area.columns - left, map.width);
    const unsigned rows = std::min<unsigned>(area.area.rows - top, map.height);
    for (unsigned y = 0; y < rows; ++y)
    {
        for (unsigned x = 0; x < columns; ++x)
        {
            const auto &square =
                area.area.squares[std::size_t{top + y} * area.area.columns + left + x];
            auto &cell = map.cells[std::size_t{y} * map.width + x];
            for (std::size_t side = 0; side < 4; ++side)
            {
                const auto wall = square.walls[side];
                if ((wall & 0x0F) == 0)
                {
                    continue;
                }
                const auto kind = wall_kind(wall);
                const bool hidden = kind == WallKind::blocked || kind == WallKind::open_secret ||
                                    kind == WallKind::locked_secret ||
                                    kind == WallKind::locked_wizard_secret;
                (hidden ? cell.walls : cell.doors)[side] = 1;
            }
        }
    }
    return map;
}

// Where a 16-square window over an axis of `extent` squares starts to keep
// `at` in its middle (view3d.c, map_scroll centering the party).
[[nodiscard]] unsigned map_window_start(unsigned at, unsigned extent)
{
    constexpr unsigned size = 16;
    if (extent <= size)
    {
        return 0;
    }
    return std::min(at > size / 2 ? at - size / 2 : 0U, extent - size);
}

// An item's name in the kit's words, last first, and the name it shows
// before it is identified (hero.c, item_name). Its count is the inventory's
// quantity, not a part of its name (DEVIATIONS.md).
void name_item(por::Equipment &item, std::span<const std::string> words)
{
    if (words.empty())
    {
        return;
    }
    item.decoded_name = por::item_name(item.stored, words);
    item.unidentified_name = por::item_name(item.stored, words, item.stored.hidden_name_words);
}

// A file of the design's folder, or else of the kit's first disk.
[[nodiscard]] std::vector<std::uint8_t> read_item_file(const DesignFiles &files,
                                                       const std::string &name)
{
    for (const auto &folder : {files.design(), files.kit() / "DISK1"})
    {
        const auto path = folder / name;
        if (!folder.empty() && std::filesystem::is_regular_file(path))
        {
            return por::detail::read_named_file(path, name);
        }
    }
    throw std::runtime_error("The kit's " + name + " is missing");
}

[[nodiscard]] std::vector<por::ItemTemplate> read_item_types(const DesignFiles &files)
{
    auto types = por::decode_item_templates(read_item_file(files, "ITEMS.DAT"),
                                            GoldBoxGame::unlimited_adventures);
    if (!types)
    {
        throw std::runtime_error("ITEMS.DAT does not decode");
    }
    return std::move(*types);
}

[[nodiscard]] Monster read_monster(const DesignFiles &files, unsigned number)
{
    const auto bytes = files.data("MONST", number);
    if (!bytes)
    {
        throw std::runtime_error("The design has no monster " + std::to_string(number));
    }
    auto monster = decode_monster(*bytes);
    if (!monster)
    {
        throw std::runtime_error("Monster " + std::to_string(number) + " does not decode");
    }
    return std::move(*monster);
}

// A MONST record's tail: its 16 items (ITEM.DAT numbers, FFh a scroll), the
// charges they come with, by number into the kit's table.
constexpr std::size_t tail_items = 0x18E, tail_charges = 0x19E, tail_item_count = 16;
constexpr std::array<std::uint8_t, 16> charge_table{0,  1,  2,  4,  6,  8,  10, 12,
                                                    15, 20, 25, 30, 40, 50, 75, 100};
constexpr std::uint8_t scroll_number = 0xFF;

// The class bits an item's class byte must share for a creature to ready it
// (the kit's class order: cleric, knight, fighter, paladin, ranger,
// magic-user, thief).
constexpr std::array<std::uint8_t, 7> class_bits{0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04};

// The kit's races (0 elf, 1 half-elf, 2 dwarf, 3 gnome, 4 halfling, 5 human,
// 6 a monster) by the original rules' numbers.
constexpr std::array<std::uint8_t, 7> original_races{2, 4, 1, 3, 5, 7, 0};

// A MONST record as the original rules read a creature's record.
[[nodiscard]] por::CharacterRecord monster_record(const Monster &monster, rules::Footprint icon)
{
    const auto &raw = monster.raw;
    por::CharacterRecord record;
    record.game = GoldBoxGame::unlimited_adventures;
    record.raw.assign(raw.begin(), raw.begin() + tail_items);
    record.name = monster.name;
    // The six abilities from +70h, a base and a current score each
    // (Strength, Intelligence, Wisdom, Dexterity, Constitution, Charisma),
    // then exceptional Strength.
    const auto scores_at = [&raw](std::size_t at)
    {
        por::AbilityScores scores;
        scores.strength = raw[at];
        scores.intelligence = raw[at + 2];
        scores.wisdom = raw[at + 4];
        scores.dexterity = raw[at + 6];
        scores.constitution = raw[at + 8];
        scores.charisma = raw[at + 10];
        scores.exceptional_strength = raw[0x7C];
        return scores;
    };
    record.abilities = scores_at(0x70);
    record.current_abilities = scores_at(0x71);
    // The kit keeps THAC0 and Armor Class as 60 less the value.
    record.base_thac0 = 60 - raw[0x7F];
    record.base_armor_class = 60 - raw[0xB3];
    record.max_hit_points = std::max<std::uint8_t>(raw[0x81], 1);
    record.current.hit_points_raw = raw[0x18B];
    record.base_movement = raw[0x88];
    for (std::size_t hand = 0; hand < 2; ++hand)
    {
        record.base_attacks[hand] = {
            raw[0xAB + hand],
            {raw[0xAD + hand], raw[0xAF + hand], static_cast<std::int8_t>(raw[0xB1 + hand])}};
    }
    record.saves = {raw[0x83], raw[0x84], raw[0x85], raw[0x86], raw[0x87]};
    // CKIT keeps knight and fighter levels separately, including former levels.
    const auto &levels = monster.levels;
    record.levels = {levels[0], 0, levels[2], levels[3], levels[4], levels[5], levels[6], levels[1]};
    record.level_at_class_change = raw[0x8A];
    record.levels_before_class_change = {raw[0xA4], 0, raw[0xA6], raw[0xA7], raw[0xA8],
                                         raw[0xA9], raw[0xAA], raw[0xA5]};
    record.highest_level_raw = raw[0x89];
    record.npc_flag = raw[0x93];
    record.race = original_races[std::min<std::size_t>(raw[0x58], 6)];
    record.alignment = raw[0x5D];
    record.undead_level = raw[0x5A];
    record.magic_resistance = raw[0xC4];
    // The spells it has memorized (+C6h, by the kit's numbers, which are
    // Pools of Darkness's; aiturn.c, spells_sort), which the original rules'
    // fight AI casts.
    constexpr std::size_t memorized = 0xC6, memorized_count = 0x8D;
    record.memorized_spells.assign(raw.begin() + memorized,
                                   raw.begin() + memorized + memorized_count);
    // Its monster types, which the kit's effects test (a dwarf's foe, a
    // giant, a ranger's foe; original::combatant_from_record).
    record.creature_type_flags = raw[0xBF];
    // Its immunities, of which bit 4 makes it a gnome's foe.
    record.target_flags = raw[0xC0];
    // The kit sizes a creature by its icon, keeping the record's top bit
    // (evcmds.c, monster_add).
    record.icon_size_raw = static_cast<std::uint8_t>((raw[0x82] & 0x80) | icon_size_code(icon));
    // The kit adds Strength's bonuses to every creature's blows (hero.c,
    // recalc_stats).
    record.strength_bonus_flag_raw = 1;
    // Platinum, gems and jewelry, which its load counts.
    for (std::size_t coin = 0; coin < 3; ++coin)
    {
        record.wealth[4 + coin] = format::read_u16(raw, 0x4C + 2 * coin);
    }
    return record;
}

// What readying an item would take: the creature's hands and the places it
// wears things (saveload.c's mon_load asks ready_check of each in turn).
struct ReadySlots
{
    unsigned hands{};
    std::array<bool, 13> taken{};
};

// The kit's ready_check: both hands at most, one item a place (two rings),
// arrows and quarrels apart, and only an item of one of the creature's
// classes. Takes the place when it may.
bool ready(ReadySlots &slots, const por::ItemTemplate &type, std::uint8_t item_type,
           std::uint8_t creature_classes)
{
    constexpr std::size_t ring = 9, second_ring = 10, arrows_place = 11, quarrels_place = 12;
    std::size_t place = type.worn_location;
    if (place == ring && slots.taken[ring])
    {
        place = second_ring;
    }
    if (item_type == 0x1E)
    {
        place = arrows_place;
    }
    else if (item_type == 0x0C || item_type == 0x4A)
    {
        place = quarrels_place;
    }
    if (slots.hands + type.hands > 2 || place >= slots.taken.size() || slots.taken[place] ||
        (type.class_restrictions & creature_classes) == 0)
    {
        return false;
    }
    slots.taken[place] = true;
    slots.hands += type.hands;
    return true;
}

} // namespace

DesignStrength design_strength(Difficulty difficulty, DesignDifficulty plays)
{
    // The kit's level for each difficulty: Easy its lowest, Normal its
    // default 3 (newgame.c), and each level above a step up, to the kit's 5.
    static constexpr std::array<int, 5> kit_levels{1, 3, 4, 5, 5};
    const int level = kit_levels[static_cast<std::size_t>(difficulty)];
    DesignStrength strength;
    if (plays != DesignDifficulty::table)
    {
        strength.party_to_hit = 3 - level;
        strength.foes.hit_points_percent = static_cast<unsigned>(level + 1) * 25;
    }
    if (plays != DesignDifficulty::design)
    {
        const auto table = original_monster_strength(difficulty);
        strength.foes.to_hit = table.to_hit;
        strength.foes.armor_class_bonus = table.armor_class_bonus;
        if (plays == DesignDifficulty::table)
        {
            strength.foes.hit_points_percent = table.hit_points_percent;
        }
    }
    return strength;
}

std::string monster_key(unsigned number)
{
    return "UA:MONST:" + std::to_string(number);
}

std::vector<por::Equipment> monster_items(const Monster &monster, const DesignItems &items)
{
    const auto &raw = monster.raw;
    std::uint8_t classes = 0;
    for (std::size_t slot = 0; slot < class_bits.size(); ++slot)
    {
        classes |= monster.levels[slot] > 0 ? class_bits[slot] : 0;
    }
    ReadySlots slots;
    std::vector<por::Equipment> carried;
    for (std::size_t n = 0; n < tail_item_count; ++n)
    {
        const unsigned number = raw[tail_items + n];
        auto item = number == scroll_number ? std::nullopt : design_item(items, number, false);
        if (!item)
        {
            continue;
        }
        auto &stored = item->stored;
        if (const unsigned charge = raw[tail_charges + n] & 0xF; charge != 0)
        {
            // A stack takes the charges as its count; else a magic item with
            // two effects and no special one as its first effect's charges.
            if (stored.stack_size != 0)
            {
                stored.stack_size = charge_table[charge];
            }
            else if (stored.effect_codes[2] < 0x80 && stored.effect_codes[1] != 0 &&
                     stored.effect_codes[0] != 0)
            {
                stored.effect_codes[0] = charge_table[charge];
            }
        }
        stored.readied_raw = ready(slots, item->base, stored.type, classes) ? 1 : 0;
        carried.push_back(std::move(*item));
    }
    return carried;
}

std::vector<por::EffectRecord> monster_effects(const Monster &monster)
{
    constexpr std::size_t tail_effects = 0x1AE, tail_effect_count = 10;
    std::vector<por::EffectRecord> effects;
    for (std::size_t n = 0; n < tail_effect_count; ++n)
    {
        const auto code = monster.raw[tail_effects + n];
        if (code != 0)
        {
            por::EffectRecord effect;
            effect.code = code;
            effect.data = 0xFF;
            effects.push_back(effect);
        }
    }
    return effects;
}

original::Combatant monster_combatant(const Monster &monster, const DesignItems &items,
                                      rules::Footprint icon)
{
    std::vector<original::CarriedItem> carried;
    for (const auto &item : monster_items(monster, items))
    {
        carried.push_back({item.stored, item.base});
    }
    const auto record = monster_record(monster, icon);
    auto numbers = original::combatant_from_record(record, carried, monster_effects(monster));
    // The kit keeps the character's progression in the same MONST record as
    // its attacks. A drain on a leveled NPC follows the hero's HP/XP rules.
    if (std::ranges::any_of(monster.levels,
                            [](auto level)
                            {
                                return level > 0;
                            }))
    {
        const auto &raw = monster.raw;
        auto &progress = numbers.native_progression.emplace();
        progress.profession = raw[0x59];
        progress.race = numbers.race;
        progress.wisdom = record.current_abilities.wisdom;
        progress.rolled_hit_points = raw[0xB8];
        progress.previous_max_hit_points = raw[0xB6];
        const auto xp = [&](std::size_t at)
        {
            return format::read_u32(raw, at);
        };
        progress.experience = xp(0x44);
        progress.previous_experience = xp(0x48);
        progress.peak_class_levels = {raw[0x96], 0,         std::max(raw[0x97], raw[0x98]),
                                      raw[0x99], raw[0x9A], raw[0x9B],
                                      raw[0x9C], 0};
    }
    return numbers;
}

original::Content load_design_content(const DesignFiles &files)
{
    original::Content content;
    content.game = GoldBoxGame::unlimited_adventures;
    auto items = load_design_items(files);
    const CombatIcons icons(files);
    if (const auto monsters = files.library("MONST.GLB"))
    {
        const auto index = decode_index(*monsters);
        for (const auto &entry : index ? *index : std::vector<IndexEntry>{})
        {
            content.bestiary.emplace(monster_key(entry.number),
                                     monster_combatant(read_monster(files, entry.number), items,
                                                       icons.footprint(entry.number)));
        }
    }
    content.item_types = std::move(items.types);
    return content;
}

DesignItems load_design_items(const DesignFiles &files)
{
    auto items = decode_items(read_item_file(files, "ITEM.DAT"));
    if (!items)
    {
        throw std::runtime_error("ITEM.DAT does not decode");
    }
    const auto program = files.program();
    auto words = program ? decode_item_words(*program) : std::nullopt;
    return {std::move(*items), read_item_types(files),
            words ? std::move(*words) : std::vector<std::string>{}};
}

namespace
{

// An item of the design's types as its record keeps it, named in the kit's
// words.
[[nodiscard]] por::Equipment equipment_from(const DesignItems &items, por::ItemRecord stored)
{
    por::Equipment item;
    stored.write_item_fields();
    item.stored = stored;
    item.base = items.types.at(stored.type);
    item.bonuses = por::equipment_bonuses(item.stored, item.base);
    name_item(item, items.words);
    return item;
}

} // namespace

std::optional<por::Equipment> design_item(const DesignItems &items, unsigned number,
                                          bool identified)
{
    if (number == 0 || number > items.items.size())
    {
        return std::nullopt;
    }
    const auto &record = items.items[number - 1];
    // The kit marks an unused record with type FFh.
    if (record.type >= items.types.size())
    {
        return std::nullopt;
    }
    por::ItemRecord stored;
    stored.type = record.type;
    stored.name_components = record.name_words;
    stored.magic_bonus = record.magic_bonus;
    stored.save_bonus = record.save_bonus;
    stored.cursed_raw = record.cursed;
    stored.hidden_name_words = identified ? 0 : record.hidden_name_words & 7;
    stored.weight = record.weight;
    stored.value = record.value;
    stored.stack_size = record.count;
    stored.effect_codes = record.effects;
    return equipment_from(items, stored);
}

por::Equipment UaSession::item_from_record(const por::ItemRecord &stored) const
{
    return equipment_from(items_, stored);
}

original::StartingStock starting_stock(const GameSettings &game)
{
    return {static_cast<int>(std::min<std::uint32_t>(game.start_experience, 100000000)),
            static_cast<int>(std::min<std::uint32_t>(game.start_platinum, 1000000))};
}

std::vector<unsigned> starting_items(unsigned set, const rules::CharacterSheet &sheet)
{
    // ITEM.DAT numbers by class group and set 1 to 8 (create.c, gear_start).
    using Sets = std::array<std::vector<unsigned>, 8>;
    static const Sets fighters{{{0x17, 0x29},
                                {0x1B, 0x2A, 0x2B},
                                {0x1C, 0x24, 0x2B, 0x06, 0x01},
                                {0x1E, 0x28, 0x05, 0x01},
                                {0x42, 0x4B, 0x35, 0x32, 0x4E, 0x49},
                                {0x60, 0x69, 0x6C, 0x50, 0x53, 0x67},
                                {0x7E, 0x87, 0x6E, 0x71, 0x8A, 0x85},
                                {0x9C, 0xA5, 0xA8, 0xA3, 0x8C, 0x8F}}};
    static const Sets clerics{{{0x08, 0x26},
                               {0x10, 0x29, 0x2B},
                               {0x10, 0x25, 0x2B, 0x0E},
                               {0x0C, 0x19, 0x28, 0x2B},
                               {0x3C, 0x47, 0x4E, 0x41},
                               {0x5A, 0x65, 0x58, 0x6C, 0x67},
                               {0x78, 0x83, 0x7D, 0x8A, 0x85},
                               {0x93, 0xA1, 0xA8, 0x9B, 0xA3}}};
    static const Sets thieves{{{0x08},
                               {0x1D, 0x27},
                               {0x1B, 0x27, 0x16},
                               {0x1C, 0x04, 0x01, 0x2C},
                               {0x42, 0x4F, 0x34, 0x32},
                               {0x60, 0x5D, 0x6D},
                               {0x7E, 0x7B, 0x8B},
                               {0x9C, 0x99, 0xD4, 0xA0}}};
    static const Sets magic_users{{{0x0B},
                                   {0x0B, 0x0A},
                                   {0x0B, 0x18, 0x23},
                                   {0x0B, 0x18, 0x22, 0x23},
                                   {0x37, 0x38, 0xD2, 0x46},
                                   {0x5E, 0x56, 0xD3, 0x64},
                                   {0x73, 0x74, 0xD4, 0x82},
                                   {0x9A, 0x2F, 0x2F, 0xD4, 0xA0}}};
    if (set == 0 || set > 8 || !sheet.original)
    {
        return {};
    }
    const auto &levels = sheet.original->class_levels;
    // The original rules' class slots: cleric, druid, fighter, paladin,
    // ranger, magic-user, thief, monk.
    const bool fighter = levels[2] > 0 || levels[3] > 0 || levels[4] > 0;
    const auto &group = fighter         ? fighters
                        : levels[0] > 0 ? clerics
                        : levels[6] > 0 ? thieves
                                        : magic_users;
    return group[set - 1];
}

void outfit_new_character(CampaignParty &party, MemberId id, const DesignFiles &files)
{
    const auto record = files.data("GAME", 1);
    const auto game = record ? decode_game_settings(*record) : std::nullopt;
    if (!game)
    {
        throw std::runtime_error("The design's game record does not decode");
    }
    party.add_coins(Coin::gems, game->start_gems);
    party.add_coins(Coin::jewelry, game->start_jewelry);
    const auto items = load_design_items(files);
    const auto &sheet = party.member(id).character.sheet();
    for (const auto number : starting_items(game->start_equipment, sheet))
    {
        auto item = design_item(items, number, true);
        if (!item ||
            original_item::excludes_ammunition(GoldBoxGame::unlimited_adventures, item->stored,
                                               party.rule_module().plays_original_records()))
        {
            continue;
        }
        // Darts come forty to a bundle (create.c, gear_add).
        if (number == 0x56)
        {
            item->stored.stack_size = 40;
        }
        party.take_item(id, *item);
        const auto taken = party.member(id).character.inventory().items().back().id;
        (void)party.auto_equip(id, taken, UnidentifiedMagic::equip);
    }
}

UaSession UaSession::start(DesignFiles files)
{
    const auto record = files.data("GAME", 1);
    if (!record)
    {
        throw std::runtime_error("The design has no game record");
    }
    auto game = decode_game_settings(*record);
    if (!game)
    {
        throw std::runtime_error("The design's game record does not decode");
    }
    return UaSession(std::move(files), std::move(*game));
}

UaSession::UaSession(DesignFiles files, GameSettings game)
    : files_(std::move(files)), game_(std::move(game)), items_(load_design_items(files_)),
      icons_(files_)
{
    load_area(game_.start_area);
    // The kit's entry points are 1-based in the game record.
    const auto entry = std::clamp<unsigned>(game_.start_entry, 1, 8) - 1;
    const auto &header = area_.area.header;
    const std::size_t at = header_spots + 4 * entry;
    move_party(std::min<unsigned>(header[at + 1], area_.area.columns - 1U),
               std::min<unsigned>(header[at], area_.area.rows - 1U), kit_facing(header[at + 2]));
    // A design has no guided opening, as Pool of Radiance's Rolf gives.
    snapshot_.tour_finished = true;
    snapshot_.phase = TourPhase::completed;
    refresh_snapshot();
}

void UaSession::restart()
{
    auto files = files_;
    *this = start(std::move(files));
}

void UaSession::load_area(unsigned number)
{
    // The kit numbers areas from 1 to 63.
    number &= 0x3F;
    const auto bytes = files_.data("GEO", number);
    if (!bytes)
    {
        throw std::runtime_error("The design has no area " + std::to_string(number));
    }
    auto area = decode_area(*bytes);
    if (!area)
    {
        throw std::runtime_error("Area " + std::to_string(number) + " does not decode");
    }
    area_ = {number, std::move(*area)};
    view_art_ = area_.overland() ? ViewArt{} : load_view_art(files_, area_.area);
    overland_art_ = area_.overland() ? std::optional{load_overland_art(files_, area_.area, number)}
                                     : std::nullopt;
    snapshot_.overland = area_.overland();
    stood_on_.assign(std::size_t{area_.area.rows} * area_.area.columns, false);
    map_left_ = map_top_ = 0;
    area_map_ = overhead_map(area_, 0, 0);
    step_counts_ = {};
    snapshot_.area_id = number;
    snapshot_.visited.reset();
    snapshot_.seen.reset();
}

void UaSession::join_scrolls(MemberId member, std::uint64_t item)
{
    if (!party_ || items_.types.size() <= 73)
    {
        throw std::runtime_error("Scroll bundle template unavailable");
    }
    party_->join_scrolls(member, item, items_.types[73]);
}

void UaSession::campaign_party(std::shared_ptr<CampaignParty> party)
{
    party_ = std::move(party);
    if (!started_)
    {
        started_ = true;
        // On the first entry, the start square's event runs.
        run_events(square_event(snapshot_.pose.x, snapshot_.pose.y));
    }
}

EventRecord UaSession::record(unsigned number) const
{
    if (number == 0 || number > event_count)
    {
        throw std::out_of_range("No such event");
    }
    EventRecord event{};
    std::copy_n(area_.area.events.begin() + static_cast<std::ptrdiff_t>((number - 1) * event_size),
                event_size, event.begin());
    return event;
}

unsigned UaSession::square_event(unsigned x, unsigned y) const
{
    if (x >= area_.area.columns || y >= area_.area.rows)
    {
        return 0;
    }
    const auto event = area_.area.squares[std::size_t{y} * area_.area.columns + x].event;
    return event <= event_count ? event : 0;
}

std::string UaSession::text(unsigned slot, bool names) const
{
    const auto &texts = area_.area.texts.texts;
    if (slot == 0 || slot > texts.size())
    {
        return {};
    }
    auto words = texts[slot - 1];
    if (!names || !party_ || !party_->selected())
    {
        return words;
    }
    const auto name = party_->member(party_->selected()).character.sheet().name;
    for (int n = 0; n < 2; ++n)
    {
        const auto caret = words.find('^');
        if (caret == std::string::npos)
        {
            break;
        }
        words.replace(caret, 1, name);
    }
    return words;
}

void UaSession::move_party(unsigned x, unsigned y, MapDirection facing)
{
    snapshot_.pose = {x, y, facing};
    // The overhead map shows the squares the party has stood on.
    stood_on_[std::size_t{y} * area_.area.columns + x] = true;
    refresh_map_window();
}

// The overhead map's window follows the party over an area larger than 16
// by 16 squares; the snapshot marks the squares stood on within it.
void UaSession::refresh_map_window()
{
    const auto left = map_window_start(snapshot_.pose.x, area_.area.columns),
               top = map_window_start(snapshot_.pose.y, area_.area.rows);
    if (area_map_ && (left != map_left_ || top != map_top_))
    {
        area_map_ = overhead_map(area_, left, top);
    }
    map_left_ = left;
    map_top_ = top;
    snapshot_.visited.reset();
    for (unsigned y = 0; y < 16 && top + y < area_.area.rows; ++y)
    {
        for (unsigned x = 0; x < 16 && left + x < area_.area.columns; ++x)
        {
            if (stood_on_[std::size_t{top + y} * area_.area.columns + left + x])
            {
                snapshot_.visited.set(y * 16 + x);
            }
        }
    }
    snapshot_.seen = snapshot_.visited;
}

void UaSession::step_back()
{
    if (step_back_pose_)
    {
        snapshot_.pose.x = step_back_pose_->x;
        snapshot_.pose.y = step_back_pose_->y;
    }
    step_back_pose_ = snapshot_.pose;
}

void UaSession::place(unsigned area, unsigned x, unsigned y, MapDirection facing)
{
    if (running_)
    {
        throw std::logic_error("An event is running");
    }
    if (area != area_.number)
    {
        load_area(area);
    }
    if (x >= area_.area.columns || y >= area_.area.rows)
    {
        throw std::out_of_range("The square is outside the area");
    }
    move_party(x, y, facing);
    bash_tried_ = pick_tried_ = false;
    step_back_pose_ = snapshot_.pose;
    // As in the kit's test mode, a won adventure plays on from where the
    // party is put.
    if (adventure_won_)
    {
        adventure_won_ = party_lost_ = snapshot_.game_won = false;
    }
    snapshot_.phase = TourPhase::completed;
    refresh_snapshot();
}

void UaSession::look()
{
    if (running_ || party_lost_)
    {
        return;
    }
    advance_minutes(10);
    const auto event = square_event(snapshot_.pose.x, snapshot_.pose.y);
    looking_ = event != 0;
    run_events(event);
}

bool UaSession::can_step(MapDirection direction) const
{
    const auto &square =
        area_.area.squares[std::size_t{snapshot_.pose.y} * area_.area.columns + snapshot_.pose.x];
    const auto wall = square.walls[por::index(direction)];
    const auto kind = wall_kind(wall);
    if (area_.overland())
    {
        return overland_destination(static_cast<unsigned>(por::index(direction)) * 2).has_value();
    }
    switch (kind)
    {
    case WallKind::open:
    case WallKind::open_secret:
        return true;
    case WallKind::blocked:
    case WallKind::false_door:
        return false;
    default:
        break;
    }
    if (kind >= WallKind::first_key && kind <= WallKind::last_key)
    {
        // A key's door opens while the party holds that key (its flag).
        return quest_flags_[static_cast<unsigned>(kind) -
                            static_cast<unsigned>(WallKind::first_key)] != 0;
    }
    // A locked door opens only to a bash, a pick or Knock (door_ahead).
    return false;
}

bool UaSession::explore(por::ExplorationCommand command)
{
    using por::ExplorationCommand;
    if (running_ || pending_.wait != Wait::nothing || party_lost_ || encounter_)
    {
        return false;
    }
    auto &pose = snapshot_.pose;
    if (area_.overland())
    {
        // The wilderness map: a step in one of eight directions (move.c,
        // move_resolve), forward the party's facing.
        if (command == ExplorationCommand::forward)
        {
            return step_overland(static_cast<unsigned>(por::index(pose.facing)) * 2);
        }
        if (command >= ExplorationCommand::north && command <= ExplorationCommand::northwest)
        {
            return step_overland(static_cast<unsigned>(command) -
                                 static_cast<unsigned>(ExplorationCommand::north));
        }
    }
    switch (command)
    {
    case ExplorationCommand::turn_left:
        pose.facing = por::turned_left(pose.facing);
        break;
    case ExplorationCommand::turn_right:
        pose.facing = por::turned_right(pose.facing);
        break;
    case ExplorationCommand::turn_around:
        pose.facing = por::reversed(pose.facing);
        break;
    case ExplorationCommand::look:
        look();
        return true;
    case ExplorationCommand::forward:
    {
        const auto kind =
            wall_kind(area_.area.squares[std::size_t{pose.y} * area_.area.columns + pose.x]
                          .walls[por::index(pose.facing)]);
        if (!area_.overland() && party_ &&
            (kind == WallKind::open_secret || !can_step(pose.facing)))
        {
            return door_ahead(kind);
        }
        if (!can_step(pose.facing))
        {
            return false;
        }
        step_ahead();
        return true;
    }
    default:
        return false;
    }
    refresh_snapshot();
    return true;
}

void UaSession::step_ahead()
{
    const auto &pose = snapshot_.pose;
    const int columns = area_.area.columns, rows = area_.area.rows;
    // A step off a dungeon's edge comes in at the other, as in the kit.
    const auto x = (static_cast<int>(pose.x) + por::step_x(pose.facing) + columns) % columns;
    const auto y = (static_cast<int>(pose.y) + por::step_y(pose.facing) + rows) % rows;
    step_to(static_cast<unsigned>(x), static_cast<unsigned>(y), pose.facing);
}

void UaSession::step_to(unsigned x, unsigned y, MapDirection facing)
{
    step_back_pose_ = snapshot_.pose;
    move_party(x, y, facing);
    ++snapshot_.footsteps;
    if (area_.overland())
    {
        advance_minutes(12 * 60);
    }
    else
    {
        advance_time(snapshot_.searching ? step_times_.searching : step_times_.step);
    }
    tavern_tales_.clear();
    bash_tried_ = pick_tried_ = false;
    run_step_events(square_event(x, y));
}

std::optional<std::pair<unsigned, unsigned>> UaSession::overland_destination(unsigned facing) const
{
    // The kit's wilderness is 38 squares by 15, and its edges stop a step.
    constexpr int wild_columns = 38, wild_rows = 15;
    const int columns = std::min<int>(area_.area.columns, wild_columns),
              rows = std::min<int>(area_.area.rows, wild_rows);
    const int x = static_cast<int>(snapshot_.pose.x), y = static_cast<int>(snapshot_.pose.y);
    const int nx = x + por::directions::step_x[facing & 7],
              ny = y + por::directions::step_y[facing & 7];
    if (nx < 0 || ny < 0 || nx >= columns || ny >= rows)
    {
        return std::nullopt;
    }
    // A wall stops it; a diagonal step looks at the side wall of the square
    // the step's first part reaches (view3d.c, wall_kind), none past the edge.
    int wx = x, wy = y;
    unsigned side = (facing & 7) / 2;
    if ((facing & 1) != 0)
    {
        wx += por::directions::step_x[facing - 1];
        wy += por::directions::step_y[facing - 1];
        side = ((facing + 1) & 6) / 2;
    }
    const bool inside = wx >= 0 && wy >= 0 && wx < static_cast<int>(area_.area.columns) &&
                        wy < static_cast<int>(area_.area.rows);
    if (inside)
    {
        const auto &square = area_.area.squares[static_cast<std::size_t>(wy) * area_.area.columns +
                                                static_cast<std::size_t>(wx)];
        if (wall_kind(square.walls[side]) != WallKind::open)
        {
            return std::nullopt;
        }
    }
    return std::pair{static_cast<unsigned>(nx), static_cast<unsigned>(ny)};
}

// The text of a zone, the area header's eight from +110h (big-endian words,
// as the kit's area_parse swaps them).
std::string UaSession::zone_text(unsigned zone) const
{
    constexpr std::size_t header_zone_texts = 0x110;
    const auto &header = area_.area.header;
    const auto at = header_zone_texts + 2 * (zone & 7);
    return text(static_cast<unsigned>(header[at] << 8 | header[at + 1]));
}

// A step on the wilderness map (move.c, move_resolve): the zone the party
// heads into says its text, after the step where the square has no event
// of its own, or as the step is refused.
bool UaSession::step_overland(unsigned facing)
{
    const auto destination = overland_destination(facing);
    const int nx = static_cast<int>(snapshot_.pose.x) + por::directions::step_x[facing & 7],
              ny = static_cast<int>(snapshot_.pose.y) + por::directions::step_y[facing & 7];
    const bool on_map = nx >= 0 && ny >= 0 && nx < static_cast<int>(area_.area.columns) &&
                        ny < static_cast<int>(area_.area.rows);
    const auto words =
        on_map ? zone_text((area_.area
                                .squares[static_cast<std::size_t>(ny) * area_.area.columns +
                                         static_cast<std::size_t>(nx)]
                                .bits >>
                            2) &
                           7)
               : std::string{};
    snapshot_.dialogue.clear();
    snapshot_.authored_dialogue.clear();
    snapshot_.exploration_rolls.clear();
    snapshot_.host_dialogue.clear();
    if (!destination)
    {
        if (!on_map)
        {
            say_kit({"The party cannot go that way.", {}});
        }
        say(words);
        refresh_snapshot();
        return !snapshot_.dialogue.empty();
    }
    // Facing turns with an orthogonal step; a diagonal keeps it.
    const auto facing_now = (facing & 1) == 0 ? MapDirection{facing / 2} : snapshot_.pose.facing;
    const bool quiet = square_event(destination->first, destination->second) == 0;
    step_to(destination->first, destination->second, facing_now);
    if (quiet && !running_ && pending_.wait == Wait::nothing)
    {
        say(words);
    }
    refresh_snapshot();
    return true;
}

Image UaSession::observe_view()
{
    const auto &pose = snapshot_.pose;
    if (area_.overland())
    {
        throw std::logic_error("An overland area has no 3D view");
    }
    return render_view(area_.area, view_art_, pose.x, pose.y, pose.facing,
                       hour() < 6 || hour() >= 20);
}

std::optional<Image> UaSession::view_picture()
{
    if (area_.overland())
    {
        return overland_art_ ? std::optional{render_overland(*overland_art_, snapshot_.pose.x,
                                                             snapshot_.pose.y)}
                             : std::nullopt;
    }
    return observe_view();
}

std::string UaSession::area_name() const
{
    // The header's name runs from +76h to the wandering monster at +106h.
    constexpr std::size_t name_at = 0x76, name_end = 0x106;
    const auto &header = area_.area.header;
    const auto *first = header.data() + name_at;
    const auto *last = std::find(first, header.data() + name_end, std::uint8_t{0});
    return {first, last};
}

std::uint8_t UaSession::quest_flag(unsigned number) const
{
    return quest_flags_.at(number);
}

bool UaSession::wait_for(std::chrono::hours duration)
{
    if (!party_ || !can_leave() || party_->in_combat() || duration.count() < 1 ||
        duration.count() > por::max_exploration_wait_hours)
    {
        return false;
    }
    advance_time(duration);
    ++snapshot_.revision;
    return true;
}

void UaSession::advance_minutes(unsigned minutes)
{
    advance_time(std::chrono::minutes(minutes));
}

void UaSession::advance_time(std::chrono::seconds elapsed)
{
    if (party_)
    {
        party_->advance_time(elapsed);
    }
    else
    {
        clock_minutes_ += static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::minutes>(elapsed).count());
    }
}

unsigned UaSession::hour() const
{
    const auto minutes = rest_clock_ ? *rest_clock_
                         : party_    ? party_->state().time_minutes
                                     : clock_minutes_;
    return static_cast<unsigned>(minutes / 60 % 24);
}

std::vector<MemberId> UaSession::party_members() const
{
    std::vector<MemberId> members;
    if (!party_)
    {
        return members;
    }
    for (const auto id : party_->state().slots)
    {
        if (id)
        {
            members.push_back(id);
        }
    }
    return members;
}

std::vector<MemberId> UaSession::active_members() const
{
    auto members = party_members();
    std::erase_if(members,
                  [this](MemberId id)
                  {
                      const auto &vitals = party_->member(id).vitals;
                      return vitals.dead || vitals.hit_points <= 0;
                  });
    return members;
}

bool UaSession::party_has_class_group(unsigned group) const
{
    // The kit's groups, by the levels a member has: 0 clerics, 2 fighters,
    // 3 paladins, 4 rangers, 5 magic-users, 6 thieves.
    static const std::array<std::string_view, 7> classes{
        "cleric", "", "fighter", "paladin", "ranger", "magic_user", "thief"};
    if (group >= classes.size() || classes[group].empty())
    {
        return false;
    }
    return std::ranges::any_of(party_members(),
                               [&](MemberId id)
                               {
                                   const auto &levels =
                                       party_->member(id).character.sheet().level_classes;
                                   return std::ranges::find(levels, classes[group]) != levels.end();
                               });
}

bool UaSession::party_has_race(unsigned race) const
{
    // The kit's races: 0 elf, 1 half-elf, 2 dwarf, 3 gnome, 4 halfling, 5 human.
    static const std::array<std::string_view, 6> races{"Elf",   "Half-Elf", "Dwarf",
                                                       "Gnome", "Halfling", "Human"};
    if (race >= races.size())
    {
        return false;
    }
    return std::ranges::any_of(party_members(),
                               [&](MemberId id)
                               {
                                   return party_->member(id).character.sheet().race == races[race];
                               });
}

unsigned UaSession::roll(unsigned sides)
{
    dice_ = dice_ * 1103515245U + 12345U;
    return sides == 0 ? 0 : (dice_ >> 16) % sides + 1;
}

unsigned UaSession::roll_percent()
{
    return roll(100) - 1;
}

void UaSession::damage_member(const EventRecord &event, MemberId member)
{
    if (!party_)
    {
        return;
    }
    rules::HazardAttack attack;
    attack.automatic = true;
    attack.dice = event[9];
    attack.sides = event[10];
    attack.damage_bonus = event[11];
    const unsigned defence = (event[7] & 0x30) >> 4;
    // A saving throw that halves the damage (defence 1) or spares the member
    // it (2); defence 0 rolls none, as a save changes nothing.
    if (defence == 1 || defence == 2)
    {
        attack.original_save = (event[13] & 0x70) >> 4;
        attack.original_save_modifier = event[13] & 0xF;
        attack.save_dc = 1;
        attack.half_on_save = defence == 1;
    }
    else if (defence == 3)
    {
        // An attack roll with the figure byte 12 gives. The editor stores a
        // THAC0 as 60 less it (evedit.c, field_load), what the roll adds.
        attack.automatic = false;
        attack.original_attack = event[12];
    }
    if (const auto result = party_->hazard_attack(member, attack))
    {
        const auto &name = party_->member(member).character.sheet().name;
        por::log_hazard_rolls(snapshot_, true, *result, attack, name);
        if (result->damage > 0)
        {
            say_kit({"{name} takes {damage} damage.",
                     {{"name", name}, {"damage", std::to_string(result->damage)}}});
        }
        else
        {
            say_kit({"{name} avoids the hazard.", {{"name", name}}});
        }
    }
}

// Every NPC who is up takes its share of a won fight's money first, by the
// leader's Charisma (npc_takings). The kit's NPCs take none (postcmbt.c,
// post_combat); here they do, one share each (the owner, 2026-12-20).
void UaSession::take_npc_shares()
{
    const auto takings = npc_takings(*party_, treasure_wealth_,
                                     [](const PartyMember &)
                                     {
                                         return 0U;
                                     });
    for (const auto &taking : takings)
    {
        for (std::size_t coin = 0; coin < treasure_wealth_.size(); ++coin)
        {
            treasure_wealth_[coin] -= std::min(treasure_wealth_[coin], taking.coins[coin]);
        }
        say_kit({"{text}",
                 {{"text", npc_taking_text(party_->coin_rates(), member_name(taking.member),
                                           taking.coins)}}});
    }
}

// The treasure the party finds, an event's and the fallen monsters', laid
// out for the treasure menu (postcmbt.c, post_combat): its money and its
// items, made as the kit makes them.
void UaSession::offer_treasure()
{
    if (!party_)
    {
        return;
    }
    static constexpr std::array<Coin, 3> money{Coin::platinum, Coin::gems, Coin::jewelry};
    for (std::size_t n = 0; n < money.size(); ++n)
    {
        pile_money_[n] += treasure_wealth_[static_cast<std::size_t>(money[n])];
    }
    for (const auto number : treasure_items_)
    {
        if (auto item = number == scroll_number ? random_scroll()
                                                : design_item(items_, number, treasure_identified_))
        {
            pile_items_.push_back(std::move(*item));
        }
    }
    pile_items_.insert(pile_items_.end(), loot_.begin(), loot_.end());
    std::erase_if(pile_items_,
                  [this](const auto &item)
                  {
                      return original_item::excludes_ammunition(
                          GoldBoxGame::unlimited_adventures, item.stored,
                          party_->rule_module().plays_original_records());
                  });
    treasure_wealth_ = {};
    treasure_items_.clear();
    loot_.clear();
    if (treasure_left())
    {
        say_kit({"The party finds treasure.", {}});
        treasure_menu();
    }
}

// Item FFh of a treasure: a scroll of three magic-user spells picked at
// random (shop.c, scroll_make).
std::optional<por::Equipment> UaSession::random_scroll()
{
    constexpr std::uint8_t scroll_type = 0x27;
    if (scroll_type >= items_.types.size())
    {
        return std::nullopt;
    }
    por::Equipment scroll;
    auto &stored = scroll.stored;
    stored.type = scroll_type;
    stored.name_components = {0x66, 0x27, 0x28};
    stored.magic_bonus = 1;
    stored.weight = 1;
    stored.value = 3000;
    stored.hidden_name_words = 4;
    for (auto &number : stored.effect_codes)
    {
        do
        {
            number = static_cast<std::uint8_t>(roll(126));
        } while (!original::spell(number) ||
                 original::spell(number)->caster_class != original::SpellClass::magic_user);
    }
    return equipment_from(items_, stored);
}

// Kinds 1 and 33: the event's groups of monsters (all of them, or one picked
// at random), up to six of a count and a MONST number each.
void UaSession::combat_event(const EventRecord &event, bool pick_one)
{
    show_event_text(event,
                    [this, event, pick_one]
                    {
                        begin_combat(event, pick_one);
                    });
}

void UaSession::begin_combat(const EventRecord &event, bool pick_one)
{
    struct Group
    {
        std::size_t slot;
        unsigned number, count;
    };

    std::vector<Group> groups;
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        const unsigned count = event[8 + 2 * slot] & 0x1F, number = event[9 + 2 * slot];
        if (count != 0 && number != 0)
        {
            groups.push_back({slot, number, count});
        }
    }
    if (pick_one && !groups.empty())
    {
        // The kit fields the group it picks first, where it is never an ally.
        auto picked = groups[roll(static_cast<unsigned>(groups.size())) - 1];
        picked.slot = 0;
        // assign rather than = {picked}: GCC 14 falsely reports that copy as
        // reading past its one-element array (-Warray-bounds).
        groups.assign(1, picked);
    }
    looking_ = false;
    if (groups.empty() || !party_)
    {
        return;
    }
    CampaignEncounter encounter;
    encounter.outdoors = area_.overland() || (event[8] & 0x20) != 0;
    auto field = fight_field(encounter.outdoors);
    encounter.field = std::move(field.field);
    encounter.terrain_art = std::move(field.terrain_art);
    encounter.facing = snapshot_.pose.facing;
    // An encounter's choice decides the surprise; else the fight's own bits.
    encounter.surprise =
        encounter_surprise_.value_or(Surprise{static_cast<std::uint8_t>((event[8] & 0xC0) >> 6)});
    encounter_surprise_.reset();
    encounter.distance = fight_distance(event);
    encounter.morale = std::min(100U, event[7] & 0x7FU);
    // Byte 0Eh's bit 80h: no one casts in this fight (evcmds.c).
    encounter.no_magic = (event[0xE] & 0x80) != 0;
    // event_combat stores this sum in a byte. monster_add grants one
    // attempt per undead group loaded, before it clones the rest of the group.
    static constexpr std::array<unsigned, 4> turning_modifiers{0, 2, 10, 41};
    encounter.turning_penalty =
        static_cast<std::uint8_t>(area_.area.header[0x107] + turning_modifiers[event[0x12] >> 6]);
    encounter.turning_tries = 0;
    const auto strength = design_strength(difficulty_, design_difficulty_);
    encounter.party_to_hit = strength.party_to_hit;
    rules::EntityId next_enemy = first_monster_id, next_ally = first_ally_id;
    fielded_monsters_.clear();
    // The kit fields at most 50 monsters.
    constexpr unsigned most_monsters = 50;
    unsigned fielded = 0;
    for (const auto &group : groups)
    {
        // Groups 4 to 6 fight for the party when byte 0Ah's bits 20h, 40h and
        // 80h say so (evcmds.c, monsters_place).
        const bool ally = group.slot >= 3 && (event[0xA] & (0x20U << (group.slot - 3))) != 0;
        const auto monster = read_monster(files_, group.number);
        if (fielded < most_monsters && monster.raw[0x5A] != 0)
        {
            ++encounter.turning_tries;
        }
        const auto icon = icons_.icon(group.number, field.palette);
        for (unsigned n = 0; n < group.count && fielded < most_monsters; ++n, ++fielded)
        {
            const auto id = ally ? next_ally++ : next_enemy++;
            rules::Participant fighter{id,
                                       monster_key(group.number),
                                       monster.name,
                                       ally ? rules::Side::party : rules::Side::opposition,
                                       {}};
            const unsigned own = monster.raw[0x93] >= 0x80 ? (monster.raw[0x93] & 0x7FU) * 2 : 0;
            fighter.morale = own > 102 ? 0 : std::min(own, 100U);
            fighter.intelligence = std::min<unsigned>(monster.raw[0x72], 30);
            if (icon)
            {
                fighter.footprint = icon->footprint;
                encounter.art.push_back({id, icon->ready, icon->action});
            }
            if (ally)
            {
                encounter.allies.push_back(std::move(fighter));
                continue;
            }
            fighter.original_strength = strength.foes;
            encounter.enemies.push_back(std::move(fighter));
            fielded_monsters_.emplace(id, group.number);
        }
    }
    // CKIT evcmds.c, wander_load. The first reserve always loads when the
    // area names a monster, then up to nine copies within the 60-NPC limit.
    const unsigned wanderer = area_.area.header[0x106];
    if (wanderer)
    {
        const auto monster = read_monster(files_, wanderer);
        const auto icon = icons_.icon(wanderer, field.palette);
        const unsigned count = std::min(10U, std::max(1U, 60U - fielded));
        for (unsigned n = 0; n < count; ++n)
        {
            const auto id = next_enemy++;
            rules::Participant reserve{
                id, monster_key(wanderer), monster.name, rules::Side::party, {}};
            reserve.npc_byte = static_cast<std::uint8_t>(monster.raw[0x93] | 0x32);
            if (icon)
            {
                reserve.footprint = icon->footprint;
                encounter.art.push_back({id, icon->ready, icon->action});
            }
            encounter.summoning_reserves.push_back(std::move(reserve));
            fielded_monsters_.emplace(id, wanderer);
        }
    }
    // The quarters the enemies start in (bits 0 to 2 north, east and south
    // from byte 10h's top bits, 3 west from byte 12h's bit 20h), dealt in
    // turn from the east; none, ahead of the party (cmbsetup.c, place_all).
    const unsigned quarters = (event[0x12] & 0x20U) >> 2 | (event[0x10] & 0xE0U) >> 5;
    encounter.enemy_quarters = por::dealt_quarters(quarters, encounter.enemies.size());
    party_can_lose_ = (event[12] & 0x40) == 0;
    monsters_keep_treasure_ = (event[12] & 0x80) != 0;
    encounter_ = std::move(encounter);
    pending_.wait = Wait::combat;
    snapshot_.phase = TourPhase::combat;
}

// Out of doors (the event's bit 20h of byte 8 in a dungeon, or an overland
// area, by the zone the party stands in) the field is WILDCOM's; in a dungeon
// the walls around the party in DUNGCOM's tiles (cmbsetup.c, map_build).
FightField UaSession::fight_field(bool outdoors)
{
    const auto &area = area_.area;
    const auto &pose = snapshot_.pose;
    const auto dice = [this](unsigned sides)
    {
        return roll(sides);
    };
    if (area_.overland())
    {
        const auto zone = (area.squares[std::size_t{pose.y} * area.columns + pose.x].bits >> 2) & 7;
        return wilderness_field(files_, area.header[header_zone_sets + zone], dice);
    }
    if (outdoors)
    {
        return wilderness_field(files_, area.header[header_outdoor_set], dice);
    }
    return dungeon_field(files_, area, pose.x, pose.y);
}

// The event's distance (0 to 2 squares), cut short in a dungeon by a wall
// ahead of the party (evcmds.c, monster_dist).
unsigned UaSession::fight_distance(const EventRecord &event) const
{
    const unsigned wanted = std::min(2U, static_cast<unsigned>((event[14] & 0x60) >> 5));
    if (area_.overland())
    {
        return wanted;
    }
    const auto &area = area_.area;
    const auto facing = snapshot_.pose.facing;
    auto x = static_cast<int>(snapshot_.pose.x), y = static_cast<int>(snapshot_.pose.y);
    unsigned open = 0;
    while (open < wanted)
    {
        const auto &square =
            area.squares[static_cast<std::size_t>(y) * area.columns + static_cast<std::size_t>(x)];
        if ((square.walls[por::index(facing)] & 0xF) != 0)
        {
            break;
        }
        ++open;
        // Past the edge the area wraps round, as for a step.
        x = (x + por::step_x(facing) + area.columns) % area.columns;
        y = (y + por::step_y(facing) + area.rows) % area.rows;
    }
    return open;
}

bool UaSession::reject_combat(std::string diagnostic)
{
    if (pending_.wait != Wait::combat || !encounter_ || (party_ && party_->in_combat()))
    {
        return false;
    }
    encounter_.reset();
    pending_ = {};
    running_ = false;
    snapshot_.phase = TourPhase::faulted;
    snapshot_.diagnostic = std::move(diagnostic);
    refresh_snapshot();
    return true;
}

namespace
{
// A monster the party killed or brought down; one that fled is not.
[[nodiscard]] bool brought_down(const rules::CombatantView &unit)
{
    return unit.side == rules::Side::opposition && !unit.fled &&
           (unit.dead || !unit.conscious || unit.hit_points <= 0);
}

// What a magic item is worth in experience: 400 a plus (postcmbt.c, loot_exp).
[[nodiscard]] unsigned plus_experience(const por::Equipment &item)
{
    return item.stored.magic_bonus > 0 ? static_cast<unsigned>(item.stored.magic_bonus) * 400 : 0;
}
} // namespace

bool UaSession::resolve_combat(const rules::Snapshot &outcome)
{
    if (pending_.wait != Wait::combat || !encounter_ || !party_ ||
        outcome.outcome == rules::Outcome::ongoing || party_->in_combat())
    {
        return false;
    }
    encounter_.reset();
    pending_ = {};
    snapshot_.phase = TourPhase::running;
    if (outcome.outcome == rules::Outcome::victory)
    {
        if (!monsters_keep_treasure_)
        {
            take_loot(outcome);
        }
        award_fight_experience(outcome);
        take_npc_shares();
        offer_treasure();
    }
    if (outcome.outcome == rules::Outcome::fled)
    {
        // combat_results returns escapees and drops the other deployed
        // characters. A reserve who never entered the fight is untouched.
        auto next = party_->state();
        for (auto &id : next.slots)
        {
            if (!id)
            {
                continue;
            }
            const auto unit = std::ranges::find(outcome.combatants, id, &rules::CombatantView::id);
            if (unit == outcome.combatants.end() || unit->fled)
            {
                continue;
            }
            std::erase_if(next.roster, [id](const PartyMember &member) { return member.id == id; });
            next.spell_plans.erase(id);
            if (next.leader == id)
            {
                next.leader = 0;
            }
            if (next.friends_member == id)
            {
                next.friends_member = 0;
                next.friends_bonus = 0;
                next.friends_until = 0;
            }
            id = 0;
        }
        if (!next.slots[next.selected_slot.index])
        {
            const auto first = std::ranges::find_if(next.slots, [](MemberId id) { return id != 0; });
            if (first != next.slots.end())
            {
                next.selected_slot = PartySlot{static_cast<unsigned>(first - next.slots.begin())};
            }
        }
        party_->restore(std::move(next));
        treasure_wealth_ = {};
        treasure_items_.clear();
        loot_.clear();
    }
    else if (!party_can_lose_)
    {
        // Where the party cannot die, a member down but not dead gets up with
        // 1 Hit Point (postcmbt.c, combat_results).
        for (const auto id : party_members())
        {
            const auto &vitals = party_->member(id).vitals;
            if (!vitals.dead && vitals.hit_points <= 0)
            {
                party_->recover_duelist(id);
            }
        }
    }
    // Even there, a party with no one left alive is lost.
    if (outcome.outcome == rules::Outcome::defeat && (party_can_lose_ || active_members().empty()))
    {
        party_lost_ = true;
    }
    pump();
    return true;
}

// The monsters the party brought down hand their coins and items over to the
// treasure (postcmbt.c, loot_exp); a monster whose first item is of type 69h
// keeps its items.
void UaSession::take_loot(const rules::Snapshot &outcome)
{
    constexpr std::uint8_t keeps_its_items = 0x69;
    for (const auto &unit : outcome.combatants)
    {
        const auto fielded = fielded_monsters_.find(unit.id);
        if (fielded == fielded_monsters_.end() || !brought_down(unit))
        {
            continue;
        }
        const auto monster = read_monster(files_, fielded->second);
        for (std::size_t coin = 0; coin < 3; ++coin)
        {
            treasure_wealth_[static_cast<std::size_t>(Coin::platinum) + coin] +=
                format::read_u16(monster.raw, 0x4C + 2 * coin);
        }
        if (unit.equipment_destroyed)
        {
            continue;
        }
        auto gear = monster_items(monster, items_);
        if (!gear.empty() && gear.front().stored.type == keeps_its_items)
        {
            continue;
        }
        for (auto &item : gear)
        {
            item.stored.readied_raw = 0;
            loot_.push_back(std::move(item));
        }
        // Its scrolls are made as a treasure's are.
        const auto tail = std::span(monster.raw).subspan(tail_items, tail_item_count);
        treasure_items_.insert(treasure_items_.end(),
                               static_cast<std::size_t>(std::ranges::count(tail, scroll_number)),
                               scroll_number);
    }
}

// The fight's experience (postcmbt.c, loot_exp and exp_award): the monsters
// brought down, and the treasure's platinum (2 each), gems (250), jewelry
// (2,200) and magic items (400 a plus), shared among the members standing,
// each share as the rules give it (single classes' bonus for their prime
// scores, divided among a member's classes).
void UaSession::award_fight_experience(const rules::Snapshot &outcome)
{
    unsigned total = 0;
    for (const auto &unit : outcome.combatants)
    {
        const auto fielded = fielded_monsters_.find(unit.id);
        if (fielded != fielded_monsters_.end() && brought_down(unit))
        {
            total += format::read_u16(read_monster(files_, fielded->second).raw, 0x54);
        }
    }
    auto standing = active_members();
    std::erase_if(standing, [&](MemberId id)
                  {
                      const auto unit = std::ranges::find(outcome.combatants, id, &rules::CombatantView::id);
                      if (unit == outcome.combatants.end() || unit->fled || unit->dead ||
                          !unit->conscious || unit->hit_points <= 0)
                      {
                          return true;
                      }
                      const auto numbers = original::Combatant::decode(unit->persistent.resources);
                      constexpr int animated = 32;
                      return numbers && std::ranges::find(numbers->effects, animated, &original::Effect::code)
                                           != numbers->effects.end();
                  });
    award_treasure_experience(total, standing);
}

void UaSession::award_treasure_experience(unsigned total, std::span<const MemberId> standing)
{
    if (standing.empty())
    {
        return;
    }
    total += treasure_wealth_[static_cast<std::size_t>(Coin::platinum)] * 2 +
             treasure_wealth_[static_cast<std::size_t>(Coin::gems)] * 250 +
             treasure_wealth_[static_cast<std::size_t>(Coin::jewelry)] * 2200;
    for (const auto number : treasure_items_)
    {
        // A scroll is a +1 item (shop.c, scroll_make).
        const auto item =
            number == scroll_number ? std::nullopt : design_item(items_, number, true);
        total += number == scroll_number ? 400 : item ? plus_experience(*item) : 0;
    }
    for (const auto &item : loot_)
    {
        total += plus_experience(item);
    }
    party_->grant_experience_shares(total / static_cast<unsigned>(standing.size()), standing);
}

unsigned UaSession::party_zone() const
{
    const auto &pose = snapshot_.pose;
    return (area_.area.squares[std::size_t{pose.y} * area_.area.columns + pose.x].bits >> 2) & 7;
}

// The area header's rest encounters, one a zone from +2Eh (rest.c,
// encounter_roll): the minutes between rolls (a word), the event, and the
// chance in 100, 80h and up the event's own test at every step. A chance
// with no minutes between rolls divided by zero in the kit; it never rolls.
std::optional<unsigned> UaSession::rest_encounter()
{
    // A service's rest is safe (rest.c, camp_rest while a service event runs).
    if (camp_end_)
    {
        return std::nullopt;
    }
    constexpr std::size_t header_rest_encounters = 0x2E;
    const std::size_t at = header_rest_encounters + 4 * std::size_t{party_zone()};
    const auto &header = area_.area.header;
    const unsigned interval = format::read_u16(header, at), event = header[at + 2],
                   chance = header[at + 3];
    rest_ticks_ += 5;
    if (event == 0 || event > event_count)
    {
        return std::nullopt;
    }
    if (chance >= 0x80)
    {
        return event_passes(event, record(event)) ? std::optional(event) : std::nullopt;
    }
    if (chance == 0 || interval == 0 || interval > rest_ticks_)
    {
        return std::nullopt;
    }
    for (auto rolls = rest_ticks_ / interval; rolls > 0; --rolls)
    {
        rest_ticks_ -= interval;
        if (roll(100) <= chance && event_passes(event, record(event)))
        {
            return event;
        }
    }
    return std::nullopt;
}

// The area header's step events, eight from +4Eh (move.c,
// step_events_tick): the steps between them (a word), the event, and the
// zones where they do not count (bit n, zone n). Each counts the steps taken
// in its zones and runs once its count comes round.
std::vector<unsigned> UaSession::due_step_events()
{
    constexpr std::size_t header_step_events = 0x4E;
    const auto &header = area_.area.header;
    const auto zone = party_zone();
    std::vector<unsigned> due;
    for (std::size_t n = 0; n < step_counts_.size(); ++n)
    {
        const std::size_t at = header_step_events + 4 * n;
        const unsigned steps = format::read_u16(header, at), event = header[at + 2],
                       zones_off = header[at + 3];
        if (event == 0 || event > event_count || ((zones_off >> zone) & 1U) != 0)
        {
            continue;
        }
        if (++step_counts_[n] >= steps)
        {
            step_counts_[n] = 0;
            due.push_back(event);
        }
    }
    return due;
}

// The kit runs a step's due events one after another and then the square's;
// the later ones wait on the event stack as a menu's own event does, so an
// event that moves the party leaves them behind.
void UaSession::run_step_events(unsigned square)
{
    auto due = due_step_events();
    if (due.empty())
    {
        run_events(square);
        return;
    }
    if (square != 0)
    {
        event_stack_.push_back(square);
    }
    for (auto later = due.rbegin(); later + 1 != due.rend(); ++later)
    {
        event_stack_.push_back(*later);
    }
    run_events(due.front());
}

bool UaSession::camp(RestKind kind)
{
    if (!party_ || !can_leave() || running_ || party_lost_ || encounter_ || party_->in_combat() ||
        party_->state().short_rest || party_->state().spell_rest || party_->state().training_rest)
    {
        return false;
    }
    const auto &rules = party_->rule_module();
    const auto minutes =
        (kind == RestKind::short_rest ? rules.short_rest_policy() : rules.long_rest_policy())
            .duration_minutes;
    snapshot_.dialogue.clear();
    snapshot_.authored_dialogue.clear();
    snapshot_.exploration_rolls.clear();
    snapshot_.host_dialogue.clear();
    (void)rest_for(minutes);
    return true;
}

void UaSession::refresh_snapshot()
{
    ++snapshot_.revision;
    // A lost party and a refused fight end the adventure where it stands.
    if (!running_ && !camp_memorizing_ && pending_.wait == Wait::nothing &&
        snapshot_.phase != TourPhase::defeated && snapshot_.phase != TourPhase::faulted)
    {
        snapshot_.phase = TourPhase::completed;
    }
}

} // namespace opengold::ua
