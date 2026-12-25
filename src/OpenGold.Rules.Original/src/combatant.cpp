#include "opengold/original_combat.h"
#include "combat_session_impl.h"
#include "opengold/character_rules.h"
#include "opengold/original_game.h"
#include "opengold/buck_rogers_combat.h"
#include "champions_rules.h"
#include "death_knights_effects.h"
#include "dark_queen_effects.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "opengold/secret_records.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace opengold::original
{
// A creature's Strength again (fxengine.pas, RecalcAbility): its own, less
// what a disease has wasted, or the best its Enlarge and Strength effects
// give; a change moves its blows' to-hit and damage when they take Strength.
void recalculate_combat_strength(Combatant &n, GoldBoxGame game)
{
    constexpr int enlarged = 12, strengthened = 38;
    int base = n.natural_strength, exceptional = n.natural_exceptional_strength;
    if (const auto wasted = std::ranges::find(n.effects, strength_wasted, &Effect::code);
        wasted != n.effects.end() && wasted->strength > 0)
    {
        base = std::max(3, base - wasted->strength);
        exceptional = 0;
    }
    for (const auto &e : n.effects)
    {
        if (e.code != enlarged && e.code != strengthened &&
            !(game == GoldBoxGame::dark_queen_of_krynn && e.code == 113))
        {
            continue;
        }
        const auto [given, given_exceptional] = strength_of_code(e.strength);
        if (stronger_than(given, given_exceptional, base, exceptional))
        {
            base = given;
            exceptional = given_exceptional;
        }
    }
    if (n.strength_counts)
    {
        n.thac0 += strength_to_hit_bonus(n.strength, n.exceptional_strength) -
                   strength_to_hit_bonus(base, exceptional);
        const int more_damage = strength_damage_bonus(base, exceptional) -
                                strength_damage_bonus(n.strength, n.exceptional_strength);
        n.attacks[0].modifier += more_damage;
        if (n.large_attack)
        {
            n.large_attack->modifier += more_damage;
        }
    }
    n.strength = base;
    n.exceptional_strength = exceptional;
}

namespace
{

constexpr std::string_view profile_format = "combatant14";
constexpr std::string_view native_profile_format = "combatant15";
constexpr std::string_view imported_profile_format = "combatant16";
constexpr std::string_view imported_progression_format = "combatant17";

int effect_flags(const Effect &effect)
{
    return static_cast<int>(effect.on_remove) + 2 * effect.saved_native_id;
}

std::vector<int> numbers_of(const Combatant &c)
{
    std::vector<int> numbers;
    // Room for the fixed numbers and the lists most combatants carry, so that
    // growing the vector is rare.
    numbers.reserve(256);
    numbers.insert(numbers.end(), {c.thac0, c.armor_class, c.rear_armor_class, c.hit_points,
                                   c.max_hit_points, c.movement});
    for (const auto &attack : c.attacks)
    {
        numbers.insert(numbers.end(),
                       {attack.rate_per_two_rounds, attack.dice, attack.sides, attack.modifier});
    }
    numbers.insert(numbers.end(), c.saving_throws.begin(), c.saving_throws.end());
    numbers.insert(numbers.end(), {c.level, c.attack_level, c.initiative_bonus,
                                   static_cast<int>(c.morale), c.intelligence, c.thief_level,
                                   c.backstabs ? 1 : 0, c.large ? 1 : 0, c.large_attack ? 1 : 0});
    const auto large = c.large_attack.value_or(AttackForm{});
    numbers.insert(numbers.end(), {large.dice, large.sides, large.modifier});
    const auto missile = c.missile.value_or(Missile{});
    const auto &after = missile.empty_handed_attack;
    numbers.insert(numbers.end(),
                   {c.missile ? 1 : 0, missile.range, missile.rate_per_two_rounds,
                    missile.thrown ? 1 : 0, missile.throwable ? 1 : 0, missile.loaded ? 1 : 0,
                    missile.needs_no_ammunition ? 1 : 0, missile.quantity,
                    missile.empty_handed_thac0, after.rate_per_two_rounds, after.dice, after.sides,
                    after.modifier, missile.empty_handed_backstabs ? 1 : 0});
    numbers.insert(numbers.end(), c.class_levels.begin(), c.class_levels.end());
    numbers.insert(numbers.end(), {c.strength,
                                   c.exceptional_strength,
                                   c.natural_strength,
                                   c.natural_exceptional_strength,
                                   c.strength_counts ? 1 : 0,
                                   c.undead_level,
                                   c.constitution,
                                   c.alignment,
                                   c.creature_type,
                                   c.kin,
                                   c.traits,
                                   c.magic_resistance,
                                   c.race,
                                   c.striker ? 1 : 0,
                                   c.striker ? c.striker->plus : 0,
                                   c.striker && c.striker->silver ? 1 : 0,
                                   c.striker ? c.striker->weapon_class : 0,
                                   (c.striker && c.striker->banishing ? 1 : 0) |
                                       (c.striker && c.striker->blessed_bolt ? 2 : 0) |
                                       (c.striker && c.striker->thrown ? 4 : 0),
                                   c.weapon_type,
                                   c.wards_gaze ? 1 : 0,
                                   c.mirror ? 1 : 0,
                                   c.save_bonus,
                                   static_cast<int>(c.effects.size())});
    for (const auto &effect : c.effects)
    {
        numbers.insert(numbers.end(),
                       {effect.code, effect.minutes, effect.strength, effect_flags(effect)});
    }
    numbers.push_back(static_cast<int>(c.spells.size()));
    for (const int number : c.spells)
    {
        numbers.push_back(c.kit_spell_table ? kit_saved_spell(number, false, true) : number);
    }
    numbers.push_back(static_cast<int>(c.items.size()));
    for (const auto &item : c.items)
    {
        const auto stored = [&](int id)
        {
            return c.kit_spell_table ? kit_saved_spell(id, !item.scroll, true) : id;
        };
        numbers.insert(numbers.end(),
                       {item.ordinal, item.readied ? 1 : 0, item.scroll ? 1 : 0, item.slot,
                        item.identified ? 1 : 0, stored(item.spells[0]), stored(item.spells[1]),
                        stored(item.spells[2]), item.charges, item.quantity});
    }
    if (c.native_progression)
    {
        const auto &p = *c.native_progression;
        numbers.insert(numbers.end(),
                       {p.profession, p.race, p.knight_order, p.female ? 1 : 0, p.rolled_hit_points,
                        p.previous_max_hit_points, static_cast<int>(p.experience),
                        static_cast<int>(p.previous_experience), p.deity, p.robe_order, p.wisdom});
        numbers.insert(numbers.end(), p.peak_class_levels.begin(), p.peak_class_levels.end());
        numbers.push_back(static_cast<int>(p.drains.size()));
        for (const auto &d : p.drains)
        {
            numbers.insert(numbers.end(),
                           {static_cast<int>(d.slot), d.hit_points, d.rolled_hit_points,
                            static_cast<int>(d.experience), d.dead ? 1 : 0, d.before_level,
                            static_cast<int>(d.previous_experience), d.previous_max_hit_points});
        }
    }
    return numbers;
}

} // namespace

std::string Combatant::encode() const
{
    // Every combat snapshot encodes every combatant, so no number gets a
    // string of its own.
    const auto numbers = numbers_of(*this);
    const bool imported = std::ranges::any_of(effects,
                                              [](const Effect &e)
                                              {
                                                  return e.saved_native_id != 0;
                                              });
    std::string text(native_progression
                         ? (imported ? imported_progression_format : native_profile_format)
                         : (imported ? imported_profile_format : profile_format));
    // A space and the widest int ("-2147483648").
    constexpr std::size_t widest_number = 12;
    text.reserve(text.size() + numbers.size() * 4);
    std::array<char, widest_number> digits{' '};
    for (const auto number : numbers)
    {
        const auto end =
            std::to_chars(digits.data() + 1, digits.data() + digits.size(), number).ptr;
        text.append(digits.data(), end);
    }
    return text;
}

std::optional<Combatant> Combatant::decode(std::string_view data, std::optional<GoldBoxGame> game)
{
    const bool imported =
        data.starts_with(imported_profile_format) || data.starts_with(imported_progression_format);
    const bool native =
        data.starts_with(native_profile_format) || data.starts_with(imported_progression_format);
    if (!imported && !native && !data.starts_with(profile_format))
    {
        return std::nullopt;
    }
    std::vector<int> numbers;
    auto rest = data.substr(profile_format.size());
    while (!rest.empty())
    {
        if (rest.front() != ' ')
        {
            return std::nullopt;
        }
        rest.remove_prefix(1);
        int value{};
        const auto [end, error] = std::from_chars(rest.data(), rest.data() + rest.size(), value);
        if (error != std::errc{})
        {
            return std::nullopt;
        }
        numbers.push_back(value);
        rest.remove_prefix(static_cast<std::size_t>(end - rest.data()));
    }
    // The fixed numbers ending with the effects' count, four for each effect,
    // the spells' count and a number for each spell, then the items' count and
    // ten for each item.
    const auto fixed = numbers_of(Combatant{}).size() - 2;
    std::size_t at = fixed;
    for (const std::size_t width : {std::size_t{4}, std::size_t{1}, std::size_t{10}})
    {
        if (numbers.size() < at || numbers[at - 1] < 0)
        {
            return std::nullopt;
        }
        at += static_cast<std::size_t>(numbers[at - 1]) * width + 1;
    }
    const auto base_end = at - 1;
    if ((!native && numbers.size() != base_end) ||
        (native &&
         (numbers.size() < base_end + 20 || numbers[base_end + 19] < 0 ||
          numbers[base_end + 19] > 512 ||
          numbers.size() != base_end + 20 + 8 * static_cast<std::size_t>(numbers[base_end + 19]))))
    {
        return std::nullopt;
    }
    Combatant c;
    auto next = numbers.begin();
    for (auto *field : {&c.thac0, &c.armor_class, &c.rear_armor_class, &c.hit_points,
                        &c.max_hit_points, &c.movement})
    {
        *field = *next++;
    }
    for (auto &attack : c.attacks)
    {
        attack = {next[0], next[1], next[2], next[3]};
        next += 4;
    }
    std::copy_n(next, c.saving_throws.size(), c.saving_throws.begin());
    next += static_cast<std::ptrdiff_t>(c.saving_throws.size());
    c.level = *next++;
    c.attack_level = *next++;
    c.initiative_bonus = *next++;
    c.morale = static_cast<unsigned>(*next++);
    c.intelligence = *next++;
    c.thief_level = *next++;
    c.backstabs = *next++ != 0;
    c.large = *next++ != 0;
    const bool large_attack = *next++ != 0;
    if (large_attack)
    {
        c.large_attack = AttackForm{c.attacks[0].rate_per_two_rounds, next[0], next[1], next[2]};
    }
    next += 3;
    if (*next++ != 0)
    {
        Missile m;
        m.range = next[0];
        m.rate_per_two_rounds = next[1];
        m.thrown = next[2] != 0;
        m.throwable = next[3] != 0;
        m.loaded = next[4] != 0;
        m.needs_no_ammunition = next[5] != 0;
        m.quantity = next[6];
        m.empty_handed_thac0 = next[7];
        m.empty_handed_attack = {next[8], next[9], next[10], next[11]};
        m.empty_handed_backstabs = next[12] != 0;
        if (m.range < 1 || m.rate_per_two_rounds < 2 || m.quantity < 0)
        {
            return std::nullopt;
        }
        c.missile = m;
    }
    next += 13;
    for (auto &level : c.class_levels)
    {
        level = *next++;
        if (level < 0)
        {
            return std::nullopt;
        }
    }
    c.strength = *next++;
    c.exceptional_strength = *next++;
    c.natural_strength = *next++;
    c.natural_exceptional_strength = *next++;
    c.strength_counts = *next++ != 0;
    c.undead_level = *next++;
    c.constitution = *next++;
    c.alignment = *next++;
    c.creature_type = *next++;
    c.kin = *next++;
    c.traits = *next++;
    c.magic_resistance = *next++;
    c.race = *next++;
    if (*next++ != 0)
    {
        c.striker = StrikingItem{
            next[0],           next[1] != 0, next[2], (next[3] & 1) != 0, (next[3] & 2) != 0,
            (next[3] & 4) != 0};
    }
    next += 4;
    c.weapon_type = *next++;
    c.wards_gaze = *next++ != 0;
    c.mirror = *next++ != 0;
    c.save_bonus = *next++;
    const auto effect_count = *next++;
    for (int n = 0; n < effect_count; ++n, next += 4)
    {
        // Canonical effects include the later games' distinct numeric banks.
        if (next[0] < 1 ||
            (next[0] > 255 + dark_queen_effect::offset &&
             next[0] != dark_queen_effect::led_by_leader) ||
            next[1] < 0 || next[2] < 0)
        {
            return std::nullopt;
        }
        if (next[3] < 0 || next[3] > (imported ? 511 : 1))
        {
            return std::nullopt;
        }
        c.effects.push_back({next[0], next[1], next[2], (next[3] & 1) != 0,
                             static_cast<std::uint8_t>(next[3] / 2)});
    }
    const auto spell_count = *next++;
    for (int n = 0; n < spell_count; ++n)
    {
        c.spells.push_back(*next++);
    }
    const auto item_count = *next++;
    for (int n = 0; n < item_count; ++n, next += 10)
    {
        c.items.push_back({next[0],
                           next[1] != 0,
                           next[2] != 0,
                           next[3],
                           next[4] != 0,
                           {next[5], next[6], next[7]},
                           next[8],
                           next[9]});
    }
    if (native)
    {
        NativeProgression p;
        p.profession = *next++;
        p.race = *next++;
        p.knight_order = *next++;
        const int female = *next++;
        p.female = female != 0;
        p.rolled_hit_points = *next++;
        p.previous_max_hit_points = *next++;
        const int experience = *next++, previous_experience = *next++;
        p.deity = *next++;
        p.robe_order = *next++;
        p.wisdom = *next++;
        if (p.profession < 0 || p.profession > 255 || p.race < 0 || p.race > 13 ||
            p.knight_order < 0 || p.knight_order > 3 || female < 0 || female > 1 ||
            p.rolled_hit_points < 0 || p.previous_max_hit_points < 0 || experience < 0 ||
            previous_experience < 0 || p.deity < 0 || p.deity > 7 || p.robe_order < 0 ||
            p.robe_order > 3 || p.wisdom < 0 || p.wisdom > 255)
        {
            return std::nullopt;
        }
        p.experience = static_cast<unsigned>(experience);
        p.previous_experience = static_cast<unsigned>(previous_experience);
        for (auto &level : p.peak_class_levels)
        {
            level = *next++;
            if (level < 0)
            {
                return std::nullopt;
            }
        }
        const int receipts = *next++;
        for (int n = 0; n < receipts; ++n)
        {
            const int slot = *next++, hp = *next++, raw = *next++, xp = *next++;
            const int dead = *next++, before = *next++, previous_xp = *next++,
                      previous_hp = *next++;
            if (slot < 0 || slot >= 8 || slot == 1 || hp < 0 || raw < 0 || xp < 0 || dead < 0 ||
                dead > 1 || before < 1 || previous_xp < 0 || previous_hp < 0)
            {
                return std::nullopt;
            }
            p.drains.push_back({static_cast<unsigned>(slot), hp, raw, static_cast<unsigned>(xp),
                                dead != 0, before, static_cast<unsigned>(previous_xp),
                                previous_hp});
        }
        c.native_progression = std::move(p);
    }
    if (c.max_hit_points < 1 || c.movement < 0 ||
        std::any_of(
            c.attacks.begin(), c.attacks.end(),
            [](const AttackForm &a)
            {
                return a.rate_per_two_rounds < 0 || a.dice < 0 || a.sides < 0;
            }))
    {
        return std::nullopt;
    }
    if (game == GoldBoxGame::unlimited_adventures)
    {
        c.kit_spell_table = true;
        for (auto &number : c.spells)
        {
            number = kit_saved_spell(number, false, false);
        }
        std::erase(c.spells, 0);
        for (auto &item : c.items)
        {
            for (auto &number : item.spells)
            {
                number = kit_saved_spell(number, !item.scroll, false);
            }
        }
    }
    return c;
}

namespace
{

// The original's equipment slots (ItemTemplate::worn_location) and race codes.
constexpr std::uint8_t weapon_slot = 0, shield_slot = 1, armor_slot = 2, first_ring_slot = 9;
constexpr std::uint8_t monster_race = 0, elf_race = 2, human_race = 7;

std::uint8_t combat_race(const por::CharacterRecord &record)
{
    if (!krynn_game(record.game))
    {
        return record.race;
    }
    static constexpr std::array<std::uint8_t, 8> canonical{2, 2, 4, 1, 1, 5, 7, 0};
    return record.race < canonical.size() ? canonical[record.race] : 0;
}

// Curse and Gateway, on the same engine, keep a human's earlier class's
// levels after a change of class (their classcal.pas).
bool keeps_earlier_class(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier;
}

// The level of a human's current class, the first with levels; 0 for
// anyone else (classcal.pas, CurrentDualClassLevel).
int current_dual_class_level(const por::CharacterRecord &record)
{
    if (record.race != human_race)
    {
        return 0;
    }
    const auto &l = record.levels;
    for (const int level : {l.cleric, l.druid, l.fighter, l.paladin, l.ranger, l.mage, l.thief})
    {
        if (level > 0)
        {
            return level;
        }
    }
    return l.monk;
}

// Whether a human's earlier class counts again: once its new class has
// passed the highest level it had at the change (classcal.pas,
// EarlierClassActive).
bool earlier_class_active(const por::CharacterRecord &record)
{
    if (record.game == GoldBoxGame::unlimited_adventures)
    {
        const auto &l = record.levels;
        // Native order in class_level starts with cleric, knight, fighter.
        for (const auto level : {l.cleric, l.monk, l.fighter, l.paladin, l.ranger, l.mage, l.thief})
        {
            if (level)
            {
                return record.race == 7 && level > record.level_at_class_change;
            }
        }
        return false;
    }
    return keeps_earlier_class(record.game) &&
           current_dual_class_level(record) > record.level_at_class_change;
}

// Its current levels, with its earlier class's added while they count.
por::ClassLevels levels_that_count(const por::CharacterRecord &record)
{
    const auto &now = record.levels;
    const auto before = active_earlier_levels(record);
    const auto sum = [&record](std::uint8_t a, std::uint8_t b)
    {
        return record.game == GoldBoxGame::unlimited_adventures ? std::max(a, b)
                                                                : static_cast<std::uint8_t>(a + b);
    };
    return {sum(now.cleric, before.cleric),   sum(now.druid, before.druid),
            sum(now.fighter, before.fighter), sum(now.paladin, before.paladin),
            sum(now.ranger, before.ranger),   sum(now.mage, before.mage),
            sum(now.thief, before.thief),     sum(now.monk, before.monk)};
}

// Curse's thief backstabs with no weapon, a club (7), a dagger (8), a broad,
// long or short sword (35 to 37) or an item of type 97, in any armor
// (cbtacts.pas, IsBackstab).
bool curse_backstab_weapon(const CarriedItem *weapon)
{
    const int type = weapon ? weapon->item.type : 0;
    return !weapon || type == 7 || type == 8 || (type >= 35 && type <= 37) || type == 97;
}

// The original keeps Armor Class as 60 minus it, so that better is more: its
// adjustments add in that form.
constexpr int stored(int armor_class) noexcept
{
    return 60 - armor_class;
}

const CarriedItem *readied_in(std::span<const CarriedItem> carried, std::uint8_t slot)
{
    const auto found = std::find_if(carried.begin(), carried.end(),
                                    [slot](const CarriedItem &c)
                                    {
                                        return c.item.readied() && c.type.worn_location == slot;
                                    });
    return found == carried.end() ? nullptr : &*found;
}

const CarriedItem *readied_of_type(std::span<const CarriedItem> carried, std::uint8_t type)
{
    const auto found = std::find_if(carried.begin(), carried.end(),
                                    [type](const CarriedItem &c)
                                    {
                                        return c.item.readied() && c.item.type == type;
                                    });
    return found == carried.end() ? nullptr : &*found;
}

// The readied stack a crossbow shoots: quarrels, or Pools of Darkness's
// blessed bolts.
const CarriedItem *readied_quarrels(std::span<const CarriedItem> carried,
                                    const AmmunitionTypes &ammunition)
{
    const auto found =
        std::find_if(carried.begin(), carried.end(),
                     [&ammunition](const CarriedItem &c)
                     {
                         return c.item.readied() && ammunition.shot_as_quarrel(c.item.type);
                     });
    return found == carried.end() ? nullptr : &*found;
}

// The coins' weight of every item carried and every coin.
int load_of(const por::CharacterRecord &record, std::span<const CarriedItem> carried)
{
    int load = 0, readied_load = 0;
    bool bag = false;
    for (const auto &c : carried)
    {
        const int weight = c.item.weight * std::max<int>(c.item.stack_size, 1);
        load += weight;
        if (c.item.readied())
        {
            readied_load += weight;
            bag = bag || c.item.name_components[0] == holding_word;
        }
    }
    for (const auto coins : record.wealth)
    {
        load += coins;
    }
    if (bag)
    {
        load = static_cast<int>(bag_of_holding_load(load, readied_load));
    }
    return load;
}

// The readied missile weapon (cbtacts.pas, RecalcAttacksLeft and CombatAimMenu;
// charhlp.pas, FindDamagingRangedWeapon). A thrown weapon is its own
// ammunition; a launcher shoots the arrows or quarrels readied, and one whose
// only properties are Dexterity and firing (a sling) shoots with none.
Missile missile_of(const por::CharacterRecord &record, std::span<const CarriedItem> carried,
                   const CarriedItem &weapon)
{
    namespace bit = por::item_property;
    const auto &type = weapon.type;
    Missile m;
    m.range = type.range - 1;
    m.rate_per_two_rounds = std::max<int>(type.rate_of_fire, 2);
    m.thrown = type.has(bit::thrown);
    m.throwable = m.thrown && type.has(bit::strength_bonus);
    // Krynn's hoopak never leaves the hand it shoots from, needs no ammunition
    // and strikes one beside its bearer too (charhlp.pas, HasReadiedHoopak and
    // HasThrowableWeapon; Dark Queen's hero.c, wields_43).
    const bool hoopak = krynn_game(record.game) && weapon.item.type == 67;
    if (hoopak)
    {
        m.thrown = false;
        m.throwable = true;
    }
    const CarriedItem *shot = m.thrown ? &weapon : nullptr;
    const auto ammunition = ammunition_types(record.game);
    if (type.has(bit::fires_ammunition))
    {
        if (type.has(bit::fires_arrows))
        {
            shot = readied_of_type(carried, ammunition.arrows);
        }
        if (type.has(bit::fires_quarrels))
        {
            shot = readied_quarrels(carried, ammunition);
        }
    }
    m.needs_no_ammunition = hoopak ||
                            (!m.thrown && type.has(bit::fires_ammunition) &&
                             unlimited_launcher_ammunition(record.game)) ||
                            type.properties == (bit::dexterity_missile | bit::fires_ammunition) ||
                            (record.game == GoldBoxGame::dark_queen_of_krynn &&
                             type.properties == (bit::strength_bonus | bit::fires_ammunition));
    m.loaded = shot || m.needs_no_ammunition;
    m.quantity = shot ? shot->item.stack_size : 0;
    if (m.thrown)
    {
        std::vector<CarriedItem> rest;
        for (const auto &c : carried)
        {
            if (&c != &weapon)
            {
                rest.push_back(c);
            }
        }
        const auto empty_handed = combatant_from_record(record, rest);
        m.empty_handed_thac0 = empty_handed.thac0;
        m.empty_handed_attack = empty_handed.attacks[0];
        m.empty_handed_backstabs = empty_handed.backstabs;
    }
    return m;
}

constexpr std::string_view blessed_crossbow_prefix = "Blessed ";

// The item a creature's blows land with: a thrown weapon itself, the arrows
// or quarrels a launcher fires, else the readied weapon (charhlp.pas,
// FindDamagingRangedWeapon); none without a weapon.
std::optional<StrikingItem> striker_of(std::span<const CarriedItem> carried,
                                       const CarriedItem *weapon, GoldBoxGame game)
{
    const auto ammunition = ammunition_types(game);
    if (!weapon)
    {
        return std::nullopt;
    }
    namespace bit = por::item_property;
    const CarriedItem *strikes = weapon;
    if (!weapon->type.has(bit::thrown) && weapon->type.has(bit::fires_ammunition))
    {
        const auto *shot =
            weapon->type.has(bit::fires_quarrels) ? readied_quarrels(carried, ammunition)
            : weapon->type.has(bit::fires_arrows) ? readied_of_type(carried, ammunition.arrows)
                                                  : nullptr;
        strikes = shot ? shot : weapon;
    }
    // Name word 177 is "Silver", in the item's third name part; a quarrel
    // with word 135 there banishes a rakshasa.
    const auto &words = strikes->item.name_components;
    const bool blessed_crossbow = game == GoldBoxGame::pools_of_darkness &&
                                  weapon->type.has(bit::fires_quarrels) &&
                                  weapon->item.stored_name.starts_with(blessed_crossbow_prefix);
    return StrikingItem{strikes->item.magic_bonus,
                        words[2] == 177,
                        strikes->type.damage_type,
                        strikes->item.type == ammunition.quarrels && words[2] == 135,
                        blessed_crossbow || (ammunition.blessed_bolts != 0 &&
                                             strikes->item.type == ammunition.blessed_bolts),
                        strikes->type.has(bit::thrown)};
}

// A mirror (name word 118 in any part) or the wooden holy symbol (word 152
// with 252 in its third part) (effhndlr.pas, EffGazeBlock).
bool wards_gaze(const por::ItemRecord &item)
{
    const auto &words = item.name_components;
    const bool mirror = std::find(words.begin(), words.end(), 118) != words.end();
    const bool holy_symbol =
        std::find(words.begin(), words.end(), 152) != words.end() && words[2] == 252;
    return mirror || holy_symbol;
}

// The kind of foe a monster is to the races that know it, by its record's
// name, for a monster of creature type 1: a dwarf's foes and a gnome's of one
// square, giants that stand two squares tall, and bugbears and gnolls
// (effhndlr.pas, the racial attack bonuses and defenses).
int kin_of(const por::CharacterRecord &record)
{
    if (record.type != 1)
    {
        return 0;
    }
    const auto named = [&record](std::initializer_list<std::string_view> names)
    {
        return std::find(names.begin(), names.end(), record.name) != names.end();
    };
    const int icon = record.icon_size_raw;
    int kinds = 0;
    if (icon == 1 && named({"ORC", "ORC LEADER", "GOBLIN", "GOBLIN LEADER", "HOBGOBLIN",
                            "HOBGOBLIN CHIEF", "GAGOOL", "MACE"}))
    {
        kinds |= kin::dwarf_foe;
    }
    if (icon == 1 && named({"KOBOLD", "KOBOLD LEADER", "GOBLIN", "GOBLIN LEADER"}))
    {
        kinds |= kin::gnome_foe;
    }
    if ((icon & 0x7F) == 2 && named({"OGRE", "OGRE LEADER", "TROLL", "FIRE GIANT", "HILL GIANT"}))
    {
        kinds |= kin::giant;
    }
    if (named({"BUGBEAR", "GNOLL"}))
    {
        kinds |= kin::bugbear;
    }
    return kinds;
}

// A Secret of the Silver Blades creature's kinds of foe and traits, from its
// record's type and target flags (effhndlr.pas and magic.pas in its
// reconstruction): the bits its effects and spells test.
int secret_kin(const por::CharacterRecord &record)
{
    namespace type = secret::creature_type;
    const auto flags = record.creature_type_flags;
    int kinds = 0;
    kinds |= (flags & type::dwarf_foe) ? kin::dwarf_foe : 0;
    kinds |= (record.target_flags & secret::target::gnome_foe) ? kin::gnome_foe : 0;
    kinds |= (flags & type::dwarf_defends) ? kin::giant : 0;
    kinds |= (flags & type::gnome_defends) ? kin::bugbear : 0;
    return kinds;
}

int champions_traits(const por::CharacterRecord &record)
{
    const auto flags = record.creature_type_flags;
    int traits = 0;
    traits |= flags & 0x01 ? trait::dispel_evil : 0;
    traits |= flags & 0x02 ? trait::unliving : 0;
    traits |= flags & 0x08 ? trait::ranger_foe : 0;
    traits |= flags & 0x10 ? trait::snake : 0;
    traits |= flags & 0x20 ? champions_reptile_trait : 0;
    traits |= record.target_flags & 0x01 ? champions_dragon_trait : 0;
    traits |= record.target_flags & 0x02 ? trait::person : 0;
    return traits;
}

int secret_traits(const por::CharacterRecord &record)
{
    namespace type = secret::creature_type;
    namespace target = secret::target;
    const auto flags = record.creature_type_flags, targets = record.target_flags;
    int traits = 0;
    traits |= (flags & type::dispel_evil) ? trait::dispel_evil : 0;
    traits |= (flags & type::mammal) ? trait::mammal : 0;
    traits |= (flags & type::ranger_foe) ? trait::ranger_foe : 0;
    traits |= (flags & type::snake) ? trait::snake : 0;
    traits |= (targets & target::giant_bane) ? trait::giant_bane : 0;
    traits |= (targets & target::person) ? trait::person : 0;
    traits |= (targets & target::unliving) ? trait::unliving : 0;
    // Pools of Darkness reads two bits more of its "immunities": 10h proof
    // against poison, whom no cloud holds back (combatai.pas, AiCanStep), and
    // 20h proof against a vorpal blade (effhndlr.pas, EffVorpal).
    if (record.game == GoldBoxGame::pools_of_darkness)
    {
        traits |= (targets & 0x20) ? trait::beheading_proof : 0;
    }
    return traits;
}

// An Unlimited Adventures monster's kinds of foe and traits, from its
// monster types (the kit's MONST record, +BFh; fxcombat.c and effects.c): a
// dwarf's foe (80h, its effect 26), a giant (4, 47), the big folk a gnome
// defends against (20h, 48) and a ranger's foe (8, 105); and from its
// immunities (+C0h, kept as the target flags) a gnome's foe (4, the kit's
// gnome's effect 7).
int kit_kin(const por::CharacterRecord &record)
{
    const auto types = record.creature_type_flags;
    int kinds = 0;
    kinds |= (record.target_flags & 0x04) ? kin::gnome_foe : 0;
    kinds |= (types & 0x80) ? kin::dwarf_foe : 0;
    kinds |= (types & 0x04) ? kin::giant : 0;
    kinds |= (types & 0x20) ? kin::bugbear : 0;
    return kinds;
}

// Its immunities (+C0h): bit 1 a giant-slaying sword's quarry, 20h proof
// against a vorpal blade (the kit's fxcombat.c, fx_damage_vs_immunity1 and
// fx_vorpal).
int kit_traits(const por::CharacterRecord &record)
{
    int traits = (record.creature_type_flags & 0x08) ? trait::ranger_foe : 0;
    traits |= (record.target_flags & 0x01) ? trait::giant_bane : 0;
    traits |= (record.target_flags & 0x20) ? trait::beheading_proof : 0;
    return traits;
}

// Native C7 type flags and C8 immunities differ from the EGA Krynn
// records. In particular a native dragon is immunity bit 80h, not bit 1.
int dark_queen_traits(const por::CharacterRecord &record)
{
    const auto flags = record.creature_type_flags, targets = record.target_flags;
    int traits = kit_traits(record);
    traits |= flags & 0x01 ? trait::dispel_evil : 0;
    traits |= flags & 0x02 ? trait::person | trait::mammal : 0;
    traits |= flags & 0x10 ? trait::snake : 0;
    traits |= flags & 0x20 ? dark_queen_effect::disruption_double_trait : 0;
    traits |= targets & 0x02 ? trait::mind_spell_target : 0;
    traits |= targets & 0x08 ? trait::unliving : 0;
    traits |= targets & 0x80 ? champions_dragon_trait : 0;
    traits |= targets & 0x04 ? champions_reptile_trait : 0;
    return traits;
}

// A Gateway creature's kinds of foe (effhndlr.pas): byte 331's 4 a dwarf's
// foe (EffDwarfHitBonus) and 2 a gnome's (EffGnomeHitBonus); a creature two
// squares tall of type 2 or 10 is one a dwarf defends against
// (EffDwarfGiantDefense), and one of type 1 one a gnome does
// (EffGnomeBugDefense).
int gateway_kin(const por::CharacterRecord &record)
{
    const auto flags = record.creature_type_flags;
    const bool two_squares_tall = (record.icon_size_raw & 0x7F) == 2;
    int kinds = 0;
    kinds |= (flags & 0x04) ? kin::dwarf_foe : 0;
    kinds |= (flags & 0x02) ? kin::gnome_foe : 0;
    kinds |= two_squares_tall && (record.type == 2 || record.type == 10) ? kin::giant : 0;
    kinds |= two_squares_tall && record.type == 1 ? kin::bugbear : 0;
    return kinds;
}

// A Gateway creature's kinds (its record's byte 331): bit 1 evil to Dispel
// Evil (EffDispelEvil, EffDispelEvilTouch), bit 8 a ranger's foe,
// its giants, ettin, scrag, trolls and stone golem (effhndlr.pas,
// EffRangerDamageBonus). Its ghoul and stone golem by name, for the
// game's options.
int gateway_traits(const por::CharacterRecord &record)
{
    int traits = (record.creature_type_flags & 0x08) ? trait::ranger_foe : 0;
    traits |= (record.creature_type_flags & 0x01) ? trait::dispel_evil : 0;
    traits |= record.name == "GHOUL" ? trait::gateway_ghoul : 0;
    traits |= record.name == "STONE GOLEM" ? trait::gateway_stone_golem : 0;
    return traits;
}

// Treasures' monster by its "immunities": bit 1 a giant-slaying sword's quarry
// and 20h proof against a vorpal blade (effhndlr.pas, EffGiantSlayingSword and
// EffVorpal), and bit 2 one a Charm Person may take (magic.pas,
// SpellCharmPerson).
int treasures_traits(const por::CharacterRecord &record)
{
    int traits = (record.target_flags & 0x02) ? trait::person : 0;
    traits |= (record.target_flags & 0x01) ? trait::giant_bane : 0;
    traits |= (record.target_flags & 0x20) ? trait::beheading_proof : 0;
    return traits;
}

// Secret's effect that turns a gaze back on the gazer (EffPetrifyingGaze in
// its reconstruction), which an item gives while it is readied: the item's
// effect byte names it, and its special byte's 0x80 with no other bit says it
// is an effect (viewchar.pas, ToggleItemEffect).
constexpr int secret_reflection = 72;

bool reflects_gazes(const CarriedItem &carried)
{
    const auto &bytes = carried.item.effect_codes;
    return carried.item.readied() && bytes[1] == secret_reflection && bytes[2] == 0x80;
}

// Champions and Death Knights lay an item's effect by its special byte 0x82 as
// by 0x80 (viewchar.pas, ToggleItemEffect), where in Curse 0x82 is a power over
// Dexterity: Champions' cursed berserking swords (effect 77).
bool special_82_grants(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::champions_of_krynn || game == GoldBoxGame::death_knights_of_krynn;
}

// The effect a readied item lays on its bearer while it stays readied, by
// the fight's numbers: the effect its effect byte (61) names, when its special
// byte (62) says the item gives one. Pool of Radiance's special byte names a
// handler of its own, and those that grant an effect are 128 to 130, 133, 134,
// 136, 138 and 139 (viewchar.pas, ToggleReadyItem; effhndlr.pas,
// EffGrantItemEffect); from Curse on, and in Unlimited Adventures, the byte's
// 0x80 with no other bit does (ToggleItemEffect; the kit's charview.c,
// item_effect). Treasures grants by 0x0F and 0x8F too, but never Spiritual
// Hammer's own effect (23), which its hammer carries.
std::optional<Effect> granted_effect(const CarriedItem &carried, GoldBoxGame game)
{
    const auto &bytes = carried.item.effect_codes;
    const int special = bytes[2], code = bytes[1];
    if (!carried.item.readied() || code == 0)
    {
        return std::nullopt;
    }
    if (game == GoldBoxGame::pool_of_radiance)
    {
        static constexpr std::array<int, 8> granting{128, 129, 130, 133, 134, 136, 138, 139};
        constexpr int strength = 12;
        if (std::ranges::find(granting, special) == granting.end())
        {
            return std::nullopt;
        }
        return Effect{canonical_effect(code, game), 0, strength, false};
    }
    constexpr int strength = 255, spiritual_hammer = 23;
    const bool grants =
        game == GoldBoxGame::treasures_of_the_savage_frontier
            ? (special == 0x80 || special == 0x8F || special == 0x0F) && code != spiritual_hammer
            : special == 0x80 || (special == 0x82 && special_82_grants(game));
    if (!grants)
    {
        return std::nullopt;
    }
    return Effect{canonical_effect(code, game), 0, strength, true};
}

// A thief backstabs with no weapon, a club or a dagger (item types 3 and 4)
// or a broad, long or short sword (17 to 19) in any armor (cbtacts.pas,
// IsBackstab, in Secret's reconstruction); in Pools of Darkness also with an
// item of type 63 or 67, as in Treasures, Dark Queen and UA. UA also allows 13.
bool secret_backstab_weapon(const CarriedItem *weapon, GoldBoxGame game)
{
    const int type = weapon ? weapon->item.type : 0;
    const bool late_type = (vga_engine(game) || game == GoldBoxGame::unlimited_adventures) &&
                           (type == 63 || type == 67);
    const bool kit_type = game == GoldBoxGame::unlimited_adventures && type == 13;
    const bool hoopak = krynn_game(game) && type == 67;
    return !weapon || hoopak || type == 3 || type == 4 || (type >= 17 && type <= 19) || late_type ||
           kit_type;
}

} // namespace

int fight_race_code(Race race, GoldBoxGame game)
{
    por::CharacterRecord record;
    record.game = game;
    record.race = static_cast<std::uint8_t>(record_race(race, game));
    return combat_race(record);
}

bool casts_when_used(const por::ItemRecord &item, GoldBoxGame game) noexcept
{
    const int effect = item.effect_codes[1], special = item.effect_codes[2];
    const bool treasures_own =
        game == GoldBoxGame::treasures_of_the_savage_frontier && special >= 0x0E && special <= 0x11;
    return effect > 0 && special < 0x80 && !treasures_own;
}

std::optional<int> used_item_power(const por::ItemRecord &item, GoldBoxGame game) noexcept
{
    constexpr int jumps = 0x0F, lays_effect = 0x11, empowerment = 159;
    const int effect = item.effect_codes[1], special = item.effect_codes[2];
    if (casts_when_used(item, game))
    {
        return canonical_item_power(effect, game);
    }
    if (game != GoldBoxGame::treasures_of_the_savage_frontier || effect == 0)
    {
        return std::nullopt;
    }
    if (special == jumps)
    {
        return treasures_jump;
    }
    // The one effect its data's items of this kind lay.
    return special == lays_effect && effect == empowerment ? std::optional{treasures_empowerment}
                                                           : std::nullopt;
}

// The items a creature can use: a scroll (an item whose type sits in slots
// 11 to 13) with a spell, or another item with a spell or power. In Pool of
// Radiance numbers above 56 are item powers 23 down (viewchar.pas, UseItem;
// magic.pas, ItemReadable); Curse and Secret name the spell itself (ovr020,
// UseMagicItem).
std::vector<UsableItem> usable_items(std::span<const CarriedItem> carried, GoldBoxGame game)
{
    std::vector<UsableItem> items;
    for (std::size_t n = 0; n < carried.size(); ++n)
    {
        const auto &c = carried[n];
        const auto &bytes = c.item.effect_codes;
        UsableItem usable;
        usable.ordinal = static_cast<int>(n);
        usable.readied = c.item.readied();
        usable.slot = c.type.worn_location;
        usable.identified = (c.item.hidden_name_words & 7) == 0;
        usable.quantity = c.item.stack_size;
        if (original_scroll_type(game, c.item.type, usable.slot))
        {
            usable.scroll = true;
            usable.identified = (c.item.hidden_name_words & scroll_identification_mask(game)) == 0;
            for (std::size_t s = 0; s < bytes.size(); ++s)
            {
                const int number = canonical_spell(bytes[s] & 0x7F, game);
                const auto *known = spell(number);
                usable.spells[s] = known && known->caster_class != SpellClass::item ? number : 0;
            }
            if (usable.spells == std::array<int, 3>{})
            {
                continue;
            }
        }
        else if (const auto power = used_item_power(c.item, game))
        {
            usable.spells[0] = *power;
            usable.charges = bytes[0];
        }
        else
        {
            continue;
        }
        items.push_back(usable);
    }
    return items;
}

namespace
{

// Secret's effects by the fight's numbers (effhndlr.pas in its reconstruction,
// judged by what each does, not by its name). Below 57 Secret keeps Curse's
// effects but for five: immunity to electricity (6, Curse's 135), a gnome's
// blow at its foes (7, Pool of Radiance's 18), Barkskin (13), the half-elf's
// resistance (18, Pool of Radiance's 124) and Dispel Evil's touch (32,
// Curse's 145). From 57 its effects are new or moved: its ring of fire
// resistance (61, EffRingFireRes) is the kit's (661).
int secret_canonical_effect(int code) noexcept
{
    static constexpr std::array<std::pair<int, int>, 27> moved{{
        {6, 335},   {7, 18},    {18, 124},  {32, 345},  {59, 127},  {61, 661},  {63, 263},
        {68, 268},  {69, 269},  {71, 207},  {73, 273},  {77, 277},  {89, 89},   {91, 291},
        {93, 112},  {95, 107},  {96, 108},  {97, 97},   {98, 310},  {99, 111},  {103, 119},
        {105, 334}, {107, 337}, {108, 338}, {110, 341}, {111, 342}, {112, 343},
    }};
    const auto found = std::ranges::find(moved, code, &std::pair<int, int>::first);
    if (found != moved.end())
    {
        return found->second;
    }
    if (code < 57 && code != 13)
    {
        return canonical_effect(code, GoldBoxGame::curse_of_the_azure_bonds);
    }
    return code + secret_effect_offset;
}

// Pools of Darkness's effects by the fight's numbers (effhndlr.pas and the
// effectFns it registers in its reconstruction, judged by what each handler
// does): Secret's but where its handler does otherwise. The Rakshasa's
// protection (40), half damage from weapons below +3 (80) and +4 (81), the
// need of a +2 weapon (125) and immunity to gazes (126) do as the
// Unlimited Adventures kit's of the same numbers, and take them; so do a
// giant-slaying sword (75, EffGiantSlayingSword: 6d6 and the Strength bonus
// at its quarry), the bulette's rake (99, EffBulletRake: 8 second attacks one
// time in 4, else 4, as its AI readies its weapons), the vorpal blade (115,
// EffVorpal: a primary blow of a natural 17 or more beheads) and the
// beholders' rays (117, AttackEyeRays, run as the AI's move begins). Half
// damage from crushing weapons (67), the blessed bolt that slays (82), the
// big red, blue and black dragons' breaths (83, 91, 96), its dragon fear
// (100), 4d6 of fire with a hit (104) and the paralyzing gaze (114) are its
// own; the green dragon's poison breath (90) is the kit's;
// half damage from cutting and piercing weapons is Pool of Radiance's (115),
// the red and white dragons' breaths Secret's fire and cold (its 104 and 83), the
// drains Pool of Radiance's (85, 86) and 2d6 of fire with a hit Fire Touch.
int darkness_canonical_effect(int code) noexcept
{
    constexpr int own = secret_effect_offset, past = darkness_effect_offset,
                  kit = kit_effect_offset;
    static constexpr std::array<std::pair<int, int>, 24> moved{{
        {40, 40 + kit},   {66, 115},         {67, 67 + past},  {75, 75 + kit},   {80, 80 + kit},
        {81, 81 + kit},   {82, 82 + past},   {83, 83 + past},  {84, 104 + own},  {85, 83 + own},
        {125, 125 + kit}, {126, 126 + kit},  {90, 690},        {91, 91 + past},  {96, 96 + past},
        {99, 99 + kit},   {100, 100 + past}, {101, 85},        {102, 86},        {104, 104 + past},
        {108, 121 + own}, {114, 114 + past}, {115, 115 + kit}, {117, 117 + kit},
    }};
    const auto found = std::ranges::find(moved, code, &std::pair<int, int>::first);
    return found != moved.end() ? found->second : secret_canonical_effect(code);
}

// Unlimited Adventures' monsters' effects by the fight's numbers (the
// kit's effects.c and fxcombat.c, judged by what each does; docs/PROJECT-REFERENCE.md,
// Monsters' effects). The kit numbers its effects as the Krynn games do, so
// none keeps its number by chance; those no game's effect plays are
// kit_effect_offset higher.
int kit_canonical_effect(int code) noexcept
{
    // The kit's need of a +1 or +3 weapon (103, 60), its paralysing blows
    // (88, 224), its 2d6 of fire with a blow (108), its beholder's rays
    // (117, which Pools of Darkness's share) and its rot (170), which takes
    // Charisma month by month, differ from every earlier game's, and are its
    // own.
    static constexpr std::array<std::pair<int, int>, 52> matched{{
        {6, 335},
        {8, 8},
        {18, 124},
        {24, 24},
        {26, 26},
        {37, 237},
        {45, 45},
        {47, 47},
        {58, 458},
        {59, 127},
        {64, 64},
        {65, 465},
        {66, 115},
        {70, 470},
        {73, 273},
        {79, 479},
        {82, 552},
        {84, 504},
        {85, 483},
        {86, 70},
        {89, 89},
        {91, 561},
        {92, 492},
        {93, 112},
        {95, 107},
        {96, 290},
        {98, 310},
        {100, 482},
        {101, 85},
        {102, 86},
        {105, 334},
        {123, 523},
        {124, 84},
        {132, 488},
        {141, 108},
        {143, 111},
        {158, 109},
        {159, 117},
        {169, 116},
        {171, 82},
        {173, 284},
        {174, 282},
        {175, 281},
        {176, 257},
        {216, 100},
        {217, 101},
        {220, 296},
        {223, 480},
        // Its items' (docs/PROJECT-REFERENCE.md, Items' special effects): resisting
        // cold, a curse, a ring of invisibility and a luckstone.
        {10, 10},
        {36, 36},
        {56, 56},
        {78, 478},
    }};
    const auto found = std::ranges::find(matched, code, &std::pair<int, int>::first);
    return found != matched.end() ? found->second : code + kit_effect_offset;
}

// Gateway's effects by the fight's numbers (effhndlr.pas in its
// reconstruction, judged by what each does): Curse's, code for code, but for
// its own new ones (126, 148 to 159 and 161), which no earlier game's effect
// does, and 160, which ends Spiritual Hammer as Pool of Radiance's 137 does.
// Three that Curse's table moves keep Pool of Radiance's numbers, as
// Gateway's handlers for them are Pool of Radiance's: fighting on while down (99, EffCanFightOn),
// proof against paralysis and poison (111, EffImmuneParalysisPoison) and harm from holy water (117,
// EffHolyWater).
int gateway_canonical_effect(int code) noexcept
{
    constexpr int hammer_gone = 160;
    if (code == hammer_gone)
    {
        return 137;
    }
    if (code == 99 || code == 111 || code == 117)
    {
        return code;
    }
    if (code == 126 || (code >= 148 && code <= 161))
    {
        return code + gateway_effect_offset;
    }
    return canonical_effect(code, GoldBoxGame::curse_of_the_azure_bonds);
}

// Treasures' effects by the fight's numbers (its effhndlr.pas, judged by
// what each does): Pools of Darkness's, whose engine it runs on, to 127; past
// them its own, which no earlier game's effect does, but for 156, which holds
// its bearer still as Curse's 136 does, and four that do as Gateway's: the
// harpy's charming touch (132, Gateway's 154), glacier armor (135, its 152),
// harm from weapons of Icewind Dale (136, its 151) and of stonecutting (139,
// its 153), each by Treasures' own name words.
int treasures_canonical_effect(int code) noexcept
{
    static constexpr std::array<std::pair<int, int>, 5> moved{{
        {156, 336},
        {132, 154 + gateway_effect_offset},
        {135, 152 + gateway_effect_offset},
        {136, 151 + gateway_effect_offset},
        {139, 153 + gateway_effect_offset},
    }};
    const auto found = std::ranges::find(moved, code, &std::pair<int, int>::first);
    if (found != moved.end())
    {
        return found->second;
    }
    return code > 127 ? code + vga_effect_offset : darkness_canonical_effect(code);
}

int effect_level_bits(GoldBoxGame game) noexcept
{
    return vga_engine(game) || game == GoldBoxGame::unlimited_adventures ? 5 : 4;
}

// The powers a readied item's special byte gives from 81h, by its low bits
// (viewchar.pas, ToggleItemEffect).
namespace power
{
constexpr int wizardry = 1, dexterity = 2, strength_18_00 = 3, giant_strength = 5, dwarves = 6,
              ioun_stone = 8, fumbling = 10, thievery = 11, stupidity = 12, powerlessness = 13;
} // namespace power

// A readied item's power, none for one put away or with no power. Treasures
// passes over its items of types 27h and 28h (its IsSpecialItem).
std::optional<int> item_power(const CarriedItem &carried, GoldBoxGame game)
{
    const int special = carried.item.effect_codes[2];
    if (!carried.item.readied() || special <= 0x80)
    {
        return std::nullopt;
    }
    if (game == GoldBoxGame::treasures_of_the_savage_frontier &&
        (carried.item.type == 0x27 || carried.item.type == 0x28))
    {
        return std::nullopt;
    }
    return special & 0x7F;
}
} // namespace

int mirror_image_strength(GoldBoxGame game, int count, int caster_level) noexcept
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return count;
    }
    // The DOS handlers OR the caster level into the count shifted to its native position.
    return ((count << effect_level_bits(game)) | caster_level) & 255;
}

