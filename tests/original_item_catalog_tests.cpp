// Every item of every game under the original rules. The catalog is what the
// installed games hold: each item type of a game's own type table (ITEMS), and
// each distinct item (its type, plus, saving-throw bonus, curse, charges,
// effect and special byte) in its item files, shops, treasures and creatures'
// gear. Each is readied or used through the rules, and the numbers it changes
// are compared with what the original's own routines make of the same bytes.
// Those routines are written out again here from the reconstructed sources
// (charhlp.pas, viewchar.pas, fxengine.pas; hero.c and charview.c for Dark
// Queen and Unlimited Adventures), and the type table is read from its bytes
// here too, so nothing is compared with the engine's own tables.
//
// An item is named by its game, type and bytes alone.
#include "area_loading.h"
#include "installed_games.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_combat.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/buck_rogers_upkeep.h"
#include "opengold/formats.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "opengold/pool_radiance.h"
#include "opengold/random_treasure.h"
#include "opengold/ua_session.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{

using namespace opengold;
using opengold::test::check;
using original::ClassSlot;
using original::Race;
using rules::Ability;

constexpr auto pool = GoldBoxGame::pool_of_radiance;
constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
constexpr auto secret = GoldBoxGame::secret_of_the_silver_blades;
constexpr auto pools = GoldBoxGame::pools_of_darkness;
constexpr auto gateway = GoldBoxGame::gateway_to_the_savage_frontier;
constexpr auto treasures = GoldBoxGame::treasures_of_the_savage_frontier;
constexpr auto champions = GoldBoxGame::champions_of_krynn;
constexpr auto death_knights = GoldBoxGame::death_knights_of_krynn;
constexpr auto dark_queen = GoldBoxGame::dark_queen_of_krynn;
constexpr auto kit = GoldBoxGame::unlimited_adventures;

bool one_of(GoldBoxGame game, std::initializer_list<GoldBoxGame> games)
{
    return std::ranges::find(games, game) != games.end();
}

// Failed checks are gathered, so one run names every entry at fault.
std::vector<std::string> failures;
long checks_run = 0;

void expect(bool ok, const std::string &message)
{
    ++checks_run;
    if (!ok && std::ranges::find(failures, message) == failures.end())
    {
        failures.push_back(message);
    }
}

// ---------------------------------------------------------------------------
// The catalog, from the installed files
// ---------------------------------------------------------------------------

// The places a type is worn in (charhlp.pas, the equip slots).
constexpr int weapon_place = 0, shield_place = 1, armor_place = 2, neck_place = 5, cloak_place = 7,
              boots_place = 8, ring_place = 9;

// A type's properties (charhlp.pas, WeaponAdjust and FindDamagingRangedWeapon).
constexpr int fires_arrows = 0x01, takes_dexterity = 0x02, takes_strength = 0x04, fires = 0x08,
              is_thrown = 0x10, fires_quarrels = 0x80;

struct Dice
{
    int count{}, sides{}, modifier{};

    bool operator==(const Dice &) const = default;
};

// An item type as the original's table of them lays it out (types.pas,
// TBaseItemRec): 16 bytes.
struct NativeType
{
    int place{}, hands{};
    Dice against_large;
    int rate{}, armor{}, damage_class{};
    Dice against_small;
    int range{}, classes{}, properties{};

    [[nodiscard]] bool has(int property) const
    {
        return (properties & property) != 0;
    }
};

int signed_byte(std::uint8_t byte)
{
    return byte > 0x7F ? byte - 0x100 : byte;
}

NativeType native_type(std::span<const std::uint8_t, 16> bytes)
{
    NativeType type;
    type.place = bytes[0];
    type.hands = bytes[1];
    type.against_large = {bytes[2], bytes[3], signed_byte(bytes[4])};
    type.rate = bytes[5];
    type.armor = bytes[6];
    type.damage_class = bytes[7];
    type.against_small = {bytes[9], bytes[10], signed_byte(bytes[11])};
    type.range = bytes[12];
    type.classes = bytes[13];
    type.properties = bytes[14];
    return type;
}

struct Catalog
{
    GoldBoxGame game{};
    std::vector<NativeType> types;
    std::vector<por::ItemRecord> items;
    std::unique_ptr<rules::RulesModule> rules;
};

std::string upper_case(std::string text)
{
    std::ranges::transform(text, text.begin(),
                           [](unsigned char c)
                           {
                               return static_cast<char>(std::toupper(c));
                           });
    return text;
}

std::vector<std::uint8_t> file_bytes(const std::filesystem::path &folder, std::string_view name)
{
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        if (upper_case(entry.path().filename().string()) == name)
        {
            std::ifstream file(entry.path(), std::ios::binary);
            return {std::istreambuf_iterator<char>(file), {}};
        }
    }
    return {};
}

// The game's item type table, read from its file here: two bytes of header
// and 16 a type to Death Knights, 24 a type in Gateway, no header from Pools of
// Darkness on.
std::vector<NativeType> native_types(const std::filesystem::path &folder, GoldBoxGame game)
{
    std::vector<std::uint8_t> bytes;
    std::size_t header = 2, stride = 16;
    if (one_of(game, {dark_queen, kit}))
    {
        const ua::DesignFiles files(folder, folder);
        bytes = files.file_bytes("ITEMS.DAT").value_or(std::vector<std::uint8_t>{});
        header = 0;
    }
    else if (game == gateway)
    {
        bytes = file_bytes(folder, "ITEMS.1");
        stride = 24;
    }
    else
    {
        bytes = file_bytes(folder, "ITEMS");
        header = one_of(game, {pools, treasures}) ? 0 : 2;
    }
    std::vector<NativeType> types;
    for (auto at = header; at + stride <= bytes.size(); at += stride)
    {
        types.push_back(native_type(std::span(bytes).subspan(at).first<16>()));
    }
    return types;
}

por::ItemRecord record_of(const ua::ItemRecord &item)
{
    por::ItemRecord record;
    record.type = item.type;
    record.name_components = item.name_words;
    record.magic_bonus = item.magic_bonus;
    record.save_bonus = item.save_bonus;
    record.cursed_raw = item.cursed;
    record.weight = item.weight;
    record.value = item.value;
    record.stack_size = item.count;
    record.hidden_name_words = item.hidden_name_words;
    record.effect_codes = item.effects;
    record.write_item_fields();
    return record;
}

using ItemList = std::vector<por::ItemRecord>;

// Every item of the game's ITEMn.DAX files, which shops, treasures and scripts
// draw on. The first holds the definitions, which load_item_definitions reads.
void add_item_files(ItemList &items, const std::filesystem::path &folder, GoldBoxGame game)
{
    const auto naming = por::detail::read_item_naming(folder, game);
    por::detail::AreaFiles files(folder, naming.templates, naming.words, game);
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        const auto name = entry.path().filename().string();
        const auto upper = upper_case(name);
        if (!upper.starts_with("ITEM") || !upper.ends_with(".DAX") || upper == "ITEM0.DAX")
        {
            continue;
        }
        for (const auto &list : files.item_lists(name))
        {
            for (const auto &item : list.second)
            {
                items.push_back(item.stored);
            }
        }
    }
}

// What the game's random treasure makes, over enough rolls to meet every kind.
void add_random_treasure(ItemList &items, GoldBoxGame game)
{
    if (por::random_treasure_types(game).empty())
    {
        return;
    }
    std::uint64_t state = 1;
    const auto roll = [&state](unsigned sides)
    {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<unsigned>((state >> 33) % sides) + 1;
    };
    for (int hoard = 0; hoard < 400; ++hoard)
    {
        const auto found = por::random_treasure_items(5, roll, game, por::TreasureAmmunition::all);
        items.insert(items.end(), found.begin(), found.end());
    }
}

// One of each distinct item: the same type and fields the rules read.
ItemList distinct(const ItemList &items)
{
    ItemList kept;
    std::set<std::tuple<int, int, int, int, int, std::array<std::uint8_t, 3>, int>> seen;
    for (const auto &item : items)
    {
        if (seen.emplace(item.type, item.magic_bonus, item.save_bonus, item.cursed_raw, item.weight,
                         item.effect_codes, item.hidden_name_words & 0x30)
                .second)
        {
            kept.push_back(item);
        }
    }
    return kept;
}

std::optional<Catalog> read_catalog(GoldBoxGame game)
{
    const auto folder = opengold::test::installed_game_folder(game);
    if (folder.empty())
    {
        return std::nullopt;
    }
    Catalog catalog;
    catalog.game = game;
    catalog.types = native_types(folder, game);
    ItemList items;
    original::Content content;
    content.game = game;
    if (game == kit)
    {
        const auto design = ua::load_design_items(ua::DesignFiles(folder, {}));
        content.item_types = design.types;
        std::ranges::transform(design.items, std::back_inserter(items), record_of);
    }
    else
    {
        content = load_original_content(folder, game);
        for (const auto &worn : content.gear)
        {
            for (const auto &carried : worn.second.carried)
            {
                items.push_back(carried.item);
            }
        }
        if (game != dark_queen)
        {
            add_item_files(items, folder, game);
        }
        if (!one_of(game, {pool, curse, secret, gateway}))
        {
            for (const auto &definition : load_item_definitions(folder, game))
            {
                items.push_back(definition.second.stored);
            }
        }
        add_random_treasure(items, game);
    }
    catalog.items = distinct(items);
    content.gear.clear();
    catalog.rules = original::rules_module(std::move(content));
    return catalog;
}

// The item's name in a message: its game, type and bytes.
std::string describe(GoldBoxGame game, const por::ItemRecord &item)
{
    const auto &bytes = item.effect_codes;
    return std::string(game_title(game)) + " type " + std::to_string(item.type) + " plus " +
           std::to_string(item.magic_bonus) + " save " + std::to_string(item.save_bonus) +
           (item.cursed_raw ? " cursed" : "") + " bytes " + std::to_string(bytes[0]) + "/" +
           std::to_string(bytes[1]) + "/" + std::to_string(bytes[2]);
}

// ---------------------------------------------------------------------------
// The holders
// ---------------------------------------------------------------------------

// Who readies the items: scores at both ends of the originals' tables, and the
// races their weapons know.
struct Holder
{
    std::string_view name;
    Race race{Race::human};
    int strength{10}, exceptional{}, dexterity{10};
    ClassSlot of_class{ClassSlot::fighter};
};

constexpr std::array holders{
    Holder{"average"},
    Holder{"strong and quick", Race::human, 18, 100, 18},
    Holder{"weak and slow", Race::human, 5, 0, 4},
    Holder{"exceptional", Race::human, 18, 76, 16},
};

// The race that is an elf to a game's weapons, and Krynn's kender.
Race elf_of(GoldBoxGame game)
{
    return one_of(game, {champions, death_knights, dark_queen}) ? Race::silvanesti_elf : Race::elf;
}

bool is_krynn(GoldBoxGame game)
{
    return one_of(game, {champions, death_knights, dark_queen});
}

rules::CharacterSheet sheet_of(const Holder &holder, GoldBoxGame game)
{
    rules::CharacterSheet sheet;
    sheet.identity = original::identity(game);
    sheet.name = "Holder";
    sheet.scores = {};
    for (const auto ability : rules::all_abilities)
    {
        sheet.scores[ability] = 10;
    }
    sheet.scores[Ability::strength] = holder.strength;
    sheet.scores[Ability::dexterity] = holder.dexterity;
    sheet.hit_points = 10;
    rules::CharacterSheet::Original numbers;
    numbers.race = static_cast<int>(holder.race);
    numbers.exceptional_strength = holder.exceptional;
    numbers.class_levels[static_cast<std::size_t>(holder.of_class)] = 1;
    numbers.thac0 = original::thac0(numbers.class_levels, game);
    numbers.saving_throws = original::saving_throws(numbers.class_levels, game);
    sheet.original = numbers;
    return sheet;
}

// ---------------------------------------------------------------------------
// The originals' arithmetic
// ---------------------------------------------------------------------------

// charhlp.pas, TranslatedStrength: 18/01 to 18/00 are 19 to 23, and 19 to 25
// are 24 to 30.
int strength_rank(int strength, int exceptional)
{
    if (strength < 18)
    {
        return strength;
    }
    if (strength > 18)
    {
        return strength + 5;
    }
    static constexpr std::array ceilings{0, 50, 75, 90, 99, 100};
    const auto step = std::ranges::lower_bound(ceilings, exceptional);
    return 18 + static_cast<int>(step - ceilings.begin());
}

// charhlp.pas, StrToHitAdjust.
int strength_to_hit(int rank)
{
    if (rank < 8)
    {
        return rank < 4 ? -3 : rank < 6 ? -2 : -1;
    }
    if (rank >= 28)
    {
        return rank - 23;
    }
    return rank < 17 ? 0 : rank < 20 ? 1 : rank < 23 ? 2 : rank < 26 ? 3 : 4;
}

// charhlp.pas, StrDamageAdjust.
int strength_damage(int rank)
{
    if (rank < 6)
    {
        return rank < 3 ? -2 : -1;
    }
    if (rank == 30)
    {
        return 14;
    }
    return rank < 16 ? 0 : rank == 16 ? 1 : rank < 20 ? rank - 16 : rank - 17;
}

// charhlp.pas, WeightAllowance.
int weight_allowance(int rank)
{
    static constexpr std::array<int, 31> allowances{-350, -350, -350, -350, -250, -250,  -150, -150,
                                                    0,    0,    0,    0,    100,  100,   200,  200,
                                                    350,  500,  750,  1000, 1250, 1500,  2000, 3000,
                                                    4000, 5000, 6000, 7500, 9000, 12000, 15000};
    return allowances.at(static_cast<std::size_t>(rank));
}

// charhlp.pas, DexterityMissileAdjustment and DexterityArmorAdjustment.
int dexterity_to_hit(int dexterity)
{
    return dexterity < 3 ? -4 : dexterity < 6 ? dexterity - 6 : dexterity < 16 ? 0 : dexterity - 15;
}

int dexterity_armor(int dexterity)
{
    return dexterity < 4 ? -4 : dexterity < 7 ? dexterity - 7 : dexterity < 15 ? 0 : dexterity - 14;
}

// The item types a game's bows and crossbows shoot (charhlp.pas, RecalcStats).
bool is_arrow(int type, GoldBoxGame game)
{
    return type == (one_of(game, {pool, curse, gateway}) ? 73 : 30);
}

bool is_quarrel(int type, GoldBoxGame game)
{
    if (one_of(game, {pool, curse, gateway}))
    {
        return type == 28;
    }
    return type == 12 || (type == 74 && one_of(game, {pools, treasures, dark_queen, kit}));
}

// charhlp.pas, WeaponAdjust: the swords and bows an elf is 1 better with.
// Secret gives them to every race; the owner chose elves alone (2026-11-14,
// docs/CAMPAIGN-GUIDE.md, Mistakes in the originals).
bool is_elf_weapon(int type, GoldBoxGame game)
{
    if (one_of(game, {pool, curse, gateway}))
    {
        return type == 36 || type == 37 || (type >= 41 && type <= 44);
    }
    const int first = one_of(game, {dark_queen, kit}) ? 21 : 22;
    const int last = one_of(game, {dark_queen, kit}) ? 27 : 26;
    return type == 18 || type == 19 || (type >= first && type <= last);
}

struct Scores
{
    int strength{}, exceptional{}, dexterity{}, constitution{}, intelligence{}, wisdom{},
        charisma{};

    bool operator==(const Scores &) const = default;
};

// What a readied item's power makes of its holder's scores (fxengine.pas,
// RecalcAbility; fxcore.c, fx_stat_recalc), called for the scores the game's
// ToggleItemEffect names: Curse and Gateway every one, the others Strength
// alone. Pool's gauntlets are handler 131 (effhndlr.pas, EffGauntlets). An
// item's Strength counts only where it is better, where the 256-color games'
// StrClamp would let 18/00 replace a higher score (docs/CAMPAIGN-GUIDE.md).
Scores scores_with(Scores scores, const por::ItemRecord &item, GoldBoxGame game)
{
    const int special = item.effect_codes[2], effect = item.effect_codes[1];
    if (special <= 0x80)
    {
        return scores;
    }
    const auto own = scores;
    const auto raise_strength = [&scores](int strength, int exceptional)
    {
        if (strength > scores.strength ||
            (strength == scores.strength && exceptional > scores.exceptional))
        {
            scores.strength = strength;
            scores.exceptional = exceptional;
        }
    };
    const int power = special & 0x7F;
    if (game == pool)
    {
        if (power == 3)
        {
            raise_strength(18, 100);
        }
        return scores;
    }
    const bool all_scores = one_of(game, {curse, gateway});
    if (power == 5)
    {
        raise_strength(18 + effect, effect == 0 ? 100 : 0);
    }
    if (power == 3 && !all_scores)
    {
        raise_strength(18, 100);
    }
    if (!all_scores)
    {
        return scores;
    }
    switch (power)
    {
    case 2:
        scores.dexterity += own.dexterity <= 6 ? 4 : own.dexterity <= 13 ? 2 : 1;
        break;
    case 6:
        ++scores.constitution;
        --scores.charisma;
        break;
    case 8:
    {
        const std::array<int *, 6> in_order{&scores.strength,     &scores.intelligence,
                                            &scores.wisdom,       &scores.dexterity,
                                            &scores.constitution, &scores.charisma};
        auto &score = *in_order.at(static_cast<std::size_t>(effect));
        score += score < 18 ? 1 : 0;
        break;
    }
    case 10:
        scores.dexterity -= 2;
        break;
    case 12:
        scores.intelligence = 7;
        break;
    case 13:
        scores.strength = scores.intelligence = 3;
        scores.exceptional = 0;
        break;
    default:
        break;
    }
    return scores;
}

// The numbers the character screen shows and a fight uses (charhlp.pas,
// RecalcStats; hero.c, recalc_stats).
struct Numbers
{
    int thac0{};
    Dice small, large;
    int front{}, rear{}, save_bonus{}, movement{};

    bool operator==(const Numbers &) const = default;
};

std::string text_of(const Dice &dice)
{
    return std::to_string(dice.count) + "d" + std::to_string(dice.sides) +
           (dice.modifier < 0 ? "" : "+") + std::to_string(dice.modifier);
}

std::string text_of(const Numbers &numbers)
{
    return "THAC0 " + std::to_string(numbers.thac0) + ", " + text_of(numbers.small) + " (" +
           text_of(numbers.large) + "), AC " + std::to_string(numbers.front) + "/" +
           std::to_string(numbers.rear) + ", saves " + std::to_string(numbers.save_bonus) +
           ", moves " + std::to_string(numbers.movement);
}

struct WornItem
{
    const por::ItemRecord *item{};
    const NativeType *type{};
};

// charhlp.pas, WeaponAdjust: what the readied weapon makes of the THAC0 and
// the blow.
void adjust_for_weapon(Numbers &numbers, const WornItem &weapon, std::span<const WornItem> worn,
                       const Holder &holder, const Scores &scores, GoldBoxGame game)
{
    const auto &type = *weapon.type;
    const int rank = strength_rank(scores.strength, scores.exceptional);
    int to_hit = type.has(takes_dexterity) ? dexterity_to_hit(scores.dexterity) : 0;
    int damage = 0;
    if (type.has(takes_strength))
    {
        to_hit += strength_to_hit(rank);
        damage += strength_damage(rank);
    }
    int plus = weapon.item->magic_bonus;
    for (const auto &shot : worn)
    {
        // A few non-launchers also have an arrow bit set. OpenGoldBox only
        // applies an enchanted stack's bonus when the weapon can shoot it.
        const bool shoots =
            type.has(fires) && !type.has(is_thrown) &&
            (type.has(fires_quarrels) ? is_quarrel(shot.item->type, game)
                                      : type.has(fires_arrows) && is_arrow(shot.item->type, game));
        plus += shoots ? shot.item->magic_bonus : 0;
    }
    damage += plus;
    const bool skilled = holder.race == elf_of(game) && is_elf_weapon(weapon.item->type, game);
    const bool hoopak = holder.race == Race::kender && weapon.item->type == 67;
    numbers.thac0 -= to_hit + plus + (skilled ? 1 : 0) + (hoopak ? 2 : 0);
    numbers.small = type.against_small;
    numbers.large = type.against_large;
    numbers.small.modifier += damage;
    numbers.large.modifier += damage;
}

