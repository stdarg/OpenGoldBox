#include "opengold/random_treasure.h"
#include "opengold/authored_items.h"
#include <algorithm>
#include <array>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>

namespace opengold::por
{
namespace
{
// Original item type IDs used by the generator (ITEMS template indices),
// compared with the type numbers it rolls.
constexpr unsigned javelin = 21, bastard_sword = 34, broad_sword = 35,
                   long_sword = 36, short_sword = 37, two_handed_sword = 38, heavy_crossbow = 45,
                   leather_armor = 50, padded_armor = 51, studded_leather = 52, ring_mail = 53,
                   scale_mail = 54, chain_mail = 55, splint_mail = 56, banded_mail = 57,
                   plate_mail = 58, shield = 59, magic_user_scroll = 61, cleric_scroll = 62,
                   gauntlets = 63, type_67 = 67, potion = 71, bracers = 77, wand_a = 78,
                   wand_b = 79, type_84 = 84, type_89 = 89, cloak = 92, ring_of_protection = 93;

// The engine's 63-byte item record, before it is decoded.
struct GeneratedItem
{
    unsigned type{}, name1{}, name2{}, name3{};
    int plus{};
    unsigned plus_save{}, hidden_names{6}, weight{}, count{}, value{};
    std::array<unsigned, 3> effects{};
};

// Preset records: name components 1-3, weight, value and three effects.
struct PresetItem
{
    unsigned name1, name2, name3, weight, value;
    std::array<unsigned, 3> effects;
};

constexpr std::array<PresetItem, 7> presets{{{0xB9, 0xBB, 0x40, 1, 800, {3, 0x63, 0}},
                                             {0xEF, 0xA7, 0x40, 1, 1100, {1, 0x3B, 0}},
                                             {0xB9, 0xA7, 0x40, 1, 400, {1, 3, 0}},
                                             {0xAD, 0xA7, 0x40, 1, 450, {1, 0x30, 0}},
                                             {0xCE, 0xA7, 0x45, 1, 11000, {0x1E, 0x0F, 0}},
                                             {0xE2, 0xA7, 0x64, 10, 15000, {0, 0x26, 0x83}},
                                             {0x9D, 0xA7, 0x15, 20, 3000, {1, 0x33, 0}}}};

unsigned rolled(const DieRoller &roll, unsigned sides)
{
    const auto value = roll(sides);
    if (value < 1 || value > sides)
    {
        throw std::runtime_error("Treasure die roll out of range");
    }
    return value;
}

// The original's item kind, with its odds.
unsigned random_item_type(const DieRoller &roll)
{
    const auto kind = rolled(roll, 100);
    if (kind <= 60)
    {
        const auto weapon = rolled(roll, 100);
        if ((weapon >= 1 && weapon <= 47) || (weapon >= 50 && weapon <= 59))
        {
            return weapon == heavy_crossbow ? shield : weapon;
        }
        if (weapon >= 60 && weapon <= 90)
        {
            const auto sword = rolled(roll, 10);
            return sword <= 4   ? long_sword
                   : sword <= 7 ? broad_sword
                   : sword == 8 ? bastard_sword
                   : sword == 9 ? short_sword
                                : two_handed_sword;
        }
        if (weapon >= 91 && weapon <= 94)
        {
            return original_item::arrows;
        }
        if (weapon >= 95 && weapon <= 97)
        {
            return ring_of_protection;
        }
        if (weapon >= 98)
        {
            return bracers;
        }
        return shield; // 48 and 49.
    }
    if (kind <= 85)
    {
        return magic_user_scroll;
    }
    if (kind <= 92)
    {
        return cleric_scroll;
    }
    if (kind <= 98)
    {
        const auto charged = rolled(roll, 15);
        return charged <= 9 ? potion : charged == 10 ? type_84 : wand_b;
    }
    return shield;
}

unsigned item_weight(unsigned type, unsigned &count)
{
    switch (type)
    {
    case 1:
    case 13:
    case 14:
    case broad_sword:
        return 75;
    case 2:
    case 20:
    case 29:
    case 31:
    case 32:
    case 33:
    case 39:
    case 42:
    case 44:
    case 46:
    case shield:
        return 50;
    case 3:
    case 24:
    case 40:
        return 125;
    case 4:
    case 15:
    case 23:
    case bastard_sword:
    case 43:
    case heavy_crossbow:
    case padded_armor:
        return 100;
    case 5:
    case 12:
    case 17:
    case 19:
    case leather_armor:
        return 150;
    case 6:
        return 15;
    case 7:
        return 30;
    case 8:
    case bracers:
        return 10;
    case 9:
        count = 5;
        return 25;
    case 10:
    case 26:
    case long_sword:
        return 60;
    case 11:
    case 16:
    case 25:
    case 27:
    case 41:
    case 47:
        return 80;
    case 18:
        return 175;
    case javelin:
        return 20;
    case 22:
    case 30:
        return 40;
    case short_sword:
        return 35;
    case two_handed_sword:
    case ring_mail:
        return 250;
    case studded_leather:
        return 200;
    case scale_mail:
    case splint_mail:
        return 400;
    case chain_mail:
        return 300;
    case banded_mail:
        return 350;
    case plate_mail:
        return 450;
    case ring_of_protection:
        return 1;
    default:
        count = 10;
        return 40;
    }
}

unsigned enchanted_value(unsigned type, int plus)
{
    const auto per_plus = (type == original_item::arrows || type == original_item::quarrels) ? 150
                          : type == shield                              ? 2500
                          : type == ring_mail || type == scale_mail   ? 3000
                          : type == chain_mail || type == splint_mail ? 3500
                          : type == banded_mail                       ? 4000
                          : type == plate_mail                        ? 5000
                          : type == bracers                           ? 3000
                                                                      : 2000;
    return static_cast<unsigned>(plus * per_plus);
}

// Weapons, armor, bracers and protection rings: +1 or +2.
std::optional<unsigned> enchant(GeneratedItem &item, const DieRoller &roll)
{
    std::optional<unsigned> preset;
    item.plus = rolled(roll, 20) <= 14 ? 1 : 2;
    const unsigned plus_name = static_cast<unsigned>(item.plus) + 0xA1;
    if (item.type == javelin)
    {
        if (rolled(roll, 5) == 5)
        {
            preset = 6;
        }
        item.name3 = 0x15;
        item.name2 = plus_name;
    }
    else if (item.type >= leather_armor && item.type <= plate_mail)
    {
        item.name3 = item.type;
        item.name2 = item.type == studded_leather ? 0x32 : item.type <= padded_armor ? 0x31 : 0x30;
        item.name1 = plus_name;
        item.hidden_names = 4;
    }
    else if (item.type == bracers)
    {
        item.name3 = 0x4F;
        item.name2 = 0xA7;
        item.plus = item.plus * 2 + 2;
        item.name1 = item.plus == 4 ? 0xDD : item.plus == 6 ? 0xDE : 0;
    }
    else if (item.type == ring_of_protection)
    {
        item.name3 = 0x42;
        item.name2 = 0xE0;
        item.name1 = plus_name;
    }
    else
    {
        item.name3 = item.type == original_item::arrows ? 61 : item.type;
        item.name2 = plus_name;
    }
    item.weight = item_weight(item.type, item.count);
    item.value = enchanted_value(item.type, item.plus);
    return preset;
}

// A random scroll's spells, each of a rolled level, by Curse's table (its
// money.pas), which reaches the fifth level; Pool of Radiance's reaches the
// third, its clerical third level running from 36 to 44 (money.pas, the
// scrolls).
void write_scroll(GeneratedItem &item, const DieRoller &roll, GoldBoxGame game)
{
    const auto spells = rolled(roll, 3);
    const bool magic_user = item.type == magic_user_scroll;
    const bool pool = game == GoldBoxGame::pool_of_radiance;
    item.name3 = magic_user ? 0xD1 : 0xD0;
    item.name2 = spells + 0xD1;
    item.plus = 1;
    item.weight = 25;
    for (unsigned n = 0; n < spells; ++n)
    {
        const auto level = rolled(roll, pool ? 3 : 5);
        static constexpr std::array<std::array<unsigned, 2>, 5> magic_user_spells{
            {{13, 8}, {7, 28}, {11, 44}, {9, 80}, {4, 90}}};
        static constexpr std::array<std::array<unsigned, 2>, 5> cleric_spells{
            {{8, 0}, {7, 0x15}, {8, 0x24}, {5, 0x41}, {6, 0x46}}};
        static constexpr std::array<std::array<unsigned, 2>, 3> pool_cleric_spells{
            {{8, 0}, {7, 0x15}, {9, 0x23}}};
        const auto &[sides, first] = magic_user ? magic_user_spells[level - 1]
                                     : pool     ? pool_cleric_spells[level - 1]
                                                : cleric_spells[level - 1];
        item.effects[n] = rolled(roll, sides) + first;
        item.value += level * 300;
    }
}

// The generated item as the game's own record.
ItemRecord encoded(const GeneratedItem &item, GoldBoxGame game)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = static_cast<std::uint8_t>(item.type);
    raw[47] = static_cast<std::uint8_t>(item.name1);
    raw[48] = static_cast<std::uint8_t>(item.name2);
    raw[49] = static_cast<std::uint8_t>(item.name3);
    raw[50] = static_cast<std::uint8_t>(item.plus);
    raw[51] = static_cast<std::uint8_t>(item.plus_save);
    raw[53] = static_cast<std::uint8_t>(item.hidden_names);
    raw[55] = static_cast<std::uint8_t>(item.weight & 255);
    raw[56] = static_cast<std::uint8_t>(item.weight >> 8);
    raw[57] = static_cast<std::uint8_t>(item.count);
    raw[58] = static_cast<std::uint8_t>(item.value & 255);
    raw[59] = static_cast<std::uint8_t>((item.value >> 8) & 255);
    for (unsigned n = 0; n < 3; ++n)
    {
        raw[60 + n] = static_cast<std::uint8_t>(item.effects[n]);
    }
    auto decoded = decode_items(raw, game);
    if (!decoded || decoded->size() != 1)
    {
        throw std::runtime_error("Generated treasure item is not a valid record");
    }
    return std::move(decoded->front());
}

ItemRecord generate_item(unsigned type, const DieRoller &roll, GoldBoxGame game)
{
    GeneratedItem item;
    item.type = type;
    std::optional<unsigned> preset;
    if ((type >= 1 && type <= shield) || type == original_item::arrows || type == bracers || type == ring_of_protection)
    {
        preset = enchant(item, roll);
    }
    else if (type == magic_user_scroll || type == cleric_scroll)
    {
        write_scroll(item, roll, game);
    }
    else if (type == gauntlets || type == type_67)
    {
        preset = 5;
    }
    else if (type == wand_a || type == wand_b)
    {
        preset = 4;
    }
    else if (type == type_89 || type == cloak)
    {
        preset = 1;
    }
    else if (type == potion)
    {
        preset = rolled(roll, 8) <= 5 ? 2 : 0;
    }
    if (preset)
    {
        const auto &p = presets[*preset];
        item.name1 = p.name1;
        item.name2 = p.name2;
        item.name3 = p.name3;
        item.plus = 1;
        item.plus_save = 1;
        item.weight = p.weight;
        item.count = 0;
        item.value = p.value;
        item.effects = p.effects;
    }
    return encoded(item, GoldBoxGame::pool_of_radiance);
}

// Secret of the Silver Blades' random treasure: its own odds (eclvm.pas,
// EclTreasure) and items (money.pas, GenerateRandomItem), by its item types
// and name words.
namespace secret
{
// Secret's item types the generator treats apart.
constexpr unsigned dart = 5, javelin = 7, quarrels = 12, staff_sling = 29, arrows = 30,
                   leather_armor = 31, ring_mail = 32, scale_mail = 33, chain_mail = 34,
                   banded_mail = 35, plate_mail = 36, shield = 37, magic_user_scroll = 39,
                   cleric_scroll = 40, potion = 47, bracers = 50, wand = 52,
                   giant_strength_potion = 53, ring_of_protection = 59, flail = 70, halberd = 71;

// Secret's name words the generator writes.
constexpr unsigned sling_word = 28, cleric_word = 38, scroll_word = 39, magic_user_word = 40,
                   ring_word = 46, mail_word = 47, armor_word = 48, protection_word = 49,
                   of_word = 90, one_spell_word = 100, ac_6_word = 107, plus_one_word = 111;

// A die's faces up to `up_to` give `type`.
struct Odds
{
    unsigned up_to, type;
};

unsigned pick(const DieRoller &roll, unsigned sides, std::span<const Odds> odds)
{
    const auto face = rolled(roll, sides);
    return std::ranges::find_if(odds,
                                [face](const Odds &odd)
                                {
                                    return face <= odd.up_to;
                                })
        ->type;
}

// Hammer, mace, flail, quarterstaff, staff sling.
constexpr std::array<Odds, 5> blunt{{{2, 6}, {6, 8}, {8, flail}, {9, 15}, {10, staff_sling}}};
constexpr std::array<Odds, 3> missiles{{{1, dart}, {2, quarrels}, {3, arrows}}};
// Javelin, long bow, composite long bow, short bow, composite short bow,
// sling, quarterstaff.
constexpr std::array<Odds, 7> launchers{
    {{3, javelin}, {6, 24}, {9, 22}, {12, 25}, {14, 23}, {17, 28}, {20, 15}}};
// Long, broad, scimitar, bastard, short and two-handed swords.
constexpr std::array<Odds, 6> swords{{{8, 18}, {13, 17}, {14, 13}, {15, 16}, {18, 19}, {20, 20}}};
// Battle axe, dagger, morning star, military pick, spear, halberd.
constexpr std::array<Odds, 6> hafted{{{1, 1}, {3, 4}, {5, 9}, {6, 10}, {7, 14}, {8, halberd}}};
constexpr std::array<Odds, 6> armor{{{3, leather_armor},
                                     {11, banded_mail},
                                     {16, plate_mail},
                                     {17, ring_mail},
                                     {18, scale_mail},
                                     {20, chain_mail}}};
constexpr std::array<Odds, 4> wonders{
    {{2, bracers}, {4, potion}, {5, wand}, {6, giant_strength_potion}}};

unsigned weapon_type(const DieRoller &roll)
{
    const auto kind = rolled(roll, 100);
    if (kind <= 20)
    {
        return pick(roll, 10, blunt);
    }
    if (kind <= 44)
    {
        return pick(roll, 3, missiles);
    }
    if (kind <= 60)
    {
        return pick(roll, 20, launchers);
    }
    return rolled(roll, 4) < 4 ? pick(roll, 20, swords) : pick(roll, 8, hafted);
}

unsigned item_type(const DieRoller &roll)
{
    const auto kind = rolled(roll, 100);
    if (kind <= 31)
    {
        return weapon_type(roll);
    }
    if (kind <= 62)
    {
        return magic_user_scroll;
    }
    if (kind <= 70)
    {
        return cleric_scroll;
    }
    if (kind <= 80)
    {
        return shield;
    }
    if (kind <= 85)
    {
        return ring_of_protection;
    }
    if (kind <= 95)
    {
        return pick(roll, 20, armor);
    }
    return pick(roll, 6, wonders);
}

// Preset records (randItemW): three name words, weight, value and three
// effects.
constexpr std::array<PresetItem, 7> presets{{{95, 94, 53, 1, 400, {3, 99, 0}},
                                             {80, 90, 53, 1, 550, {1, 59, 0}},
                                             {95, 90, 53, 1, 200, {1, 62, 0}},
                                             {92, 90, 53, 1, 225, {1, 57, 0}},
                                             {98, 90, 51, 1, 5500, {30, 65, 0}},
                                             {104, 90, 53, 1, 500, {1, 97, 0}},
                                             {88, 90, 7, 20, 1500, {1, 60, 0}}}};
constexpr std::size_t extra_healing = 0, giant_strength = 1, healing = 2, speed = 3,
                      magic_missiles = 4, invisibility = 5, lightning_javelin = 6;

// The spells a random scroll can hold, by level, as many of each level as
// the generator's die has faces (spellsByLevel, clericSpellsByLevel).
struct ScrollLevel
{
    unsigned faces;
    std::array<unsigned, 11> spells;
};

constexpr std::array<ScrollLevel, 7> magic_user_levels{
    {{10, {9, 10, 13, 16, 17, 19, 20, 14, 15, 12}},
     {7, {29, 30, 31, 32, 33, 34, 35}},
     {11, {45, 46, 48, 49, 50, 51, 52, 53, 54, 55, 47}},
     {10, {81, 82, 83, 84, 85, 86, 87, 88, 89, 100}},
     {4, {91, 92, 93, 94}},
     {5, {111, 112, 113, 114, 110}},
     {3, {115, 116, 117}}}};
constexpr std::array<ScrollLevel, 6> cleric_levels{{{8, {1, 2, 3, 4, 5, 6, 7, 8}},
                                                    {7, {22, 23, 24, 25, 26, 27, 28}},
                                                    {8, {37, 38, 39, 40, 46, 42, 43, 44}},
                                                    {6, {58, 66, 67, 68, 69, 70}},
                                                    {6, {71, 72, 73, 74, 75, 76}},
                                                    {2, {36, 56}}}};

// A weapon's or armor's plus (RandomBonus): +1 on a d10's 1-6, +2 on 7-9, +3
// on 10.
int random_plus(const DieRoller &roll)
{
    const auto face = rolled(roll, 10);
    return face <= 6 ? 1 : face <= 9 ? 2 : 3;
}

bool enchanted(unsigned type)
{
    return (type >= 1 && type <= shield) || type == bracers || type == ring_of_protection ||
           type == flail || type == halberd;
}

unsigned item_weight(unsigned type, unsigned &count)
{
    switch (type)
    {
    case 1:
    case 17:
        return 75;
    case 6:
    case 14:
    case 15:
    case 23:
    case 25:
    case shield:
    case staff_sling:
        return 50;
    case 9:
        return 125;
    case 8:
    case 16:
    case 24:
        return 100;
    case flail:
    case leather_armor:
        return 150;
    case halberd:
        return 175;
    case 4:
    case bracers:
        return 10;
    case dart:
        count = 20;
        return 5;
    case 10:
    case 18:
        return 60;
    case 22:
        return 80;
    case javelin:
        return 20;
    case 13:
        return 40;
    case 19:
        return 35;
    case 20:
    case ring_mail:
        return 250;
    case scale_mail:
        return 400;
    case chain_mail:
        return 300;
    case banded_mail:
        return 350;
    case plate_mail:
        return 450;
    case 28:
    case ring_of_protection:
        return 1;
    default:
        count = 20;
        return 4;
    }
}

unsigned value_per_plus(unsigned type)
{
    switch (type)
    {
    case dart:
    case quarrels:
    case arrows:
        return 50;
    case shield:
        return 1250;
    case ring_mail:
    case scale_mail:
    case bracers:
        return 1500;
    case chain_mail:
        return 1750;
    case banded_mail:
        return 2000;
    case plate_mail:
        return 2500;
    default:
        return 1000;
    }
}

// A weapon, armor, bracers or a ring of protection, with its plus; a javelin
// may be one of lightning instead. Champions of Krynn, whose generator Secret's
// grew from, names a staff sling by its own word alone (its money.pas,
// GenerateRandomItem).
std::optional<std::size_t> add_plus(GeneratedItem &item, const DieRoller &roll, GoldBoxGame game)
{
    std::optional<std::size_t> preset;
    item.plus = random_plus(roll);
    const auto plus_word = static_cast<unsigned>(item.plus) + plus_one_word - 1;
    if (item.type == staff_sling && game == GoldBoxGame::secret_of_the_silver_blades)
    {
        item.name3 = staff_sling;
        item.name2 = sling_word;
        item.name1 = plus_word;
        item.hidden_names = 4;
    }
    else if (item.type == leather_armor || (item.type >= ring_mail && item.type <= plate_mail))
    {
        item.name3 = item.type;
        item.name2 = item.type == leather_armor ? armor_word : mail_word;
        item.name1 = plus_word;
        item.hidden_names = 4;
    }
    else if (item.type == bracers)
    {
        item.plus = 4;
        item.name3 = bracers;
        item.name2 = of_word;
        item.name1 = ac_6_word;
    }
    else if (item.type == ring_of_protection)
    {
        item.plus = 1;
        item.plus_save = 1;
        item.name3 = ring_word;
        item.name2 = protection_word;
        item.name1 = plus_one_word;
    }
    else
    {
        if (item.type == javelin && rolled(roll, 5) == 5)
        {
            preset = lightning_javelin;
        }
        item.name3 = item.type;
        item.name2 = plus_word;
    }
    item.weight = item_weight(item.type, item.count);
    item.value = static_cast<unsigned>(item.plus) * value_per_plus(item.type);
    return preset;
}

// A scroll of d3 spells, each of a random level, worth 150 a level.
void write_spells(GeneratedItem &item, const DieRoller &roll)
{
    const bool magic_user = item.type == magic_user_scroll;
    const auto spells = rolled(roll, 3);
    item.name1 = spells + one_spell_word - 1;
    item.name2 = scroll_word;
    item.name3 = magic_user ? magic_user_word : cleric_word;
    item.plus = 1;
    item.weight = 25;
    // A magic-user's scroll hides its count of spells; a cleric's is known.
    item.hidden_names = magic_user ? 4 : 0;
    for (unsigned n = 0; n < spells; ++n)
    {
        const auto level = rolled(roll, magic_user ? 7 : 6);
        const auto &spell_level =
            magic_user ? magic_user_levels.at(level - 1) : cleric_levels.at(level - 1);
        item.effects[n] = spell_level.spells.at(rolled(roll, spell_level.faces) - 1);
        item.value += level * 150;
    }
}

std::optional<std::size_t> potion_preset(const DieRoller &roll)
{
    const auto face = rolled(roll, 8);
    return face <= 2 ? extra_healing : face <= 4 ? healing : face <= 6 ? speed : invisibility;
}

ItemRecord generate_item(unsigned type, const DieRoller &roll,
                         GoldBoxGame game = GoldBoxGame::secret_of_the_silver_blades)
{
    GeneratedItem item;
    item.type = type;
    std::optional<std::size_t> preset;
    if (enchanted(type))
    {
        preset = add_plus(item, roll, game);
    }
    else if (type == magic_user_scroll || type == cleric_scroll)
    {
        write_spells(item, roll);
    }
    else if (type == wand)
    {
        preset = magic_missiles;
    }
    else if (type == giant_strength_potion)
    {
        preset = giant_strength;
    }
    else if (type == potion)
    {
        preset = potion_preset(roll);
    }
    if (preset)
    {
        const auto &p = presets.at(*preset);
        item.name1 = p.name1;
        item.name2 = p.name2;
        item.name3 = p.name3;
        item.plus = 1;
        item.plus_save = 0;
        item.weight = p.weight;
        item.count = 0;
        item.value = p.value;
        item.effects = p.effects;
    }
    return encoded(item, game);
}
} // namespace secret

// Champions of Krynn's random treasure odds (eclvm.pas, EclTreasure), in the
// item types Secret's follow. random_treasure_items still rolls Curse's table
// for Champions; random_treasure_types reads these.
namespace champions
{
using secret::Odds;
using secret::pick;

// Dart, javelin, long bow, composite long bow, short bow, composite short
// bow, sling, staff sling, arrows.
constexpr std::array<Odds, 9> missiles{{{3, secret::dart},
                                        {5, secret::javelin},
                                        {8, 24},
                                        {10, 22},
                                        {12, 25},
                                        {14, 23},
                                        {16, 28},
                                        {18, secret::staff_sling},
                                        {20, secret::arrows}}};
// Battle axe, dagger, mace, military pick, spear, halberd.
constexpr std::array<Odds, 6> hafted{
    {{1, 1}, {3, 4}, {5, 8}, {6, 10}, {7, 14}, {8, secret::halberd}}};
constexpr std::array<Odds, 4> wonders{{{2, secret::bracers}, {4, 48}, {5, secret::wand}, {6, 53}}};

unsigned weapon_type(const DieRoller &roll)
{
    const auto kind = rolled(roll, 100);
    if (kind <= 10)
    {
        return pick(roll, 10, secret::blunt);
    }
    if (kind <= 25)
    {
        return pick(roll, 20, missiles);
    }
    return rolled(roll, 4) < 4 ? pick(roll, 20, secret::swords) : pick(roll, 8, hafted);
}

unsigned item_type(const DieRoller &roll)
{
    const auto kind = rolled(roll, 100);
    if (kind <= 20)
    {
        return weapon_type(roll);
    }
    if (kind <= 65)
    {
        return secret::magic_user_scroll;
    }
    if (kind <= 70)
    {
        return secret::cleric_scroll;
    }
    if (kind <= 80)
    {
        return secret::shield;
    }
    if (kind <= 85)
    {
        return secret::ring_of_protection;
    }
    if (kind <= 95)
    {
        return pick(roll, 20, secret::armor);
    }
    return pick(roll, 6, wonders);
}
} // namespace champions

// Every type a table of the dice gives, by trying each face of each die it
// rolls in turn.
std::set<unsigned> every_type(const std::function<unsigned(const DieRoller &)> &table)
{
    std::set<unsigned> types;
    std::vector<unsigned> faces, sides;
    do
    {
        std::size_t rolls = 0;
        const DieRoller next_face = [&](unsigned die)
        {
            if (rolls == faces.size())
            {
                faces.push_back(1);
                sides.push_back(die);
            }
            return faces[rolls++];
        };
        types.insert(table(next_face));
        faces.resize(rolls);
        sides.resize(rolls);
        while (!faces.empty() && faces.back() == sides.back())
        {
            faces.pop_back();
            sides.pop_back();
        }
        if (!faces.empty())
        {
            ++faces.back();
        }
    } while (!faces.empty());
    return types;
}

} // namespace

