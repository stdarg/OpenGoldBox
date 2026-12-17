#pragma once

// Characters for the original rules' character sheet (issue 862), made as a
// saved character arrives in a game (CharacterRules::imported_draft), so a
// check names its levels, scores and Hit Points outright.
#include "opengold/campaign_party.h"
#include "opengold/original.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "opengold/pool_radiance.h"

#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace opengold::test
{
struct SheetCharacter
{
    std::string name{"Rowan"}, gender{"Female"};
    original::Race race{original::Race::human};
    original::Profession profession{original::Profession::fighter};
    original::Alignment alignment{original::Alignment::lawful_good};
    // Levels by class slot (original::ClassSlot).
    std::array<int, 8> levels{};
    // Strength, Dexterity, Constitution, Intelligence, Wisdom, Charisma.
    std::array<int, 6> scores{10, 10, 10, 10, 10, 10};
    int hit_points{10}, age{20};
    unsigned experience{};
    std::vector<int> known_spells;
    // A dual-class human's earlier class, and the level it changed at.
    std::array<int, 8> earlier_levels{};
    int level_at_class_change{};
    // Krynn's deity, robe and knightly order, by the record's numbers.
    int deity{}, robe_order{}, knight_order{};
};

// The character as its party's creation rules make it from a saved sheet.
[[nodiscard]] inline Character sheet_character(const CampaignParty &party,
                                               const SheetCharacter &wanted)
{
    rules::CharacterSheet source;
    source.identity = party.rule_module().identity();
    source.name = wanted.name;
    source.gender = wanted.gender;
    source.hit_points = wanted.hit_points;
    for (std::size_t at = 0; at < rules::all_abilities.size(); ++at)
    {
        const auto ability = rules::all_abilities[at];
        source.base[ability] = source.scores[ability] = wanted.scores[at];
    }
    source.original = rules::CharacterSheet::Original{};
    auto &numbers = *source.original;
    numbers.race = static_cast<int>(wanted.race);
    numbers.profession = static_cast<int>(wanted.profession);
    numbers.alignment = static_cast<int>(wanted.alignment);
    numbers.class_levels = wanted.levels;
    numbers.age = wanted.age;
    numbers.rolled_hit_points = wanted.hit_points;
    numbers.known_spells = wanted.known_spells;
    numbers.earlier_class_levels = wanted.earlier_levels;
    numbers.level_at_class_change = wanted.level_at_class_change;
    numbers.deity = wanted.deity;
    numbers.robe_order = wanted.robe_order;
    numbers.knight_order = wanted.knight_order;
    const auto draft = party.character_rules()->imported_draft(source, wanted.experience);
    if (!draft)
    {
        throw std::runtime_error("The rules make no such character");
    }
    return Character(*party.character_rules(), *draft, {});
}

// An item of a type of the game's ITEMS, with a magic plus, identified.
[[nodiscard]] inline por::Equipment sheet_item(const std::vector<por::ItemTemplate> &types,
                                               std::uint8_t type, int plus = 0)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = type;
    raw[50] = static_cast<std::uint8_t>(plus);
    por::Equipment item;
    item.stored = por::decode_items(raw)->front();
    item.base = types.at(type);
    return item;
}

// Gives the member an item and returns its inventory ID.
inline std::uint64_t give(CampaignParty &party, MemberId id, const por::Equipment &item)
{
    party.take_item(id, item);
    return party.member(id).character.inventory().items().back().id;
}

// Issue 862's illustrated character, as far as Pool of Radiance's data
// allows: an elven fighter / magic-user / thief of levels 4 / 4 / 5 with
// 11,250 experience, in leather armor with a short sword +1 readied and a
// long sword and a dagger carried.
inline constexpr std::array mira_spells{"magic_user:magic_missile", "magic_user:sleep",
                                        "magic_user:mirror_image", "magic_user:stinking_cloud"};

[[nodiscard]] inline SheetCharacter mira()
{
    SheetCharacter mira;
    mira.name = "Mira Nightfall";
    mira.race = original::Race::elf;
    mira.profession = original::Profession::fighter_magic_user_thief;
    mira.alignment = original::Alignment::chaotic_good;
    mira.levels[static_cast<std::size_t>(original::ClassSlot::fighter)] = 4;
    mira.levels[static_cast<std::size_t>(original::ClassSlot::magic_user)] = 4;
    mira.levels[static_cast<std::size_t>(original::ClassSlot::thief)] = 5;
    mira.scores = {16, 18, 14, 17, 12, 16};
    mira.hit_points = 24;
    mira.age = 180;
    mira.experience = 11'250;
    for (const auto *spell : mira_spells)
    {
        mira.known_spells.push_back(original::spell_number(spell).value());
    }
    return mira;
}

inline constexpr std::uint8_t pool_dagger = 8, pool_long_sword = 36, pool_short_sword = 37,
                              pool_leather_armor = 50, pool_shield = 59;

// Adds Mira to a Pool of Radiance party with her gear, and returns her.
inline MemberId add_mira(CampaignParty &party, const std::vector<por::ItemTemplate> &types)
{
    const auto id = party.add_pc(sheet_character(party, mira()));
    const auto armor = give(party, id, sheet_item(types, pool_leather_armor));
    const auto sword = give(party, id, sheet_item(types, pool_short_sword, 1));
    give(party, id, sheet_item(types, pool_long_sword));
    give(party, id, sheet_item(types, pool_dagger));
    party.equip(id, armor, rules::EquipmentOperation::equip);
    party.equip(id, sword, rules::EquipmentOperation::equip);
    // A day's rest memorizes two Magic Missiles and one of each other spell.
    if (!party.rest())
    {
        throw std::runtime_error("The party cannot rest");
    }
    party.choose_spells(
        id, {{},
             std::vector<std::string>{mira_spells[0], std::string(mira_spells[0]) + "#2",
                                      mira_spells[1], mira_spells[2], mira_spells[3]}});
    return id;
}
} // namespace opengold::test