// charhlp.pas, AddItemArmorAdjust and the end of RecalcStats: Armor Class as
// 60 less it, as the originals count. A magic suit of body armor, once it is
// the best armor, takes the ring's plus away, and from Pools of Darkness on
// the cloak's (but one of the C games' type 58) and Treasures' necklace's.
void adjust_for_armor(Numbers &numbers, std::span<const WornItem> worn, const Scores &scores,
                      GoldBoxGame game)
{
    const bool late = one_of(game, {pools, treasures, dark_queen, kit});
    int shield = 0, others = 0, ring = 0, cloak = 0, necklace = 0, best = 0;
    bool magic_body = false, special_cloak = false;
    for (const auto &[item, type] : worn)
    {
        if (type->armor <= 0x7F)
        {
            continue;
        }
        const int protection = type->armor & 0x7F, plus = item->magic_bonus;
        if (type->place == shield_place)
        {
            shield = protection + plus;
            continue;
        }
        if (protection == 0)
        {
            numbers.save_bonus += item->save_bonus;
            if (type->place == ring_place)
            {
                ring = std::max(ring, plus);
            }
            else if (late && type->place == cloak_place)
            {
                cloak = plus;
                special_cloak = one_of(game, {dark_queen, kit}) && item->type == 58;
            }
            else if (game == treasures && type->place == neck_place)
            {
                necklace = plus;
            }
            else
            {
                others += plus;
            }
            continue;
        }
        if (protection + plus > best)
        {
            best = protection + plus;
            magic_body |= plus > 0 && type->place == armor_place;
        }
    }
    if (magic_body)
    {
        ring = 0;
        cloak = special_cloak ? cloak : std::min(cloak, 0);
        necklace = std::min(necklace, 0);
    }
    constexpr int unarmored = 60 - 10;
    best = std::max(best, unarmored);
    const int guarded = best + others + ring + cloak;
    numbers.front = 60 - (guarded + necklace + shield + dexterity_armor(scores.dexterity));
    numbers.rear = 60 - (guarded - 2);
}

// charhlp.pas, ArmorMoveAdjust and EncumbranceAdjust, from a character's own
// movement of 12, which no armor betters.
int movement_with(std::span<const WornItem> worn, const Scores &scores)
{
    constexpr int own = 12;
    int movement = own, load = 0;
    for (const auto &[item, type] : worn)
    {
        load += item->weight;
        if (type->place != armor_place)
        {
            continue;
        }
        movement = item->weight <= 150 ? own : item->weight <= 399 ? 9 : 6;
        movement += item->magic_bonus != 0 && movement <= 9 ? 3 : 0;
    }
    const int over = load - weight_allowance(strength_rank(scores.strength, scores.exceptional));
    const int most = over <= 512 ? own : over <= 768 ? 9 : over <= 1024 ? 6 : 3;
    return std::min(movement, most);
}

Numbers original_numbers(const Catalog &catalog, const Holder &holder,
                         std::span<const por::ItemRecord *const> readied)
{
    std::vector<WornItem> worn;
    Scores scores{holder.strength, holder.exceptional, holder.dexterity, 10, 10, 10, 10};
    for (const auto *item : readied)
    {
        worn.push_back({item, &catalog.types.at(item->type)});
        scores = scores_with(scores, *item, catalog.game);
    }
    Numbers numbers;
    numbers.thac0 = sheet_of(holder, catalog.game).original->thac0;
    const auto weapon = std::ranges::find_if(worn,
                                             [](const WornItem &item)
                                             {
                                                 return item.type->place == weapon_place;
                                             });
    if (weapon != worn.end())
    {
        adjust_for_weapon(numbers, *weapon, worn, holder, scores, catalog.game);
    }
    else
    {
        const int rank = strength_rank(scores.strength, scores.exceptional);
        numbers.thac0 -= strength_to_hit(rank);
        numbers.small = numbers.large = {1, 2, strength_damage(rank)};
    }
    adjust_for_armor(numbers, worn, scores, catalog.game);
    numbers.movement = movement_with(worn, scores);
    return numbers;
}

// ---------------------------------------------------------------------------
// The numbers the rules give
// ---------------------------------------------------------------------------

std::vector<std::string> keys_of(std::span<const por::ItemRecord *const> items)
{
    std::vector<std::string> keys;
    for (const auto *item : items)
    {
        keys.push_back(por::original_item_key(*item));
    }
    return keys;
}

original::Combatant fight_numbers(const Catalog &catalog, const Holder &holder,
                                  std::span<const por::ItemRecord *const> readied)
{
    const auto profile =
        catalog.rules->character_profile(sheet_of(holder, catalog.game), keys_of(readied));
    const auto numbers = original::Combatant::decode(profile.data);
    check(numbers.has_value(), "A holder's profile holds its fight numbers");
    return *numbers;
}

Dice dice_of(const original::AttackForm &attack)
{
    return {attack.dice, attack.sides, attack.modifier};
}

Numbers engine_numbers(const original::Combatant &c)
{
    Numbers numbers;
    numbers.thac0 = c.thac0;
    numbers.small = dice_of(c.attacks[0]);
    numbers.large = c.large_attack ? dice_of(*c.large_attack) : numbers.small;
    numbers.front = c.armor_class;
    numbers.rear = c.rear_armor_class;
    numbers.save_bonus = c.save_bonus;
    numbers.movement = c.movement;
    return numbers;
}

void check_numbers(const Catalog &catalog, const Holder &holder,
                   const std::vector<const por::ItemRecord *> &readied)
{
    const auto expected = original_numbers(catalog, holder, readied);
    const auto actual = engine_numbers(fight_numbers(catalog, holder, readied));
    if (actual == expected)
    {
        return;
    }
    std::string worn;
    for (const auto *item : readied)
    {
        worn += (worn.empty() ? "" : " with ") + describe(catalog.game, *item);
    }
    expect(false, worn + ", " + std::string(holder.name) + " holder: the original gives " +
                      text_of(expected) + "; the rules give " + text_of(actual));
}

std::vector<Holder> holders_for(GoldBoxGame game)
{
    std::vector<Holder> all(holders.begin(), holders.end());
    all.push_back({"elf", elf_of(game), 17, 0, 17});
    if (is_krynn(game))
    {
        all.push_back({"kender", Race::kender, 17, 0, 17});
    }
    return all;
}

void every_items_numbers(const Catalog &catalog)
{
    const auto all_holders = holders_for(catalog.game);
    for (const auto &item : catalog.items)
    {
        for (const auto &holder : all_holders)
        {
            check_numbers(catalog, holder, {&item});
        }
    }
}

// The items of the catalog the condition picks, one for each type, plus and
// saving-throw bonus.
template <class Condition>
std::vector<const por::ItemRecord *> pick(const Catalog &catalog, Condition &&condition)
{
    std::vector<const por::ItemRecord *> picked;
    std::set<std::tuple<int, int, int>> seen;
    for (const auto &item : catalog.items)
    {
        if (condition(item, catalog.types.at(item.type)) &&
            seen.emplace(item.type, item.magic_bonus, item.save_bonus).second)
        {
            picked.push_back(&item);
        }
    }
    return picked;
}

// Items that change what another does: each launcher with each ammunition, and
// each shield, ring, cloak and other protection over each suit of armor.
void every_pairs_numbers(const Catalog &catalog)
{
    const auto game = catalog.game;
    const auto launchers = pick(catalog,
                                [](const auto &, const NativeType &type)
                                {
                                    return type.has(fires_arrows) || type.has(fires_quarrels);
                                });
    const auto shots = pick(catalog,
                            [game](const auto &item, const NativeType &)
                            {
                                return is_arrow(item.type, game) || is_quarrel(item.type, game);
                            });
    const auto suits = pick(catalog,
                            [](const auto &, const NativeType &type)
                            {
                                return type.place == armor_place;
                            });
    const auto protections = pick(catalog,
                                  [](const auto &, const NativeType &type)
                                  {
                                      return type.armor > 0x7F && type.place != armor_place;
                                  });
    for (const auto *launcher : launchers)
    {
        for (const auto *shot : shots)
        {
            check_numbers(catalog, holders[1], {launcher, shot});
        }
    }
    for (const auto *suit : suits)
    {
        for (const auto *protection : protections)
        {
            check_numbers(catalog, holders[0], {suit, protection});
        }
    }
}

// ---------------------------------------------------------------------------
// Who may ready a type, and beside what
// ---------------------------------------------------------------------------

// The bits a type's class byte holds, by the rules' class slots: cleric,
// druid, fighter, paladin, ranger, magic-user, thief and, last, Pool's monk
// or Krynn's knight (gdconsts.pas; combtab.c, class_mask_bits). A class the
// game lacks has none.
std::array<int, 8> class_bits(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance: // The optional Paladin uses the fighter mask.
        return {0x02, 0x10, 0x08, 0x08, 0x80, 0x01, 0x04, 0x20};
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return {0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04, 0x20};
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
        return {0x02, 0x20, 0x08, 0x40, 0x80, 0x01, 0x04, 0x10};
    case GoldBoxGame::dark_queen_of_krynn:
        return {0x02, 0x00, 0x08, 0x40, 0x80, 0x01, 0x04, 0x10};
    default:
        return {0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04, 0x00};
    }
}

// One plain item of the type, light enough to change nobody's movement.
por::ItemRecord plain_item(int type)
{
    por::ItemRecord item;
    item.type = static_cast<std::uint8_t>(type);
    item.weight = 1;
    item.write_item_fields();
    return item;
}

rules::CharacterSheet sheet_with_levels(const std::array<int, 8> &levels, GoldBoxGame game)
{
    auto sheet = sheet_of(holders[0], game);
    sheet.original->class_levels = levels;
    sheet.original->thac0 = original::thac0(levels, game);
    sheet.original->saving_throws = original::saving_throws(levels, game);
    return sheet;
}

constexpr std::array<int, 8> every_class{1, 1, 1, 1, 1, 1, 1, 1};

std::string type_name(const Catalog &catalog, std::size_t type)
{
    return std::string(game_title(catalog.game)) + " type " + std::to_string(type);
}

// Krynn's types that ask for more than a class (viewchar.pas,
// ToggleReadyItem): a hoopak its kender, a robe its order.
constexpr int hoopak_type = 67, robe_type = 39;

bool asks_for_more_than_class(int type, GoldBoxGame game)
{
    return is_krynn(game) && (type == hoopak_type || type == robe_type);
}

void every_types_users(const Catalog &catalog)
{
    const auto bits = class_bits(catalog.game);
    for (std::size_t type = 0; type < catalog.types.size(); ++type)
    {
        const auto &native = catalog.types[type];
        const auto key = por::original_item_key(plain_item(static_cast<int>(type)));
        const auto info = catalog.rules->equipment_info(key);
        expect(static_cast<int>(info.hands) == native.hands,
               type_name(catalog, type) + " takes another number of hands");
        expect(info.ranged == (native.range > 1), type_name(catalog, type) + " is ranged or not");
        if (asks_for_more_than_class(static_cast<int>(type), catalog.game))
        {
            continue;
        }
        for (std::size_t slot = 0; slot < bits.size(); ++slot)
        {
            std::array<int, 8> levels{};
            levels[slot] = 1;
            const bool usable =
                catalog.rules->can_use_item(sheet_with_levels(levels, catalog.game), key);
            expect(usable == ((native.classes & bits[slot]) != 0),
                   type_name(catalog, type) + " and the class of slot " + std::to_string(slot));
        }
    }
}

// Why the member may not ready the item beside those it has readied; empty
// when it may.
std::string refusal(const Catalog &catalog, const rules::CharacterSheet &sheet,
                    const por::ItemRecord &chosen, std::span<const por::ItemRecord *const> readied)
{
    auto candidates = keys_of(readied);
    candidates.push_back(por::original_item_key(chosen));
    try
    {
        const auto selected = static_cast<unsigned>(candidates.size() - 1);
        const auto change = catalog.rules->equipment_change(sheet, candidates, selected,
                                                            rules::EquipmentOperation::equip);
        check(change.indices.size() == candidates.size(), "A readied item displaces no other");
        return {};
    }
    catch (const std::runtime_error &error)
    {
        return error.what();
    }
}

constexpr std::string_view wrong_class = "Wrong Class", kender_only = "Usable Only By Kender",
                           wrong_order = "Wrong Magical Order", too_low = "Thief Level Too Low",
                           place_taken = "Already using another item there",
                           hands_full = "Your hands are full!", is_cursed = "It's cursed";

// viewchar.pas, ToggleReadyItem: the places up to the boots hold one item,
// arrows and quarrels one stack each, and both hands no more than 2.
std::string_view original_refusal(const Catalog &catalog, int chosen, int readied)
{
    const auto &a = catalog.types.at(static_cast<std::size_t>(chosen));
    const auto &b = catalog.types.at(static_cast<std::size_t>(readied));
    const auto game = catalog.game;
    const bool same_place = a.place <= boots_place && a.place == b.place;
    const bool same_stack = (is_arrow(chosen, game) && is_arrow(readied, game)) ||
                            (is_quarrel(chosen, game) && is_quarrel(readied, game));
    if (same_place || same_stack)
    {
        return place_taken;
    }
    return a.hands + b.hands > 2 ? hands_full : std::string_view{};
}

// Each type beside each kind of type: one of every place, hands and shot.
void every_types_company(const Catalog &catalog)
{
    std::vector<int> kinds;
    std::set<std::tuple<int, int, bool, bool>> seen;
    for (std::size_t n = 0; n < catalog.types.size(); ++n)
    {
        const auto &type = catalog.types[n];
        const int number = static_cast<int>(n);
        if (type.classes != 0 && !asks_for_more_than_class(number, catalog.game) &&
            seen.emplace(type.place, type.hands, is_arrow(number, catalog.game),
                         is_quarrel(number, catalog.game))
                .second)
        {
            kinds.push_back(number);
        }
    }
    const auto sheet = sheet_with_levels(every_class, catalog.game);
    const auto usability = class_bits(catalog.game);
    const int any_class = std::accumulate(usability.begin(), usability.end(), 0, std::bit_or{});
    for (std::size_t type = 0; type < catalog.types.size(); ++type)
    {
        const int number = static_cast<int>(type);
        if (asks_for_more_than_class(number, catalog.game))
        {
            continue;
        }
        const auto chosen = plain_item(number);
        const bool any_user = (catalog.types[type].classes & any_class) != 0;
        for (const int kind : kinds)
        {
            const auto beside = plain_item(kind);
            const std::array readied{&beside};
            const auto expected = any_user ? original_refusal(catalog, number, kind) : wrong_class;
            const auto actual = refusal(catalog, sheet, chosen, readied);
            expect(actual == expected,
                   type_name(catalog, type) + " beside type " + std::to_string(kind) + ": \"" +
                       actual + "\" where the original says \"" + std::string(expected) + "\"");
        }
        if (any_user && catalog.types[type].place == ring_place)
        {
            const std::array one{&chosen};
            const std::array two{&chosen, &chosen};
            expect(refusal(catalog, sheet, chosen, one).empty() &&
                       refusal(catalog, sheet, chosen, std::span(one).first(0)).empty() &&
                       refusal(catalog, sheet, chosen, two) == place_taken,
                   type_name(catalog, type) + ": two rings may be worn, never three");
        }
    }
}