std::vector<ItemRecord> random_treasure_items(unsigned count, const DieRoller &roll,
                                              GoldBoxGame game, bool include_ammunition)
{
    if (count > 127)
    {
        throw std::runtime_error("Too many random treasure items");
    }
    // Secret rolls its own tables; the other games roll Curse's, in Pool of
    // Radiance's item types.
    const bool secret_tables = game == GoldBoxGame::secret_of_the_silver_blades;
    const auto table_game = secret_tables ? game : GoldBoxGame::pool_of_radiance;
    const auto roll_type = [&]
    {
        return secret_tables ? secret::item_type(roll) : random_item_type(roll);
    };
    std::vector<ItemRecord> items;
    for (unsigned n = 0; n < count; ++n)
    {
        auto type = roll_type();
        while (!include_ammunition && original_item::is_ammunition(table_game, static_cast<std::uint8_t>(type)))
        {
            type = roll_type();
        }
        items.push_back(secret_tables ? secret::generate_item(type, roll)
                                      : generate_item(type, roll, game));
    }
    return items;
}

const std::set<unsigned> &random_treasure_types(GoldBoxGame game)
{
    static const std::set<unsigned> none;
    static const auto curse = every_type(random_item_type);
    static const auto silver_blades = every_type(secret::item_type);
    static const auto krynn = every_type(champions::item_type);
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return curse;
    case GoldBoxGame::secret_of_the_silver_blades:
        return silver_blades;
    case GoldBoxGame::champions_of_krynn:
        return krynn;
    default:
        return none;
    }
}

