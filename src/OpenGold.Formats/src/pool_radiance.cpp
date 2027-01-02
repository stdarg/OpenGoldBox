#include "opengold/ua_formats.h"
#include "opengold/pool_radiance.h"
#include "opengold/curse_records.h"
#include "opengold/champions_records.h"
#include "opengold/death_knights_records.h"
#include "opengold/late_records.h"
#include "opengold/secret_records.h"
#include "opengold/little_endian.h"
#include "record_fields.h"

#include <algorithm>
#include <optional>
#include <string_view>
#include <utility>

namespace opengold::por
{
namespace
{
using format::copy_bytes;
using format::signed_byte;

// An item type's dice, in three consecutive bytes.
DamageDice damage(std::span<const std::uint8_t> b, std::size_t p)
{
    return {b[p], b[p + 1], signed_byte(b[p + 2])};
}

// Where a game's item types start in their file, how many bytes each takes and how many
// item words START.EXE names. Pools of Darkness, Treasures, Unlimited Adventures and Dark
// Queen (ITEMS.DAT) read the types from the file's first byte; Gateway's ITEMS.1 follows
// each type's 16 bytes with 8 the game never reads.
struct ItemLayout
{
    std::size_t header{}, stride{}, word_count{};
};

constexpr ItemLayout pool_item_layout{.header = 2, .stride = 16, .word_count = 255};

constexpr ItemLayout item_layout(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
    case GoldBoxGame::curse_of_the_azure_bonds:
        return pool_item_layout;
    case GoldBoxGame::secret_of_the_silver_blades:
        return {.header = 2, .stride = 16, .word_count = 123};
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return {.header = 2, .stride = 24, .word_count = 255};
    case GoldBoxGame::pools_of_darkness:
        return {.header = 0, .stride = 16, .word_count = 125};
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return {.header = 0, .stride = 16, .word_count = 181};
    case GoldBoxGame::unlimited_adventures:
        return {.header = 0, .stride = 16, .word_count = 255};
    case GoldBoxGame::champions_of_krynn:
        return {.header = 2, .stride = 16, .word_count = 123};
    case GoldBoxGame::death_knights_of_krynn:
        return {.header = 2, .stride = 16, .word_count = 125};
    case GoldBoxGame::dark_queen_of_krynn:
        return {.header = 0, .stride = 16, .word_count = 155};
    case GoldBoxGame::countdown_to_doomsday:
        return {.header = 2, .stride = 16, .word_count = 44};
    case GoldBoxGame::matrix_cubed:
        return {.header = 2, .stride = 16, .word_count = 45};
    }
    return pool_item_layout;
}

struct StringTable
{
    std::size_t start{}, slot{};
};

std::vector<std::uint8_t> pascal(std::string_view text)
{
    std::vector<std::uint8_t> bytes{static_cast<std::uint8_t>(text.size())};
    bytes.insert(bytes.end(), text.begin(), text.end());
    return bytes;
}

// START.EXE keeps each name table as Pascal strings in fixed-size slots. The tables have no
// header, so one is found by its first two entries; their distance is the slot size.
std::optional<StringTable> find_string_table(std::span<const std::uint8_t> image,
                                             std::string_view first, std::string_view second)
{
    const auto head = pascal(first), next = pascal(second);

    for (auto at = std::search(image.begin(), image.end(), head.begin(), head.end());
         at != image.end(); at = std::search(at + 1, image.end(), head.begin(), head.end()))
    {
        const auto start = static_cast<std::size_t>(at - image.begin());

        for (std::size_t slot = head.size(); slot <= 256 && start + slot < image.size(); ++slot)
        {
            const auto candidate = image.subspan(start + slot);

            if (candidate.size() >= next.size() &&
                std::equal(next.begin(), next.end(), candidate.begin()))
            {
                return StringTable{start, slot};
            }
        }
    }

    return std::nullopt;
}

// nullopt when the slot is outside the image or does not hold a printable string.
std::optional<std::string> slot_text(std::span<const std::uint8_t> image, const StringTable &table,
                                     std::size_t index)
{
    const auto offset = table.start + index * table.slot;

    if (offset + table.slot > image.size() || image[offset] >= table.slot)
    {
        return std::nullopt;
    }

    const auto text = image.subspan(offset + 1, image[offset]);

    if (!std::all_of(text.begin(), text.end(),
                     [](auto c)
                     {
                         return c >= 32 && c < 127;
                     }))
    {
        return std::nullopt;
    }

    return std::string(text.begin(), text.end());
}
} // namespace