// Krynn's hoopak is a kender's alone, whom Dark Queen lets use it whatever its
// class; and its robes are of one of two orders, by bits 20h and 10h of the
// item, but for Death Knights' and Dark Queen's thieves of level 10 up.
void krynns_own_types(const Catalog &catalog)
{
    if (!is_krynn(catalog.game))
    {
        return;
    }
    const auto hoopak = plain_item(hoopak_type);
    const auto &hoopak_classes = catalog.types[hoopak_type].classes;
    const auto bits = class_bits(catalog.game);
    for (std::size_t slot = 0; slot < bits.size(); ++slot)
    {
        std::array<int, 8> levels{};
        levels[slot] = 1;
        auto sheet = sheet_with_levels(levels, catalog.game);
        const bool of_class = (hoopak_classes & bits[slot]) != 0;
        expect(refusal(catalog, sheet, hoopak, {}) == (of_class ? kender_only : wrong_class),
               type_name(catalog, hoopak_type) + " in a human's hands, slot " +
                   std::to_string(slot));
        sheet.original->race = static_cast<int>(Race::kender);
        const bool waived = catalog.game == dark_queen;
        expect(refusal(catalog, sheet, hoopak, {}) ==
                   (of_class || waived ? std::string_view{} : wrong_class),
               type_name(catalog, hoopak_type) + " in a kender's hands, slot " +
                   std::to_string(slot));
    }

    const auto robe_refusal = [&](int marks, int order, int thief_level)
    {
        auto robe = plain_item(robe_type);
        robe.hidden_name_words = static_cast<std::uint8_t>(marks);
        robe.write_item_fields();
        std::array<int, 8> levels{};
        levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 5;
        levels[static_cast<std::size_t>(ClassSlot::thief)] = thief_level;
        auto sheet = sheet_with_levels(levels, catalog.game);
        sheet.original->robe_order = order;
        return refusal(catalog, sheet, robe, {});
    };
    for (const int marks : {0x00, 0x10, 0x20, 0x30})
    {
        for (const int order : {0, 1, 2})
        {
            const bool own = (order == 1 && (marks & 0x20)) || (order == 2 && (marks & 0x10));
            const bool thieves_may = catalog.game != champions;
            for (const int thief_level : {0, 1, 9, 10})
            {
                const auto expected = own                                ? std::string_view{}
                                      : !thieves_may || thief_level == 0 ? wrong_order
                                      : thief_level < 10                 ? too_low
                                                                         : std::string_view{};
                expect(robe_refusal(marks, order, thief_level) == expected,
                       type_name(catalog, robe_type) + " marked " + std::to_string(marks) +
                           " for order " + std::to_string(order) + ", thief level " +
                           std::to_string(thief_level));
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Missile weapons and their ammunition
// ---------------------------------------------------------------------------

// charhlp.pas, FindDamagingRangedWeapon; cbtacts.pas, CombatAimMenu and
// RecalcAttacksLeft: how far a weapon shoots, how often, and with what.
void every_missile_type(const Catalog &catalog)
{
    const auto game = catalog.game;
    std::vector<int> shots;
    for (std::size_t n = 0; n < catalog.types.size(); ++n)
    {
        const int type = static_cast<int>(n);
        if (is_arrow(type, game) || is_quarrel(type, game))
        {
            shots.push_back(type);
        }
    }
    check(shots.size() >= 2, "Each game has arrows and quarrels");
    for (std::size_t n = 0; n < catalog.types.size(); ++n)
    {
        const auto &type = catalog.types[n];
        const auto weapon = plain_item(static_cast<int>(n));
        if (type.place != weapon_place)
        {
            continue;
        }
        const auto name = type_name(catalog, n);
        const auto alone = fight_numbers(catalog, holders[0], std::array{&weapon});
        expect(alone.missile.has_value() == (type.range > 1), name + " shoots or not");
        if (!alone.missile)
        {
            expect(alone.striker && alone.striker->plus == 0, name + " strikes with itself");
            continue;
        }
        const auto &missile = *alone.missile;
        expect(missile.range == type.range - 1, name + "'s range");
        expect(missile.rate_per_two_rounds == std::max(type.rate, 2), name + "'s rate of fire");
        // Krynn's hoopak stays in hand (HasReadiedHoopak), shoots without
        // ammunition and also strikes nearby (HasThrowableWeapon).
        const bool hoopak = is_krynn(game) && n == hoopak_type;
        const bool thrown = type.has(is_thrown) && !hoopak;
        const bool strikes_nearby = hoopak || (thrown && type.has(takes_strength));
        const bool needs_nothing =
            hoopak || (!thrown && type.has(fires)) ||
            type.properties == (takes_dexterity | fires) ||
            (game == dark_queen && type.properties == (takes_strength | fires));
        expect(missile.thrown == thrown, name + " is thrown or not");
        expect(missile.throwable == strikes_nearby, name + " strikes one beside it or not");
        expect(missile.needs_no_ammunition == needs_nothing, name + " needs no ammunition or does");
        expect(missile.loaded == (thrown || needs_nothing), name + " with no ammunition readied");
        for (const int shot : shots)
        {
            auto ammunition = plain_item(shot);
            ammunition.magic_bonus = 2;
            ammunition.write_item_fields();
            const std::array<const por::ItemRecord *, 2> readied{&weapon, &ammunition};
            const auto armed = fight_numbers(catalog, holders[0], readied);
            const bool fits =
                type.has(fires) && !type.has(is_thrown) &&
                (type.has(fires_quarrels) ? is_quarrel(shot, game)
                                          : type.has(fires_arrows) && is_arrow(shot, game));
            expect(armed.missile && armed.missile->loaded == (thrown || needs_nothing || fits),
                   name + " with type " + std::to_string(shot) + " readied");
            expect(armed.striker && armed.missile && armed.striker->plus == (fits ? 2 : 0) &&
                       armed.missile->needs_no_ammunition == (needs_nothing && !fits),
                   name + " strikes with its shot of type " + std::to_string(shot));
        }
    }
}

// ---------------------------------------------------------------------------
// Curses, scores, spells, thieves' skills and saving throws
// ---------------------------------------------------------------------------

// viewchar.pas, ToggleReadyItem: a cursed item is never put away; any other is.
void every_items_curse(const Catalog &catalog)
{
    const auto sheet = sheet_with_levels(every_class, catalog.game);
    for (const auto &item : catalog.items)
    {
        const std::array key{por::original_item_key(item)};
        const bool cursed = item.cursed_raw != 0;
        std::string refused;
        try
        {
            const auto change =
                catalog.rules->equipment_change(sheet, key, 0, rules::EquipmentOperation::unequip);
            check(change.indices.empty(), "The item put away was the only one");
        }
        catch (const std::runtime_error &error)
        {
            refused = error.what();
        }
        expect(refused == (cursed ? is_cursed : std::string_view{}) &&
                   catalog.rules->cursed_item(key[0]) == cursed,
               describe(catalog.game, item) + " binds its holder or not");
    }
}

Scores scores_of(const rules::CharacterSheet &sheet)
{
    const auto &s = sheet.scores;
    return {s[Ability::strength],     sheet.original->exceptional_strength,
            s[Ability::dexterity],    s[Ability::constitution],
            s[Ability::intelligence], s[Ability::wisdom],
            s[Ability::charisma]};
}

void every_items_scores(const Catalog &catalog)
{
    static constexpr std::array bases{
        Scores{10, 0, 10, 10, 10, 10, 10}, Scores{18, 40, 6, 17, 18, 18, 18},
        Scores{18, 100, 14, 18, 7, 3, 3},  Scores{6, 0, 13, 9, 3, 17, 17},
        Scores{20, 0, 18, 16, 12, 12, 12},
    };
    for (const auto &item : catalog.items)
    {
        const std::array key{por::original_item_key(item)};
        for (const auto &base : bases)
        {
            auto sheet = sheet_of(holders[0], catalog.game);
            sheet.scores[Ability::strength] = base.strength;
            sheet.original->exceptional_strength = base.exceptional;
            sheet.scores[Ability::dexterity] = base.dexterity;
            sheet.scores[Ability::constitution] = base.constitution;
            sheet.scores[Ability::intelligence] = base.intelligence;
            sheet.scores[Ability::wisdom] = base.wisdom;
            sheet.scores[Ability::charisma] = base.charisma;
            const auto worn = scores_of(catalog.rules->sheet_as_worn(sheet, key));
            expect(worn == scores_with(base, item, catalog.game),
                   describe(catalog.game, item) + " on a Strength of " +
                       std::to_string(base.strength) + " makes other scores");
        }
    }
}

// classcal.pas, RecalcSpellSlots; herostat.c, recalc_spells: what special
// byte 81h makes of the magic-user's slots. Curse and Gateway double levels 1
// to 3, the games of higher levels the fifth, and the C games by the first
// such ring alone.
std::array<int, 9> slots_with(std::array<int, 9> slots, int rings, GoldBoxGame game)
{
    if (one_of(game, {pool, champions, death_knights}))
    {
        return slots;
    }
    const int counted = one_of(game, {dark_queen, kit}) ? std::min(rings, 1) : rings;
    for (int ring = 0; ring < counted; ++ring)
    {
        if (one_of(game, {curse, gateway}))
        {
            for (std::size_t level = 0; level < 3; ++level)
            {
                slots[level] *= 2;
            }
        }
        else
        {
            slots[4] *= 2;
        }
    }
    return slots;
}

void every_items_spell_slots(const Catalog &catalog)
{
    auto sheet = sheet_of(holders[0], catalog.game);
    sheet.original->magic_user_slots = {5, 5, 4, 3, 2, 0, 0, 0, 0};
    for (const auto &item : catalog.items)
    {
        const bool ring = item.effect_codes[2] == 0x81;
        const auto key = por::original_item_key(item);
        for (int worn = 1; worn <= (ring ? 2 : 1); ++worn)
        {
            const std::vector<std::string> keys(static_cast<std::size_t>(worn), key);
            const auto slots = catalog.rules->sheet_as_worn(sheet, keys).original->magic_user_slots;
            expect(slots ==
                       slots_with(sheet.original->magic_user_slots, ring ? worn : 0, catalog.game),
                   describe(catalog.game, item) + ", " + std::to_string(worn) +
                       " worn, gives other spell slots");
        }
    }
}

// classcal.pas, RecalcThiefSkills, in Curse and Gateway: Gloves of Thievery
// (8Bh) pick pockets at level 5 and open locks at level 7 at least, 5 better
// past them, where the last 5 stays with every later skill; Gauntlets of
// Dexterity (82h) make a thief below level 4 one of level 4 and give another
// 10 at every skill. Other games' items change no skill.
std::array<int, 8> skills_with(const por::ItemRecord &item, int level, int dexterity,
                               GoldBoxGame game)
{
    constexpr int thievery = 0x8B, gauntlets = 0x82;
    const auto skills_at = [&](int at)
    {
        return original::thief_skills(Race::human, at, dexterity, game);
    };
    auto skills = skills_at(level);
    const int special = item.effect_codes[2];
    if (!one_of(game, {curse, gateway}))
    {
        return skills;
    }
    if (special == thievery)
    {
        skills[0] = level < 5 ? skills_at(5)[0] : skills[0] + 5;
        skills[1] = level < 7 ? skills_at(7)[1] : skills[1] + 5;
        for (std::size_t skill = 2; skill < skills.size() && level >= 7; ++skill)
        {
            skills[skill] += 5;
        }
    }
    if (special == gauntlets)
    {
        if (level < 4)
        {
            return skills_at(4);
        }
        for (auto &skill : skills)
        {
            skill += 10;
        }
    }
    return skills;
}

void every_items_thief_skills(const Catalog &catalog)
{
    // Champions' and Death Knights' 82h lays an effect and no power; its
    // swords suit no thief's skills either way.
    for (const auto &item : catalog.items)
    {
        if (is_krynn(catalog.game) && item.effect_codes[2] == 0x82)
        {
            continue;
        }
        const std::array key{por::original_item_key(item)};
        for (const int level : {2, 5, 8})
        {
            std::array<int, 8> levels{};
            levels[static_cast<std::size_t>(ClassSlot::thief)] = level;
            auto sheet = sheet_with_levels(levels, catalog.game);
            sheet.original->thief_skills =
                original::thief_skills(Race::human, level, 10, catalog.game);
            const auto worn = catalog.rules->sheet_as_worn(sheet, key);
            expect(worn.original->thief_skills ==
                       skills_with(item, level, worn.scores[Ability::dexterity], catalog.game),
                   describe(catalog.game, item) + " on a thief of level " + std::to_string(level) +
                       " gives other skills");
        }
    }
}

// fxengine.pas, RollSavingThrow: a readied protection's saving-throw bonus is
// added to every saving throw. A trap's dart asks each throw with the same
// dice, with and without the item.
void every_items_saving_throws(const Catalog &catalog)
{
    const auto sheet = sheet_of(holders[0], catalog.game);
    std::set<std::pair<int, int>> tried;
    for (const auto &item : catalog.items)
    {
        const auto &type = catalog.types.at(item.type);
        const int special = item.effect_codes[2];
        // Effects and powers that change a throw have cases of their own.
        if (special >= 0x80 || item.save_bonus == 0 ||
            !tried.emplace(item.type, item.save_bonus).second)
        {
            continue;
        }
        const int expected = type.armor == 0x80 ? item.save_bonus : 0;
        for (int category = 0; category < 5; ++category)
        {
            rules::HazardAttack dart{0, 1, 1, 0, "piercing"};
            dart.automatic = true;
            dart.original_save = category;
            rules::VitalState bare_state{sheet.hit_points, false, {}, {}}, worn_state = bare_state;
            RandomState bare_dice{7}, worn_dice{7};
            const std::array gear{por::original_item_key(item)};
            const auto bare = catalog.rules->hazard_attack(bare_state, sheet, {}, dart, bare_dice);
            const auto worn =
                catalog.rules->hazard_attack(worn_state, sheet, gear, dart, worn_dice);
            expect(worn.save_total - bare.save_total == expected &&
                       worn.damage == (worn.saved ? 0 : 1),
                   describe(catalog.game, item) + " changes saving throw " +
                       std::to_string(category) + " by " +
                       std::to_string(worn.save_total - bare.save_total));
        }
    }
}

// charhlp.pas, ItemWeight: a stack weighs each of its items.
void every_stacks_weight(const Catalog &catalog)
{
    std::set<std::pair<int, int>> tried;
    for (const auto &item : catalog.items)
    {
        const auto &type = catalog.types.at(item.type);
        if (item.stack_size < 2 || type.place == armor_place || item.effect_codes[2] >= 0x80 ||
            !tried.emplace(item.weight, item.stack_size).second)
        {
            continue;
        }
        por::CharacterRecord record;
        record.game = catalog.game;
        record.current_abilities.strength = 10;
        record.base_movement = 12;
        original::CarriedItem carried{item, {}};
        carried.item.readied_raw = 1;
        const auto moved = original::combatant_from_record(record, std::array{carried}).movement;
        auto whole = item;
        whole.weight = static_cast<std::uint16_t>(item.weight * item.stack_size);
        const std::array worn{WornItem{&whole, &type}};
        const int expected = movement_with(worn, {10, 0, 10, 10, 10, 10, 10});
        expect(moved == expected, describe(catalog.game, item) + ", " +
                                      std::to_string(item.stack_size) + " of " +
                                      std::to_string(item.weight) + ", lets its bearer move " +
                                      std::to_string(moved) + ", not " + std::to_string(expected));
    }
}

// ---------------------------------------------------------------------------
// Fights, to see what an item does
// ---------------------------------------------------------------------------

constexpr std::string_view user = "User", mark = "Mark";

struct Fighter
{
    std::string name;
    rules::Side side{rules::Side::party};
    rules::Cell cell;
    original::Combatant numbers;
    std::string record;
    std::vector<rules::CarriedEquipment> inventory;
};

constexpr int human_race = 7;

// A creature of 500 Hit Points that fails every saving throw but on a
// natural 20, or, resolute, makes every one but on a natural 1.
original::Combatant victim(bool resolute = false)
{
    original::Combatant c;
    c.race = human_race; // whom every game's Charm Person may take
    c.hit_points = c.max_hit_points = 500;
    c.attacks[0] = {2, 1, 2, 0};
    c.level = 1;
    const int needed = resolute ? 1 : 21;
    c.saving_throws = {needed, needed, needed, needed, needed};
    return c;
}

Fighter foe(rules::Cell cell, original::Combatant numbers, std::string_view name = mark)
{
    return {std::string(name), rules::Side::opposition, cell, std::move(numbers), {}, {}};
}

// Every class but the paladin, whose own protection from evil would hide an
// item's.
constexpr std::array<int, 8> wearers_classes{1, 1, 1, 0, 1, 1, 1, 1};

// A level 1 human of those classes with these items readied, whose own numbers
// the rules work out. It has 500 Hit Points and fails its saving throws.
Fighter wearer(const Catalog &catalog, std::span<const por::ItemRecord *const> items,
               rules::Cell cell = {1, 3})
{
    const auto sheet = sheet_with_levels(wearers_classes, catalog.game);
    Fighter fighter{std::string(user), rules::Side::party, cell, {}, {}, {}};
    const auto keys = keys_of(items);
    for (std::size_t n = 0; n < items.size(); ++n)
    {
        // The inventory counts an item's charges as its quantity.
        const unsigned quantity = std::max<unsigned>(items[n]->effect_codes[0], 1);
        fighter.inventory.push_back(
            {n + 1, keys[n], quantity, static_cast<int>(n), "Item " + std::to_string(n + 1), {}});
    }
    const auto profile = catalog.rules->character_profile(sheet, keys);
    fighter.numbers = *original::Combatant::decode(profile.data);
    fighter.numbers.hit_points = fighter.numbers.max_hit_points = 500;
    fighter.numbers.saving_throws = victim().saving_throws;
    fighter.record = profile.record;
    return fighter;
}

// A fight on an open field of 8 by 8 squares, out of doors, where a Fireball
// reaches 2 squares.
std::unique_ptr<rules::CombatSession> fight(const Catalog &catalog,
                                            const std::vector<Fighter> &fighters,
                                            std::uint64_t seed, bool underwater = false)
{
    rules::Encounter encounter;
    encounter.morale = 100;
    encounter.outdoors = true;
    encounter.underwater = underwater;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    rules::EntityId id = 1;
    for (const auto &fighter : fighters)
    {
        rules::Participant participant;
        participant.id = id++;
        participant.name = fighter.name;
        participant.definition = fighter.side == rules::Side::party ? "member" : "monster";
        participant.side = fighter.side;
        participant.cell = fighter.cell;
        participant.character_profile = fighter.numbers.encode();
        participant.character_record = fighter.record;
        participant.inventory = fighter.inventory;
        encounter.participants.push_back(std::move(participant));
    }
    return catalog.rules->create(std::move(encounter), seed);
}

const rules::CombatantView &view_of(const rules::Snapshot &state, std::string_view name)
{
    const auto found = std::ranges::find(state.combatants, name, &rules::CombatantView::name);
    check(found != state.combatants.end(), std::string(name) + " is in the fight");
    return *found;
}

int lost_hit_points(const rules::CombatSession &session, std::string_view name)
{
    const auto state = session.snapshot();
    const auto &view = view_of(state, name);
    return view.max_hit_points - view.hit_points;
}

original::Combatant left_by_fight(const rules::CombatSession &session, std::string_view name)
{
    const auto state = session.snapshot();
    const auto numbers = original::Combatant::decode(view_of(state, name).persistent.resources);
    check(numbers.has_value(), std::string(name) + "'s numbers outlast the fight");
    return *numbers;
}

const original::Effect *effect_of(const original::Combatant &numbers, int code)
{
    const auto found = std::ranges::find(numbers.effects, code, &original::Effect::code);
    return found == numbers.effects.end() ? nullptr : &*found;
}

std::string actor_name(const rules::CombatSession &session)
{
    const auto state = session.snapshot();
    const auto found = std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
    return found != state.combatants.end() ? found->name : std::string{};
}

int logged(const rules::CombatSession &session, std::string_view source)
{
    const auto state = session.snapshot();
    return static_cast<int>(std::ranges::count_if(state.log_entries,
                                                  [source](const rules::LogEntry &entry)
                                                  {
                                                      return entry.message.source == source;
                                                  }));
}

// The legal command of this verb, at this creature or square when given.
std::optional<rules::Command> offered(const rules::CombatSession &session, std::string_view verb,
                                      std::string_view target = {},
                                      std::optional<rules::Cell> square = {})
{
    const auto state = session.snapshot();
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb &&
            (target.empty() || command.target == view_of(state, target).id) &&
            (!square || command.destination == *square))
        {
            return command;
        }
    }
    return std::nullopt;
}

void obey(rules::CombatSession &session, const std::optional<rules::Command> &command,
          std::string_view what)
{
    check(command.has_value() && session.submit(*command),
          actor_name(session) + " is offered " + std::string(what));
}

// The named creature's turn, the others ending theirs until it comes; false
// when none comes.
bool turn_of(rules::CombatSession &session, std::string_view name)
{
    for (int step = 0; step < 60 && session.snapshot().outcome == rules::Outcome::ongoing; ++step)
    {
        if (actor_name(session) == name)
        {
            return true;
        }
        obey(session, offered(session, "end"), "the end of its turn");
    }
    return false;
}

// Aims what was begun at the creature, or at its square where the spell asks
// for one, until it goes off.
void aim_at(rules::CombatSession &session, std::string_view target)
{
    const auto square = view_of(session.snapshot(), target).cell;
    for (int step = 0; step < 8; ++step)
    {
        auto command = offered(session, "aim", target);
        command = command ? command : offered(session, "aim", {}, square);
        command = command && step == 0 ? command : offered(session, "aim_done");
        if (!command)
        {
            return;
        }
        check(session.submit(*command), "The aim is taken");
    }
}

// The user uses its item at its first turn, on the target; false when the
// fight does not offer it.
bool use_item(rules::CombatSession &session, std::string_view target)
{
    check(turn_of(session, user), "The user gets a turn");
    const auto use = offered(session, "use");
    if (!use)
    {
        return false;
    }
    check(session.submit(*use), "The item is used");
    aim_at(session, target);
    return true;
}

// The least, the greatest and the average of some rolls.
struct Rolled
{
    int least{std::numeric_limits<int>::max()}, greatest{std::numeric_limits<int>::min()}, count{};
    double total{};

    void add(int value)
    {
        least = std::min(least, value);
        greatest = std::max(greatest, value);
        total += value;
        ++count;
    }

    // Whether they are rolls of the dice, times `unit`: none out of range, and
    // their average within 4 standard errors.
    [[nodiscard]] bool are(const Dice &dice, int unit = 1) const
    {
        if (count == 0)
        {
            return false;
        }
        const double average = dice.count * (dice.sides + 1) / 2.0 + dice.modifier;
        const double error =
            std::sqrt(dice.count * (dice.sides * dice.sides - 1) / 12.0 / count) + 1e-9;
        return least >= (dice.count + dice.modifier) * unit &&
               greatest <= (dice.count * dice.sides + dice.modifier) * unit &&
               std::abs(total / count / unit - average) <= 4 * error;
    }

    [[nodiscard]] std::string text() const
    {
        return count == 0
                   ? "nothing"
                   : std::to_string(least) + " to " + std::to_string(greatest) + ", " +
                         std::to_string(total / count) + " on average of " + std::to_string(count);
    }
};

// ---------------------------------------------------------------------------
// Items used: their spells and powers
// ---------------------------------------------------------------------------

// What a power does when an item casts it.
enum class Use
{
    harms,         // the dice in damage, by `save`
    heals,         // the dice in Hit Points
    lays,          // an effect for the dice's rounds, by `save`
    strengthens,   // Strength 21 for the dice's tens of rounds
    makes_younger, // the dice in years, no younger than 18
    javelin,       // a bolt: the dice at its mark and 20 beyond
    missile,       // a Fireball of 3, 5 or 7 dice
    cone_blast,    // 6d6 to creature type 18, nothing to another
    frees_stone,   // Stone to Flesh, which finds no statue here
    strike,        // the dice in damage to the creature its user fights
    stone_gaze,    // turns to stone one that fails its saving throw
    camp_only,     // nothing in a fight
    nothing,       // past the original's own table
};

enum class Save
{
    none,
    halves,
    negates
};

struct Power
{
    Use use{};
    Dice dice;
    Save save{};
    int effect{};   // the effect laid, by the rules' numbers
    int unit{1};    // rounds a point of the dice
    bool on_mark{}; // aimed at the enemy, not at its user
};

// The effects the powers lay, by the rules' numbers (original_combat.h).
constexpr int bless = 1, charm = 11, invisible = 25, haste = 39, paralysis = 52, dust = 71,
              paralysis_proof = 109, breath_proof = 273;

// The number of the spell an item's effect byte names (viewchar.pas, UseItem;
// charview.c, use_item): Pool's powers above 56 are 23 less, and the C games
// keep the powers of 57 to 99 from 127 on, here by the older number.
int power_number(const por::ItemRecord &item, GoldBoxGame game)
{
    const int stored = item.effect_codes[1];
    if (game == pool)
    {
        return stored > 56 ? stored - 23 : stored;
    }
    return game == dark_queen ? stored : stored & 0x7F;
}

// What the power does (magic.pas and spellfx.c, by the number of its handler;
// charhlp.pas, GetCasterLevel: level 6 for a spell, 12 for a power of the
// items' own list; CalcSpellDuration and the spell table for how long). None
// for a number this list does not know.
std::optional<Power> power_of(int number, GoldBoxGame game)
{
    const bool early = one_of(game, {pool, curse, gateway});
    const bool late = one_of(game, {pools, treasures, dark_queen, kit});
    const bool has_dust = early || game == champions;
    switch (number)
    {
    case 1: // Bless
        return Power{Use::lays, {0, 0, 6}, Save::none, bless};
    case 3: // Cure Light Wounds
        return Power{Use::heals, {1, 8, 0}};
    case 10: // Charm Person
        return Power{Use::lays, {0, 0, early ? 0 : 420}, Save::negates, charm, 1, true};
    case 15: // Magic Missile
        return Power{Use::harms, {3, 4, 3}, Save::none, 0, 1, true};
    case 22: // Find Traps
        return Power{Use::camp_only};
    case 47: // Fireball
    case 51: // Lightning Bolt
        return Power{Use::harms, {6, 6, 0}, Save::halves, 0, 1, true};
    case 57: // speed
        return Power{Use::lays, {5, 4, 0}, Save::none, haste};
    case 59: // giant strength
        return Power{Use::strengthens, {1, 4, 4}, Save::none, 0, 10};
    case 60:
        return Power{Use::javelin, late ? Dice{0, 0, 20} : Dice{1, 6, 20}, Save::halves, 0, 1,
                     true};
    case 61:
        return Power{Use::lays, {5, 4, 0}, Save::negates, paralysis, 1, true};
    case 62:
    case 99:
        return Power{Use::heals, {2, 4, 2}};
    case 63: // Dust of Disappearance, or from Secret on the elixir of youth
        return has_dust ? Power{Use::lays, {2, 10, 0}, Save::none, dust, 10}
                        : Power{Use::makes_younger, {1, 4, 1}};
    case 64:
        return Power{Use::missile, {}, Save::halves, 0, 1, true};
    case 65:
        return Power{Use::harms, {2, 4, 2}, Save::none, 0, 1, true};
    case 67: // Pool's manual, read for a month in camp
        return game == pool ? std::optional{Power{Use::camp_only}} : std::nullopt;
    case 76: // Pool's table ends at 67
        return game == pool ? std::optional{Power{Use::nothing}} : std::nullopt;
    case 87: // Ice Storm
        return Power{Use::harms, {3, 10, 0}, Save::none, 0, 1, true};
    case 92: // Cone of Cold
        return Power{Use::harms, {6, 4, 6}, Save::halves, 0, 1, true};
    case 95: // protection from dragon breath: a round a level
        return Power{
            Use::lays, {0, 0, one_of(game, {curse, gateway}) ? 0 : 12}, Save::none, breath_proof};
    case 96:
        return game == death_knights ? Power{Use::makes_younger, {1, 4, 1}}
                                     : Power{Use::lays, {0, 0, 0}, Save::none, paralysis_proof};
    case 97:
        return Power{Use::lays, {0, 0, game == death_knights ? 6 : 0}, Save::none, invisible};
    case 98:
        return Power{Use::cone_blast, {6, 6, 0}, Save::none, 0, 1, true};
    case 113:
        return Power{Use::frees_stone};
    case 138:
        return Power{Use::strike, {1, 6, 9}, Save::none, 0, 1, true};
    case 139:
        return Power{Use::stone_gaze, {}, Save::negates, 0, 1, true};
    default:
        return std::nullopt;
    }
}

// Where the mark and one beyond it stand: in reach of every power, within a
// Fireball of 2 squares of each other but not of the user.
constexpr rules::Cell mark_cell{4, 3}, beyond_cell{6, 3}, beside_cell{2, 3};
constexpr std::string_view beyond = "Beyond";

struct Used
{
    std::unique_ptr<rules::CombatSession> session;
    bool offered{};
};

Used use_in_fight(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                  std::uint64_t seed, const original::Combatant &target)
{
    const std::array items{&item};
    auto member = wearer(catalog, items);
    member.numbers.hit_points = 100;
    // It acts first, with nothing yet counted down.
    member.numbers.initiative_bonus = 20;
    const auto cell = power.use == Use::strike ? beside_cell : mark_cell;
    Used used{fight(catalog, {member, foe(cell, target), foe(beyond_cell, target, beyond)}, seed),
              false};
    used.offered = use_item(*used.session, power.on_mark ? mark : user);
    return used;
}

constexpr std::uint64_t power_seeds = 100;

// The harm to the mark over many throws, where it does not save, and whether
// one that saves takes its share of it.
void check_harm(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                const std::string &name)
{
    Rolled harm;
    int fair = 0;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto failed = use_in_fight(catalog, item, power, seed, victim());
        const auto saved = use_in_fight(catalog, item, power, seed, victim(true));
        const int whole = lost_hit_points(*failed.session, mark);
        const int part = lost_hit_points(*saved.session, mark);
        const bool halved = power.save == Save::halves;
        const bool lucky = halved && whole == part; // a natural 20
        if (!lucky)
        {
            harm.add(whole);
        }
        fair += part == (halved ? whole / 2 : whole) ? 1 : 0;
        if (power.use == Use::javelin && !lucky)
        {
            const int past = lost_hit_points(*failed.session, beyond);
            expect(past == 20 || past == 10, name + " runs on for " + std::to_string(past));
        }
    }
    if (power.use == Use::missile)
    {
        expect(harm.least >= 3 && harm.least <= 14 && harm.greatest > 24 && harm.greatest <= 42 &&
                   std::abs(harm.total / harm.count - 17.5) < 3.5,
               name + " strikes for 3, 5 or 7 dice: " + harm.text());
    }
    else
    {
        expect(harm.are(power.dice),
               name + " harms for " + harm.text() + ", not " + text_of(power.dice));
    }
    expect(fair >= static_cast<int>(power_seeds) * 80 / 100,
           name + ": a saving throw takes its share of the harm");
}

// The rounds an effect lasts, counted as it is laid, and who may resist it.
void check_effect_laid(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                       const std::string &name)
{
    const auto bearer = power.on_mark ? mark : user;
    Rolled rounds;
    int resisted = 0;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto failed = use_in_fight(catalog, item, power, seed, victim());
        const auto numbers = left_by_fight(*failed.session, bearer);
        if (const auto *laid = effect_of(numbers, power.effect))
        {
            const int passed = static_cast<int>(failed.session->snapshot().round) - 1;
            rounds.add(laid->minutes + (laid->minutes > 0 ? passed : 0));
        }
        if (power.on_mark)
        {
            const auto saved = use_in_fight(catalog, item, power, seed, victim(true));
            const auto free = left_by_fight(*saved.session, bearer);
            resisted += effect_of(free, power.effect) ? 0 : 1;
        }
    }
    const int most = static_cast<int>(power_seeds);
    expect(rounds.count >= (power.save == Save::negates ? most * 80 / 100 : most),
           name + " lays its effect " + std::to_string(rounds.count) + " times of " +
               std::to_string(most));
    expect(rounds.are(power.dice, power.unit),
           name + " lasts " + rounds.text() + " rounds, not " + text_of(power.dice));
    expect(!power.on_mark || resisted >= most * 80 / 100, name + " may be resisted");
}