int mirror_image_unit(GoldBoxGame game, int strength) noexcept
{
    // A newly cast packed spell always has at least one image. Values 1–4
    // were written by earlier remake builds that stored only the image count.
    const bool old_count =
        game != GoldBoxGame::dark_queen_of_krynn && strength >= 1 && strength <= 4;
    return game == GoldBoxGame::pool_of_radiance || old_count ? 1 : 1 << effect_level_bits(game);
}

int dispel_percent(GoldBoxGame game, int caster_level, int strength) noexcept
{
    const int effect_level = strength & ((1 << effect_level_bits(game)) - 1);
    const int difference = caster_level - effect_level;
    return 50 + (difference >= 0 ? 5 : 2) * difference;
}

int canonical_effect(int code, GoldBoxGame game) noexcept
{
    // All ten AD&D tables assign native effect 19 to Find Traps.
    if ((code == 19 && !is_buck_rogers(game)) ||
        (code == 5 && game == GoldBoxGame::unlimited_adventures))
    {
        return code;
    }
    if (code == 69 && game == GoldBoxGame::unlimited_adventures)
    {
        return 269;
    }
    if (code == 0)
    {
        return 0;
    }
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        // Matched by native handler behavior and trigger group. Unmatched
        // native IDs occupy their own bank, never an unrelated old effect.
        static constexpr std::pair<int, int> shared[]{
            {1, 1},      {2, 2},      {3, 203},    {4, 1704},   {6, 335},    {8, 8},
            {9, 9},      {10, 10},    {11, 11},    {12, 12},    {13, 413},   {14, 14},
            {15, 15},    {16, 16},    {17, 17},    {18, 124},   {20, 20},    {21, 21},
            {22, 22},    {23, 23},    {24, 24},    {25, 25},    {26, 26},    {27, 506},
            {28, 28},    {29, 29},    {30, 30},    {31, 31},    {32, 345},   {33, 33},
            {34, 34},    {35, 235},   {36, 36},    {37, 237},   {38, 38},    {39, 39},
            {40, 640},   {41, 41},    {42, 42},    {43, 43},    {44, 44},    {45, 45},
            {46, 46},    {47, 47},    {49, 49},    {50, 250},   {51, 51},    {52, 52},
            {53, 53},    {54, 254},   {55, 55},    {56, 56},    {57, 457},   {58, 458},
            {60, 660},   {61, 661},   {63, 263},   {64, 64},    {65, 465},   {66, 115},
            {67, 537},   {68, 268},   {73, 273},   {74, 674},   {76, 676},   {79, 479},
            {80, 680},   {81, 681},   {82, 552},   {83, 553},   {84, 504},   {85, 483},
            {86, 486},   {88, 688},   {89, 89},    {90, 690},   {91, 561},   {92, 492},
            {93, 112},   {94, 494},   {95, 107},   {97, 97},    {98, 310},   {99, 699},
            {100, 482},  {101, 85},   {102, 86},   {103, 703},  {105, 334},  {106, 506},
            {107, 337},  {108, 708},  {111, 342},  {112, 343},  {113, 113},  {115, 715},
            {117, 717},  {121, 1774}, {122, 522},  {123, 523},  {124, 84},   {125, 725},
            {129, 1702}, {130, 336},  {131, 1707}, {132, 488},  {134, 1775}, {135, 1776},
            {137, 737},  {138, 1780}, {141, 108},  {142, 109},  {143, 111},  {148, 748},
            {151, 1404}, {152, 1413}, {154, 1468}, {155, 1469}, {156, 1470}, {158, 109},
            {159, 109},  {160, 1432}, {161, 1448}, {162, 1457}, {163, 1458}, {165, 1459},
            {166, 1460}, {167, 1466}, {168, 768},  {169, 116},  {175, 281},  {176, 257},
            {177, 213},  {178, 337},  {180, 1800}, {186, 786},  {193, 793},  {195, 795},
            {203, 795},  {70, 470},   {96, 290},   {171, 82},   {173, 284},  {174, 282},
            {181, 1161}, {172, 772},  {69, 269},   {71, 207},   {118, 518},  {119, 519},
            {200, 1514}, {145, 1515}, {75, 675},   {78, 478}};
        const auto found = std::ranges::find(shared, code, &std::pair<int, int>::first);
        return found == std::end(shared) ? dark_queen_effect::offset + code : found->second;
    }
    if (game == GoldBoxGame::death_knights_of_krynn)
    {
        // Matched by the native handler's behavior, not by the reused ID.
        static constexpr std::array<std::pair<int, int>, 89> shared{
            {{1, 1},     {3, 203},    {5, 5},      {6, 336},    {8, 8},     {9, 474},   {10, 10},
             {11, 11},   {12, 12},    {13, 207},   {14, 14},    {15, 15},   {16, 16},   {17, 17},
             {18, 124},  {19, 19},    {20, 20},    {21, 21},    {22, 22},   {23, 23},   {24, 24},
             {25, 25},   {26, 26},    {27, 506},   {28, 28},    {29, 29},   {30, 30},   {31, 31},
             {32, 56},   {33, 33},    {34, 345},   {35, 235},   {36, 36},   {37, 237},  {38, 38},
             {39, 39},   {41, 41},    {42, 42},    {45, 45},    {47, 47},   {48, 413},  {49, 49},
             {50, 250},  {52, 52},    {53, 53},    {54, 254},   {55, 55},   {57, 518},  {58, 523},
             {59, 457},  {60, 522},   {61, 268},   {63, 263},   {64, 64},   {65, 335},  {67, 85},
             {68, 86},   {69, 1469},  {71, 1471},  {72, 1472},  {73, 273},  {77, 277},  {78, 1478},
             {79, 1479}, {81, 524},   {85, 561},   {86, 486},   {87, 479},  {88, 1488}, {89, 89},
             {90, 566},  {92, 492},   {93, 115},   {94, 494},   {95, 107},  {96, 108},  {97, 109},
             {98, 310},  {99, 111},   {103, 119},  {105, 334},  {107, 337}, {111, 342}, {112, 343},
             {113, 113}, {114, 1514}, {115, 1515}, {117, 1517}, {118, 1518}}};
        const auto found = std::ranges::find(shared, code, &std::pair<int, int>::first);
        return found != shared.end() ? found->second : death_knights_effect::offset + code;
    }
    if (game == GoldBoxGame::champions_of_krynn)
    {
        static constexpr std::array<std::pair<int, int>, 27> shared{
            {{18, 124},  {61, 661},  {63, 263},  {64, 64},   {65, 65},   {73, 273}, {77, 277},
             {83, 483},  {84, 690},  {85, 561},  {86, 486},  {89, 89},   {90, 566}, {92, 492},
             {93, 94},   {94, 494},  {95, 107},  {96, 108},  {97, 109},  {98, 310}, {99, 111},
             {100, 115}, {101, 117}, {103, 119}, {104, 504}, {105, 334}, {106, 506}}};
        const auto found = std::ranges::find(shared, code, &std::pair<int, int>::first);
        if (found != shared.end())
        {
            return found->second;
        }
        if (code == 107)
        {
            return 337;
        }
        if (code == 108)
        {
            return 338;
        }
        if (code == 111)
        {
            return 342;
        }
        if (code == 112)
        {
            return 343;
        }
        if (code == 113)
        {
            return 113;
        }
        static constexpr std::array<int, 6> own_low{4, 6, 7, 13, 32, 48};
        if (code < 57 && std::ranges::find(own_low, code) == own_low.end())
        {
            return canonical_effect(code, GoldBoxGame::curse_of_the_azure_bonds);
        }
        return champions_effect_offset + code;
    }
    if (game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return gateway_canonical_effect(code);
    }
    if (game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        return treasures_canonical_effect(code);
    }
    if (game == GoldBoxGame::unlimited_adventures && code != 0)
    {
        return kit_canonical_effect(code);
    }
    if (game == GoldBoxGame::secret_of_the_silver_blades && code != 0)
    {
        return secret_canonical_effect(code);
    }
    if (game == GoldBoxGame::pools_of_darkness && code != 0)
    {
        return darkness_canonical_effect(code);
    }
    if (game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds)
    {
        // The ring of fire resistance (61: effhndlr.pas, EffRingFireRes,
        // EffNormalFireImmunity) is the kit's, and the efreeti's 1 less fire a
        // die (113: EffEfreetiFire, EffFireDamageReduction) the kit's 219.
        if (code == 61)
        {
            return 61 + kit_effect_offset;
        }
        if (code == 113)
        {
            return 219 + kit_effect_offset;
        }
    }
    if (game != GoldBoxGame::curse_of_the_azure_bonds || code == 0)
    {
        return code;
    }
    // Curse's codes that do what Pool of Radiance's of the same number do.
    static constexpr std::array<int, 72> same{
        1,  2,  5,  6,  8,  9,  10, 11, 12, 13,  14,  15,  16,  17,  18,  19,  20,  21,
        22, 23, 24, 25, 26, 28, 29, 30, 31, 32,  33,  34,  36,  38,  39,  40,  41,  42,
        43, 44, 45, 46, 47, 48, 49, 51, 52, 53,  55,  56,  58,  59,  64,  65,  66,  67,
        70, 71, 72, 79, 80, 83, 88, 89, 98, 100, 101, 102, 104, 107, 108, 109, 112, 119};
    static constexpr std::array<int, 11> also_same{121, 124, 125, 127, 114, 115,
                                                   116, 93,  94,  118, 120};
    if (std::ranges::find(same, code) != same.end() ||
        std::ranges::find(also_same, code) != also_same.end())
    {
        return code;
    }
    // Fumbling ends its bearer's actions as Pool of Radiance's helplessness does.
    if (code == 27)
    {
        return 31;
    }
    return code + curse_effect_offset;
}