std::optional<CharacterRecord> decode_character(std::span<const std::uint8_t> b)
{
    auto decoded = format::named_record(b, 285, GoldBoxGame::pool_of_radiance);
    if (!decoded)
    {
        return std::nullopt;
    }
    auto &c = *decoded;
    c.abilities = {b[16], b[17], b[18], b[19], b[20], b[21], b[22]};
    c.current_abilities = c.abilities;
    c.base_thac0 = 60 - b[45];
    c.base_armor_class = 60 - b[169];
    c.max_hit_points = b[50];
    c.rolled_hit_points = b[177];
    c.base_movement = b[114];
    c.base_attacks = format::base_attacks(b, 161);
    c.saves = format::saving_throws(b, 109);
    c.levels = format::class_levels(b, 150);
    c.race = b[46];
    c.character_class = b[47];
    c.age = format::read_u16(b, 48);
    c.gender = b[158];
    c.alignment = b[160];
    c.type = b[159];
    c.npc_flag = b[132];
    c.npc_treasure_share = b[133];
    c.icon_size_raw = b[108];
    c.attack_level = b[107];
    c.highest_level_raw = b[115];
    c.drained_levels = b[116];
    c.drained_hit_points = b[117];
    c.undead_level = b[118];
    copy_bytes(b, 119, c.thief_skills);
    c.spell_book.assign(b.begin() + 51, b.begin() + 51 + 55);
    c.memorized_spells.assign(b.begin() + 23, b.begin() + 23 + 21);
    std::copy_n(b.begin() + 178, 3, c.spell_slots[0].begin());
    std::copy_n(b.begin() + 181, 3, c.spell_slots[2].begin());
    c.spell_byte_44_raw = b[44];
    c.experience = format::read_u32(b, 172);
    c.base_xp_award = format::read_u16(b, 184);
    c.xp_per_hit_point = b[186];
    format::read_wealth(c, b, 136);
    c.strength_bonus_flag_raw = b[170];
    c.item_count = b[199];
    c.item_limit = b[176];
    c.hands_equipped = b[256];
    c.save_bonus = signed_byte(b[257]);
    c.encumbrance = format::read_u16(b, 258);
    format::read_fight_state(c, b, 268);
    return decoded;
}

std::optional<CharacterRecord> decode_character(std::span<const std::uint8_t> bytes,
                                                GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        return decode_character(bytes);
    case GoldBoxGame::curse_of_the_azure_bonds:
        return curse::decode_creature(bytes);
    case GoldBoxGame::secret_of_the_silver_blades:
        return secret::decode_creature(bytes);
    case GoldBoxGame::champions_of_krynn:
        return champions::decode_creature(bytes);
    case GoldBoxGame::death_knights_of_krynn:
        return death_knights::decode_creature(bytes);
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return late::decode_creature(bytes, game);
    case GoldBoxGame::gateway_to_the_savage_frontier:
    {
        // Gateway keeps Curse's 422-byte layout (docs/PROJECT-REFERENCE.md),
        // with the kinds of creature its effects test in byte 331
        // (creatureTypeFlags in its types.pas).
        auto creature = curse::decode_creature(bytes);
        if (creature)
        {
            creature->game = game;
            // An NPC's shares of a won fight's coins (postcbt.pas,
            // NpcTreasureShare, the low three bits of its modified byte).
            constexpr std::size_t treasure_share = 248;
            creature->npc_treasure_share = bytes[treasure_share];
            creature->creature_type_flags = bytes[331];
        }
        return creature;
    }
    default:
        return std::nullopt;
    }
}

std::optional<std::vector<ItemRecord>> decode_items(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() % format::named_item_size != 0)
    {
        return std::nullopt;
    }
    std::vector<ItemRecord> result;
    for (std::size_t p = 0; p < bytes.size(); p += format::named_item_size)
    {
        const auto b = bytes.subspan(p, format::named_item_size);
        if (b[0] > 45)
        {
            return std::nullopt;
        }
        ItemRecord item;
        copy_bytes(b, 0, item.raw);
        item.stored_name.assign(b.begin() + 1, b.begin() + 1 + b[0]);
        item.type = b[46];
        item.name_components = {b[47], b[48], b[49]};
        item.magic_bonus = signed_byte(b[50]);
        item.save_bonus = signed_byte(b[51]);
        item.readied_raw = b[52];
        item.hidden_name_words = b[53];
        item.cursed_raw = b[54];
        item.weight = format::read_u16(b, 55);
        item.stack_size = b[57];
        item.value = format::read_u16(b, 58);
        item.effect_codes = {b[60], b[61], b[62]};
        result.push_back(std::move(item));
    }
    return result;
}