void check_healing(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                   const std::string &name)
{
    Rolled healed;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto used = use_in_fight(catalog, item, power, seed, victim());
        healed.add(400 - lost_hit_points(*used.session, user));
    }
    expect(healed.are(power.dice),
           name + " heals " + healed.text() + ", not " + text_of(power.dice));
}

void check_strength(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                    const std::string &name)
{
    constexpr int giants = 21, strengthened = 38, frost_giants = 113;
    Rolled tens;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto used = use_in_fight(catalog, item, power, seed, victim());
        const auto strong = left_by_fight(*used.session, user);
        const int damage = strength_damage(strength_rank(giants, 0));
        expect(strong.strength == giants && strong.attacks[0].modifier == damage,
               name + " gives a Strength of " + std::to_string(strong.strength));
        const auto *laid = effect_of(strong, strengthened);
        laid = laid ? laid : effect_of(strong, frost_giants);
        if (laid)
        {
            tens.add(laid->minutes);
        }
    }
    expect(tens.are(power.dice, power.unit), name + " lasts " + tens.text() + " rounds");
}

void check_youth(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                 const std::string &name)
{
    const auto key = por::original_item_key(item);
    const auto age_after = [&](int age, std::uint64_t seed)
    {
        auto sheet = sheet_of(holders[0], catalog.game);
        sheet.original->age = age;
        rules::VitalState state{10, false, {}, {}};
        RandomState random{seed};
        catalog.rules->drink_potion(sheet, state, key, random);
        const auto carried = original::carried_state(state.resources, catalog.game);
        const auto found =
            std::ranges::find(carried.conditions, original::age_in_years, &original::Effect::code);
        return found == carried.conditions.end() ? age : found->strength;
    };
    Rolled years;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        years.add(40 - age_after(40, seed));
    }
    expect(years.are(power.dice), name + " takes " + years.text() + " years off");
    expect(age_after(19, 1) == 18, name + " leaves no one younger than 18");
}

void check_cone_blast(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                      const std::string &name)
{
    constexpr int harmed_type = 18;
    auto harmed = victim(true);
    harmed.creature_type = harmed_type;
    Rolled harm;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        harm.add(lost_hit_points(*use_in_fight(catalog, item, power, seed, harmed).session, mark));
        expect(lost_hit_points(*use_in_fight(catalog, item, power, seed, victim()).session, mark) ==
                   0,
               name + " harms only creature type 18");
    }
    expect(harm.are(power.dice), name + " harms type 18 for " + harm.text());
}

void check_stone_gaze(const Catalog &catalog, const por::ItemRecord &item, const Power &power,
                      const std::string &name)
{
    int stone = 0, saved = 0, reflected = 0;
    constexpr int mirror = 72;
    auto bearer = victim();
    bearer.effects.push_back({original::canonical_effect(mirror, catalog.game), 0, 255, false});
    constexpr std::string_view turned = "{name} is stoned.";
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto petrified = [&](const original::Combatant &target)
        {
            return logged(*use_in_fight(catalog, item, power, seed, target).session, turned);
        };
        stone += petrified(victim());
        saved += petrified(victim(true)) == 0 ? 1 : 0;
        const auto turned_back = use_in_fight(catalog, item, power, seed, bearer);
        reflected += view_of(turned_back.session->snapshot(), user).hit_points == 0 ? 1 : 0;
    }
    const int most = static_cast<int>(power_seeds) * 80 / 100;
    expect(stone >= most, name + " turns to stone " + std::to_string(stone) + " times");
    expect(saved >= most, name + " may be saved against");
    expect(reflected >= most,
           name + " is turned back by a mirror's bearer " + std::to_string(reflected) + " times");
}

void check_power(const Catalog &catalog, const por::ItemRecord &item, const Power &power)
{
    const auto name = describe(catalog.game, item);
    const auto first = use_in_fight(catalog, item, power, 1, victim());
    const bool idle = power.use == Use::camp_only || power.use == Use::nothing;
    expect(first.offered == !idle, name + (idle ? " is offered in a fight" : " is not offered"));
    if (idle || !first.offered)
    {
        return;
    }
    switch (power.use)
    {
    case Use::harms:
    case Use::javelin:
    case Use::missile:
    case Use::strike:
        check_harm(catalog, item, power, name);
        break;
    case Use::lays:
        check_effect_laid(catalog, item, power, name);
        break;
    case Use::heals:
        check_healing(catalog, item, power, name);
        break;
    case Use::strengthens:
        check_strength(catalog, item, power, name);
        break;
    case Use::makes_younger:
        check_youth(catalog, item, power, name);
        break;
    case Use::cone_blast:
        check_cone_blast(catalog, item, power, name);
        break;
    case Use::stone_gaze:
        check_stone_gaze(catalog, item, power, name);
        break;
    case Use::frees_stone:
    case Use::camp_only:
    case Use::nothing:
        break;
    }
}

// viewchar.pas, UseItem: a stack loses one of its items, a charged item a
// charge, gone with its last; one of no charges never runs out.
void check_charges(const Catalog &catalog, const por::ItemRecord &item, const Power &power)
{
    const auto used = use_in_fight(catalog, item, power, 1, victim());
    if (!used.offered)
    {
        return;
    }
    const auto state = used.session->snapshot();
    const int charges = item.effect_codes[0];
    const auto &left = view_of(state, user).items.item_uses_left;
    std::string seen = "no count";
    if (!left.empty())
    {
        seen = std::to_string(left.front().second);
    }
    const bool right =
        charges == 0 ? left.empty()
                     : left.size() == 1 && static_cast<int>(left.front().second) == charges - 1;
    expect(right, describe(catalog.game, item) + " of " + std::to_string(charges) +
                      " charges has " + seen + " left");
}

// Outside a fight an item works whose spell has a camp target (gdconsts.pas and
// spelltab.c; magic.pas, CastSpell), on its user.
enum class CampUse
{
    works,
    refused // "is a combat-only item"
};

CampUse camp_use(int number)
{
    switch (number)
    {
    case 1:
    case 3:
    case 22:
    case 57:
    case 59:
    case 62:
    case 63:
    case 67:
    case 95:
    case 96:
    case 97:
    case 99:
    case 113:
        return CampUse::works;
    default:
        return CampUse::refused;
    }
}

// Uses an item in camp: the spell or power it offers, on the user and the
// mark or on the mark alone, or drunk by its user.
void use_in_camp(const Catalog &catalog, const std::string &key, const rules::CharacterSheet &sheet,
                 rules::VitalState &user_state, rules::VitalState &mark_state, RandomState &random)
{
    const auto offered = catalog.rules->scroll_actions(sheet, user_state, key);
    if (offered.empty())
    {
        catalog.rules->drink_potion(sheet, user_state, key, random);
        return;
    }
    const auto &action = offered.front();
    if (action.whole_party)
    {
        std::vector<rules::CampTarget> party{{sheet, user_state}, {sheet, mark_state}};
        (void)catalog.rules->use_original_party_scroll(sheet, user_state, party, key, action.id,
                                                       random);
        return;
    }
    (void)catalog.rules->use_original_scroll(sheet, user_state, sheet, mark_state, key, action.id,
                                             random);
}

// Bless and the dust go on the whole party, Cure Light Wounds and Stone to
// Flesh on the member chosen, and every other power on its user.
void check_camp_use(const Catalog &catalog, const por::ItemRecord &item, int number,
                    const Power &power)
{
    const auto key = por::original_item_key(item);
    const auto name = describe(catalog.game, item);
    const bool works = camp_use(number) == CampUse::works;
    expect(catalog.rules->usable_outside_combat(key) == works,
           name + (works ? " is refused in camp" : " works in camp: check it"));
    if (!works)
    {
        return;
    }
    constexpr int find_traps_effect = 19, studying = 4;
    const bool for_party = number == 1 || power.effect == dust;
    const bool on_mark = number == 3 || number == 113;
    const int effect = number == 22 ? find_traps_effect : number == 67 ? studying : power.effect;
    const auto lies_on = [&](const rules::VitalState &state)
    {
        const auto carried = original::carried_state(state.resources, catalog.game);
        return std::ranges::find(carried.conditions, effect, &original::Effect::code) !=
               carried.conditions.end();
    };
    Rolled healed;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        // Hurt by more than any of them heals.
        constexpr int wounds = 20;
        auto hale = sheet_of(holders[0], catalog.game);
        hale.hit_points = 50;
        rules::VitalState user_state{hale.hit_points - wounds, false, {}, {}};
        rules::VitalState mark_state = user_state;
        if (number == 113)
        {
            mark_state = {0, false, {}, std::string(original::stoned_description)};
        }
        RandomState random{seed};
        use_in_camp(catalog, key, hale, user_state, mark_state, random);
        healed.add((on_mark ? mark_state : user_state).hit_points - (hale.hit_points - wounds));
        expect(effect == 0 || lies_on(user_state), name + " lays its effect in camp");
        expect(effect == 0 || lies_on(mark_state) == for_party,
               name + (for_party ? " misses the party in camp" : " reaches others in camp"));
        expect(number != 113 || (mark_state.hit_points == 1 && mark_state.description.empty()),
               name + " frees a statue in camp");
    }
    expect(power.use != Use::heals || healed.are(power.dice),
           name + " heals " + healed.text() + " in camp");
}

bool is_scroll(const por::ItemRecord &item, const Catalog &catalog)
{
    const int place = catalog.types.at(item.type).place;
    if (one_of(catalog.game, {pool, curse, gateway}))
    {
        return place >= 11 && place <= 13;
    }
    return item.type == 39 || item.type == 40 ||
           (item.type == 73 && one_of(catalog.game, {secret, dark_queen, kit}));
}

// Treasures' items whose special byte runs a routine of its own: its lucky
// papers (0Eh), jumping boots (0Fh), maps (10h) and one that lays an effect
// (11h).
bool has_own_routine(const por::ItemRecord &item, GoldBoxGame game)
{
    const int special = item.effect_codes[2];
    return game == treasures && special >= 0x0E && special <= 0x11;
}

bool logged_nothing_cast(const rules::CombatSession &session)
{
    const auto state = session.snapshot();
    return std::ranges::none_of(state.log_entries,
                                [](const rules::LogEntry &entry)
                                {
                                    return entry.message.source == "{name} casts {spell}.";
                                });
}

void every_used_power(const Catalog &catalog)
{
    std::set<std::pair<int, int>> powers;
    for (const auto &item : catalog.items)
    {
        if (is_scroll(item, catalog) || item.effect_codes[1] == 0 || item.effect_codes[2] >= 0x80)
        {
            continue;
        }
        if (has_own_routine(item, catalog.game))
        {
            // Papers and maps are only read, on the town screen (treasure_tests);
            // the boots jump in a fight, and the potion empowers anywhere.
            // None casts the spell its effect byte happens to number.
            constexpr int jumps = 0x0F, lays_effect = 0x11;
            const int special = item.effect_codes[2];
            const auto used = use_in_fight(catalog, item, {}, 1, victim());
            const auto name = describe(catalog.game, item);
            expect(used.offered == (special == jumps || special == lays_effect) &&
                       logged_nothing_cast(*used.session),
                   name + " is misused in a fight");
            expect(catalog.rules->usable_outside_combat(por::original_item_key(item)) ==
                       (special == lays_effect),
                   name + " is misused in camp");
            continue;
        }
        const int number = power_number(item, catalog.game);
        const auto power = power_of(number, catalog.game);
        expect(power.has_value(), describe(catalog.game, item) + " has a power with no case");
        if (!power)
        {
            continue;
        }
        check_charges(catalog, item, *power);
        if (powers.emplace(item.type, number).second)
        {
            check_power(catalog, item, *power);
            check_camp_use(catalog, item, number, *power);
        }
    }
}

// ---------------------------------------------------------------------------
// Items worn: the effects their special byte lays
// ---------------------------------------------------------------------------

// The same item without its effect: what it does by its plus alone.
por::ItemRecord without_effect(por::ItemRecord item)
{
    item.effect_codes = {};
    item.write_item_fields();
    return item;
}

// One attack of the attacker's at its first turn.
struct Blow
{
    bool hit{};
    int harm{};
    std::unique_ptr<rules::CombatSession> session;
};

Blow strike(const Catalog &catalog, const Fighter &attacker, const Fighter &defender,
            std::uint64_t seed)
{
    // A third creature keeps a fight going that the blow would end.
    auto bystander = foe({7, 7}, victim(), "Bystander");
    Blow blow;
    blow.session = fight(catalog, {attacker, defender, bystander}, seed);
    auto &session = *blow.session;
    check(turn_of(session, attacker.name), "The attacker gets a turn");
    auto attack = offered(session, "melee", defender.name);
    attack = attack ? attack : offered(session, "ranged", defender.name);
    if (!attack)
    {
        return blow;
    }
    check(session.submit(*attack), "The attacker strikes");
    blow.hit = logged(session, "{attacker} hits {name} for {damage}.") > 0;
    blow.harm = lost_hit_points(session, defender.name);
    return blow;
}

// The lowest Armor Class of the defender's that the attack hits with these
// dice; none when the die is a natural 1 or 20, which heed no Armor Class.
std::optional<int> lowest_hit(const Catalog &catalog, const Fighter &attacker, Fighter defender,
                              std::uint64_t seed)
{
    const auto hits = [&](int armor_class)
    {
        defender.numbers.armor_class = defender.numbers.rear_armor_class = armor_class;
        return strike(catalog, attacker, defender, seed).hit;
    };
    int missed = -60, hit = 60;
    if (hits(missed) || !hits(hit))
    {
        return std::nullopt;
    }
    while (hit - missed > 1)
    {
        const int middle = (hit + missed) / 2;
        (hits(middle) ? hit : missed) = middle;
    }
    return hit;
}

// By how much better the first attacker hits than the second, with the same
// dice, against its own defender.
int hits_better(const Catalog &catalog, const std::pair<Fighter, Fighter> &first,
                const std::pair<Fighter, Fighter> &second)
{
    for (std::uint64_t seed = 1; seed < 20; ++seed)
    {
        const auto a = lowest_hit(catalog, first.first, first.second, seed);
        const auto b = lowest_hit(catalog, second.first, second.second, seed);
        if (a && b)
        {
            return *b - *a;
        }
    }
    throw std::runtime_error("No die between 1 and 20 in 19 seeds");
}