namespace
{
// The protection the games from Pools of Darkness on count apart from the
// other items without armor of their own (charhlp.pas, AddItemArmorAdjust;
// hero.c, item_ac): a cloak's, and in Treasures what hangs from the neck.
struct CloakAndNecklace
{
    int cloak{}, necklace{};
    bool cloak_yields{true};

    // Whether the item is one of the two; its plus is then taken.
    bool take(const CarriedItem &item, GoldBoxGame game)
    {
        constexpr int neck_slot = 5, cloak_slot = 7, steadfast_cloak = 0x3A;
        const bool c_engine =
            game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures;
        if (item.type.worn_location == cloak_slot && (vga_engine(game) || c_engine))
        {
            cloak = item.item.magic_bonus;
            cloak_yields = !c_engine || item.item.type != steadfast_cloak;
            return true;
        }
        if (item.type.worn_location == neck_slot &&
            game == GoldBoxGame::treasures_of_the_savage_frontier)
        {
            necklace = item.item.magic_bonus;
            return true;
        }
        return false;
    }

    // Beside magic body armor neither helps, though a cursed one still harms.
    void yield_to_magic_armor()
    {
        cloak = cloak_yields ? std::min(cloak, 0) : cloak;
        necklace = std::min(necklace, 0);
    }
};
} // namespace

