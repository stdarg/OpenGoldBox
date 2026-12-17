#include "opengold/ecl_party_host.h"
#include "opengold/item_key.h"
#include "opengold/coin_purse.h"
#include "opengold/original_combat.h"
#include "opengold/original_rules.h"
#include "opengold/original_game.h"
#include <algorithm>
#include <limits>
#include <array>
#include <cctype>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace opengold::por
{
namespace
{
// The original class groups whose THAC0 tables PARTY STRENGTH reads.
enum class AdndGroup
{
    fighter,
    cleric,
    magic_user,
    thief
};

// Takes the class's stable ID, not its label, which is presentation only.
AdndGroup adnd_group(std::string_view class_id)
{
    if (class_id == "cleric" || class_id == "druid" || class_id == "monk")
    {
        return AdndGroup::cleric;
    }
    if (class_id == "wizard" || class_id == "sorcerer" || class_id == "warlock")
    {
        return AdndGroup::magic_user;
    }
    if (class_id == "rogue" || class_id == "bard")
    {
        return AdndGroup::thief;
    }
    return AdndGroup::fighter;
}

// How many of the member's levels are in classes of the group: a multiclass
// character is each of its classes to the scripts (MULTI-1).
int group_levels(const PartyMember &m, AdndGroup group)
{
    const auto &taken = m.character.sheet().level_classes;
    return static_cast<int>(std::count_if(taken.begin(), taken.end(),
                                          [&](const std::string &id)
                                          {
                                              return adnd_group(id) == group;
                                          }));
}

// The Gold Box race code that scripts read at character byte 0x72 (coab
// Classes/Enums.cs Race; 7 is human). Species the original lacks are
// non-human people, as its half-orc, never monsters (code 0).
std::uint16_t adnd_race_code(std::string_view species_id)
{
    using Code = std::pair<std::string_view, unsigned>;
    // The original rules' half-elf is 4.
    static constexpr std::array<Code, 7> codes{{{"dwarf", 1},
                                                {"elf", 2},
                                                {"gnome", 3},
                                                {"half_elf", 4},
                                                {"halfling", 5},
                                                {"orc", 6},
                                                {"human", 7}}};
    const auto match = std::ranges::find(codes, species_id, &Code::first);
    return static_cast<std::uint16_t>(match == codes.end() ? 6 : match->second);
}

// The original's alignment codes, lawful good to chaotic evil (coab
// Player.alignment, record byte 0xD8): Valjevo's Temple of Bane reads them.
std::uint16_t adnd_alignment_code(std::string_view alignment)
{
    static constexpr std::array<std::string_view, 9> codes{
        "lawful_good",  "lawful_neutral", "lawful_evil",     "neutral_good", "neutral",
        "neutral_evil", "chaotic_good",   "chaotic_neutral", "chaotic_evil"};
    const auto match = std::ranges::find(codes, alignment);
    return static_cast<std::uint16_t>(match == codes.end() ? 4 : match - codes.begin());
}

// Gold Box THAC0 by level 1..12 (coab engine/ovr018.cs thac0_table, stored
// there as 60 - THAC0). Higher levels keep the level-12 value: the original
// table ends there and nothing is extrapolated.
int adnd_thac0(AdndGroup group, unsigned level)
{
    static constexpr std::array<std::array<int, 12>, 4> table{
        {{20, 20, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9},
         {20, 20, 20, 18, 18, 18, 16, 16, 16, 14, 14, 14},
         {21, 21, 21, 21, 21, 19, 19, 19, 19, 19, 17, 17},
         {20, 20, 20, 20, 19, 19, 19, 19, 16, 16, 16, 16}}};
    const auto row = static_cast<std::size_t>(group);
    return table[row][std::clamp(level, 1u, 12u) - 1];
}

// AD&D descending AC of worn armor (nearest original suit for SRD-only suits),
// or nullopt for items that are not armor. A shield improves AC by one.
std::optional<int> adnd_armor(std::string_view definition)
{
    static constexpr std::array<std::pair<std::string_view, int>, 12> suits{{{"padded", 8},
                                                                             {"leather", 8},
                                                                             {"studded_leather", 7},
                                                                             {"hide", 6},
                                                                             {"chain_shirt", 6},
                                                                             {"scale_mail", 6},
                                                                             {"breastplate", 5},
                                                                             {"half_plate", 4},
                                                                             {"ring_mail", 7},
                                                                             {"chain_mail", 5},
                                                                             {"splint", 4},
                                                                             {"plate", 3}}};
    const auto found = std::find_if(suits.begin(), suits.end(),
                                    [&](const auto &suit)
                                    {
                                        return suit.first == definition;
                                    });
    if (found == suits.end())
    {
        return std::nullopt;
    }
    return found->second;
}

// PARTY STRENGTH reads an equivalent AD&D character: THAC0 by class and level,
// AC from armor and shield worn, with original magic bonuses on equipped items.
struct AdndCombatValues
{
    int thac0{20}, armor_class{10};
};

AdndCombatValues adnd_combat_values(const PartyMember &m)
{
    AdndCombatValues values;
    // The best THAC0 of the member's classes, each at its own levels.
    values.thac0 = std::numeric_limits<int>::max();
    for (const auto group :
         {AdndGroup::fighter, AdndGroup::cleric, AdndGroup::thief, AdndGroup::magic_user})
    {
        if (const int levels = group_levels(m, group))
        {
            values.thac0 = std::min(values.thac0, adnd_thac0(group, static_cast<unsigned>(levels)));
        }
    }
    int weapon_bonus = 0;
    for (const auto equipped : m.equipped)
    {
        const auto item = m.character.inventory().find(equipped);
        if (!item)
        {
            throw std::runtime_error("Equipped item is missing");
        }
        const auto source = m.item_sources.find(equipped);
        const int magic = source == m.item_sources.end() ? 0 : source->second.stored.magic_bonus;
        // The magic comes from the original record; the key's base names the item.
        const auto definition = rules::base_item_key(item->get().definition_id);
        if (definition == "shield")
        {
            values.armor_class -= 1 + magic;
        }
        else if (const auto suit = adnd_armor(definition))
        {
            values.armor_class -= 10 - *suit + magic;
        }
        else if (const auto type = source == m.item_sources.end() ? 0 : source->second.stored.type;
                 type <= 47 || type == 73)
        {
            // Weapon types: a ring's or bracers' bonus is not a weapon's (MAGIC-4).
            weapon_bonus = std::max(weapon_bonus, magic);
        }
    }
    values.thac0 -= weapon_bonus;
    return values;
}
} // namespace

bool party_has_item(const CampaignParty &party, unsigned type)
{
    for (auto id : party.state().slots)
    {
        if (id)
        {
            for (const auto &item : party.member(id).character.inventory().items())
            {
                if (std::cmp_equal(item.original_type, type))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

bool has_ranger(const CampaignParty &party)
{
    return std::ranges::any_of(party.state().slots,
                               [&](MemberId id)
                               {
                                   if (!id)
                                   {
                                       return false;
                                   }
                                   const auto &taken =
                                       party.member(id).character.sheet().level_classes;
                                   return std::ranges::find(taken, "ranger") != taken.end();
                               });
}

namespace
{
// Whether the member was made under Pool of Radiance's original rules, whose
// record the scripts below read as the original's own.
bool pool_original(const rules::CharacterSheet &sheet)
{
    return sheet.original && original::game_of(sheet.identity) == GoldBoxGame::pool_of_radiance;
}

// A member's share of PARTY STRENGTH under the original rules, the original's
// own (eclvm.pas, EclPartyStrength): cleric level x 4, magic-user level x 8,
// current Hit Points, 5 per point of Armor Class below 0 and 5 per point of
// THAC0 below 21, as the member stands with its gear, over 10. The dead count
// too, as the original's party list holds them.
unsigned original_strength_share(const CampaignParty &party, MemberId id)
{
    const auto &m = party.member(id);
    const auto &levels = m.character.sheet().original->class_levels;
    const auto numbers = original::Combatant::decode(party.profile(id).data);
    if (!numbers)
    {
        throw std::runtime_error("An original-rules member has no fighting numbers");
    }
    const int cleric_levels = levels[static_cast<std::size_t>(original::ClassSlot::cleric)];
    const int magic_user_levels = levels[static_cast<std::size_t>(original::ClassSlot::magic_user)];
    const int share = cleric_levels * 4 + std::max(0, m.vitals.hit_points) +
                      5 * std::max(0, -numbers->armor_class) +
                      5 * std::max(0, 21 - numbers->thac0) + magic_user_levels * 8;
    return static_cast<unsigned>(share / 10);
}
} // namespace

unsigned party_strength(const CampaignParty &party)
{
    unsigned result = 0;
    for (auto id : party.state().slots)
    {
        if (id)
        {
            const auto &m = party.member(id);
            if (pool_original(m.character.sheet()))
            {
                result += original_strength_share(party, id);
                continue;
            }
            if (m.vitals.dead)
            {
                continue;
            }
            // The original per-member term (coab CMD_PartyStrength): Cleric level x 4,
            // magic-user level x 8, current HP, 5 per point of AC below 0 and
            // 5 per point of THAC0 below 21.
            const auto adnd = adnd_combat_values(m);
            const auto &sheet = m.character.sheet();
            const auto &taken = sheet.level_classes;
            const int cleric_levels =
                static_cast<int>(std::count(taken.begin(), taken.end(), std::string("cleric")));
            const int magic_user_levels = group_levels(m, AdndGroup::magic_user);
            result +=
                static_cast<unsigned>(cleric_levels * 4 + m.vitals.hit_points +
                                      5 * std::max(0, -adnd.armor_class) +
                                      5 * std::max(0, 21 - adnd.thac0) + magic_user_levels * 8) /
                10;
        }
    }
    return result & 255;
}

namespace
{
// The record's thief skills, eight bytes from 0xA5 in the original's order
// (pick pockets, open locks, find/remove traps, ...; eclmenu.pas
// SpecialReadZ1).
constexpr unsigned first_thief_skill_field = 0xA5, last_thief_skill_field = 0xAC;

// A thief's skill under Pool of Radiance's original rules, as the record's
// byte `field` holds it. Kovel Mansion's lock reads pick pockets (ECL3:14
// 0x9F91), an obvious bug, so 0xA5 holds open locks (DEVIATIONS.md).
unsigned original_thief_skill(const rules::CharacterSheet &sheet, unsigned field)
{
    auto skill = static_cast<original::ThiefSkill>(field - first_thief_skill_field);
    if (skill == original::ThiefSkill::pick_pockets)
    {
        skill = original::ThiefSkill::open_locks;
    }
    return static_cast<unsigned>(
        std::max(original::skill_chance(sheet.original->thief_skills, skill), 0));
}

// A member's thief skill as the character record's byte `field` holds it.
// Otherwise picking a lock (0xA5, which Kovel Mansion's locks read) and
// finding or removing traps (0xA7) are Thieves' Tools checks, climbing walls
// (0xAB) an Athletics check.
unsigned thief_skill(const CampaignParty &party, MemberId id, unsigned field)
{
    if (const auto &sheet = party.member(id).character.sheet(); pool_original(sheet))
    {
        return original_thief_skill(sheet, field);
    }
    switch (field)
    {
    case 0xA5:
    case 0xA7:
        return party.thieves_tools_chance(id);
    case 0xAB:
        return party.climbing_chance(id);
    default:
        throw std::runtime_error("Unsupported thief skill " + std::to_string(field));
    }
}

// A member's thief skill at Secret's or Curse's record byte `field` (A5h to
// ACh), picking pockets first: the skill its sheet's original numbers hold, 0
// for one with none.
unsigned record_thief_skill(const CampaignParty &party, MemberId id, std::ptrdiff_t field)
{
    const auto &sheet = party.member(id).character.sheet();
    if (!sheet.original)
    {
        return 0;
    }
    return static_cast<unsigned>(
        std::max(sheet.original->thief_skills.at(static_cast<std::size_t>(field - 0xA5)), 0));
}

} // namespace

// Characters under the original rules (and every Death Knights character)
// have the original's own figure, five feet a point; an SRD character's 30
// feet are the original's ordinary 12.
unsigned member_movement(const CampaignParty &party, MemberId id)
{
    const auto &m = party.member(id);
    const auto &sheet = m.character.sheet();
    if (pool_original(sheet) && !m.vitals.dead &&
        m.vitals.description == original::animated_description)
        return 6;
    const bool original_figure =
        sheet.original || original::game_of(sheet.identity) == GoldBoxGame::death_knights_of_krynn;
    return m.vitals.dead || m.vitals.hit_points == 0
               ? 0
               : party.profile(id).movement_feet * (original_figure ? 1 : 2) / 5;
}

namespace
{

// A member's race by Secret's numbers (elf 1, half-elf 2, dwarf 3, gnome 4,
// halfling 5, human 6); 0 for one not made under the original rules.
unsigned secret_race(const rules::CharacterSheet &sheet)
{
    if (!sheet.original)
    {
        return 0;
    }
    if (krynn_game(original::game_of(sheet.identity)))
    {
        return original::record_race(static_cast<original::Race>(sheet.original->race),
                                     original::game_of(sheet.identity));
    }
    switch (static_cast<original::Race>(sheet.original->race))
    {
    case original::Race::elf:
        return 1;
    case original::Race::half_elf:
        return 2;
    case original::Race::dwarf:
        return 3;
    case original::Race::gnome:
        return 4;
    case original::Race::halfling:
        return 5;
    case original::Race::human:
        return 6;
    default:
        return 0;
    }
}

// Secret's class level fields (EclCheckParty): magic-user, cleric, thief,
// fighter, then paladin and ranger; 0xCD and 0xCE name none.
std::optional<original::ClassSlot> secret_level_class(unsigned field)
{
    using original::ClassSlot;
    switch (field)
    {
    case 0xC9:
        return ClassSlot::magic_user;
    case 0xCA:
        return ClassSlot::cleric;
    case 0xCB:
        return ClassSlot::thief;
    case 0xCC:
        return ClassSlot::fighter;
    case 0xCF:
        return ClassSlot::paladin;
    case 0xD0:
        return ClassSlot::ranger;
    default:
        return std::nullopt;
    }
}

// Secret's own CHECK PARTY fields over every member: whether one is of a
// race; Charisma's lowest, highest and average; a class's lowest and highest
// level of those at least `effect`, and its average over all.
std::optional<std::array<unsigned, 4>> secret_check_party(const CampaignParty &party,
                                                          unsigned field, unsigned effect)
{
    constexpr unsigned race_field = 0x72, charisma_field = 0x19;
    const auto level_class = secret_level_class(field);
    if (field != race_field && field != charisma_field && !level_class)
    {
        return std::nullopt;
    }
    unsigned count = 0, low = 255, high = 0, total = 0, found = 0;
    for (const auto id : party.state().slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &sheet = party.member(id).character.sheet();
        ++count;
        if (field == race_field)
        {
            found = found || secret_race(sheet) == effect;
            continue;
        }
        const unsigned value =
            field == charisma_field
                ? static_cast<unsigned>(party.reaction_charisma(id))
                : static_cast<unsigned>(sheet.original ? sheet.original->class_levels.at(
                                                             static_cast<std::size_t>(*level_class))
                                                       : 0);
        total += value;
        if (level_class && value < effect)
        {
            continue;
        }
        low = std::min(low, value);
        high = std::max(high, value);
    }
    if (field == race_field)
    {
        return std::array<unsigned, 4>{255, 0, 0, found};
    }
    return std::array<unsigned, 4>{low, high, count ? total / count : 0, 0};
}

} // namespace

std::array<unsigned, 4> check_party(const CampaignParty &party, EclAddress attribute,
                                    unsigned effect, GoldBoxGame game)
{
    // The original's effect 19 is Find Traps, which Kovel Mansion's traps ask
    // about (ECL3:14 0xB3B4).
    constexpr unsigned find_traps_effect = 19;
    if (attribute == EclAddress{0})
    {
        if (effect != find_traps_effect)
        {
            throw std::runtime_error("Unsupported CHECK PARTY effect " + std::to_string(effect));
        }
        return {0, 0, 0, party.finding_traps() ? 1U : 0U};
    }
    const auto field = attribute.location - ecl_character_record.location;
    if (game == GoldBoxGame::secret_of_the_silver_blades || krynn_game(game))
    {
        if (const auto values = secret_check_party(party, static_cast<unsigned>(field), effect))
        {
            return *values;
        }
    }
    // Secret's and Curse's thief skill fields are their record's eight skills,
    // from Pick Pockets at A5h (EclCheckParty): A7h is Find/Remove Traps; the
    // Zhentil Keep pickpocket asks for A5h (ECL4:32 0x8A42).
    const bool record_skill = (game == GoldBoxGame::secret_of_the_silver_blades ||
                               game == GoldBoxGame::curse_of_the_azure_bonds) &&
                              field >= 0xA5 && field <= 0xAC;
    const bool movement = attribute == EclAddress{0x6C1B} || (krynn_game(game) && field == 0x9F);
    if (effect || (!movement && (std::cmp_less(field, first_thief_skill_field) ||
                                 std::cmp_greater(field, last_thief_skill_field))))
    {
        throw std::runtime_error("Unsupported CHECK PARTY attribute/effect conversion");
    }
    unsigned count = 0, low = 255, high = 0, total = 0;
    for (auto id : party.state().slots)
    {
        if (id)
        {
            const unsigned value = movement       ? member_movement(party, id)
                                   : record_skill ? record_thief_skill(party, id, field)
                                                  : thief_skill(party, id, field);
            low = std::min(low, value);
            high = std::max(high, value);
            total += value;
            ++count;
        }
    }
    if (!count)
    {
        return {};
    }
    // The fourth output is not recoverable from the scripts for movement; the
    // Slums' Run after a parley compares it with the monsters' speed, as the
    // encounter menu's Flee compares the slowest member, so it is the slowest
    // member too. For a thief skill the original leaves it 0.
    return {low, high, total / count, movement ? low : 0};
}

unsigned reaction_score(int charisma)
{
    // The original reads this table for Charisma 3 to 18 (and 25); a
    // Charisma above 18 keeps 18's score.
    static constexpr std::array<unsigned, 16> by_charisma{0,  5,  10, 15, 20, 25, 25, 25,
                                                          25, 25, 30, 35, 40, 50, 55, 60};
    return by_charisma[static_cast<std::size_t>(std::clamp(charisma, 3, 18) - 3)];
}

EclHostReply party_character_reply(const CampaignParty &party, PartySlot slot)
{
    if (slot.index > ecl_scanned_slots)
    {
        throw std::runtime_error("Invalid ECL party position");
    }
    std::array<std::uint16_t, 285> fields{};
    EclHostReply reply;
    if (const auto id = slot.index < 8 ? party.state().slots[slot.index] : MemberId{})
    {
        const auto &m = party.member(id);
        const auto &sheet = m.character.sheet();
        const auto &name = sheet.name;
        // The original keeps names in capitals, as its scripts compare them
        // (Skullcrusher's search, ECL4:2 0xAAA5).
        for (std::size_t n = 0; n < name.size() && n < 15; ++n)
        {
            fields[n] =
                static_cast<unsigned char>(std::toupper(static_cast<unsigned char>(name[n])));
        }
        fields[0x18] = static_cast<std::uint16_t>(sheet.scores[rules::Ability::constitution]);
        fields[0x72] = adnd_race_code(m.character.creation_data().race);
        fields[0xD8] = adnd_alignment_code(m.character.creation_data().alignment);
        // The thief skills: Kovel Mansion's lock and traps roll picking a
        // lock and removing traps (ECL3:14 0x9F91, 0xB3A2), the Cadorna
        // Textile House's dry well climbing walls (ECL4:2 0xACC5). Only Pool
        // of Radiance's original rules have all eight.
        for (const auto field : pool_original(sheet) ? std::vector<unsigned>{0xA5, 0xA6, 0xA7, 0xA8,
                                                                             0xA9, 0xAA, 0xAB, 0xAC}
                                                     : std::vector<unsigned>{0xA5, 0xA7, 0xAB})
        {
            fields[field] = static_cast<std::uint16_t>(thief_skill(party, id, field));
        }
        // The petrification save, which Valjevo Castle's trap door rolls
        // (ECL5:7 0x9C5D): the member is stoned when its d20 is below it.
        // Under the SRD rules the glance is a Constitution save against the
        // Medusa's DC 13 (CASTLE-1), so the d20 must reach 13 less the
        // member's bonus.
        if (pool_original(sheet))
        {
            fields[0x9B] = static_cast<std::uint16_t>(sheet.original->saving_throws[1]);
        }
        else if (const auto bonus = party.saving_throw_bonus(id, rules::Ability::constitution))
        {
            constexpr int trap_door_dc = 13, highest_roll = 20;
            fields[0x9B] =
                static_cast<std::uint16_t>(std::clamp(trap_door_dc - *bonus, 0, highest_roll + 1));
        }
        // The current movement, which the castle's well slows a swimmer by
        // (ECL5:3 0xAEF9).
        fields[0x11B] = static_cast<std::uint16_t>(member_movement(party, id));
        // The high bit of the control byte marks a companion (coab's
        // control_morale, NPC_Base 0x80); the Temple of Bane looks for it
        // before Dirten takes his leave (ECL1:24 0xAC5D).
        fields[0xB8] = m.npc_source.empty() ? 0 : 0x80;
        if (pool_original(sheet) && m.vitals.description == original::animated_description)
        {
            const auto profile = original::Combatant::decode(m.vitals.resources);
            if (profile)
                fields[0xB8] = static_cast<std::uint16_t>(profile->morale);
            fields[0x10C] = 0x80; // Pool SpecialReadZ1: an allied computer-controlled member.
        }
        fields[0x100] = m.vitals.dead ? 0 : 1;
        fields[0x119] = static_cast<std::uint16_t>(m.vitals.hit_points);
        const auto coins = party.uses_personal_wealth()
                               ? m.personal_wealth
                               : script_coins(party.state().wealth, party.coin_rates());
        for (unsigned n = 0; n < 7; ++n)
        {
            fields[ecl_coin_addresses[n].location - ecl_character_record.location] =
                static_cast<std::uint16_t>(std::min(coins[n], script_coin_limit));
        }
    }
    for (unsigned n = 0; n < fields.size(); ++n)
    {
        reply.writes.push_back(
            {EclAddress(static_cast<std::uint16_t>(ecl_character_record.location + n)), fields[n]});
    }
    reply.writes.push_back({EclAddress{0x6DB1}, static_cast<std::uint16_t>(slot.index)});
    reply.writes.push_back({EclAddress{0x6DB4}, static_cast<std::uint16_t>(slot.index)});
    return reply;
}
} // namespace opengold::por