// The wearer, with its item, striking the target beside it.
Fighter striker_with(const Catalog &catalog, const por::ItemRecord &item, bool always_hits)
{
    const std::array items{&item};
    auto fighter = wearer(catalog, items);
    if (always_hits)
    {
        fighter.numbers.thac0 = -40;
    }
    return fighter;
}

Rolled harm_to(const Catalog &catalog, const por::ItemRecord &item,
               const original::Combatant &target)
{
    const auto attacker = striker_with(catalog, item, true);
    Rolled harm;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto blow = strike(catalog, attacker, foe(beside_cell, target), seed);
        if (blow.hit)
        {
            harm.add(blow.harm);
        }
    }
    return harm;
}

int bonus_against(const Catalog &catalog, const por::ItemRecord &item,
                  const original::Combatant &target)
{
    return hits_better(
        catalog, {striker_with(catalog, item, false), foe(beside_cell, target)},
        {striker_with(catalog, without_effect(item), false), foe(beside_cell, target)});
}

// The item's own dice, plus included, against a creature of one square.
Dice blow_of(const Catalog &catalog, const por::ItemRecord &item)
{
    auto dice = catalog.types.at(item.type).against_small;
    dice.modifier += item.magic_bonus;
    return dice;
}

original::Combatant of_type(int creature_type)
{
    auto creature = victim();
    creature.race = 0;
    creature.creature_type = creature_type;
    return creature;
}

// A monster with these type and target flags in its record.
original::Combatant flagged(GoldBoxGame game, int type_flags, int target_flags)
{
    por::CharacterRecord record;
    record.game = game;
    record.creature_type_flags = static_cast<std::uint8_t>(type_flags);
    record.target_flags = static_cast<std::uint8_t>(target_flags);
    auto creature = of_type(0);
    creature.traits = original::combatant_from_record(record).traits;
    return creature;
}

// What a weapon's effect makes of its blow at a foe of its own kind.
struct Bane
{
    original::Combatant foe;
    int to_hit{};
    Dice blow;
};

void check_bane(const Catalog &catalog, const por::ItemRecord &item, const Bane &bane,
                const std::string &kind)
{
    const auto name = describe(catalog.game, item);
    const auto harm = harm_to(catalog, item, bane.foe);
    expect(harm.are(bane.blow),
           name + " strikes " + kind + " for " + harm.text() + ", not " + text_of(bane.blow));
    const int to_hit = bonus_against(catalog, item, bane.foe);
    expect(to_hit == bane.to_hit, name + " hits " + kind + " " + std::to_string(to_hit) +
                                      " better, not " + std::to_string(bane.to_hit));
}

void check_plain_foe(const Catalog &catalog, const por::ItemRecord &item)
{
    check_bane(catalog, item, {of_type(0), 0, blow_of(catalog, item)}, "another creature");
}

// EffFlameTongue.
void flame_tongue(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    for (const auto &[type, bonus] : {std::pair{10, 1}, {9, 2}, {12, 2}, {4, 3}})
    {
        auto blow = blow_of(catalog, item);
        blow.modifier += bonus;
        check_bane(catalog, item, {of_type(type), bonus, blow}, "type " + std::to_string(type));
    }
}

// Pool's EffUndeadSlayer: 2 better and harder at creature type 4.
void undead_slayer(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    auto blow = blow_of(catalog, item);
    blow.modifier += 2;
    check_bane(catalog, item, {of_type(4), 2, blow}, "type 4");
}

// How often the bearer strikes, in 20 fights, at an enemy that steps away from
// beside it (cbtacts.pas, AttacksOfOpportunity).
int free_attacks_of(const Catalog &catalog, const por::ItemRecord &item)
{
    const std::array items{&item};
    int struck = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto session =
            fight(catalog, {wearer(catalog, items), foe(beside_cell, victim())}, seed);
        check(turn_of(*session, mark), "The enemy gets a turn");
        constexpr rules::Cell away{beside_cell.x + 1, beside_cell.y};
        obey(*session, offered(*session, "move", {}, away), "a step away");
        struck += logged(*session, "{attacker} strikes {name} leaving.");
    }
    return struck;
}

// The bearers of Curse's effects 74 and 75 strike no one leaving them.
void check_no_free_attacks(const Catalog &catalog, const por::ItemRecord &item)
{
    expect(free_attacks_of(catalog, without_effect(item)) >= 10 &&
               free_attacks_of(catalog, item) == 0,
           describe(catalog.game, item) + " keeps its bearer from free attacks");
}

// Curse's EffDragonSlayer: three times a d12, and 4, at creature type 3.
void curse_dragon_slayer(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    const int to_hit = bonus_against(catalog, item, of_type(3));
    expect(to_hit == 2, describe(catalog.game, item) + " hits dragons 2 better");
    const auto attacker = striker_with(catalog, item, true);
    Rolled dice;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto blow = strike(catalog, attacker, foe(beside_cell, of_type(3)), seed);
        if (!blow.hit)
        {
            continue; // a natural 1
        }
        expect((blow.harm - 4) % 3 == 0, "The slayer's blow is three times one die");
        dice.add((blow.harm - 4) / 3);
    }
    expect(dice.are({1, 12, 0}),
           describe(catalog.game, item) + " slays dragons for " + dice.text());
    check_no_free_attacks(catalog, item);
}

// Curse's EffBaneWeapon: 3 better and harder at creature type 8.
void bane_of_type_8(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    auto blow = blow_of(catalog, item);
    blow.modifier += 3;
    check_bane(catalog, item, {of_type(8), 3, blow}, "type 8");
}

// EffHolyWater in Secret, EffGiantSlayingSword from Pools on (C: fx_damage_vs_
// immunity1): 6d6 in place of the sword's own, and 1 better.
void giant_slayer(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    check_bane(catalog, item, {flagged(catalog.game, 0, 0x01), 1, {6, 6, 0}}, "a giant");
}

// EffDragonlance; fx_hp_damage_vs_immunity80: its wielder's own Hit Points.
void dragonlance(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    auto dragon = flagged(catalog.game, 0, catalog.game == dark_queen ? 0x80 : 0x01);
    auto attacker = striker_with(catalog, item, true);
    attacker.numbers.hit_points = 77;
    const auto blow = strike(catalog, attacker, foe(beside_cell, dragon), 5);
    expect(blow.hit && blow.harm == 77, describe(catalog.game, item) + " strikes a dragon for " +
                                            std::to_string(blow.harm) +
                                            ", not its wielder's 77 Hit Points");
}

// EffTypeDamageBonus: 3 harder at type flag 20h.
void draconian_slayer(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    auto blow = blow_of(catalog, item);
    blow.modifier += 3;
    check_bane(catalog, item, {flagged(catalog.game, 0x20, 0), 0, blow}, "type flag 20h");
}

// EffDisruption and fx_disruption_attack: the undead are gone, and creatures
// of one type flag take double harm. Champions asks the flag (02h) of the
// undead too, Death Knights doubles the harm to one that has it, undead or
// not, and Dark Queen's flag is 20h.
void disruption(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    const auto game = catalog.game;
    const auto name = describe(game, item);
    const int flag = game == dark_queen ? 0x20 : 0x02;
    const auto unflagged = of_type(0);
    const auto marked = flagged(game, flag, 0);
    const auto outcome = [&](original::Combatant target, bool undead)
    {
        target.undead_level = undead ? 1 : 0;
        const auto attacker = striker_with(catalog, item, true);
        auto plain = striker_with(catalog, without_effect(item), true);
        const auto blow = strike(catalog, attacker, foe(beside_cell, target), 5);
        const auto ordinary = strike(catalog, plain, foe(beside_cell, target), 5);
        if (logged(*blow.session, "{name} is disrupted.") > 0)
        {
            return std::string("gone");
        }
        return std::string(blow.harm == 2 * ordinary.harm ? "double"
                           : blow.harm == ordinary.harm   ? "plain"
                                                          : "other");
    };
    const bool champion = game == champions;
    expect(outcome(marked, true) == (champion ? "gone" : "double"),
           name + " leaves flagged undead " + outcome(marked, true));
    expect(outcome(marked, false) == "double", name + " doubles the harm to its flagged foes");
    expect(outcome(unflagged, true) == (champion ? "plain" : "gone"),
           name + " leaves other undead " + outcome(unflagged, true));
    expect(outcome(unflagged, false) == "plain", name + " does the living its own harm");
}

// EffVorpal: a hit on a natural 17 or more beheads but one with immunity 20h.
void vorpal(const Catalog &catalog, const por::ItemRecord &item)
{
    const auto name = describe(catalog.game, item);
    const auto attacker = striker_with(catalog, item, true);
    int beheaded = 0, spared = 0;
    for (std::uint64_t seed = 1; seed <= 2 * power_seeds; ++seed)
    {
        const auto beheads = [&](const original::Combatant &target)
        {
            const auto blow = strike(catalog, attacker, foe(beside_cell, target), seed);
            return logged(*blow.session, "{name} is beheaded.") > 0 ? 1 : 0;
        };
        beheaded += beheads(of_type(0));
        spared += beheads(flagged(catalog.game, 0, 0x20)) == 0 ? 1 : 0;
    }
    // 4 faces of 20, 40 times of 200, give or take 4 standard errors.
    expect(std::abs(beheaded - 40) <= 23,
           name + " beheads " + std::to_string(beheaded) + " times of 200");
    expect(spared == 2 * static_cast<int>(power_seeds), name + " spares the immune");
}

// EffStunOnHit: one it hits that fails its saving throw does nothing for 3
// rounds (effect 6, held still).
void stunning(const Catalog &catalog, const por::ItemRecord &item)
{
    const int held = original::canonical_effect(6, catalog.game);
    const auto name = describe(catalog.game, item);
    const auto attacker = striker_with(catalog, item, true);
    int stunned = 0, resisted = 0;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto holds = [&](const original::Combatant &target)
        {
            const auto blow = strike(catalog, attacker, foe(beside_cell, target), seed);
            const auto numbers = left_by_fight(*blow.session, mark);
            const auto *hold = effect_of(numbers, held);
            const int passed = blow.session->snapshot().round - 1;
            expect(!hold || hold->minutes + passed == 3,
                   name + " stuns for " + std::to_string(hold ? hold->minutes + passed : 0) +
                       " rounds, not 3");
            return hold != nullptr;
        };
        stunned += holds(victim()) ? 1 : 0;
        resisted += holds(victim(true)) ? 0 : 1;
    }
    const int most = static_cast<int>(power_seeds) * 80 / 100;
    expect(stunned >= most && resisted >= most, name + " stuns " + std::to_string(stunned) +
                                                    " times, resisted " + std::to_string(resisted));
}

// Dark Queen's dragon slayer (fx_attack_vs_immunity80): 3d12 and 6 at a
// dragon, or 6 more than its own where the dragon has effect 84. That a dragon
// hits its bearer 3 better is set before the attack roll, which overwrites it.
void dark_queen_dragon_slayer(const Catalog &catalog, const por::ItemRecord &item)
{
    check_plain_foe(catalog, item);
    const auto dragon = flagged(catalog.game, 0, 0x80);
    check_bane(catalog, item, {dragon, 0, {3, 12, 6}}, "a dragon");
    auto warded = dragon;
    warded.effects.push_back({original::canonical_effect(84, catalog.game), 0, 255, false});
    auto blow = blow_of(catalog, item);
    blow.modifier += 6;
    check_bane(catalog, item, {warded, 0, blow}, "a dragon with effect 84");
    const auto bearer = striker_with(catalog, item, false);
    const auto plain = striker_with(catalog, without_effect(item), false);
    const int better =
        hits_better(catalog, {foe(beside_cell, dragon), bearer}, {foe(beside_cell, dragon), plain});
    expect(better == 0, describe(catalog.game, item) + ": a dragon hits its bearer " +
                            std::to_string(better) + " better");
}

// --- Protections ---

constexpr int fireball = 47, lightning_bolt = 51, cone_of_cold = 192, cause_disease = 40;

// How a wearer fares against a spell a monster of level 6 casts at it, with
// the same dice, with and without the item's effect.
struct Suffered
{
    int bare{}, warded{};
    original::Combatant bare_after, warded_after;
};

Suffered suffer(const Catalog &catalog, const por::ItemRecord &item, int spell, ClassSlot list,
                std::uint64_t seed)
{
    auto caster = victim();
    caster.level = 6;
    caster.class_levels[static_cast<std::size_t>(list)] = 6;
    caster.spells.assign(1, spell);
    const auto cast_at = [&](const por::ItemRecord &worn)
    {
        const std::array items{&worn};
        auto target = wearer(catalog, items);
        // Cause Disease is a touch; the others are cast from afar.
        const auto cell = spell == cause_disease ? beside_cell : mark_cell;
        auto session =
            fight(catalog, {target, foe(cell, caster), foe({7, 7}, victim(), beyond)}, seed);
        check(turn_of(*session, mark), "The caster gets a turn");
        obey(*session, offered(*session, "cast"), "its spell");
        for (int step = 0; step < 6 && !offered(*session, "aim"); ++step)
        {
            // Its casting time passes.
            check(turn_of(*session, mark), "The caster finishes its spell");
        }
        aim_at(*session, user);
        return session;
    };
    const auto bare = cast_at(without_effect(item)), warded = cast_at(item);
    return {lost_hit_points(*bare, user), lost_hit_points(*warded, user),
            left_by_fight(*bare, user), left_by_fight(*warded, user)};
}

// EffRingFireRes: 2 off each die of magical fire, to no less than 1 a die,
// and 4 better at its saving throw.
void fire_resistance(const Catalog &catalog, const por::ItemRecord &item)
{
    int whole = 0;
    const auto name = describe(catalog.game, item);
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto fire = suffer(catalog, item, fireball, ClassSlot::magic_user, seed);
        const auto spared = [](int rolled)
        {
            return std::max(rolled - 12, 6);
        };
        // The one without the ring may have saved for half, and lost a half
        // point; the one with it may have saved too.
        const std::array rolls{fire.bare, 2 * fire.bare, 2 * fire.bare + 1};
        const bool right = std::ranges::any_of(rolls,
                                               [&](int rolled)
                                               {
                                                   return fire.warded == spared(rolled) ||
                                                          fire.warded == spared(rolled) / 2;
                                               });
        whole += fire.warded == spared(fire.bare) ? 1 : 0;
        expect(right, name + " leaves " + std::to_string(fire.warded) + " of " +
                          std::to_string(fire.bare) + " from a fire of 6 dice");
    }
    expect(whole >= 10, name + " takes 12 off 6 dice of fire");
}

// EffImmuneElectricity.
void lightning_immunity(const Catalog &catalog, const por::ItemRecord &item)
{
    for (std::uint64_t seed = 1; seed <= 5; ++seed)
    {
        const auto bolt = suffer(catalog, item, lightning_bolt, ClassSlot::magic_user, seed);
        expect(bolt.bare > 0 && bolt.warded == 0,
               describe(catalog.game, item) + " lets " + std::to_string(bolt.warded) + " of " +
                   std::to_string(bolt.bare) + " lightning through");
    }
}

// EffResistCold: half the harm of cold (and 3 better at the saving throw).
void cold_resistance(const Catalog &catalog, const por::ItemRecord &item)
{
    int halved = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto cold = suffer(catalog, item, cone_of_cold, ClassSlot::magic_user, seed);
        halved += cold.warded == cold.bare / 2 ? 1 : 0;
        expect(cold.bare > 0 && cold.warded <= cold.bare / 2,
               describe(catalog.game, item) + " leaves " + std::to_string(cold.warded) + " of " +
                   std::to_string(cold.bare) + " of cold");
    }
    expect(halved >= 14, describe(catalog.game, item) + " halves cold");
}

// EffImmuneDisease.
void disease_immunity(const Catalog &catalog, const por::ItemRecord &item)
{
    constexpr int diseased = 34;
    int caught = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto touch = suffer(catalog, item, cause_disease, ClassSlot::cleric, seed);
        caught += effect_of(touch.bare_after, diseased) ? 1 : 0;
        expect(!effect_of(touch.warded_after, diseased),
               describe(catalog.game, item) + " lets disease take hold");
    }
    expect(caught >= 10, "Cause Disease takes hold of one without the item");
}

// By how much the item's effect changes each saving throw against a trap's
// dart.
int saves_better(const Catalog &catalog, const por::ItemRecord &item, int category)
{
    const auto sheet = sheet_of(holders[0], catalog.game);
    rules::HazardAttack dart{0, 1, 1, 0, "piercing"};
    dart.automatic = true;
    dart.original_save = category;
    const auto total = [&](const por::ItemRecord &worn)
    {
        rules::VitalState state{sheet.hit_points, false, {}, {}};
        RandomState dice{7};
        const std::array gear{por::original_item_key(worn)};
        return catalog.rules->hazard_attack(state, sheet, gear, dart, dice).save_total;
    };
    return total(item) - total(without_effect(item));
}

void check_saves(const Catalog &catalog, const por::ItemRecord &item, int bonus)
{
    for (int category = 0; category < 5; ++category)
    {
        const int better = saves_better(catalog, item, category);
        expect(better == bonus, describe(catalog.game, item) + " makes saving throw " +
                                    std::to_string(category) + " " + std::to_string(better) +
                                    " better, not " + std::to_string(bonus));
    }
}

// EffSaveBonus, EffMagicalStone.
void luck(const Catalog &catalog, const por::ItemRecord &item)
{
    check_saves(catalog, item, 1);
}

// EffBestowCurse: 4 worse at every attack and saving throw.
void curse_laid(const Catalog &catalog, const por::ItemRecord &item)
{
    check_saves(catalog, item, -4);
    const int to_hit = bonus_against(catalog, item, victim());
    expect(to_hit == -4,
           describe(catalog.game, item) + " makes attacks " + std::to_string(to_hit) + " better");
}

// How much better a monster hits the item's wearer than one without its effect.
int hit_better_through(const Catalog &catalog, const por::ItemRecord &item,
                       const original::Combatant &monster)
{
    return hits_better(
        catalog, {foe(beside_cell, monster), striker_with(catalog, item, false)},
        {foe(beside_cell, monster), striker_with(catalog, without_effect(item), false)});
}

// EffProtEvil: evil creatures' attacks (alignments 2, 5 and 8) are 2 worse.
void evil_warding(const Catalog &catalog, const por::ItemRecord &item)
{
    for (int alignment = 0; alignment <= 8; ++alignment)
    {
        auto monster = of_type(0);
        monster.alignment = alignment;
        const int better = hit_better_through(catalog, item, monster);
        expect(better == (alignment % 3 == 2 ? -2 : 0),
               describe(catalog.game, item) + ": alignment " + std::to_string(alignment) +
                   " hits " + std::to_string(better) + " better");
    }
}

// Squares the wearer moves in a round of a fight, under another effect too.
int squares_moved(const Catalog &catalog, const por::ItemRecord &item, int other_effect = 0,
                  bool underwater = false)
{
    const std::array items{&item};
    auto mover = wearer(catalog, items);
    if (other_effect != 0)
    {
        mover.numbers.effects.push_back({other_effect, 0, 255, false});
    }
    const auto session = fight(catalog, {mover, foe({7, 7}, victim())}, 5, underwater);
    check(turn_of(*session, user), "The wearer gets a turn");
    constexpr int feet_a_square = 5;
    return view_of(session->snapshot(), user).movement_feet / feet_a_square;
}

// EffBootsOfSpeed and RecalcMovement: twice the movement, and in Secret an
// Armor Class 2 better.
void boots_of_speed(const Catalog &catalog, const por::ItemRecord &item)
{
    const int shod = squares_moved(catalog, item);
    const int plain = squares_moved(catalog, without_effect(item));
    expect(shod == 2 * plain, describe(catalog.game, item) + " moves " + std::to_string(shod) +
                                  " squares where " + std::to_string(plain) + " is its own");
    const int better = hit_better_through(catalog, item, victim());
    expect(better == (catalog.game == secret ? -2 : 0),
           describe(catalog.game, item) + " is hit " + std::to_string(better) + " better");
    // A slowed 9 squares are 4, which the boots double.
    constexpr int slowed = 42, feet_a_square = 5;
    const std::array items{&item};
    auto mover = wearer(catalog, items);
    mover.numbers.movement = 9;
    mover.numbers.effects.push_back({slowed, 0, 255, false});
    const auto session = fight(catalog, {mover, foe({7, 7}, victim())}, 5);
    check(turn_of(*session, user), "The wearer gets a turn");
    expect(view_of(session->snapshot(), user).movement_feet == 8 * feet_a_square,
           describe(catalog.game, item) + " doubles the whole squares Slow leaves");
}