Combatant combatant_from_record(const por::CharacterRecord &record,
                                std::span<const CarriedItem> carried,
                                std::span<const por::EffectRecord> effects,
                                CombatantBreakdown *breakdown)
{
    Combatant c;
    // The parts a sheet explains, noted as each is taken; unread otherwise.
    CombatantBreakdown unread;
    auto &parts = breakdown ? *breakdown : unread;
    parts = {};
    const bool kit = record.game == GoldBoxGame::unlimited_adventures;
    c.kit_spell_table = kit;
    const auto scores = abilities_with_items(record, carried);
    const int strength = scores.strength, exceptional = scores.exceptional_strength;
    const int dexterity = scores.dexterity;
    const bool uses_strength = record.strength_bonus_flag_raw != 0;
    c.max_hit_points = std::max<int>(record.max_hit_points, 1);
    c.hit_points = record.current.hit_points_raw ? record.current.hit_points_raw : c.max_hit_points;
    c.movement = record.base_movement;
    for (std::size_t form = 0; form < c.attacks.size(); ++form)
    {
        const auto &attack = record.base_attacks[form];
        c.attacks[form] = {attack.attacks_per_two_rounds, attack.damage.count, attack.damage.sides,
                           attack.damage.modifier};
    }
    c.thac0 = parts.base_thac0 = record.base_thac0;
    const auto *weapon = parts.weapon = readied_in(carried, weapon_slot);
    if (!weapon && uses_strength)
    {
        c.thac0 -= parts.strength_to_hit = strength_to_hit_bonus(strength, exceptional);
        c.attacks[0].modifier += parts.strength_damage =
            strength_damage_bonus(strength, exceptional);
    }
    if (weapon)
    {
        namespace bit = por::item_property;
        const auto &type = weapon->type;
        if (type.has(bit::dexterity_missile))
        {
            c.thac0 -= parts.dexterity_to_hit = dexterity_missile_bonus(dexterity);
        }
        c.attacks[0].dice = type.small_medium_damage.count;
        c.attacks[0].sides = type.small_medium_damage.sides;
        c.attacks[0].modifier = type.small_medium_damage.modifier;
        if (type.has(bit::strength_bonus) && uses_strength)
        {
            c.thac0 -= parts.strength_to_hit = strength_to_hit_bonus(strength, exceptional);
            c.attacks[0].modifier += parts.strength_damage =
                strength_damage_bonus(strength, exceptional);
        }
        int plus = weapon->item.magic_bonus;
        parts.enchantment_to_hit = parts.enchantment_damage = plus;
        const auto ammunition = ammunition_types(record.game);
        const auto *bolts = readied_quarrels(carried, ammunition);
        const auto *arrows = readied_of_type(carried, ammunition.arrows);
        if (type.has(bit::fires_quarrels) && bolts)
        {
            plus += bolts->item.magic_bonus;
            parts.ammunition_to_hit += bolts->item.magic_bonus;
        }
        if (type.has(bit::fires_arrows) && arrows)
        {
            plus += arrows->item.magic_bonus;
            parts.ammunition_to_hit += arrows->item.magic_bonus;
        }
        parts.ammunition_damage = parts.ammunition_to_hit;
        c.attacks[0].modifier += plus;
        // Against a large creature the weapon's large dice and modifier take
        // the small ones' place (cbtacts.pas, RollAttacks).
        c.large_attack = AttackForm{
            c.attacks[0].rate_per_two_rounds, type.large_damage.count, type.large_damage.sides,
            c.attacks[0].modifier - type.small_medium_damage.modifier + type.large_damage.modifier};
        if (combat_race(record) == elf_race && elf_weapon(weapon->item.type, record.game))
        {
            ++plus;
            parts.race_skill_to_hit = 1;
        }
        if (krynn_game(record.game) && record.race == 5 && weapon->item.type == 67)
        {
            plus += 2; // Kender's hoopak accuracy, after damage's bonus was applied.
            parts.hoopak_to_hit = 2;
        }
        c.thac0 -= plus;
    }
    // Armor Class: Dexterity, then the shield, the pluses of items with no
    // armor of their own, the best ring and the best armor, never worse than
    // the creature's own (charhlp.pas, AddItemArmorAdjust).
    std::array<int, 5> adjustments{dexterity_armor_class_bonus(dexterity), 0, 0, 0, 0};
    // The later games count a cloak apart from the other items, and Treasures
    // what hangs from the neck, which does nothing from behind.
    CloakAndNecklace apart;
    bool magic_body_armor = false;
    for (const auto &r : carried)
    {
        if (!r.item.readied() || r.type.protection_raw <= 0x7F)
        {
            continue;
        }
        const int protection = r.type.protection_raw & 0x7F;
        if (r.type.worn_location == shield_slot)
        {
            adjustments[1] = protection + r.item.magic_bonus;
            parts.shield = &r;
        }
        else if (protection == 0)
        {
            if (r.type.worn_location == first_ring_slot)
            {
                adjustments[3] = std::max(adjustments[3], r.item.magic_bonus);
            }
            else if (!apart.take(r, record.game))
            {
                adjustments[2] += r.item.magic_bonus;
            }
            c.save_bonus += r.item.save_bonus;
        }
        else if (protection + r.item.magic_bonus > adjustments[4])
        {
            adjustments[4] = protection + r.item.magic_bonus;
            parts.armor = &r;
            magic_body_armor =
                magic_body_armor || (r.item.magic_bonus > 0 && r.type.worn_location == armor_slot);
        }
    }
    // Magic body armor takes the place of the other magic protection
    // (charhlp.pas, RecalcStats; hero.c, recalc_stats): the ring adds nothing.
    if (magic_body_armor)
    {
        adjustments[3] = 0;
        apart.yield_to_magic_armor();
    }
    adjustments[2] += apart.cloak + apart.necklace;
    if (stored(record.base_armor_class) >= adjustments[4])
    {
        adjustments[4] = stored(record.base_armor_class);
        parts.armor = nullptr;
    }
    parts.armor_adjustments = adjustments;
    // Readied body armor sets the movement from the creature's own, then the
    // load slows it (charhlp.pas, ArmorMoveAdjust and EncumbranceAdjust).
    for (const auto &r : carried)
    {
        if (r.item.readied() && r.type.worn_location == armor_slot)
        {
            c.movement =
                armored_movement(record.base_movement, r.item.weight, r.item.magic_bonus != 0);
        }
    }
    c.movement = encumbered_movement(c.movement, load_of(record, carried),
                                     weight_allowance(strength, exceptional));
    c.armor_class =
        stored(adjustments[0] + adjustments[1] + adjustments[2] + adjustments[3] + adjustments[4]);
    // From behind: the armor, its pluses and the ring, without Dexterity and
    // the shield, and 2 worse (charhlp.pas, RecalcStats).
    c.rear_armor_class =
        stored(adjustments[4] + adjustments[2] - apart.necklace + adjustments[3] - 2);
    c.saving_throws = {record.saves.paralysis_poison_death, record.saves.petrification_polymorph,
                       record.saves.rods_staves_wands, record.saves.breath, record.saves.spells};
    // A dual-class human fights with its earlier class's levels too once
    // they count again (classcal.pas, EarlierClassActive).
    const auto l = levels_that_count(record);
    c.level =
        std::max({l.cleric, l.druid, l.fighter, l.paladin, l.ranger, l.mage, l.thief, l.monk});
    c.level = std::max<int>(c.level, record.highest_level_raw);
    c.class_levels = {l.cleric, l.druid, l.fighter, l.paladin, l.ranger, l.mage, l.thief, l.monk};
    // Champions RecalcStats uses its highest fighter, knight (slot 7) or ranger
    // level. A monster never receives the class sweep budget.
    const int attack_level = record.game == GoldBoxGame::champions_of_krynn
                                 ? std::max({l.fighter, l.monk, l.ranger})
                                 : l.fighter;
    c.attack_level = combat_race(record) > monster_race ? std::max(1, attack_level) : 1;
    c.initiative_bonus = dexterity_missile_bonus(dexterity);
    c.morale = record.npc_flag;
    c.intelligence = scores.intelligence;
    c.thief_level = l.thief;
    // A backstab needs no armor or leather (type 50), and no weapon, a club (7),
    // a dagger (8) or a broad, long or short sword (35 to 37) (cbtacts.pas, IsBackstab).
    const auto *armor = readied_in(carried, 2);
    const auto weapon_type = weapon ? weapon->item.type : std::uint8_t{0};
    c.backstabs = l.thief > 0 && (!armor || armor->item.type == 50) &&
                  (!weapon || weapon_type == 7 || weapon_type == 8 ||
                   (weapon_type >= 35 && weapon_type <= 37));
    // Curse's and Gateway's backstab: a thief now, or before a change of
    // class once that class counts again, with its levels then added
    // (cbtacts.pas, IsBackstab and CalcWeaponDamage).
    if (keeps_earlier_class(record.game))
    {
        c.thief_level = l.thief;
        c.backstabs = c.thief_level > 0 && curse_backstab_weapon(weapon);
    }
    // Pools of Darkness reads its records' flags, backstabs and mirrors as
    // Secret does (its reconstruction's cbtacts.pas, effhndlr.pas and magic.pas).
    const bool secret = record.game == GoldBoxGame::secret_of_the_silver_blades ||
                        record.game == GoldBoxGame::pools_of_darkness || krynn_game(record.game);
    if (secret || kit || record.game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        c.backstabs = l.thief > 0 && secret_backstab_weapon(weapon, record.game);
    }
    // The combat icon's size: above 0x80, or a size above 1 (cbtacts.pas, RollAttacks).
    c.large = record.icon_size_raw > 0x80 || (record.icon_size_raw & 7) > 1;
    if (weapon && weapon->type.range > 1)
    {
        c.missile = missile_of(record, carried, *weapon);
    }
    c.strength = c.natural_strength = strength;
    c.exceptional_strength = c.natural_exceptional_strength = exceptional;
    c.strength_counts =
        uses_strength && (!weapon || weapon->type.has(por::item_property::strength_bonus));
    c.undead_level = record.undead_level;
    c.constitution = scores.constitution;
    c.alignment = record.alignment;
    c.creature_type = record.type;
    c.kin = record.game == GoldBoxGame::dark_queen_of_krynn              ? kit_kin(record)
            : secret                                                     ? secret_kin(record)
            : kit                                                        ? kit_kin(record)
            : record.game == GoldBoxGame::gateway_to_the_savage_frontier ? gateway_kin(record)
                                                                         : kin_of(record);
    c.traits = record.game == GoldBoxGame::dark_queen_of_krynn ? dark_queen_traits(record)
               : krynn_game(record.game)                       ? champions_traits(record)
               : secret                                        ? secret_traits(record)
               : kit                                           ? kit_traits(record)
               : record.game == GoldBoxGame::treasures_of_the_savage_frontier
                   ? treasures_traits(record)
               : record.game == GoldBoxGame::gateway_to_the_savage_frontier ? gateway_traits(record)
                                                                            : 0;
    const bool late = record.game == GoldBoxGame::pools_of_darkness ||
                      record.game == GoldBoxGame::treasures_of_the_savage_frontier ||
                      record.game == GoldBoxGame::dark_queen_of_krynn || kit;
    if (late && (record.target_flags & 0x10) != 0)
    {
        c.traits |= trait::poison_proof;
    }
    if (late && (record.creature_type_flags & 0x40) != 0)
    {
        c.traits |= trait::hold_animal;
    }
    if ((late || record.game == GoldBoxGame::death_knights_of_krynn) &&
        (record.target_flags & 0x08) != 0)
    {
        c.traits |= trait::immune_to_death_magic;
    }
    if (kit && (record.creature_type_flags & 2) != 0)
    {
        c.traits |= trait::mammal;
    }
    if (kit && (record.target_flags & 2) != 0)
    {
        c.traits |= trait::mind_spell_target;
    }
    if ((record.creature_type_flags & 0x45) != 0)
    {
        c.traits |= trait::animal_invisibility_mask;
    }
    if (krynn_game(record.game) && l.mage > 0 && record.robe_order >= 1 && record.robe_order <= 3)
    {
        c.effects.push_back(
            {death_knights_effect::casting_moon, 0, 4 * record.robe_order + 2, false});
    }
    c.magic_resistance = record.magic_resistance;
    c.items = usable_items(carried, record.game);
    // Memorized spells; those still being learned (bit 0x80) are not ready.
    for (const auto memorized : record.memorized_spells)
    {
        if (memorized != 0 && memorized < 0x80)
        {
            if (const int number = canonical_spell(memorized, record.game))
            {
                c.spells.push_back(number);
            }
        }
    }
    c.race = combat_race(record);
    c.weapon_type = weapon ? weapon->item.type : -1;
    c.striker = striker_of(carried, weapon, record.game);
    c.wards_gaze = std::any_of(carried.begin(), carried.end(),
                               [](const CarriedItem &item)
                               {
                                   return item.item.readied() && wards_gaze(item.item);
                               });
    c.mirror = std::any_of(carried.begin(), carried.end(),
                           [](const CarriedItem &item)
                           {
                               const auto &words = item.item.name_components;
                               return item.item.readied() &&
                                      std::find(words.begin(), words.end(), 118) != words.end();
                           });
    // The kit's gaze turns back on a gazer from one with its effect 72, as
    // Secret's does (effects.c, fx_stone_gaze), and Treasures' from one with
    // the same effect (effhndlr.pas, EffPetrifyingGaze and EffParalyzeGaze).
    if (secret || kit || record.game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        c.mirror = std::ranges::any_of(carried, reflects_gazes) ||
                   std::ranges::any_of(effects,
                                       [](const por::EffectRecord &effect)
                                       {
                                           return effect.code == secret_reflection;
                                       });
    }
    // Code 0 is no effect: the original dispatches none for it.
    for (const auto &effect : effects)
    {
        if (effect.code != 0)
        {
            c.effects.push_back({canonical_effect(effect.code, record.game), effect.duration_raw,
                                 effect.data, effect.table_flag != 0});
        }
    }
    // What its readied items give, unless its record holds the effect already,
    // as a monster's saved with its items does.
    for (const auto &item : carried)
    {
        const auto granted = granted_effect(item, record.game);
        if (granted &&
            std::ranges::find(c.effects, granted->code, &Effect::code) == c.effects.end())
        {
            c.effects.push_back(*granted);
        }
    }
    // A Girdle of the Dwarves saves against poison as a dwarf does. The
    // originals after Pool raise the number to roll instead (RecalcSaves), a
    // slip that makes the save worse (the owner, 2026-12-20).
    const bool girdle =
        std::ranges::any_of(carried,
                            [&record](const CarriedItem &item)
                            {
                                return item_power(item, record.game) == power::dwarves;
                            });
    if (girdle && record.game != GoldBoxGame::pool_of_radiance &&
        std::ranges::find(c.effects, detail::effect::constitution_poison_save, &Effect::code) ==
            c.effects.end())
    {
        c.effects.push_back({detail::effect::constitution_poison_save, 0, 255, false});
    }
    // Dark Queen's behind_target also admits its raw effect 190 without thief levels.
    if (record.game == GoldBoxGame::dark_queen_of_krynn && !c.thief_level &&
        std::ranges::find(c.effects, canonical_effect(190, record.game), &Effect::code) !=
            c.effects.end())
    {
        c.backstabs = secret_backstab_weapon(weapon, record.game);
    }
    return c;
}