std::optional<std::vector<ItemRecord>> decode_items(std::span<const std::uint8_t> bytes,
                                                    GoldBoxGame game)
{
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        return late::decode_items(bytes);
    }
    if (game == GoldBoxGame::pool_of_radiance || bytes.size() % format::named_item_size != 0)
    {
        return decode_items(bytes);
    }
    std::vector<std::uint8_t> nameless(bytes.begin(), bytes.end());
    for (std::size_t p = 0; p < nameless.size(); p += format::named_item_size)
    {
        nameless[p] = 0;
    }
    return decode_items(nameless);
}

std::optional<std::vector<EffectRecord>> decode_effects(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() % 9 != 0)
    {
        return std::nullopt;
    }
    std::vector<EffectRecord> result;
    for (std::size_t p = 0; p < bytes.size(); p += 9)
    {
        const auto b = bytes.subspan(p, 9);
        EffectRecord effect;
        copy_bytes(b, 0, effect.raw);
        effect.code = b[0];
        effect.duration_raw = format::read_u16(b, 1);
        effect.data = b[3];
        effect.table_flag = b[4];
        effect.next_pointer_raw = format::read_u32(b, 5);
        result.push_back(effect);
    }
    return result;
}

std::optional<std::vector<ItemTemplate>> decode_item_templates(std::span<const std::uint8_t> bytes)
{
    return decode_item_templates(bytes, GoldBoxGame::pool_of_radiance);
}

std::optional<std::vector<ItemTemplate>> decode_item_templates(std::span<const std::uint8_t> bytes,
                                                               GoldBoxGame game)
{
    const std::size_t header = item_layout(game).header;
    const std::size_t stride = item_layout(game).stride;
    if (bytes.size() < header + stride || (bytes.size() - header) % stride != 0 ||
        (bytes.size() - header) / stride > 256)
    {
        return std::nullopt;
    }
    std::vector<ItemTemplate> result;
    for (std::size_t p = header; p < bytes.size(); p += stride)
    {
        const auto b = bytes.subspan(p, 16);
        ItemTemplate item;
        copy_bytes(b, 0, item.raw);
        item.worn_location = b[0];
        item.hands = b[1];
        item.large_damage = damage(b, 2);
        item.rate_of_fire = b[5];
        item.protection_raw = b[6];
        item.damage_type = b[7];
        item.melee_flag = b[8];
        item.small_medium_damage = damage(b, 9);
        item.range = b[12];
        item.class_restrictions = b[13];
        item.properties = b[14];
        result.push_back(item);
    }
    return result;
}

std::optional<std::vector<std::string>> decode_item_words(std::span<const std::uint8_t> image)
{
    return decode_item_words(image, GoldBoxGame::pool_of_radiance);
}

std::optional<std::vector<std::string>> decode_item_words(std::span<const std::uint8_t> image,
                                                          GoldBoxGame game)
{
    const std::size_t count = item_layout(game).word_count;
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        return ua::decode_item_words(image, count);
    }
    // The Buck Rogers games' words are their weapons' and armor's (gdconsts.pas itemNameParts).
    const auto table = is_buck_rogers(game) ? find_string_table(image, "Knife", "Mono")
                                            : find_string_table(image, "Battle Axe", "Hand Axe");

    if (!table)
    {
        return std::nullopt;
    }

    std::vector<std::string> words{""};

    for (std::size_t index = 0; index < count; ++index)
    {
        auto text = slot_text(image, *table, index);

        if (!text)
        {
            return std::nullopt;
        }

        words.push_back(std::move(*text));
    }

    return words;
}

std::optional<std::vector<std::string>> decode_spell_names(std::span<const std::uint8_t> image)
{
    return decode_spell_names(image, GoldBoxGame::pool_of_radiance);
}