// EffDisplaced: the first attack at its wearer each fight goes astray.
void displacement(const Catalog &catalog, const por::ItemRecord &item)
{
    auto monster = victim();
    monster.thac0 = -40;
    monster.attacks[0].rate_per_two_rounds = 4;
    int unhurt = 0, once = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto blows = [&](const por::ItemRecord &worn)
        {
            const auto blow = strike(catalog, foe(beside_cell, monster),
                                     striker_with(catalog, worn, false), seed);
            return logged(*blow.session, "{attacker} hits {name} for {damage}.");
        };
        const int cloaked = blows(item), plain = blows(without_effect(item));
        once += plain == 2 && cloaked == 1 ? 1 : 0;
        unhurt += plain == cloaked ? 1 : 0;
    }
    expect(once >= 30, describe(catalog.game, item) + " turns the first of two attacks aside " +
                           std::to_string(once) + " times of 40, and none " +
                           std::to_string(unhurt));
}

// Whether the monster, at its next turn, may strike the wearer beside it.
bool may_strike(rules::CombatSession &session)
{
    check(turn_of(session, mark), "The monster gets a turn");
    const bool may = offered(session, "melee", user).has_value();
    obey(session, offered(session, "end"), "the end of its turn");
    return may;
}

// EffRenewInvisibility: its wearer is unseen again each round after it has
// shown itself by attacking.
void renewed_invisibility(const Catalog &catalog, const por::ItemRecord &item)
{
    const std::array items{&item};
    auto hider = wearer(catalog, items);
    hider.numbers.initiative_bonus = 20;
    const auto session = fight(catalog, {hider, foe(beside_cell, of_type(0))}, 31);
    const auto name = describe(catalog.game, item);
    expect(!may_strike(*session), name + " hides its wearer as the fight begins");
    for (int attack = 0; attack < 2; ++attack)
    {
        check(turn_of(*session, user), "The wearer gets a turn");
        obey(*session, offered(*session, "melee", mark), "an attack");
        expect(may_strike(*session), name + ": its wearer's attack shows it for the round");
        expect(!may_strike(*session), name + " hides its wearer again the next round");
    }
}

// EffBlinking: one that has had its turn is out of reach until the next round.
void blinking(const Catalog &catalog, const por::ItemRecord &item)
{
    auto monster = of_type(0);
    monster.thac0 = -40;
    const auto harmed = [&](bool wearer_first, const por::ItemRecord &worn)
    {
        const std::array items{&worn};
        auto blinker = wearer(catalog, items);
        blinker.numbers.initiative_bonus = wearer_first ? 20 : -20;
        const auto session = fight(catalog, {blinker, foe(beside_cell, monster)}, 5);
        check(turn_of(*session, mark), "The monster gets a turn");
        check((session->snapshot().round == 1), "It acts in the first round");
        if (const auto melee = offered(*session, "melee", user))
        {
            check(session->submit(*melee), "The monster strikes");
        }
        return lost_hit_points(*session, user) > 0;
    };
    const auto plain = without_effect(item);
    const auto name = describe(catalog.game, item);
    expect(harmed(true, plain) && harmed(false, plain), "The monster's blow lands without it");
    expect(!harmed(true, item), name + ": one that has acted cannot be struck");
    expect(harmed(false, item), name + ": one yet to act can be struck");
}

// EffBerserk: its bearer fights on its own, against the creature nearest it.
void berserk(const Catalog &catalog, const por::ItemRecord &item)
{
    const std::array items{&item};
    const auto bearer = wearer(catalog, items);
    Fighter companion{"Companion", rules::Side::party, {1, 4}, victim(), {}, {}};
    companion.numbers.armor_class = companion.numbers.rear_armor_class = 60;
    const auto session = fight(catalog, {bearer, companion, foe({7, 7}, victim())}, 5);
    // The computer plays the bearer; the others do nothing.
    for (int step = 0; step < 24 && session->snapshot().round < 4; ++step)
    {
        const bool plays = actor_name(*session) == user;
        const auto quick = plays ? offered(*session, "quick") : std::nullopt;
        obey(*session, quick ? quick : offered(*session, "end"), "a way to go on");
    }
    const auto name = describe(catalog.game, item);
    expect(logged(*session, "{name} goes berserk.") > 0, name + " drives its bearer berserk");
    expect(lost_hit_points(*session, "Companion") > 0,
           name + ": its bearer strikes the companion beside it");
}

// Secret's effect 72 and the later games': a gaze that turns to stone is
// turned back on the gazer (EffStoneGaze and its like).
void gaze_reflection(const Catalog &catalog, const por::ItemRecord &item)
{
    const std::array items{&item};
    const auto plain = without_effect(item);
    const std::array bare{&plain};
    expect(wearer(catalog, items).numbers.mirror && !wearer(catalog, bare).numbers.mirror,
           describe(catalog.game, item) + " turns gazes back");
}

// PoisonTarget: its bearer adds the effect's strength to its saving throw, so
// a poisoned blow that kills another leaves it standing. (The original's byte
// wrapped 255 to a 1 worse; docs/CAMPAIGN-GUIDE.md, Bugs.)
void poison_resistance(const Catalog &catalog, const por::ItemRecord &item)
{
    constexpr int poisonous = 64;
    auto monster = victim();
    monster.thac0 = -40;
    monster.effects.push_back({original::canonical_effect(poisonous, catalog.game), 0, 255, false});
    int killed = 0, spared = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto dies = [&](const por::ItemRecord &worn)
        {
            const auto blow = strike(catalog, foe(beside_cell, monster),
                                     striker_with(catalog, worn, false), seed);
            return logged(*blow.session, "{name} is poisoned.") > 0;
        };
        killed += dies(without_effect(item)) ? 1 : 0;
        spared += dies(item) ? 0 : 1;
    }
    expect(killed >= 32 && spared >= 32, describe(catalog.game, item) + " spares its bearer " +
                                             std::to_string(spared) + " times of 40, where " +
                                             std::to_string(killed) + " others die");
}

// An effect no handler of the game's reads: it changes no blow, saving throw
// or attack.
void nothing_at_all(const Catalog &catalog, const por::ItemRecord &item)
{
    check_saves(catalog, item, 0);
    expect(bonus_against(catalog, item, victim()) == 0 &&
               hit_better_through(catalog, item, victim()) == 0 &&
               squares_moved(catalog, item) == squares_moved(catalog, without_effect(item)),
           describe(catalog.game, item) + " does something");
}

// EffSpellFailure and CastSpell: half its bearer's spells are miscast, and
// stay memorized.
void spell_failure(const Catalog &catalog, const por::ItemRecord &item)
{
    constexpr int magic_missile = 15;
    const auto name = describe(catalog.game, item);
    const std::array items{&item};
    auto caster = wearer(catalog, items);
    caster.numbers.spells.assign(1, magic_missile);
    int failed = 0;
    for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
    {
        const auto session = fight(catalog, {caster, foe(mark_cell, victim())}, seed);
        check(turn_of(*session, user), "The caster gets a turn");
        obey(*session, offered(*session, "cast"), "its spell");
        const auto settled = [&]
        {
            return offered(*session, "aim") || logged(*session, "{name} miscasts {spell}.") > 0;
        };
        while (!settled())
        {
            obey(*session, offered(*session, "end"), "the end of its turn");
        }
        const bool spoiled = logged(*session, "{name} miscasts {spell}.") > 0;
        aim_at(*session, mark);
        failed += spoiled ? 1 : 0;
        const bool kept = !left_by_fight(*session, user).spells.empty();
        expect(spoiled == kept && spoiled == (lost_hit_points(*session, mark) == 0),
               name + ": a miscast spell is kept and does nothing, another is spent");
    }
    expect(std::abs(failed - 50) <= 20,
           name + " spoils " + std::to_string(failed) + " spells of 100");
    check_no_free_attacks(catalog, item);
}

// EffSetAttackDamage and fx_fixed_dice_attack: a hoopak's own dice, whatever
// its target's size and wherever it stands.
void hoopak(const Catalog &catalog, const por::ItemRecord &item)
{
    const auto name = describe(catalog.game, item);
    const auto attacker = striker_with(catalog, item, true);
    auto giant = victim();
    giant.large = true;
    const auto harm_of = [&](std::string_view verb, rules::Cell cell)
    {
        Rolled harm;
        for (std::uint64_t seed = 1; seed <= power_seeds; ++seed)
        {
            const auto session = fight(catalog, {attacker, foe(cell, giant)}, seed);
            check(turn_of(*session, user), "The attacker gets a turn");
            obey(*session, offered(*session, verb, mark), verb);
            const int hits = logged(*session, "{attacker} hits {name} for {damage}.");
            if (hits == 1)
            {
                harm.add(lost_hit_points(*session, mark));
            }
        }
        return harm;
    };
    const auto beside = harm_of("melee", beside_cell), afar = harm_of("ranged", mark_cell);
    expect(beside.are({1, 6, 2 + item.magic_bonus}), name + " strikes for " + beside.text());
    expect(afar.are({1, 4, 1 + item.magic_bonus}), name + " shoots for " + afar.text());

    // It hits by its bearer's own THAC0 and Strength's bonus beside the target
    // or Dexterity's from afar: neither its plus nor a kender's 2 counts, of
    // which the bearer's numbers here have the plus alone.
    constexpr int kender = 5, strength_bonus = 1, dexterity_bonus = 3;
    auto bearer = striker_with(catalog, item, false);
    bearer.numbers.strength = 18;
    bearer.numbers.exceptional_strength = 0;
    bearer.numbers.initiative_bonus = dexterity_bonus;
    for (const auto &[cell, bonus] :
         {std::pair{beside_cell, strength_bonus}, std::pair{mark_cell, dexterity_bonus}})
    {
        bearer.numbers.race = kender;
        auto plain = bearer;
        std::erase_if(plain.numbers.effects,
                      [own = original::canonical_effect(item.effect_codes[1], catalog.game)](
                          const original::Effect &effect)
                      {
                          return effect.code == own;
                      });
        check(plain.numbers.effects != bearer.numbers.effects, "The hoopak lays its effect");
        const auto target = foe(cell, victim());
        const int better = hits_better(catalog, {bearer, target}, {plain, target});
        expect(better == bonus - item.magic_bonus - 2,
               name + " hits " + std::to_string(better) + " better by its effect");
    }
}

// Dark Queen's effect 150 (fx_slowed; hero.c, calc_move; spellcst.c, the hold
// spells' saving throw): water and the hold spells do not hold its wearer
// back, but Slow still halves its movement.
void free_action(const Catalog &catalog, const por::ItemRecord &item)
{
    constexpr int slowed = 42;
    const auto plain = without_effect(item);
    const auto name = describe(catalog.game, item);
    const int stride = squares_moved(catalog, plain);
    expect(squares_moved(catalog, item, slowed) == stride / 2 &&
               squares_moved(catalog, plain, slowed) == stride / 2,
           name + " spares its wearer's movement from Slow");
    expect(squares_moved(catalog, item, 0, true) == stride &&
               squares_moved(catalog, plain, 0, true) == stride / 3,
           name + " moves its wearer freely under water");
    constexpr int hold_person = 49, paralysis_of_hold = 52;
    int held = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto hold = suffer(catalog, item, hold_person, ClassSlot::magic_user, seed);
        const int code = original::canonical_effect(paralysis_of_hold, catalog.game);
        held += effect_of(hold.bare_after, code) ? 1 : 0;
        expect(!effect_of(hold.warded_after, code), name + " lets its wearer be held");
    }
    expect(held >= 10, "Hold Person holds one without the item");
}

// Readying Dark Queen's item of effect 140 turns its bearer to stone
// (charview.c, item_effect; spellfx.c, power_stone_self). One already readied
// as a fight begins does nothing more.
void turns_bearer_to_stone(const Catalog &catalog, const por::ItemRecord &item)
{
    const std::array items{&item};
    const auto session = fight(catalog, {wearer(catalog, items), foe({7, 7}, victim())}, 5);
    expect(lost_hit_points(*session, user) == 0 &&
               catalog.rules->stones_wielder(por::original_item_key(item)),
           describe(catalog.game, item) + " does not turn whoever readies it to stone");
}

using WornCheck = void (*)(const Catalog &, const por::ItemRecord &);

// The check of a laid effect, by the game's number for it (its effhndlr.pas or
// effects.c, InitEffectHandlers); null for one this list does not know.
WornCheck worn_check(int effect, GoldBoxGame game)
{
    const bool late = one_of(game, {pools, treasures, dark_queen, kit});
    const bool ega_krynn = one_of(game, {champions, death_knights});
    if (effect == 89)
    {
        return displacement;
    }
    if (effect == 61 && !ega_krynn)
    {
        return fire_resistance;
    }
    if (effect == 56 && !ega_krynn)
    {
        return renewed_invisibility;
    }
    if (game == pool)
    {
        return effect == 3 ? undead_slayer : nullptr;
    }
    if (game == curse)
    {
        switch (effect)
        {
        case 6:
            return flame_tongue;
        case 75:
            return curse_dragon_slayer;
        case 76:
            return bane_of_type_8;
        case 77:
            return berserk;
        case 74:
            return spell_failure;
        default:
            return nullptr;
        }
    }
    if (ega_krynn)
    {
        switch (effect)
        {
        case 7:
            return hoopak;
        case 2:
            return game == death_knights ? stunning : nullptr;
        case 9:
            return game == death_knights ? boots_of_speed : nullptr;
        case 77:
            return berserk;
        case 114:
            return dragonlance;
        case 115:
            return draconian_slayer;
        case 116:
            return poison_resistance;
        case 117:
            return disruption;
        default:
            return nullptr;
        }
    }
    if (game != secret && !late)
    {
        return nullptr;
    }
    switch (effect)
    {
    case 6:
        return late ? lightning_immunity : nullptr;
    case 10:
        return late ? cold_resistance : nullptr;
    case 36:
        return late ? curse_laid : nullptr;
    case 37:
        return late ? blinking : nullptr;
    case 45:
        return late ? evil_warding : nullptr;
    case 72:
        return gaze_reflection;
    case 74:
        return boots_of_speed;
    case 75:
        return giant_slayer;
    case 76: // Secret's handler is empty; the owner has it work (PROJECT-REFERENCE)
        return disease_immunity;
    case 78: // Dark Queen calls it for no saving throw (fxcore.c, fx_trigger_group)
        return game == dark_queen ? nothing_at_all : luck;
    case 131:
        return game == dark_queen ? hoopak : nullptr;
    case 140:
        return game == dark_queen ? turns_bearer_to_stone : nullptr;
    case 150:
        return game == dark_queen ? free_action : nullptr;
    case 160: // Treasures' handler for it is empty (EffWearingMagicalBoots)
        return game == treasures ? nothing_at_all : nullptr;
    case 115:
        return late ? vorpal : nullptr;
    case 147:
        return game == dark_queen ? disruption : nullptr;
    case 200:
        return game == dark_queen ? dragonlance : nullptr;
    case 214:
        return game == dark_queen ? dark_queen_dragon_slayer : nullptr;
    default:
        return nullptr;
    }
}

// Whether readying the item lays its effect (viewchar.pas, ToggleItemEffect).
bool lays_effect(const por::ItemRecord &item, GoldBoxGame game)
{
    const int special = item.effect_codes[2], effect = item.effect_codes[1];
    if (effect == 0)
    {
        return false;
    }
    if (game == pool)
    {
        static constexpr std::array granting{128, 129, 130, 133, 134, 136, 138, 139};
        return std::ranges::find(granting, special) != granting.end();
    }
    if (game == treasures && (special == 0x0F || special == 0x8F))
    {
        return effect != 23;
    }
    return special == 0x80 || (special == 0x82 && one_of(game, {champions, death_knights}));
}

// The special bytes from 80h whose power this program checks, by game
// (viewchar.pas and charview.c, the readying of an item; Pool's effhndlr.pas):
// 80h and the like lay effects, the others change scores, spells and skills.
bool worn_power_is_known(int special, GoldBoxGame game)
{
    if (one_of(game, {curse, gateway}))
    {
        static constexpr std::array known{0x80, 0x81, 0x82, 0x85, 0x86,
                                          0x88, 0x8A, 0x8B, 0x8C, 0x8D};
        return std::ranges::find(known, special) != known.end();
    }
    switch (special)
    {
    case 0x80:
    case 0x85:
        return true;
    case 0x81:
        return game != death_knights;
    case 0x82:
        return one_of(game, {pool, champions, death_knights});
    case 0x83:
        return !one_of(game, {pools, treasures});
    case 0x84:
    case 0x87:
    case 0x88:
        return game == pool;
    default:
        return false;
    }
}

// Pool's aligned weapons (handler 132, EffAlignedWeapon) leave the hand of one
// whose alignment is not their effect byte's low half, and burn it for the high
// half; and its boulder (135, EffBoulder) the hand of one with a Strength below
// 19.
void pools_particular_weapons(const Catalog &catalog)
{
    constexpr int aligned = 132, boulder = 135, alignments = 9;
    for (const auto &item : catalog.items)
    {
        const int special = item.effect_codes[2];
        if (catalog.game != pool || (special != aligned && special != boulder))
        {
            continue;
        }
        const auto key = por::original_item_key(item);
        auto sheet = sheet_with_levels(every_class, pool);
        const auto rebuff = [&]
        {
            return catalog.rules->wielder_rebuff(sheet, {}, {}, key);
        };
        if (special == boulder)
        {
            sheet.scores[rules::Ability::strength] = 18;
            expect(rebuff().refusal == "Must have Giant Strength",
                   describe(pool, item) + " is readied without giant strength");
            sheet.scores[rules::Ability::strength] = 19;
            expect(rebuff().refusal.empty(), describe(pool, item) + " is refused to a giant");
            continue;
        }
        for (int alignment = 0; alignment < alignments; ++alignment)
        {
            sheet.original->alignment = alignment;
            const auto burn = rebuff().burn;
            const bool suits = alignment == item.effect_codes[1] % 16;
            expect(suits ? !burn : burn == item.effect_codes[1] / 16,
                   describe(pool, item) + " meets alignment " + std::to_string(alignment));
        }
    }
}

// Takes every choice what was begun asks for, aiming at the mark or its square
// where it may, until it goes off.
void aim_anywhere(rules::CombatSession &session)
{
    for (int step = 0; step < 30; ++step)
    {
        auto command = offered(session, "aim_done");
        command = command ? command : offered(session, "aim", mark);
        command = command ? command : offered(session, "aim", {}, mark_cell);
        for (const std::string_view choice : {"aim", "flames", "blast_delay"})
        {
            command = command ? command : offered(session, choice);
        }
        if (!command)
        {
            return;
        }
        check(session.submit(*command), "The aim is taken");
    }
}

// viewchar.pas, ItemReadable and UseItem: every byte of a scroll is a spell,
// which one who can read it may cast, and that spell alone leaves the scroll.
void every_scroll(const Catalog &catalog)
{
    std::set<std::array<std::uint8_t, 3>> read;
    for (auto item : catalog.items)
    {
        if (!is_scroll(item, catalog) || !read.insert(item.effect_codes).second)
        {
            continue;
        }
        const auto name = describe(catalog.game, item);
        item.hidden_name_words = 0; // identified, so that it can be read
        item.write_item_fields();
        const std::array items{&item};
        const auto reader = wearer(catalog, items);
        const auto written = [](const std::array<int, 3> &spells)
        {
            return std::ranges::count_if(spells,
                                         [](int spell)
                                         {
                                             return spell != 0;
                                         });
        };
        const auto spells = std::ranges::count_if(item.effect_codes,
                                                  [](int code)
                                                  {
                                                      return (code & 0x7F) != 0;
                                                  });
        if (spells == 0)
        {
            expect(reader.numbers.items.empty(), name + " holds no spell to read");
            continue;
        }
        expect(reader.numbers.items.size() == 1 && reader.numbers.items[0].scroll &&
                   written(reader.numbers.items[0].spells) == spells,
               name + " holds " + std::to_string(spells) + " spells");
        const auto session = fight(catalog, {reader, foe(mark_cell, victim())}, 5);
        check(turn_of(*session, user), "The reader gets a turn");
        const auto use = offered(*session, "use");
        if (!use)
        {
            continue; // every spell of it is for camp
        }
        obey(*session, use, "its scroll");
        aim_anywhere(*session);
        const auto left = left_by_fight(*session, user).items;
        const auto still = left.empty() ? 0 : written(left[0].spells);
        expect(still == spells - 1, name + " keeps " + std::to_string(still) + " spells");
    }
}