namespace
{
// What a game's readied items do to scores (fxengine.pas, RecalcAbility, as
// its ToggleItemEffect calls it): Curse and Gateway every score; Treasures
// Strength and Dexterity; the others, and Unlimited Adventures (the kit's
// fxcore.c, fx_stat_recalc), Strength alone; Pool of Radiance none, its
// special byte naming a handler of its own (with_pool_items).
enum class ItemScores
{
    none,
    strength,
    strength_and_dexterity,
    every_score
};

ItemScores item_scores(GoldBoxGame game) noexcept
{
    switch (game)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
        return ItemScores::every_score;
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return ItemScores::strength_and_dexterity;
    case GoldBoxGame::secret_of_the_silver_blades:
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::unlimited_adventures:
    case GoldBoxGame::dark_queen_of_krynn:
        return ItemScores::strength;
    default:
        return ItemScores::none;
    }
}

// The ability an ioun stone's effect byte names (the original's C_Stat).
enum class Score
{
    strength,
    intelligence,
    wisdom,
    dexterity,
    constitution,
    charisma
};

// Strength as the items give it: the best of the creature's own and each
// girdle's, gauntlets' or ioun stone's, unless a Robe of Powerlessness
// leaves it 3. A girdle (85h) gives 18/00 at effect 0 and 18 more than its
// effect above, up to 24 in the games with Curse's table, without end in
// Treasures', Pools of Darkness's, Dark Queen's and the kit's; 83h gives
// 18/00 in all but Curse and Gateway, which have no such power.
std::pair<int, int> strength_with_items(const por::AbilityScores &own,
                                        std::span<const CarriedItem> carried, GoldBoxGame game)
{
    const ItemScores scores = item_scores(game);
    const bool capped = game == GoldBoxGame::curse_of_the_azure_bonds ||
                        game == GoldBoxGame::gateway_to_the_savage_frontier ||
                        game == GoldBoxGame::secret_of_the_silver_blades ||
                        game == GoldBoxGame::champions_of_krynn ||
                        game == GoldBoxGame::death_knights_of_krynn;
    int strength = own.strength, exceptional = own.exceptional_strength;
    bool powerless = false;
    const auto offer = [&](int given, int given_exceptional)
    {
        if (stronger_than(given, given_exceptional, strength, exceptional))
        {
            strength = given;
            exceptional = given_exceptional;
        }
    };
    for (const auto &item : carried)
    {
        const auto code = item_power(item, game);
        const int effect = item.item.effect_codes[1];
        if (code == power::giant_strength && (!capped || effect <= 6))
        {
            offer(std::min(18 + effect, 25), effect == 0 ? 100 : 0);
        }
        if (code == power::strength_18_00 && game != GoldBoxGame::curse_of_the_azure_bonds &&
            game != GoldBoxGame::gateway_to_the_savage_frontier)
        {
            offer(18, 100);
        }
        if (scores != ItemScores::every_score)
        {
            continue;
        }
        if (code == power::ioun_stone && effect == static_cast<int>(Score::strength) &&
            own.strength < 18)
        {
            offer(own.strength + 1, 0);
        }
        powerless = powerless || code == power::powerlessness;
    }
    return powerless ? std::pair{3, 0} : std::pair{strength, exceptional};
}

// What an ioun stone adds to the score it names: 1 below 18.
int ioun_bonus(int code, int effect, Score score, int own) noexcept
{
    return code == power::ioun_stone && effect == static_cast<int>(score) && own < 18 ? 1 : 0;
}

// Pool of Radiance's special byte names an effect handler, not a power
// (viewchar.pas, ToggleReadyItem). Only Gauntlets of Ogre Power's, 131
// (effhndlr.pas, EffGauntlets), changes a score: Strength 18/00 where that
// beats the current Strength (fxengine.pas, AdjustForNewStrength), which
// putting them away restores.
por::AbilityScores with_pool_items(por::AbilityScores scores, std::span<const CarriedItem> carried)
{
    constexpr int gauntlets_handler = 131;
    const bool gauntlets_readied = std::ranges::any_of(
        carried,
        [](const CarriedItem &c)
        {
            return c.item.readied() && c.item.effect_codes[2] == gauntlets_handler;
        });
    if (gauntlets_readied && stronger_than(18, 100, scores.strength, scores.exceptional_strength))
    {
        scores.strength = 18;
        scores.exceptional_strength = 100;
    }
    return scores;
}
} // namespace