std::optional<std::vector<std::string>> decode_spell_names(std::span<const std::uint8_t> image,
                                                           GoldBoxGame game)
{
    const bool death_knights = game == GoldBoxGame::death_knights_of_krynn;
    const auto table = find_string_table(image, "Bless", death_knights ? "Barkskin" : "Curse");

    if (!table)
    {
        return std::nullopt;
    }

    // The table ends at the first slot without a name.
    std::vector<std::string> spells{""};

    for (std::size_t index = 0;; ++index)
    {
        if (death_knights && index == 114)
        {
            return spells;
        }
        auto text = slot_text(image, *table, index);
        if (!text)
        {
            return death_knights ? std::nullopt : std::optional{spells};
        }
        if (!death_knights && text->empty())
        {
            return spells;
        }

        spells.push_back(std::move(*text));
    }
}

std::string item_name(const ItemRecord &item, std::span<const std::string> words,
                      std::uint8_t hidden)
{
    std::string name;

    for (std::size_t n = item.name_components.size(); n-- > 0;)
    {
        const auto component = item.name_components[n];
        const auto mask = static_cast<std::uint8_t>(4 >> n);
        if (component == 0 || component >= words.size() || words[component].empty() ||
            (hidden & mask))
        {
            continue;
        }

        if (!name.empty())
        {
            name += ' ';
        }

        name += words[component];
    }

    return name;
}

namespace
{
constexpr std::string_view item_key_prefix = "original:";
constexpr std::string_view hex_digits = "0123456789abcdef";

// The value of one of hex_digits, or nothing for any other character. Worked out
// from the character: a key has two for each byte of its record, and searching
// the digits for every one cost more than the rest of reading it.
[[nodiscard]] constexpr std::optional<int> hex_value(char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }

    if (digit >= 'a' && digit <= 'f')
    {
        return digit - 'a' + 10;
    }

    return std::nullopt;
}
} // namespace

void ItemRecord::write_item_fields() noexcept
{
    raw[46] = type;
    std::ranges::copy(name_components, raw.begin() + 47);
    raw[50] = static_cast<std::uint8_t>(magic_bonus);
    raw[51] = static_cast<std::uint8_t>(save_bonus);
    raw[52] = readied_raw;
    raw[53] = hidden_name_words;
    raw[54] = cursed_raw;
    raw[55] = static_cast<std::uint8_t>(weight);
    raw[56] = static_cast<std::uint8_t>(weight >> 8);
    raw[57] = stack_size;
    raw[58] = static_cast<std::uint8_t>(value);
    raw[59] = static_cast<std::uint8_t>(value >> 8);
    std::ranges::copy(effect_codes, raw.begin() + 60);
}

std::string original_item_key(const ItemRecord &item)
{
    // Whether it is readied and how many there are, the inventory keeps.
    auto raw = item.raw;
    constexpr std::size_t readied_byte = 52, stack_byte = 57;
    raw[readied_byte] = 0;
    raw[stack_byte] = 0;
    // Sized once: every combat snapshot writes the key of each weapon in hand,
    // and an append for each digit costs more than writing it.
    std::string key(item_key_prefix.size() + 2 * raw.size(), '\0');
    auto out = std::ranges::copy(item_key_prefix, key.begin()).out;

    for (const auto byte : raw)
    {
        *out++ = hex_digits[byte >> 4];
        *out++ = hex_digits[byte & 0xF];
    }

    return key;
}

std::optional<ItemRecord> item_of_original_key(std::string_view key)
{
    if (!key.starts_with(item_key_prefix))
    {
        return std::nullopt;
    }
    key.remove_prefix(item_key_prefix.size());
    key = key.substr(0, key.find(':'));
    std::array<std::uint8_t, format::named_item_size> bytes{};
    if (key.size() != bytes.size() * 2)
    {
        return std::nullopt;
    }
    for (std::size_t n = 0; n < bytes.size(); ++n)
    {
        const auto high = hex_value(key[2 * n]);
        const auto low = hex_value(key[2 * n + 1]);

        if (!high || !low)
        {
            return std::nullopt;
        }

        bytes[n] = static_cast<std::uint8_t>(*high * 16 + *low);
    }
    const auto items = decode_items(bytes);
    if (!items || items->size() != 1)
    {
        return std::nullopt;
    }
    return items->front();
}

} // namespace opengold::por