void every_worn_effect(const Catalog &catalog)
{
    std::set<std::pair<int, int>> tried;
    for (const auto &item : catalog.items)
    {
        const int effect = item.effect_codes[1];
        expect(item.effect_codes[2] < 0x80 || is_scroll(item, catalog) ||
                   worn_power_is_known(item.effect_codes[2], catalog.game),
               describe(catalog.game, item) + " has a worn power with no case");
        if (is_scroll(item, catalog) || !lays_effect(item, catalog.game) ||
            !tried.emplace(item.type, effect).second)
        {
            continue;
        }
        const auto checked = worn_check(effect, catalog.game);
        expect(checked != nullptr, describe(catalog.game, item) + " lays an effect with no case");
        if (checked)
        {
            checked(catalog, item);
        }
    }
}

// ---------------------------------------------------------------------------
// The Buck Rogers games
// ---------------------------------------------------------------------------

// Their items are laid out otherwise and follow their own rules (the two
// games' charhlp.pas, cbtacts.pas, viewchar.pas and shop.pas, which agree).
// What a grenade's cloud, a dazzle, a stun or a jetpack then does to a fight
// is checked in buck_rogers_effect_efficacy_tests.cpp.
namespace buck
{

using buck_rogers::Creature;
using buck_rogers::Item;
using original::BuckRogersStatus;
using rules::Cell;
using rules::CombatSession;
using rules::EntityId;
using rules::Side;

// The slots of a type (c_equip.pas and charhlp.pas AdjustEquippedItem); one
// item may be readied in each up to the ECM package's, any number past it.
constexpr int weapon_slot = 0, armor_slot = 1, jetpack_slot = 2, goggles_slot = 3, mask_slot = 4,
              launcher_slot = 6, ecm_slot = 7, last_slot = 8;
// The classes of weapon that a rule here names (c_wclass.pas); 1, 5 and 6
// are the slug throwers', the heat gun's and the sonic stunner's.
constexpr int melee = 0, rocket = 2, laser = 3, microwave = 4, rocket_launcher = 7, grenade = 8,
              plasma = 9;
constexpr int sonic_stunner = 15, launcher_type = 16, fielded_armor = 24;
constexpr int not_joinable = 0x20, readied_flag = 0x80;
// The armor flags (c_armor.pas).
constexpr int goggles_bit = 0x08, ecm_bit = 0x10, fields_bit = 0x20, body_bit = 0x40,
              breathing_bit = 0x80;
constexpr int helpless = 1, blind = 13, stunned = 14;

// A row of ITEMS as the game lays it out (types.pas TItemType): 9 bytes.
struct Row
{
    int slot{}, attacks_doubled{}, weapon_class{}, heavy{}, dice{}, sides{}, bonus{}, range{},
        consumable{};
};

struct Shelf
{
    GoldBoxGame game{};
    std::vector<Row> rows;
    // The same table as the rules read it.
    std::vector<buck_rogers::ItemType> types;
    std::vector<Item> items;

    [[nodiscard]] const Row &row(const Item &item) const
    {
        return rows.at(item.type);
    }
};

bool is_ready(const Item &item)
{
    return (item.flags & readied_flag) != 0;
}

Item made_ready(Item item, bool ready = true)
{
    item.flags =
        static_cast<std::uint8_t>(ready ? item.flags | readied_flag : item.flags & ~readied_flag);
    return item;
}

std::string describe(const Shelf &shelf, const Item &item)
{
    return std::string(game_title(shelf.game)) + " type " + std::to_string(item.type) + " plus " +
           std::to_string(item.plus) + " flags " + std::to_string(item.flags) + " quantity " +
           std::to_string(item.quantity) + " special " + std::to_string(item.special[1]) + "/" +
           std::to_string(item.special[2]);
}

std::vector<Row> native_rows(const std::filesystem::path &folder)
{
    const auto bytes = por::detail::read_archive(por::detail::resolve_archive(folder, "ITEMS"));
    constexpr std::size_t row_size = 9;
    std::vector<Row> rows;
    for (std::size_t start = 0; start + row_size <= bytes.size(); start += row_size)
    {
        const auto byte = [&bytes, start](std::size_t at)
        {
            return static_cast<int>(bytes[start + at]);
        };
        rows.push_back({byte(0), byte(1), byte(2), byte(3), byte(4), byte(5),
                        static_cast<std::int8_t>(bytes[start + 6]), byte(7), byte(8)});
    }
    return rows;
}

// The templates that shops, treasures and scripts copy (ITEM0.DAX), and the
// creatures' gear (MON0ITM.DAX), each different item once.
std::optional<Shelf> read_shelf(GoldBoxGame game)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        return std::nullopt;
    }
    auto stock = load_buck_rogers_stock(folder, game);
    Shelf shelf{game, native_rows(folder), std::move(stock.types), {}};
    const auto add = [&shelf](Item item)
    {
        // The name and list link before an item's template are leftovers.
        item.list_bytes = {};
        if (item.type != Item::no_type && std::ranges::find(shelf.items, item) == shelf.items.end())
        {
            shelf.items.push_back(item);
        }
    };
    std::ranges::for_each(stock.templates, add);
    const auto gear = decode_dax_archive(
        por::detail::read_archive(por::detail::resolve_archive(folder, "MON0ITM.DAX")));
    if (!gear)
    {
        throw std::runtime_error("MON0ITM.DAX cannot be read");
    }
    for (const auto &record : gear.records)
    {
        const auto items = buck_rogers::decode_items(record.bytes);
        if (!items)
        {
            throw std::runtime_error("A creature's gear cannot be read");
        }
        std::ranges::for_each(*items, add);
    }
    return shelf;
}

// A creature whose abilities change nothing: Strength 12, Dexterity 14.
Creature plain_holder()
{
    Creature holder;
    holder.race = static_cast<std::uint8_t>(
        original::record_race(Race::terran, GoldBoxGame::countdown_to_doomsday));
    holder.career = original::record_career(original::Profession::warrior);
    holder.level = 2;
    holder.enabled = 1;
    holder.status = 1;
    holder.abilities = {12, 14, 12, 13, 11, 10, 15};
    holder.current_abilities = holder.abilities;
    holder.base_combat = 40;
    holder.base_armor_class = 50;
    holder.base_movement = 12;
    holder.hit_points = holder.hit_point_maximum = 20;
    holder.unarmed_attacks_doubled = 2;
    holder.unarmed_dice_count = {1, 0};
    holder.unarmed_dice_sides = {3, 0};
    holder.saves = {15, 14, 14, 13, 13, 16, 13, 13};
    return holder;
}

struct Holder
{
    Creature creature;
    BuckRogersStatus status{BuckRogersStatus::okay};
    bool tactics{};
    // How often the holder has specialized in the weapon at hand.
    int specializations{};
};

std::vector<Holder> holders()
{
    std::vector<Holder> made(4);
    for (auto &holder : made)
    {
        holder.creature = plain_holder();
    }
    made[1].creature.abilities = {3, 4, 12, 13, 11, 10, 15};
    made[1].creature.level = 3;
    made[1].status = BuckRogersStatus::dodging;
    made[2].creature.abilities = {18, 17, 12, 13, 11, 10, 15};
    made[2].specializations = 2;
    made[2].status = BuckRogersStatus::failed_zero_g;
    made[2].creature.unarmed_damage_bonus = {1, 2};
    made[2].creature.unarmed_dice_count = {2, 1};
    made[2].creature.unarmed_dice_sides = {4, 6};
    made[3].creature.abilities = {20, 21, 12, 13, 11, 10, 15};
    made[3].creature.level = 9;
    made[3].status = BuckRogersStatus::dodging;
    made[3].specializations = 1;
    made[3].tactics = true;
    for (auto &holder : made)
    {
        holder.creature.current_abilities = holder.creature.abilities;
        original::set_status(holder.creature, holder.status);
    }
    return made;
}

// gdconsts.pas, by Strength or Dexterity from 1.
constexpr std::array strength_to_hit{-5, -4, -3, -2, -2, -1, -1, 0, 0, 0, 0,
                                     0,  0,  0,  0,  0,  1,  2,  3, 3, 4, 4};
constexpr std::array strength_damage{-4, -3, -2, -1, -1, 0, 0, 0, 0, 0, 0,
                                     0,  0,  0,  0,  1,  1, 2, 4, 6, 8, 10};
constexpr std::array dexterity_missile{-6, -4, -3, -2, -1, 0, 0, 0, 0, 0, 0,
                                       0,  0,  0,  0,  1,  2, 2, 3, 3, 4, 4};
constexpr std::array dexterity_armor{-5, -5, -4, -3, -2, -1, 0, 0, 0, 0, 0,
                                     0,  0,  0,  1,  2,  3,  4, 4, 4, 5, 5};
constexpr std::array weight_allowance{2,   4,   10,  20,  30,  40,  50,  60,  70,  80,  90,
                                      100, 110, 120, 130, 140, 170, 220, 400, 600, 900, 1200};

template <std::size_t size> int by_score(const std::array<int, size> &table, int score)
{
    return table.at(static_cast<std::size_t>(score) - 1);
}

// charhlp.pas RecalcStats, WeaponAdjust, AdjustEquippedItem and RecalcMovement.
original::GroundNumbers expected_numbers(const Holder &holder, const std::vector<Item> &items,
                                         const Shelf &shelf)
{
    const auto &creature = holder.creature;
    const int strength = creature.abilities[0], dexterity = creature.abilities[1];
    original::GroundNumbers numbers;
    const Item *weapon = nullptr;
    int front = creature.base_armor_class;
    int flags = 0;
    for (const auto &item : items)
    {
        const auto &row = shelf.row(item);
        const bool stacked = item.quantity > 0 && (item.flags & not_joinable) == 0;
        if (row.slot != armor_slot || !is_ready(item))
        {
            numbers.encumbrance += item.weight * (stacked ? item.quantity : 1);
        }
        if (!is_ready(item))
        {
            continue;
        }
        switch (row.slot)
        {
        case weapon_slot:
            weapon = &item;
            break;
        case armor_slot:
            front += row.weapon_class - 50 + item.plus;
            flags |= body_bit | breathing_bit | (item.type == fielded_armor ? fields_bit : 0);
            break;
        case goggles_slot:
            flags |= goggles_bit;
            break;
        case mask_slot:
            flags |= breathing_bit;
            break;
        case ecm_slot:
            flags |= ecm_bit;
            break;
        default:
            break;
        }
    }
    numbers.armor_flags = static_cast<std::uint8_t>(flags);
    for (std::size_t slot = 0; slot < 2; ++slot)
    {
        numbers.damage[slot] = {creature.unarmed_dice_count[slot],
                                creature.unarmed_dice_sides[slot],
                                creature.unarmed_damage_bonus[slot]};
    }
    numbers.attack_bonus = creature.base_combat;
    if (weapon)
    {
        const auto &row = shelf.row(*weapon);
        const int adjustment = holder.specializations + weapon->plus;
        numbers.damage[0] = {row.dice, row.sides,
                             row.bonus + (weapon->type == sonic_stunner ? 0 : adjustment)};
        numbers.attack_bonus += adjustment;
    }
    if (!weapon || shelf.row(*weapon).weapon_class == melee)
    {
        numbers.attack_bonus += by_score(strength_to_hit, strength);
        numbers.damage[0].bonus += by_score(strength_damage, strength);
    }
    else
    {
        numbers.attack_bonus += by_score(dexterity_missile, dexterity);
    }
    numbers.attack_bonus -= holder.status == BuckRogersStatus::failed_zero_g ? 2 : 0;
    numbers.attack_bonus += holder.tactics ? 1 : 0;
    if (holder.status == BuckRogersStatus::dodging)
    {
        front += creature.level < 4 ? 2 : creature.level / 2;
    }
    numbers.armor_class = {front + by_score(dexterity_armor, dexterity), front - 2};
    const bool burdened = by_score(weight_allowance, strength) / 2 < numbers.encumbrance;
    numbers.movement = burdened ? creature.base_movement / 2 : creature.base_movement;
    return numbers;
}

void check_numbers(const Shelf &shelf, const std::vector<Item> &items, const std::string &whose)
{
    for (auto holder : holders())
    {
        const auto weapon =
            std::ranges::find_if(items,
                                 [&shelf](const Item &item)
                                 {
                                     return is_ready(item) && shelf.row(item).slot == weapon_slot;
                                 });
        if (weapon != items.end())
        {
            for (int count = 0; count < holder.specializations; ++count)
            {
                holder.creature.specializations.at(static_cast<std::size_t>(count) * 3) =
                    weapon->type;
            }
        }
        const auto found =
            original::ground_numbers(holder.creature, items, shelf.types, holder.tactics);
        expect(found == expected_numbers(holder, items, shelf),
               whose + " gives a holder of Strength " +
                   std::to_string(holder.creature.abilities[0]) + " other numbers");
    }
}

// Every item in the pack and readied, alone and beside a readied weapon, a
// suit of armor, goggles and a grenade launcher.
void every_items_numbers(const Shelf &shelf)
{
    static constexpr std::array<std::size_t, 5> companions{1, 7, 20, 27, 16};
    for (const auto &item : shelf.items)
    {
        for (const bool ready : {false, true})
        {
            const auto held = made_ready(item, ready);
            check_numbers(shelf, {held}, describe(shelf, held));
            for (const auto type : companions)
            {
                const auto beside = std::ranges::find(shelf.items, type, &Item::type);
                if (beside == shelf.items.end())
                {
                    throw std::runtime_error("A companion type has no item");
                }
                if (!ready || shelf.row(item).slot != shelf.rows.at(type).slot)
                {
                    check_numbers(shelf, {held, made_ready(*beside)},
                                  describe(shelf, held) + " beside type " + std::to_string(type));
                }
            }
        }
    }
}

// Every type's row is one this program knows what to do with, and every
// item's special bytes are one of the projectiles (cbtacts.pas MakeAttack), or
// the 17 the sonic stunners carry, which nothing reads.
void every_entry_is_known(const Shelf &shelf)
{
    for (std::size_t type = 0; type < shelf.rows.size(); ++type)
    {
        const auto &row = shelf.rows[type];
        const auto name = std::string(game_title(shelf.game)) + " type " + std::to_string(type);
        static constexpr std::array known_slots{weapon_slot,  armor_slot, jetpack_slot,
                                                goggles_slot, mask_slot,  launcher_slot,
                                                ecm_slot,     last_slot};
        expect(std::ranges::find(known_slots, row.slot) != known_slots.end(),
               name + " has a slot with no case");
        expect(row.slot != weapon_slot || (row.weapon_class >= melee && row.weapon_class <= plasma),
               name + " has a weapon class with no case");
        expect(row.slot == weapon_slot || row.dice == 0, name + " is no weapon but has damage");
        expect(row.slot == weapon_slot || row.slot == armor_slot || row.weapon_class == 0,
               name + " is neither weapon nor armor but has a class");
        // The first row is empty.
        const bool used = std::ranges::find(shelf.items, type, &Item::type) != shelf.items.end();
        expect(used != (type == 0), name + " has no item to check it with");
    }
    for (const auto &item : shelf.items)
    {
        const int kind = item.special[1];
        const bool fires_projectile = item.special[2] != 0 && kind >= 5 && kind <= 12;
        const bool area = shelf.row(item).weapon_class >= rocket_launcher;
        expect(item.special[0] == 0, describe(shelf, item) + " has a first special byte");
        expect(fires_projectile || kind == 0 || (kind == 17 && item.type == sonic_stunner),
               describe(shelf, item) + " has a special byte with no case");
        expect(!fires_projectile || (area && shelf.row(item).slot == weapon_slot),
               describe(shelf, item) + " fires a projectile and is no area weapon");
        expect(original::projectile_kind(item) == (fires_projectile ? kind : 0),
               describe(shelf, item) + " fires another projectile");
    }
}

// viewchar.pas ToggleReadyItem: any career may ready any item, one in each
// slot up to the ECM package's.
void every_types_company(const Shelf &shelf)
{
    for (std::size_t worn = 0; worn < shelf.rows.size(); ++worn)
    {
        for (std::size_t other = 0; other < shelf.rows.size(); ++other)
        {
            Item first, second;
            first.type = static_cast<std::uint8_t>(worn);
            second.type = static_cast<std::uint8_t>(other);
            const std::vector items{made_ready(first), second};
            const int slot = shelf.rows[other].slot;
            const bool allowed = slot > ecm_slot || slot != shelf.rows[worn].slot;
            const auto name = std::string(game_title(shelf.game)) + " type " +
                              std::to_string(other) + " beside type " + std::to_string(worn);
            expect(original::may_ready(items, shelf.types, 1) == allowed,
                   name + " may be readied, or not, against the original");
            expect(original::may_ready(items, shelf.types, 0),
                   name + " keeps it from being put by");
        }
    }
}

// viewchar.pas ReadiedWeaponRange, and the grenade launcher's 12 squares.
int expected_range(const Row &row, bool with_launcher)
{
    if (row.weapon_class == grenade && with_launcher)
    {
        return 12;
    }
    return row.range == 0 || row.range == 255 ? 1 : row.range;
}

Item launcher()
{
    Item made;
    made.type = launcher_type;
    made.flags = not_joinable;
    return made;
}

void every_weapons_range(const Shelf &shelf)
{
    for (const auto &item : shelf.items)
    {
        if (shelf.row(item).slot != weapon_slot)
        {
            continue;
        }
        for (const bool ready : {false, true})
        {
            const std::vector items{made_ready(launcher(), ready), made_ready(item)};
            expect(original::readied_weapon_range(items, shelf.types) ==
                       expected_range(shelf.row(item), ready),
                   describe(shelf, item) + " has another range");
        }
    }
}

// cbtacts.pas CalcWeaponDamage: how many hits in a hundred the armor a target
// wears, or a cloud on the way, lets through.
int expected_percent(int weapon_class, int armor_flags, bool chaff, bool mist)
{
    switch (weapon_class)
    {
    case rocket:
        return chaff ? 0
                     : ((armor_flags & ecm_bit) != 0 ? 50 : 100) *
                           ((armor_flags & fields_bit) != 0 ? 25 : 100) / 100;
    case laser:
        return mist ? 0 : 100;
    case microwave:
        return (armor_flags & body_bit) != 0 ? 0 : 100;
    default:
        return 100;
    }
}

void every_weapon_against_gear(const Shelf &shelf)
{
    constexpr int hits = 1000;
    constexpr std::uint64_t seed = 29;
    for (std::size_t type = 1; type < shelf.rows.size(); ++type)
    {
        const auto &row = shelf.rows[type];
        if (row.slot != weapon_slot || row.weapon_class >= rocket_launcher)
        {
            continue;
        }
        // Bare, in armor, in fielded armor, with an ECM package, with both,
        // and in goggles and a mask.
        static constexpr std::array gear{
            0,       body_bit | breathing_bit,        body_bit | breathing_bit | fields_bit,
            ecm_bit, body_bit | fields_bit | ecm_bit, goggles_bit | breathing_bit};
        for (const int flags : gear)
        {
            for (const int cloud : {0, 1, 2})
            {
                const bool chaff = cloud == 1, mist = cloud == 2;
                RandomState random{seed};
                int through = 0;
                for (int hit = 0; hit < hits; ++hit)
                {
                    const original::HitDefense defense{
                        static_cast<original::WeaponClass>(row.weapon_class),
                        2,
                        {2, false, chaff, mist},
                        static_cast<std::uint8_t>(flags),
                        30};
                    through +=
                        original::damage_after_defenses(10, defense, {}, random) == 10 ? 1 : 0;
                }
                const int expected = expected_percent(row.weapon_class, flags, chaff, mist);
                const int slack = expected == 0 || expected == 100 ? 0 : 50;
                expect(std::abs(through - expected * hits / 100) <= slack,
                       std::string(game_title(shelf.game)) + " type " + std::to_string(type) +
                           " against armor flags " + std::to_string(flags) + " and cloud " +
                           std::to_string(cloud) + " lands " + std::to_string(through));
            }
        }
    }
}