por::AbilityScores abilities_with_items(const por::CharacterRecord &record,
                                        std::span<const CarriedItem> carried)
{
    const auto game = record.game;
    const auto &own = record.abilities;
    auto scores = record.current_abilities;
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return with_pool_items(scores, carried);
    }
    const ItemScores kind = item_scores(game);
    if (kind == ItemScores::none)
    {
        return scores;
    }
    std::array<bool, 6> touched{};
    int dexterity = own.dexterity, constitution = own.constitution, intelligence = own.intelligence,
        wisdom = own.wisdom, charisma = own.charisma;
    std::optional<int> wit; // Intelligence set outright, the last item's.
    for (const auto &item : carried)
    {
        const auto code = item_power(item, game);
        if (!code)
        {
            continue;
        }
        const int effect = item.item.effect_codes[1];
        const auto touch = [&touched](Score score)
        {
            touched[static_cast<std::size_t>(score)] = true;
        };
        if (*code == power::giant_strength || *code == power::strength_18_00 ||
            *code == power::powerlessness ||
            (*code == power::ioun_stone && effect == static_cast<int>(Score::strength)))
        {
            touch(Score::strength);
        }
        if (kind == ItemScores::strength)
        {
            continue;
        }
        // Gauntlets of Dexterity give 4 to a Dexterity up to 6, 2 up to 13,
        // 1 above; Gauntlets of Fumbling take 2.
        if (*code == power::dexterity && !special_82_grants(game))
        {
            dexterity += own.dexterity <= 6 ? 4 : own.dexterity <= 13 ? 2 : 1;
            touch(Score::dexterity);
        }
        if (*code == power::fumbling)
        {
            dexterity -= 2;
            touch(Score::dexterity);
        }
        dexterity += ioun_bonus(*code, effect, Score::dexterity, own.dexterity);
        if (*code == power::ioun_stone && effect == static_cast<int>(Score::dexterity))
        {
            touch(Score::dexterity);
        }
        if (kind == ItemScores::strength_and_dexterity)
        {
            continue;
        }
        // A Girdle of the Dwarves gives 1 Constitution and takes 1 Charisma;
        // a Hat of Stupidity leaves Intelligence 7 and a Robe of
        // Powerlessness 3.
        if (*code == power::dwarves)
        {
            ++constitution;
            --charisma;
            touch(Score::constitution);
            touch(Score::charisma);
        }
        if (*code == power::stupidity || *code == power::powerlessness)
        {
            wit = *code == power::stupidity ? 7 : 3;
            touch(Score::intelligence);
        }
        if (*code == power::ioun_stone)
        {
            constitution += ioun_bonus(*code, effect, Score::constitution, own.constitution);
            intelligence += ioun_bonus(*code, effect, Score::intelligence, own.intelligence);
            wisdom += ioun_bonus(*code, effect, Score::wisdom, own.wisdom);
            charisma += ioun_bonus(*code, effect, Score::charisma, own.charisma);
            if (effect >= 0 && effect < 6)
            {
                touch(static_cast<Score>(effect));
            }
        }
    }
    const auto byte = [](int score)
    {
        return static_cast<std::uint8_t>(std::clamp(score, 0, 255));
    };
    const auto is = [&touched](Score score)
    {
        return touched[static_cast<std::size_t>(score)];
    };
    if (is(Score::strength))
    {
        const auto [strength, exceptional] = strength_with_items(own, carried, game);
        scores.strength = byte(strength);
        scores.exceptional_strength = byte(exceptional);
    }
    scores.dexterity = is(Score::dexterity) ? byte(dexterity) : scores.dexterity;
    scores.constitution = is(Score::constitution) ? byte(constitution) : scores.constitution;
    scores.intelligence =
        is(Score::intelligence) ? byte(wit.value_or(intelligence)) : scores.intelligence;
    scores.wisdom = is(Score::wisdom) ? byte(wisdom) : scores.wisdom;
    scores.charisma = is(Score::charisma) ? byte(charisma) : scores.charisma;
    return scores;
}

ThiefSkillItem thief_skill_item(std::span<const CarriedItem> carried, GoldBoxGame game)
{
    if (game != GoldBoxGame::curse_of_the_azure_bonds &&
        game != GoldBoxGame::gateway_to_the_savage_frontier &&
        game != GoldBoxGame::champions_of_krynn)
    {
        return ThiefSkillItem::none;
    }
    for (const auto &item : carried)
    {
        const auto code = item_power(item, game);
        if (code == power::thievery)
        {
            return ThiefSkillItem::gloves_of_thievery;
        }
        if (code == power::dexterity)
        {
            return ThiefSkillItem::gauntlets_of_dexterity;
        }
    }
    return ThiefSkillItem::none;
}

std::array<int, 9> magic_user_slots_with_items(std::array<int, 9> slots,
                                               std::span<const CarriedItem> carried,
                                               GoldBoxGame game)
{
    const bool lower_levels = game == GoldBoxGame::curse_of_the_azure_bonds ||
                              game == GoldBoxGame::gateway_to_the_savage_frontier ||
                              game == GoldBoxGame::champions_of_krynn;
    const bool fifth_level = game == GoldBoxGame::secret_of_the_silver_blades ||
                             game == GoldBoxGame::treasures_of_the_savage_frontier ||
                             game == GoldBoxGame::pools_of_darkness ||
                             game == GoldBoxGame::dark_queen_of_krynn ||
                             game == GoldBoxGame::unlimited_adventures;
    for (const auto &item : carried)
    {
        if (!item.item.readied() || item.item.effect_codes[2] != 0x80 + power::wizardry)
        {
            continue;
        }
        if (lower_levels)
        {
            for (std::size_t level = 0; level < 3; ++level)
            {
                slots[level] *= 2;
            }
        }
        if (fifth_level)
        {
            slots[4] *= 2;
        }
        // Dark Queen and the kit count the first ring alone (herostat.c,
        // recalc_spells).
        if (game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures)
        {
            break;
        }
    }
    return slots;
}

bool bless_crossbow(por::ItemRecord &item, const por::ItemTemplate &type, std::string_view name)
{
    namespace bit = por::item_property;
    if (type.worn_location != 0 || !type.has(bit::fires_ammunition) ||
        !type.has(bit::fires_quarrels) || type.has(bit::thrown))
    {
        return false;
    }
    if (!item.stored_name.starts_with(blessed_crossbow_prefix))
    {
        item.stored_name = std::string(blessed_crossbow_prefix) + std::string(name);
        // The original-item key carries the name bytes into combat and saves.
        constexpr std::size_t max_name = 45;
        item.stored_name.resize(std::min(item.stored_name.size(), max_name));
        item.raw[0] = static_cast<std::uint8_t>(item.stored_name.size());
        std::ranges::fill(std::span(item.raw).subspan(1, max_name), 0);
        std::ranges::copy(item.stored_name, item.raw.begin() + 1);
    }
    return true;
}

AmmunitionTypes ammunition_types(GoldBoxGame game) noexcept
{
    // The native ready routines assign these item types to the arrow and
    // quarrel slots; only the later titles accept the special quarrel too.
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier ||
        game == GoldBoxGame::unlimited_adventures || game == GoldBoxGame::dark_queen_of_krynn)
    {
        return {30, 12, 74};
    }
    if (game == GoldBoxGame::secret_of_the_silver_blades ||
        game == GoldBoxGame::champions_of_krynn || game == GoldBoxGame::death_knights_of_krynn)
    {
        return {30, 12};
    }
    return {73, 28};
}

bool launcher_shoots(const por::ItemTemplate &launcher, std::uint8_t ammunition,
                     GoldBoxGame game) noexcept
{
    namespace bit = por::item_property;
    if (launcher.has(bit::thrown) || !launcher.has(bit::fires_ammunition))
    {
        return false;
    }
    const auto types = ammunition_types(game);
    // A launcher that takes both shoots quarrels (missile_of).
    if (launcher.has(bit::fires_quarrels))
    {
        return types.shot_as_quarrel(ammunition);
    }
    return launcher.has(bit::fires_arrows) && ammunition == types.arrows;
}

bool elf_weapon(std::uint8_t type, GoldBoxGame game) noexcept
{
    if (game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures)
    {
        return type == 18 || type == 19 || (type >= 21 && type <= 27);
    }
    if (game == GoldBoxGame::secret_of_the_silver_blades || vga_engine(game) || krynn_game(game))
    {
        return type == 18 || type == 19 || (type >= 22 && type <= 26);
    }
    return type == 36 || type == 37 || (type > 40 && type < 45);
}

std::vector<Effect> saved_character_effects(std::span<const por::EffectRecord> rows,
                                            GoldBoxGame game)
{
    std::vector<Effect> effects;
    for (const auto &row : rows)
    {
        if (row.code)
        {
            effects.push_back({canonical_effect(row.code, game), row.duration_raw, row.data,
                               row.table_flag != 0, row.code});
        }
    }
    return effects;
}

std::vector<Effect> sequel_effects(std::span<const Effect> effects, GoldBoxGame earlier,
                                   GoldBoxGame sequel)
{
    std::vector<Effect> result;
    for (auto e : effects)
    {
        int native = e.saved_native_id;
        if (!native)
        {
            // Character history markers have no DOS effect number.
            if (e.code == age_in_years || e.code == strength_wasted || e.code == restoring)
            {
                continue;
            }
            // A spell cast by the rebuilt game holds its canonical handler number.
            for (int id = 1; id <= 255; ++id)
            {
                if (canonical_effect(id, earlier) == e.code)
                {
                    native = id;
                    break;
                }
            }
        }
        if (sequel == GoldBoxGame::treasures_of_the_savage_frontier)
        {
            // DOS RemapLegacyType rejects every other Gateway effect.
            static constexpr std::pair<int, int> allowed[] = {{97, 97},  {26, 26}, {47, 47},
                                                              {48, 48},  {18, 7},  {107, 95},
                                                              {124, 18}, {8, 8},   {134, 105}};
            const auto found = std::ranges::find(allowed, native, &std::pair<int, int>::first);
            native = found == std::end(allowed) ? 0 : found->second;
        }
        if (native)
        {
            e.code = canonical_effect(native, sequel);
            e.saved_native_id = static_cast<std::uint8_t>(native);
            result.push_back(e);
        }
    }
    return result;
}

void remove_finished_imported_effects(std::vector<Effect> &effects, GoldBoxGame game)
{
    // The native PostCbt tables, independent of an effect's duration or onRemove callback.
    static constexpr std::uint8_t champions_secret[]{3, 11, 21, 23, 27, 35, 40, 51, 52, 53, 31};
    static constexpr std::uint8_t gateway[]{3,  11, 13,  21,  23,  27,  35,  40, 51, 52,
                                            53, 91, 136, 137, 139, 142, 144, 31, 150};
    static constexpr std::uint8_t dark_queen[]{3,  11,  21,  23,  27,  35,  31,  51,  52,
                                               53, 120, 118, 111, 106, 178, 177, 149, 77};
    static constexpr std::uint8_t death_knights[]{3,  6,  11, 13, 21, 23,  27,  30,  35, 40,
                                                  52, 53, 57, 31, 77, 107, 108, 111, 118};
    static constexpr std::uint8_t pools[]{3,  11, 21,  23,  27,  35,  31, 51,
                                          52, 53, 120, 118, 111, 106, 77};
    static constexpr std::uint8_t treasures[]{3,  11,  21,  23,  27,  35, 31,  51, 52,
                                              53, 120, 118, 111, 106, 77, 156, 42};
    std::span<const std::uint8_t> cleared;
    switch (game)
    {
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::secret_of_the_silver_blades:
        cleared = champions_secret;
        break;
    case GoldBoxGame::gateway_to_the_savage_frontier:
        cleared = gateway;
        break;
    case GoldBoxGame::dark_queen_of_krynn:
        cleared = dark_queen;
        break;
    case GoldBoxGame::death_knights_of_krynn:
        cleared = death_knights;
        break;
    case GoldBoxGame::pools_of_darkness:
        cleared = pools;
        break;
    case GoldBoxGame::treasures_of_the_savage_frontier:
        cleared = treasures;
        break;
    default:
        return;
    }
    for (const auto id : cleared)
    {
        const auto found = std::ranges::find(effects, id, &Effect::saved_native_id);
        if (found != effects.end())
        {
            effects.erase(found);
        }
    }
}

int barkskin_spell_effect(GoldBoxGame game) noexcept
{
    switch (game)
    {
    case GoldBoxGame::death_knights_of_krynn:
        return canonical_effect(48, game);
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
    case GoldBoxGame::dark_queen_of_krynn:
    case GoldBoxGame::unlimited_adventures:
        return canonical_effect(13, game);
    default:
        return 0;
    }
}

// Pool's magic.pas::SpellAnimateDead and effhndlr.pas::EffAnimateDead.
void apply_pool_animation(Combatant &target, bool npc)
{
    target.undead_level = 2;
    target.movement = 6;
    target.attack_level = 0;
    target.spells.clear();
    target.creature_type = 4;
    target.morale = npc ? pool_animated_npc : pool_animated_member;
}

void end_pool_animation(Combatant &target)
{
    target.creature_type = 0;
    target.undead_level = 0;
    target.movement = 12;
    target.attack_level = level_in(target.class_levels, ClassSlot::fighter);
    if (target.morale == pool_animated_member)
    {
        target.morale = 0;
    }
}

bool lasting_condition(const Effect &effect, GoldBoxGame game) noexcept
{
    static constexpr std::array<int, 40> lasting{
        33, 34, 43, 44, 55, 15, 22, 36, 268, 340, 341, 12, 38, strength_wasted, 23,
        // Treasures' romance's love (131), which its pair keeps.
        1331,
        // The spells cast in camp before a fight (camp.pas, NoncombatCastMenu),
        // Pools of Darkness's Protection from Fire, Fire Touch, Iron Skin and
        // Mind Blank among them, plus the two globes of invulnerability.
        1, 8, 9, 10, 14, 16, 17, 19, 20, 24, 25, 28, 37, 39, 41, 45, 46, 49, 263, 457, 519, 521,
        522, 523};
    constexpr int rot = 50, mummy_rot = 57, helpless = 31;
    const int code = effect.code;
    const bool pool_rot = game == GoldBoxGame::pool_of_radiance &&
                          (code == rot || code == mummy_rot || code == charisma_rotted);
    // The kit's rot: no healing (its 215, the fight's 50), the months it
    // rots, and the Charisma it has taken.
    const bool kit_rot = game == GoldBoxGame::unlimited_adventures &&
                         (code == rot || code == kit_rotting || code == charisma_rotted);
    // Champions' temple treats these native conditions after combat as well
    // (temple.pas, CureWounds). Their canonical IDs differ from earlier games'.
    const bool champions_ailment =
        game == GoldBoxGame::champions_of_krynn &&
        (code == canonical_effect(50, game) || code == canonical_effect(57, game) ||
         code == canonical_effect(68, game));
    const bool helpless_for_good = code == helpless && effect.minutes == 0;
    const bool native_venom =
        game == GoldBoxGame::dark_queen_of_krynn &&
        (code == dark_queen_effect::venomed || code == dark_queen_effect::rot_recovery ||
         code == kit_rotting || code == charisma_rotted ||
         code == dark_queen_effect::spore_infection || code == dark_queen_effect::green_fire ||
         code == 113);
    const bool fire_shield = game != GoldBoxGame::pool_of_radiance && !is_buck_rogers(game) &&
                             (code == 250 || code == 254 || code == 343);
    const bool animal_spell =
        (code == 269 && game != GoldBoxGame::pool_of_radiance) ||
        (game == GoldBoxGame::death_knights_of_krynn && code == canonical_effect(69, game));
    // The charged items' own effects, which no game's clean-up after a fight
    // takes away (gdconsts.pas, its lists of effects).
    constexpr int dust = 71, resist_paralysis = 109, breath_protection = 273;
    const bool item_power =
        code == dust || code == resist_paralysis || code == breath_protection || code == empowered;
    const bool manual = game == GoldBoxGame::pool_of_radiance &&
                        (code == studying_manual || code == training_with_manual ||
                         code == constitution_heals || code == manual_finished);
    const bool kit_detection = game == GoldBoxGame::unlimited_adventures && code == 5;
    return (game == GoldBoxGame::unlimited_adventures && code == ua_cure_allowance) ||
           (code != 0 && code == barkskin_spell_effect(game)) || fire_shield || animal_spell ||
           (game == GoldBoxGame::pool_of_radiance && code == pool_animation) || kit_detection ||
           effect.saved_native_id != 0 || pool_rot || kit_rot || champions_ailment ||
           helpless_for_good || item_power || manual || native_venom ||
           std::ranges::find(lasting, code) != lasting.end();
}