ItemRecord plain_treasure_item(GoldBoxGame game, unsigned type)
{
    const DieRoller lowest = [](unsigned)
    {
        return 1u;
    };
    switch (game)
    {
    case GoldBoxGame::secret_of_the_silver_blades:
    case GoldBoxGame::champions_of_krynn:
        return secret::generate_item(type, lowest, game);
    default:
        return generate_item(type, lowest, game);
    }
}

std::vector<Equipment> random_treasure(GoldBoxGame game, unsigned count, const DieRoller &roll,
                                       std::span<const ItemTemplate> templates,
                                       std::span<const std::string> words, bool include_ammunition)
{
    std::vector<Equipment> treasure;
    for (auto &record : random_treasure_items(count, roll, game, include_ammunition))
    {
        Equipment item;
        if (!templates.empty())
        {
            if (record.type >= templates.size())
            {
                throw std::runtime_error("Missing item template for generated treasure");
            }
            item.base = templates[record.type];
        }
        item.bonuses = equipment_bonuses(record, item.base);
        // A game that names every item by its words (names_every_item) names
        // its treasure so, not by Pool of Radiance's type names.
        if (names_every_item(game) && !words.empty())
        {
            item.decoded_name = item_name(record, words);
            item.unidentified_name = item_name(record, words, record.hidden_name_words);
        }
        item.stored = std::move(record);
        treasure.push_back(std::move(item));
    }
    return treasure;
}
} // namespace opengold::por