// viewchar.pas SellItem, HalveItem and JoinItem.
void every_items_bundle(const Shelf &shelf)
{
    constexpr int fullest = 100;
    for (const auto &item : shelf.items)
    {
        const auto name = describe(shelf, item);
        const bool joins = (item.flags & not_joinable) == 0;
        const int priced = joins && item.quantity > 1 ? item.quantity : 1;
        expect(original::sale_price(item) == static_cast<std::uint32_t>(item.value / 2 * priced),
               name + " sells for another price");

        std::vector halved{made_ready(item)};
        const int half = item.quantity / 2;
        const bool splits = joins && half > 0;
        expect(original::halve_item(halved, 0) == splits, name + " halves against the original");
        if (splits && halved.size() == 2)
        {
            expect(halved[0].quantity == item.quantity - half && halved[1].quantity == half &&
                       is_ready(halved[0]) && !is_ready(halved[1]),
                   name + " halves into other bundles");
        }

        std::vector pair{made_ready(item, false), made_ready(item, false)};
        original::join_item(pair, 0);
        const int each = std::max<int>(item.quantity, 1);
        if (!joins)
        {
            expect(pair.size() == 2 && pair[0].quantity == item.quantity, name + " joins another");
        }
        else if (2 * each <= fullest)
        {
            expect(pair.size() == 1 && pair[0].quantity == 2 * each, name + " joins otherwise");
        }
        else
        {
            // The first is filled and the rest stays in the second; a bundle
            // over 100 keeps its byte's arithmetic.
            expect(pair.size() == 2 && pair[0].quantity == fullest &&
                       pair[1].quantity == static_cast<std::uint8_t>(2 * each - fullest),
                   name + " overflows otherwise");
        }
    }
}

// shop.pas ShopAmmoMenu, AmmoValues, with gdconsts.pas ammoPrices by type
// from 5.
void every_weapons_ammunition(const Shelf &shelf)
{
    static constexpr std::array prices{10, 5, 10, 0, 35, 50, 100, 50, 35, 100, 80, 0, 80, 100};
    constexpr int first_priced = 5;
    for (const auto &item : shelf.items)
    {
        const auto &row = shelf.row(item);
        const auto name = describe(shelf, item);
        const bool listed = row.slot == weapon_slot && row.weapon_class != melee &&
                            row.weapon_class != grenade && (item.flags & not_joinable) != 0;
        expect(original::takes_ammunition(item, shelf.types) == listed,
               name + " is sold ammunition, or not, against the original");
        if (!listed)
        {
            continue;
        }
        const bool by_the_round = row.weapon_class >= rocket_launcher;
        const int capacity = by_the_round ? 10 : 250;
        const int price = prices.at(static_cast<std::size_t>(item.type - first_priced));
        for (const int loaded : {0, 1, static_cast<int>(item.quantity), 9, 245})
        {
            if (loaded > capacity)
            {
                continue;
            }
            auto weapon = item;
            weapon.quantity = static_cast<std::uint8_t>(loaded);
            for (const bool fill : {false, true})
            {
                const int wanted = fill ? capacity : (by_the_round ? 1 : 10);
                const int rounds = std::min(wanted, capacity - loaded);
                const int clips = by_the_round ? rounds : (rounds + 9) / 10;
                const auto offer = original::ammunition_offer(weapon, shelf.types, fill);
                expect(offer.rounds == rounds &&
                           offer.cost == static_cast<std::uint32_t>(clips * price),
                       name + " holding " + std::to_string(loaded) + " is sold otherwise");
            }
        }
    }
}

// ---- In a fight ----------------------------------------------------------

constexpr EntityId bearer = 1;
// No roll but a natural 20 makes a save of 21, and none but a natural 1
// fails one of 2.
constexpr std::uint8_t fails_saves = 21, makes_saves = 2;
constexpr std::uint16_t sturdy = 5000;

rules::Participant fighter(const Shelf &shelf, EntityId id, Side side, Cell cell,
                           const Creature &creature, std::vector<Item> items = {})
{
    rules::Participant made;
    made.id = id;
    made.name = "FIGHTER " + std::to_string(id);
    made.definition = made.name;
    made.side = side;
    made.cell = cell;
    made.character_profile =
        original::encode_ground_record({creature, std::move(items), shelf.types});
    return made;
}

Creature sturdy_creature(std::uint8_t save = fails_saves)
{
    auto made = plain_holder();
    made.hit_points = made.hit_point_maximum = sturdy;
    made.saves.fill(save);
    // Only a natural 1 misses.
    made.base_combat = 100;
    return made;
}

struct Fight
{
    std::unique_ptr<rules::RulesModule> module;
    std::unique_ptr<CombatSession> session;
};

Fight fight(const Shelf &shelf, std::uint64_t seed, std::vector<rules::Participant> participants)
{
    rules::Encounter encounter;
    encounter.morale = 100;
    encounter.outdoors = true;
    encounter.battlefield.width = 30;
    encounter.battlefield.height = 9;
    encounter.battlefield.terrain = std::vector(30U * 9U, rules::Terrain::open);
    encounter.participants = std::move(participants);
    original::Content content;
    content.game = shelf.game;
    Fight made{original::rules_module(std::move(content)), nullptr};
    made.session = made.module->create(std::move(encounter), seed);
    return made;
}

std::optional<rules::Command> offered(const CombatSession &session, std::string_view verb)
{
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb)
        {
            return command;
        }
    }
    return std::nullopt;
}

void submit(CombatSession &session, const std::optional<rules::Command> &command)
{
    if (!command || !session.submit(*command))
    {
        throw std::runtime_error("The fight refuses a command it needs");
    }
}

void to_bearers_turn(CombatSession &session, unsigned round)
{
    while (session.snapshot().actor != bearer || session.snapshot().round < round)
    {
        submit(session, offered(session, "end"));
    }
}

// The bearer's turn in this round goes on. Another turn may be its own too,
// when it acts first in the next round.
bool keeps_its_turn(const CombatSession &session, unsigned round)
{
    const auto snapshot = session.snapshot();
    return snapshot.actor == bearer && snapshot.round == round;
}

original::GroundRecord record_of(const CombatSession &session, EntityId id)
{
    const auto snapshot = session.snapshot();
    const auto view = std::ranges::find(snapshot.combatants, id, &rules::CombatantView::id);
    auto record = original::decode_ground_record(view->persistent.resources);
    if (!record)
    {
        throw std::runtime_error("A fighter lost its record");
    }
    return std::move(*record);
}

int damage_taken(const CombatSession &session, EntityId id)
{
    const auto snapshot = session.snapshot();
    const auto view = std::ranges::find(snapshot.combatants, id, &rules::CombatantView::id);
    return sturdy - view->hit_points;
}

std::optional<int> rounds_of(const CombatSession &session, EntityId id, int effect)
{
    const auto effects = record_of(session, id).effects;
    const auto found = std::ranges::find(effects, effect, &original::GroundEffect::code);
    return found == effects.end() ? std::nullopt : std::optional{found->minutes};
}

// A readied weapon that fires no projectile: cbtacts.pas RecalcAttacksLeft
// and MakeAttack give it half its doubled attacks each round, no more than
// the rounds it holds, and take those rounds from it.
void check_attacks(const Shelf &shelf, const Item &item, int loaded)
{
    const auto &row = shelf.row(item);
    const bool shoots = row.weapon_class != melee;
    const int reach = std::min(expected_range(row, false), 25);
    const auto name = describe(shelf, item) + " holding " + std::to_string(loaded);
    auto weapon = made_ready(item);
    weapon.quantity = static_cast<std::uint8_t>(loaded);
    auto made = fight(shelf, 7,
                      {fighter(shelf, bearer, Side::party, {1, 4}, sturdy_creature(), {weapon}),
                       fighter(shelf, 2, Side::opposition, {1 + reach, 4}, sturdy_creature())});
    auto &session = *made.session;
    const auto *const verb = reach > 1 ? "ranged" : "melee";
    int left = loaded;
    for (unsigned round = 1; round <= 2; ++round)
    {
        to_bearers_turn(session, round);
        const int rate = (row.attacks_doubled + static_cast<int>(round & 1U)) / 2;
        const int attacks = shoots ? std::min(rate, left) : rate;
        const auto attack = offered(session, verb);
        expect(attack.has_value() == (attacks > 0),
               name + " attacks, or not, against the original");
        if (!attack)
        {
            return;
        }
        const int before = damage_taken(session, 2);
        submit(session, attack);
        const int damage = damage_taken(session, 2) - before;
        const bool stuns = item.type == sonic_stunner;
        const int most = stuns ? 0 : row.dice * row.sides + row.bonus + item.plus;
        const int least = stuns ? 0 : row.dice + row.bonus + item.plus;
        expect(damage <= attacks * most && (damage == 0 || damage >= least),
               name + " does " + std::to_string(damage) + " damage in a round");
        left -= shoots ? attacks : 0;
        const auto items = record_of(session, bearer).items;
        const bool used_up = shoots && left <= 0 && row.consumable != 0;
        expect(used_up ? items.empty() : items.size() == 1 && items[0].quantity == left,
               name + " holds another number of rounds after its attacks");
        if (used_up)
        {
            return;
        }
    }
}

// Past its range a weapon has no target.
void check_out_of_range(const Shelf &shelf, const Item &item)
{
    const int range = expected_range(shelf.row(item), false);
    if (range > 25)
    {
        return;
    }
    auto weapon = made_ready(item);
    weapon.quantity = 10;
    auto made = fight(shelf, 7,
                      {fighter(shelf, bearer, Side::party, {1, 4}, sturdy_creature(), {weapon}),
                       fighter(shelf, 2, Side::opposition, {2 + range, 4}, sturdy_creature())});
    to_bearers_turn(*made.session, 1);
    expect(!offered(*made.session, "ranged") && !offered(*made.session, "melee"),
           describe(shelf, item) + " reaches past its range");
}

// What a projectile does to those its blast reaches (gdconsts.pas
// projectileKinds; cbtacts.pas CombatLaunchProjectile).
struct Blast
{
    int radius{};
    // The effect it lays, 0 for none, and whether the weapon's dice give its
    // rounds and not its damage.
    int effect{};
    bool dice_are_rounds{};
    // Whether a made save halves the damage; if not, it cancels all.
    bool halves{};
};

std::optional<Blast> blast_of(int kind)
{
    switch (kind)
    {
    case 5:
        return Blast{1, blind, false, false};
    case 6:
        return Blast{1, 0, false, true};
    case 7:
        return Blast{1, helpless, true, false};
    // The clouds of chaff and mist harm nobody.
    case 8:
    case 9:
        return Blast{1, 0, false, false};
    case 10:
        return Blast{3, 0, false, true};
    case 11:
        return Blast{2, 0, false, true};
    case 12:
        return Blast{1, stunned, true, false};
    default:
        return std::nullopt;
    }
}

struct BlastTally
{
    int harmed{}, spared{}, volleys{};
};

void check_volley(const Shelf &shelf, const Item &item, const Blast &blast, std::uint64_t seed,
                  bool from_launcher, BlastTally &tally)
{
    const auto &row = shelf.row(item);
    const auto name = describe(shelf, item);
    auto weapon = made_ready(item);
    weapon.quantity = std::max<std::uint8_t>(item.quantity, 1);
    std::vector items{weapon};
    if (from_launcher)
    {
        items.push_back(made_ready(launcher()));
    }
    // Far enough off that the blast spares the bearer, but a thrown grenade
    // must land within its 3 squares.
    const int range = expected_range(row, from_launcher);
    const Cell aim{1 + std::min(range, 12), 4};
    auto made = fight(
        shelf, seed,
        {fighter(shelf, bearer, Side::party, {1, 4}, sturdy_creature(), items),
         fighter(shelf, 2, Side::opposition, aim, sturdy_creature()),
         fighter(shelf, 3, Side::opposition, {aim.x + blast.radius, 4}, sturdy_creature()),
         fighter(shelf, 4, Side::opposition, {aim.x + blast.radius + 1, 4}, sturdy_creature()),
         fighter(shelf, 5, Side::opposition, {aim.x, 5}, sturdy_creature(makes_saves))});
    auto &session = *made.session;
    to_bearers_turn(session, 1);
    std::optional<rules::Command> launch;
    bool overreaches = false;
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == "launch" && command.destination == aim)
        {
            launch = command;
        }
        overreaches = overreaches || (command.verb == "launch" && command.destination.y == 4 &&
                                      command.destination.x > 1 + range);
    }
    expect(launch.has_value() && !overreaches, name + " launches to another range");
    if (!launch)
    {
        return;
    }
    submit(session, launch);
    ++tally.volleys;

    const int least = row.dice + row.bonus + item.plus;
    const int most = row.dice * row.sides + row.bonus + item.plus;
    const bool wounds = !blast.dice_are_rounds && most > 0;
    const int struck = damage_taken(session, 2);
    const int edge = damage_taken(session, 3);
    if (blast.halves && !blast.dice_are_rounds)
    {
        // One roll for the whole blast: a save, by a natural 20, halves it.
        expect((struck >= least || struck >= least / 2) && struck <= most,
               name + " does " + std::to_string(struck) + " damage");
        expect(struck == edge || struck / 2 == edge || edge / 2 == struck,
               name + " does not reach as far as its blast");
        tally.harmed += struck >= least && struck == edge ? 1 : 0;
        tally.spared += damage_taken(session, 5) == struck / 2 ? 1 : 0;
    }
    else
    {
        for (const EntityId id : {2U, 3U})
        {
            const int hurt = damage_taken(session, id);
            const auto rounds =
                blast.effect == 0 ? std::nullopt : rounds_of(session, id, blast.effect);
            expect(wounds ? hurt == 0 || (hurt >= least && hurt <= most) : hurt == 0,
                   name + " does " + std::to_string(hurt) + " damage");
            if (rounds && blast.dice_are_rounds)
            {
                expect(*rounds <= most && *rounds >= std::max(least - 1, 0),
                       name + " lasts " + std::to_string(*rounds) + " rounds");
            }
            tally.harmed += (rounds || blast.effect == 0) && id == 3U ? 1 : 0;
        }
        const bool untouched = damage_taken(session, 5) == 0 &&
                               (blast.effect == 0 || !rounds_of(session, 5, blast.effect));
        tally.spared += untouched ? 1 : 0;
    }
    expect(damage_taken(session, 4) == 0 &&
               (blast.effect == 0 || !rounds_of(session, 4, blast.effect)),
           name + " reaches past its blast");

    const auto after = record_of(session, bearer).items;
    const int left = weapon.quantity - 1;
    const bool gone = left == 0 && row.consumable != 0;
    const auto kept = std::ranges::find(after, item.type, &Item::type);
    expect((kept == after.end()) == gone, name + " is used up, or not, against the original");
    if (kept != after.end())
    {
        // A rocket launcher and a plasma thrower are loaded again by hand.
        expect(kept->quantity == left && is_ready(*kept) == (row.weapon_class == grenade),
               name + " is left otherwise after its shot");
    }
    if (from_launcher)
    {
        const auto tube = std::ranges::find(after, launcher_type, &Item::type);
        expect(tube != after.end() && !is_ready(*tube), name + " leaves its launcher readied");
    }
    expect(!keeps_its_turn(session, 1), name + " does not end the bearer's turn");
}

void check_blast(const Shelf &shelf, const Item &item)
{
    const auto blast = blast_of(item.special[1]);
    expect(blast.has_value(), describe(shelf, item) + " fires a projectile with no case");
    if (!blast)
    {
        return;
    }
    const bool thrown = shelf.row(item).weapon_class == grenade;
    BlastTally tally;
    constexpr std::uint64_t seeds = 12;
    for (std::uint64_t seed = 1; seed <= seeds; ++seed)
    {
        check_volley(shelf, item, *blast, seed, thrown && seed % 2 == 0, tally);
    }
    const int most_of_them = tally.volleys * 2 / 3;
    expect(tally.harmed >= most_of_them, describe(shelf, item) + " harms too few");
    expect(tally.spared >= most_of_them, describe(shelf, item) + " harms those who save");
}

// Every weapon used in a fight, each different weapon once.
void every_weapon_in_a_fight(const Shelf &shelf)
{
    std::set<std::tuple<int, int, int, int>> tried;
    for (const auto &item : shelf.items)
    {
        const auto &row = shelf.row(item);
        if (row.slot != weapon_slot ||
            !tried.emplace(item.type, item.plus, item.special[1], item.special[2]).second)
        {
            continue;
        }
        if (original::projectile_kind(item) != 0)
        {
            check_blast(shelf, item);
            continue;
        }
        check_attacks(shelf, item, 100);
        check_attacks(shelf, item, 1);
        if (row.weapon_class != melee && row.consumable == 0)
        {
            check_attacks(shelf, item, 0);
        }
        check_out_of_range(shelf, item);
    }
}

// Readying in a fight (viewchar.pas ToggleReadyItem): every career may, and
// a heavy weapon ends the turn. Only a jetpack lets its bearer fly
// (combat.pas ManualControl).
void every_type_readied_in_a_fight(const Shelf &shelf)
{
    constexpr std::uint8_t careers = 6;
    for (std::size_t type = 1; type < shelf.rows.size(); ++type)
    {
        const auto &row = shelf.rows[type];
        const auto item = std::ranges::find(shelf.items, type, &Item::type);
        const auto name = std::string(game_title(shelf.game)) + " type " + std::to_string(type);
        for (std::uint8_t career = 1; career <= careers; ++career)
        {
            auto holder = sturdy_creature();
            holder.career = career;
            auto made = fight(
                shelf, career,
                {fighter(shelf, bearer, Side::party, {1, 4}, holder, {made_ready(*item, false)}),
                 fighter(shelf, 2, Side::opposition, {9, 4}, sturdy_creature())});
            auto &session = *made.session;
            to_bearers_turn(session, 1);
            expect(!offered(session, "jetpack"), name + " flies unreadied");
            const auto ready = offered(session, "ready");
            expect(ready.has_value(), name + " is refused to career " + std::to_string(career));
            if (!ready)
            {
                continue;
            }
            submit(session, ready);
            expect(is_ready(record_of(session, bearer).items.at(0)), name + " stays unreadied");
            const bool keeps_turn = keeps_its_turn(session, 1);
            expect(keeps_turn == (row.heavy == 0),
                   name + " ends the turn, or not, against the original");
            if (keeps_turn)
            {
                expect(offered(session, "jetpack").has_value() == (row.slot == jetpack_slot),
                       name + " flies, or not, against the original");
                expect(offered(session, "unready").has_value(), name + " cannot be put by");
            }
        }
    }
}

void every_item(const Shelf &shelf)
{
    every_entry_is_known(shelf);
    every_items_numbers(shelf);
    every_types_company(shelf);
    every_weapons_range(shelf);
    every_weapon_against_gear(shelf);
    every_items_bundle(shelf);
    every_weapons_ammunition(shelf);
    every_weapon_in_a_fight(shelf);
    every_type_readied_in_a_fight(shelf);
}

} // namespace buck

} // namespace

int main()
{
    try
    {
        std::size_t games = 0;
        for (const auto game : gold_box_games)
        {
            if (is_buck_rogers(game))
            {
                if (const auto shelf = buck::read_shelf(game))
                {
                    ++games;
                    const auto faults = failures.size();
                    buck::every_item(*shelf);
                    std::cout << game_title(game) << ": " << shelf->rows.size() << " types, "
                              << shelf->items.size() << " items, " << failures.size() - faults
                              << " faults\n";
                }
                continue;
            }
            const auto catalog = read_catalog(game);
            if (!catalog)
            {
                continue;
            }
            ++games;
            const auto before = failures.size();
            every_items_numbers(*catalog);
            const auto alone = failures.size();
            every_pairs_numbers(*catalog);
            every_types_users(*catalog);
            every_types_company(*catalog);
            krynns_own_types(*catalog);
            every_missile_type(*catalog);
            every_items_curse(*catalog);
            every_items_scores(*catalog);
            every_items_spell_slots(*catalog);
            every_items_thief_skills(*catalog);
            every_items_saving_throws(*catalog);
            every_stacks_weight(*catalog);
            every_used_power(*catalog);
            every_worn_effect(*catalog);
            every_scroll(*catalog);
            pools_particular_weapons(*catalog);
            std::cout << game_title(game) << ": " << catalog->types.size() << " types, "
                      << catalog->items.size() << " items, " << alone - before << " and "
                      << failures.size() - alone << " faults\n";
        }
        if (games == 0)
        {
            std::cout << "Skipped: no installed game\n";
            return 0;
        }
    }
    catch (const std::exception &error)
    {
        failures.push_back(error.what());
    }
    std::cout << checks_run << " checks\n";
    for (const auto &failure : failures)
    {
        std::cerr << failure << '\n';
    }
    return failures.empty() ? 0 : 1;
}