HammerMaking hammer_making(GoldBoxGame game) noexcept
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return {20, 243, 137, false, false};
    }
    if (game == GoldBoxGame::curse_of_the_azure_bonds ||
        game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return {20, 243, 0xA0, true, false};
    }
    if (game == GoldBoxGame::unlimited_adventures)
    {
        return {6, 121, 0x89, false, true};
    }
    return {6, 121, 0x80, false, true};
}

bool original_scroll_type(GoldBoxGame game, unsigned type, unsigned slot) noexcept
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return slot >= 11 && slot <= 13;
    case GoldBoxGame::secret_of_the_silver_blades:
    case GoldBoxGame::dark_queen_of_krynn:
    case GoldBoxGame::unlimited_adventures:
        return type == 39 || type == 40 || type == 73;
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return type == 39 || type == 40;
    default:
        return false;
    }
}

void clear_scroll_entry(por::ItemRecord &item, unsigned entry, GoldBoxGame game)
{
    if (entry >= item.effect_codes.size() || !item.effect_codes[entry])
    {
        return;
    }
    item.effect_codes[entry] = item.raw[60 + entry] = 0;
    const bool early = game == GoldBoxGame::pool_of_radiance ||
                       game == GoldBoxGame::curse_of_the_azure_bonds ||
                       game == GoldBoxGame::gateway_to_the_savage_frontier;
    const unsigned word = early ? 1 : 0;
    const unsigned one_spell = early ? 210 : 100;
    auto &name = item.name_components[word];
    // Some unnumbered records (including older saved items) contain only
    // spell bytes. Only a native count word changes when a spell is spent.
    if (name >= one_spell && name <= one_spell + 2)
    {
        item.raw[47 + word] = --name;
    }
}

bool is_spiritual_hammer(const por::ItemRecord &item, GoldBoxGame game) noexcept
{
    // Campaigns saved before the kit's native item was restored may still
    // hold the older Curse-style conjured hammer until its spell expires.
    if (game == GoldBoxGame::unlimited_adventures && item.type == 20 &&
        item.name_components[2] == 243 && item.effect_codes[1] == 23 &&
        item.effect_codes[2] == 0xA0)
    {
        return true;
    }
    const auto making = hammer_making(game);
    return item.type == making.type && item.name_components[2] == making.name_word;
}

por::ItemRecord spiritual_hammer_record(GoldBoxGame game) noexcept
{
    // Its power is the spell's effect, 23.
    constexpr std::uint8_t spiritual_hammer_effect = 23;
    const auto making = hammer_making(game);
    por::ItemRecord item;
    item.type = making.type;
    item.name_components = {0, making.type, making.name_word};
    item.magic_bonus = 1;
    item.effect_codes = {0, spiritual_hammer_effect, making.special};
    item.raw[46] = item.type;
    item.raw[47 + 1] = item.name_components[1];
    item.raw[47 + 2] = item.name_components[2];
    item.raw[50] = 1;
    item.raw[61] = item.effect_codes[1];
    item.raw[62] = item.effect_codes[2];
    return item;
}

namespace
{
constexpr std::string_view rested_format = "rested";
constexpr std::string_view imported_rested_format = "rested2";
} // namespace

CarriedState carried_state(std::string_view resources, GoldBoxGame game)
{
    CarriedState carried;
    if (resources.starts_with(rested_format))
    {
        const bool imported = resources.starts_with(imported_rested_format);
        std::istringstream in{std::string(
            resources.substr(imported ? imported_rested_format.size() : rested_format.size()))};
        Effect effect;
        int on_remove{};
        while (in >> std::ws && !in.eof())
        {
            if (!(in >> effect.code >> effect.minutes >> effect.strength >> on_remove) ||
                effect.code <= 0 || effect.minutes < 0 || effect.strength < 0 || on_remove < 0 ||
                on_remove > (imported ? 511 : 1))
            {
                throw std::invalid_argument("Invalid saved effect record");
            }
            effect.on_remove = (on_remove & 1) != 0;
            effect.saved_native_id = static_cast<std::uint8_t>(on_remove / 2);
            carried.conditions.push_back(effect);
        }
        return carried;
    }
    carried.last_fight = Combatant::decode(resources, game);
    if (carried.last_fight)
    {
        std::ranges::copy_if(carried.last_fight->effects, std::back_inserter(carried.conditions),
                             [game](const Effect &e)
                             {
                                 return lasting_condition(e, game);
                             });
    }
    return carried;
}

bool enabled_for_battle_experience(const rules::VitalState &state, GoldBoxGame game)
{
    if (state.dead || state.hit_points <= 0 || state.description == stoned_description)
    {
        return false;
    }
    // Animate Dead restores HP and places the member on the battlefield.
    // The native ANIMATED status still bars both division and payment.
    const auto carried = carried_state(state.resources, game);
    const auto &effects = carried.last_fight ? carried.last_fight->effects : carried.conditions;
    return std::ranges::find(effects, 32, &Effect::code) == effects.end();
}

std::string rested_state(std::span<const Effect> conditions)
{
    if (conditions.empty())
    {
        return {};
    }
    const bool imported = std::ranges::any_of(conditions,
                                              [](const Effect &e)
                                              {
                                                  return e.saved_native_id != 0;
                                              });
    std::string text(imported ? imported_rested_format : rested_format);
    for (const auto &e : conditions)
    {
        text += ' ' + std::to_string(e.code) + ' ' + std::to_string(e.minutes) + ' ' +
                std::to_string(e.strength) + ' ' + std::to_string(effect_flags(e));
    }
    return text;
}

std::vector<std::string_view> saved_record_formats()
{
    return {profile_format,          native_profile_format,
            imported_profile_format, imported_progression_format,
            imported_rested_format,  ground_record_format};
}

namespace
{
using UsabilityBits = std::array<std::uint8_t, class_slot_count>;

// Each game's usability bit by OpenGoldBox's class slot: cleric, druid,
// fighter, paladin, ranger, magic-user, thief, and monk or Krynn knight. Most
// games from Curse on give the ranger the paladin's bit; the Krynn games move
// the druid's and knight's bits. Dark Queen keeps its knight where the druid
// was (its slot 1, bit 10h); here the knight stays in the eighth slot.
[[nodiscard]] UsabilityBits usability_bits(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:       // gdconsts.pas, classItemMasks
    case GoldBoxGame::gateway_to_the_savage_frontier: // gdconsts.pas, createClassBits
        return {0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04, 0x20};
    case GoldBoxGame::secret_of_the_silver_blades:      // gdconsts.pas, classMaskTbl
    case GoldBoxGame::pools_of_darkness:                // gdconsts.pas, classMaskBit
    case GoldBoxGame::treasures_of_the_savage_frontier: // gdconsts.pas, classMaskBit
    case GoldBoxGame::unlimited_adventures:             // combtab.c, class_mask_bits
        return {0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04, 0x00};
    case GoldBoxGame::champions_of_krynn:     // gdconsts.pas, classMaskTable
    case GoldBoxGame::death_knights_of_krynn: // gdconsts.pas, classMaskBits
        return {0x02, 0x20, 0x08, 0x40, 0x80, 0x01, 0x04, 0x10};
    case GoldBoxGame::dark_queen_of_krynn: // combtab.c, class_mask_bits
        return {0x02, 0x00, 0x08, 0x40, 0x80, 0x01, 0x04, 0x10};
    default: // Pool of Radiance's gdconsts.pas, usabilityBit
        return {0x02, 0x10, 0x08, 0x40, 0x80, 0x01, 0x04, 0x20};
    }
}

constexpr std::uint8_t magic_user_scroll_type = 39, hoopak_type = 67;
constexpr unsigned kender_race = 5;
} // namespace

std::uint8_t usability_of(const std::array<int, 8> &class_levels, GoldBoxGame game)
{
    const auto bits_of = usability_bits(game);
    std::uint8_t bits = 0;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        if (class_levels[at] > 0)
        {
            bits |= bits_of[at];
        }
    }
    return bits;
}

ItemUser item_user(const por::CharacterRecord &record)
{
    return {record.item_limit, record.race, record.robe_order, record.levels.thief};
}

std::optional<ReadyRefusal> class_refusal(const CarriedItem &chosen, const ItemUser &user,
                                          GoldBoxGame game)
{
    const bool kender_hoopak = chosen.item.type == hoopak_type && user.race == kender_race;
    // Dark Queen lets a kender ready a hoopak whatever its classes.
    const bool class_waived = game == GoldBoxGame::dark_queen_of_krynn && kender_hoopak;
    if ((chosen.type.class_restrictions & user.usability) == 0 && !class_waived)
    {
        return ReadyRefusal::wrong_class;
    }
    if (!krynn_game(game))
    {
        return std::nullopt;
    }
    if (chosen.item.type == hoopak_type && !kender_hoopak)
    {
        return ReadyRefusal::kender_only;
    }
    const auto marks = chosen.item.hidden_name_words;
    const bool own_robe =
        (user.robe_order == 1 && (marks & 0x20)) || (user.robe_order == 2 && (marks & 0x10));
    if (chosen.item.type != magic_user_scroll_type || own_robe)
    {
        return std::nullopt;
    }
    if (game == GoldBoxGame::champions_of_krynn || user.thief_level == 0)
    {
        return ReadyRefusal::wrong_magical_order;
    }
    if (user.thief_level < 10)
    {
        return ReadyRefusal::thief_level_too_low;
    }
    return std::nullopt;
}

namespace
{
// Whether `other`, readied, holds the place `chosen` would take: one place
// up to the boots, or one stack of arrows or of quarrels.
bool holds_place_of(const CarriedItem &chosen, const CarriedItem &other, GoldBoxGame game)
{
    constexpr std::uint8_t boots_slot = 8;
    const auto place = chosen.type.worn_location;
    const auto ammunition = ammunition_types(game);
    const bool shot =
        chosen.item.type == ammunition.arrows || ammunition.shot_as_quarrel(chosen.item.type);
    const bool same_place = place <= boots_slot && other.type.worn_location == place;
    // Quarrels and blessed bolts fill the one bolt place.
    const bool same_stack = shot && (other.item.type == chosen.item.type ||
                                     (ammunition.shot_as_quarrel(other.item.type) &&
                                      ammunition.shot_as_quarrel(chosen.item.type)));
    return same_place || same_stack;
}
} // namespace

std::optional<ReadyRefusal> readying_refusal(const CarriedItem &chosen,
                                             std::span<const CarriedItem> readied,
                                             const ItemUser &user, GoldBoxGame game)
{
    if (const auto refusal = class_refusal(chosen, user, game))
    {
        return refusal;
    }
    const auto place = chosen.type.worn_location;
    unsigned hands = chosen.type.hands, rings = 0;
    for (const auto &other : readied)
    {
        hands += other.type.hands;
        rings += other.type.worn_location == first_ring_slot ? 1 : 0;
        if (holds_place_of(chosen, other, game))
        {
            return ReadyRefusal::place_taken;
        }
    }
    if (place == first_ring_slot && rings >= 2)
    {
        return ReadyRefusal::place_taken;
    }
    if (hands > 2)
    {
        return ReadyRefusal::hands_full;
    }
    return std::nullopt;
}

std::optional<int> aligned_weapon_burn(const por::ItemRecord &item, int alignment,
                                       GoldBoxGame game) noexcept
{
    constexpr int aligned_weapon = 132;
    const int bound = item.effect_codes[1];
    if (game != GoldBoxGame::pool_of_radiance || item.effect_codes[2] != aligned_weapon ||
        (bound & 0x0F) == alignment)
    {
        return std::nullopt;
    }
    return bound >> 4;
}

bool too_heavy_a_boulder(const por::ItemRecord &item, int strength, GoldBoxGame game) noexcept
{
    constexpr int boulder = 135, giant_strength = 19;
    return game == GoldBoxGame::pool_of_radiance && item.effect_codes[2] == boulder &&
           strength < giant_strength;
}

bool stones_bearer(const por::ItemRecord &item, GoldBoxGame game) noexcept
{
    constexpr int stone_self = 140, grants_effect = 0x80;
    return game == GoldBoxGame::dark_queen_of_krynn && item.effect_codes[1] == stone_self &&
           item.effect_codes[2] == grants_effect;
}

namespace
{
// The one readied item that holds the place `chosen` would take; none when
// the place is free or more than one holds it.
std::optional<std::size_t> item_in_place(const CarriedItem &chosen,
                                         std::span<const CarriedItem> readied, GoldBoxGame game)
{
    std::optional<std::size_t> holder;
    for (std::size_t at = 0; at < readied.size(); ++at)
    {
        if (!holds_place_of(chosen, readied[at], game))
        {
            continue;
        }
        if (holder)
        {
            return std::nullopt;
        }
        holder = at;
    }
    return holder;
}
} // namespace

std::vector<std::size_t> items_in_the_way(const CarriedItem &chosen,
                                          std::span<const CarriedItem> readied, GoldBoxGame game)
{
    constexpr unsigned all_hands = 2;
    std::vector<std::size_t> in_the_way;
    const auto holder = item_in_place(chosen, readied, game);
    if (holder)
    {
        in_the_way.push_back(*holder);
    }
    unsigned hands = chosen.type.hands;
    std::vector<std::size_t> holding;
    for (std::size_t at = 0; at < readied.size(); ++at)
    {
        if (at != holder && readied[at].type.hands > 0)
        {
            hands += readied[at].type.hands;
            holding.push_back(at);
        }
    }
    if (hands <= all_hands)
    {
        return in_the_way;
    }
    if (chosen.type.hands >= all_hands)
    {
        in_the_way.insert(in_the_way.end(), holding.begin(), holding.end());
        return in_the_way;
    }
    // A one-handed item takes a hand from the one two-handed item readied.
    const auto two_handed = std::ranges::find_if(holding,
                                                 [&](std::size_t at)
                                                 {
                                                     return readied[at].type.hands >= all_hands;
                                                 });
    if (two_handed != holding.end() && hands - readied[*two_handed].type.hands <= all_hands)
    {
        in_the_way.push_back(*two_handed);
    }
    return in_the_way;
}

namespace
{
constexpr std::string_view fight_record_format = "FIGHTRECORD1";
constexpr std::string_view native_fight_record_format = "FIGHTRECORD2";
// A record that changed class also keeps its earlier levels and its level
// at the change.
constexpr std::string_view dual_class_fight_record_format = "FIGHTRECORD3";
constexpr std::string_view krynn_dual_fight_record_format = "FIGHTRECORD4";

bool changed_class(const por::CharacterRecord &r)
{
    const auto &e = r.levels_before_class_change;
    return r.level_at_class_change != 0 || e.cleric || e.druid || e.fighter || e.paladin ||
           e.ranger || e.mage || e.thief || e.monk;
}
} // namespace

std::string encode_fight_record(const por::CharacterRecord &r)
{
    std::vector<int> numbers;
    const auto add = [&numbers](auto... values)
    {
        (numbers.push_back(static_cast<int>(values)), ...);
    };
    const auto &a = r.current_abilities;
    add(r.game, a.strength, a.intelligence, a.wisdom, a.dexterity, a.constitution, a.charisma,
        a.exceptional_strength, r.base_thac0, r.base_armor_class, r.max_hit_points,
        r.base_movement);
    for (const auto &attack : r.base_attacks)
    {
        add(attack.attacks_per_two_rounds, attack.damage.count, attack.damage.sides,
            attack.damage.modifier);
    }
    const auto &v = r.saves;
    add(v.paralysis_poison_death, v.petrification_polymorph, v.rods_staves_wands, v.breath,
        v.spells);
    const auto &l = r.levels;
    add(l.cleric, l.druid, l.fighter, l.paladin, l.ranger, l.mage, l.thief, l.monk);
    add(r.npc_flag, r.race, r.alignment, r.type, r.icon_size_raw, r.highest_level_raw,
        r.undead_level, r.creature_type_flags, r.target_flags, r.magic_resistance,
        r.strength_bonus_flag_raw, r.item_limit, r.current.hit_points_raw);
    for (const auto coins : r.wealth)
    {
        add(coins);
    }
    // Earlier Krynn profiles also carry the caster's patron into and across a fight.
    const bool native = krynn_game(r.game);
    if (native)
    {
        add(r.deity, r.knight_order, r.robe_order);
    }
    const bool dual = r.game != GoldBoxGame::dark_queen_of_krynn && changed_class(r);
    if (dual)
    {
        const auto &e = r.levels_before_class_change;
        add(e.cleric, e.druid, e.fighter, e.paladin, e.ranger, e.mage, e.thief, e.monk,
            r.level_at_class_change);
    }
    add(r.name.size());
    for (const char c : r.name)
    {
        add(static_cast<unsigned char>(c));
    }
    std::string text(native && dual ? krynn_dual_fight_record_format
                     : native       ? native_fight_record_format
                     : dual         ? dual_class_fight_record_format
                                    : fight_record_format);
    for (const int number : numbers)
    {
        text += ' ' + std::to_string(number);
    }
    return text;
}

std::optional<por::CharacterRecord> decode_fight_record(std::string_view data)
{
    const bool krynn_dual = data.starts_with(krynn_dual_fight_record_format);
    const bool native = krynn_dual || data.starts_with(native_fight_record_format);
    const bool dual = krynn_dual || data.starts_with(dual_class_fight_record_format);
    if (!native && !dual && !data.starts_with(fight_record_format))
    {
        return std::nullopt;
    }
    std::istringstream in{std::string(data.substr(fight_record_format.size()))};
    std::vector<int> numbers;
    for (int number{}; in >> number;)
    {
        numbers.push_back(number);
    }
    const std::size_t fixed = 12 + 8 + 5 + 8 + 13 + 7 + 1 + (native ? 3 : 0) + (dual ? 9 : 0);
    if (!in.eof() || numbers.size() < fixed ||
        numbers.size() != fixed + static_cast<std::size_t>(std::max(numbers[fixed - 1], 0)))
    {
        return std::nullopt;
    }
    auto next = numbers.begin();
    const auto take = [&next](auto &field)
    {
        field = static_cast<std::remove_reference_t<decltype(field)>>(*next++);
    };
    por::CharacterRecord r;
    take(r.game);
    auto &a = r.current_abilities;
    for (auto *score : {&a.strength, &a.intelligence, &a.wisdom, &a.dexterity, &a.constitution,
                        &a.charisma, &a.exceptional_strength})
    {
        take(*score);
    }
    r.abilities = a;
    take(r.base_thac0);
    take(r.base_armor_class);
    take(r.max_hit_points);
    take(r.base_movement);
    for (auto &attack : r.base_attacks)
    {
        take(attack.attacks_per_two_rounds);
        take(attack.damage.count);
        take(attack.damage.sides);
        take(attack.damage.modifier);
    }
    auto &v = r.saves;
    for (auto *save : {&v.paralysis_poison_death, &v.petrification_polymorph, &v.rods_staves_wands,
                       &v.breath, &v.spells})
    {
        take(*save);
    }
    auto &l = r.levels;
    for (auto *level :
         {&l.cleric, &l.druid, &l.fighter, &l.paladin, &l.ranger, &l.mage, &l.thief, &l.monk})
    {
        take(*level);
    }
    for (auto *byte :
         {&r.npc_flag, &r.race, &r.alignment, &r.type, &r.icon_size_raw, &r.highest_level_raw,
          &r.undead_level, &r.creature_type_flags, &r.target_flags, &r.magic_resistance,
          &r.strength_bonus_flag_raw, &r.item_limit, &r.current.hit_points_raw})
    {
        take(*byte);
    }
    for (auto &coins : r.wealth)
    {
        take(coins);
    }
    if (native)
    {
        for (auto *order : {&r.deity, &r.knight_order, &r.robe_order})
        {
            take(*order);
        }
        if (!krynn_game(r.game) || r.deity > 7 || r.knight_order > 3 || r.robe_order > 3)
        {
            return std::nullopt;
        }
    }
    if (dual)
    {
        auto &e = r.levels_before_class_change;
        for (auto *level : {&e.cleric, &e.druid, &e.fighter, &e.paladin, &e.ranger, &e.mage,
                            &e.thief, &e.monk, &r.level_at_class_change})
        {
            take(*level);
        }
    }
    ++next;
    while (next != numbers.end())
    {
        r.name += static_cast<char>(*next++);
    }
    return r;
}

por::ClassLevels record_levels(const ClassLevels &levels) noexcept
{
    const auto level = [&levels](ClassSlot slot)
    {
        return static_cast<std::uint8_t>(level_in(levels, slot));
    };
    return {level(ClassSlot::cleric),  level(ClassSlot::druid),  level(ClassSlot::fighter),
            level(ClassSlot::paladin), level(ClassSlot::ranger), level(ClassSlot::magic_user),
            level(ClassSlot::thief),   level(ClassSlot::monk)};
}

// Fight profiles can include active former levels. Remove only the levels actually
// lost since the record supplied that profile; retain the separate original history.
por::ClassLevels live_scroll_levels(const por::CharacterRecord &reader,
                                    const ClassLevels &live) noexcept
{
    const auto baseline = levels_that_count(reader);
    const auto &now = reader.levels;
    const auto remaining = [&](std::uint8_t por::ClassLevels::*column, ClassSlot slot)
    {
        const int lost = std::max(0, baseline.*column - level_in(live, slot));
        return static_cast<std::uint8_t>(std::max(0, now.*column - lost));
    };
    using L = por::ClassLevels;
    return {remaining(&L::cleric, ClassSlot::cleric),   remaining(&L::druid, ClassSlot::druid),
            remaining(&L::fighter, ClassSlot::fighter), remaining(&L::paladin, ClassSlot::paladin),
            remaining(&L::ranger, ClassSlot::ranger),   remaining(&L::mage, ClassSlot::magic_user),
            remaining(&L::thief, ClassSlot::thief),     remaining(&L::monk, ClassSlot::monk)};
}

namespace
{
auto native_first_class(const por::ClassLevels &levels, GoldBoxGame game)
{
    // CKIT stores its knight in slot 1 (the normalized monk column).
    const std::array slots{
        levels.cleric,  game == GoldBoxGame::unlimited_adventures ? levels.monk : levels.druid,
        levels.fighter, levels.paladin,
        levels.ranger,  levels.mage,
        levels.thief};
    const auto first = std::ranges::find_if(slots,
                                            [](auto value)
                                            {
                                                return value != 0;
                                            });
    return std::pair{first - slots.begin(), first == slots.end() ? 0 : int(*first)};
}

por::ClassLevels scroll_menu_levels(const por::CharacterRecord &reader) noexcept
{
    const auto &now = reader.levels;
    const auto game = reader.game;
    if ((game != GoldBoxGame::gateway_to_the_savage_frontier &&
         game != GoldBoxGame::unlimited_adventures &&
         game != GoldBoxGame::secret_of_the_silver_blades &&
         game != GoldBoxGame::treasures_of_the_savage_frontier &&
         game != GoldBoxGame::pools_of_darkness) ||
        combat_race(reader) != human_race ||
        native_first_class(now, game).second <= reader.level_at_class_change)
    {
        return now;
    }
    const auto &old = reader.levels_before_class_change;
    return {std::max(now.cleric, old.cleric),   std::max(now.druid, old.druid),
            std::max(now.fighter, old.fighter), std::max(now.paladin, old.paladin),
            std::max(now.ranger, old.ranger),   std::max(now.mage, old.mage),
            std::max(now.thief, old.thief),     std::max(now.monk, old.monk)};
}

} // namespace

bool scroll_cleric(const por::CharacterRecord &reader) noexcept
{
    // These three AddScrollSpells procedures compare the old clerical level itself
    // with the threshold. Gateway and later engines ask their effective class level.
    if (reader.game == GoldBoxGame::curse_of_the_azure_bonds ||
        reader.game == GoldBoxGame::secret_of_the_silver_blades ||
        reader.game == GoldBoxGame::champions_of_krynn)
    {
        return reader.levels.cleric ||
               reader.levels_before_class_change.cleric > reader.level_at_class_change;
    }
    return scroll_menu_levels(reader).cleric > 0;
}

bool scroll_entry_usable(const por::CharacterRecord &reader, const Spell &known,
                         bool armored_in_combat) noexcept
{
    const auto game = reader.game;
    const bool secret = game == GoldBoxGame::secret_of_the_silver_blades;
    const bool queen = game == GoldBoxGame::dark_queen_of_krynn;
    if (!secret && !queen && game != GoldBoxGame::unlimited_adventures)
    {
        return true;
    }
    const auto levels = scroll_menu_levels(reader);
    const auto &scores = reader.current_abilities;
    switch (known.caster_class)
    {
    case SpellClass::cleric:
        return scores.wisdom > 8 &&
               (levels.cleric || levels.paladin > 8 || (queen && levels.monk > 5));
    case SpellClass::druid:
        return scores.wisdom > 8 && levels.ranger > (secret ? 6 : queen ? 7 : 0);
    case SpellClass::magic_user:
        return scores.intelligence > 8 &&
               ((levels.mage && !(armored_in_combat && combat_race(reader) == human_race)) ||
                levels.ranger > 8 || levels.thief > 10);
    default:
        return false;
    }
}

unsigned scroll_read_chance(const por::CharacterRecord &reader) noexcept
{
    const auto game = reader.game;
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return 100;
    }
    auto levels = reader.levels;
    if (game == GoldBoxGame::curse_of_the_azure_bonds ||
        game == GoldBoxGame::secret_of_the_silver_blades ||
        game == GoldBoxGame::gateway_to_the_savage_frontier ||
        game == GoldBoxGame::champions_of_krynn)
    {
        // FirstEarlierClass looks only at humans, even before requalification.
        if (combat_race(reader) == human_race)
        {
            const auto earlier = native_first_class(reader.levels_before_class_change, game).first;
            if (earlier == 0 || earlier == 5)
            {
                return 100;
            }
        }
    }
    else
    {
        levels = scroll_menu_levels(reader);
    }
    return levels.cleric || levels.mage ? 100U : levels.thief > 9 ? 75U : 0U;
}

por::ClassLevels active_earlier_levels(const por::CharacterRecord &record)
{
    return earlier_class_active(record) ? record.levels_before_class_change : por::ClassLevels{};
}

// The member's state with its conditions changed: its last fight's numbers
// keep the change, or after a rest only its conditions do.
void change_conditions(const rules::CharacterSheet &sheet, rules::VitalState &state,
                       const std::function<void(std::vector<Effect> &)> &change)
{
    auto carried = carried_state(state.resources, game_of(sheet.identity));
    if (carried.last_fight)
    {
        change(carried.last_fight->effects);
        state.resources = carried.last_fight->encode();
        return;
    }
    change(carried.conditions);
    state.resources = rested_state(carried.conditions);
}

void restore_friends(const rules::CharacterSheet &caster, rules::VitalState &state, int bonus,
                     int minutes)
{
    change_conditions(caster, state,
                      [&](std::vector<Effect> &effects)
                      {
                          std::erase_if(effects,
                                        [](const Effect &effect)
                                        {
                                            return effect.code == friends_effect;
                                        });
                          effects.push_back({friends_effect, minutes, bonus, true});
                      });
}

} // namespace opengold::original

namespace opengold::original::detail
{

// The saving throw's modifier with the saver's own effects (effhndlr.pas,
// SAVING_THROW, condition 12): Constitution for a dwarf, gnome or halfling
// against poison, spells and wands; Shield; and resistance to the cold or
// fire the harm carries. `modifier` holds what others give already (Prayer,
// protection against the caster), as Dark Queen's ward against element 16
// sets the modifier whole. A script's saving throw counts these too
// (RollSavingThrow), with no element and no caster.
int saving_throw_modifier(const Combatant &saver, Save save, int modifier, int element,
                          GoldBoxGame game, bool spell_uses_spell_save)
{
    const auto has = [&saver](int code)
    {
        return std::ranges::find(saver.effects, code, &Effect::code) != saver.effects.end();
    };
    const int constitution = saver.constitution;
    const int hardiness = constitution < 4     ? 0
                          : constitution <= 6  ? 1
                          : constitution <= 10 ? 2
                          : constitution <= 13 ? 3
                          : constitution <= 17 ? 4
                          : constitution <= 20 ? 5
                                               : 0;
    // The Krynn games' 494 counts Constitution against all three (their 94,
    // EffConPsnSave).
    const bool poison_spell_or_wand =
        save == Save::paralysis_poison_death || save == Save::rod_staff_wand || save == Save::spell;
    if ((has(90) && save == Save::paralysis_poison_death) ||
        (has(97) && (save == Save::spell || save == Save::rod_staff_wand)) ||
        (has(effect::hardy) && poison_spell_or_wand))
    {
        modifier += hardiness;
    }
    // Every original after Pool raises anyone's number to roll against
    // paralysis, poison and death by 1 to 4 for Constitution 19 to 25
    // (RecalcSaves; herostat.c, recalc_saves), a slip that makes the save
    // worse; here it helps the roll (the owner, 2026-12-20).
    if (save == Save::paralysis_poison_death && game != GoldBoxGame::pool_of_radiance &&
        !is_buck_rogers(game) && constitution >= 19 && constitution <= 25)
    {
        modifier += (constitution - 17) / 2;
    }
    // Secret's luckstone saves 1 better (EffSaveBonus). Dark Queen's bonuses
    // are those of its trigger group 0Ch (fxcore.c, fx_trigger_group): its
    // magic stone, which shares the luckstone's number, is not among them,
    // and its Barkskin saves 1 better against what is not magic
    // (effects.c, fx_barkskin).
    const bool native = game == GoldBoxGame::dark_queen_of_krynn;
    modifier += has(effect::luck) && !native ? 1 : 0;
    const int barkskin_effect = barkskin_spell_effect(game);
    const bool helps_save =
        game == GoldBoxGame::death_knights_of_krynn ? !spell_uses_spell_save : !(element & 8);
    modifier += barkskin_effect != 0 && helps_save && has(barkskin_effect) ? 1 : 0;
    modifier += has(effect::shield) ? 1 : 0;
    modifier -= has(effect::blind) ? 4 : 0;
    modifier -= has(effect::bestow_curse) ? 4 : 0;
    if (((element & 2) && has(effect::resist_cold)) || ((element & 1) && has(effect::resist_fire)))
    {
        modifier += 3;
    }
    modifier += (element & 1) && has(effect::fire_resistance_ring) ? 4 : 0;
    modifier += (element & 1) && has(dq_effect::resists_fire) ? 4 : 0;
    if ((element & 16) && has(dq_effect::mask_16_save_bonus))
    {
        modifier = 20;
    }
    // Curse's fire shields: the hot one saves 2 better against cold, the
    // cold one against fire (HotFireShield, ColdFireShield).
    if (((element & 2) && has(250)) || ((element & 1) && has(254)))
    {
        modifier += 2;
    }
    // Death Knights (RollSavingThrow) and Dark Queen (fx_saving_throw)
    // use the mage's robe moon; Champions reads a different DOS byte.
    const auto moon = std::ranges::find(saver.effects, dkk_effect::casting_moon, &Effect::code);
    if ((native || game == GoldBoxGame::death_knights_of_krynn) &&
        level_in(saver.class_levels, ClassSlot::magic_user) > 0 && moon != saver.effects.end() &&
        moon->strength / 4 >= 1 && moon->strength / 4 <= 3)
    {
        const int phase = moon->strength % 4;
        modifier += phase == 0 ? -1 : phase == 2 ? 1 : 0;
    }
    return modifier;
}

} // namespace opengold::original::detail
