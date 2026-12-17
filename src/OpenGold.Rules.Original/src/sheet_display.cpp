#include "sheet_display.h"
#include "camp_magic.h"
#include "combat_session.h"
#include "combat_session_impl.h"
#include "death_knights_rules.h"
#include "opengold/original.h"
#include "opengold/original_spells.h"
#include "rules_module.h"

#include <algorithm>
#include <iterator>

namespace opengold::original
{
using namespace rules;

namespace
{
// An item's place among `carried`, which the gear's keys share.
std::optional<std::size_t> position(std::span<const CarriedItem> carried, const CarriedItem *item)
{
    return item ? std::optional<std::size_t>{static_cast<std::size_t>(item - carried.data())}
                : std::nullopt;
}

void add_bonus(std::vector<AttackBonus> &bonuses, AttackBonusSource source, int amount)
{
    if (amount != 0)
    {
        bonuses.push_back({source, amount});
    }
}

// rules::DamageDice: the fight has dice of its own by that name.
rules::DamageDice dice_of(const AttackForm &form)
{
    return {form.dice, form.sides, form.modifier};
}
} // namespace

// The original keeps each part as what it adds to 60 less the Armor Class
// (charhlp.pas, AddItemArmorAdjust), so a part here is its negative and the
// armor's is 60 less its own.
ArmorClassParts sheet_armor_class_parts(const CharacterSheet &sheet,
                                        std::span<const CarriedItem> carried)
{
    CombatantBreakdown breakdown;
    const auto combatant = character_combatant(sheet, carried, &breakdown);
    const auto &adjustments = breakdown.armor_adjustments;
    ArmorClassParts parts;
    parts.dexterity = -adjustments[0];
    parts.shield = -adjustments[1];
    parts.other_items = -adjustments[2];
    parts.ring = -adjustments[3];
    parts.armor = 60 - adjustments[4];
    parts.armor_item = position(carried, breakdown.armor);
    parts.shield_item = position(carried, breakdown.shield);
    parts.armor_class = combatant.armor_class;
    return parts;
}

AttackDisplay sheet_attack(const CharacterSheet &sheet, std::span<const CarriedItem> carried)
{
    CombatantBreakdown breakdown;
    const auto combatant = character_combatant(sheet, carried, &breakdown);
    AttackDisplay attack;
    attack.weapon = position(carried, breakdown.weapon);
    attack.base_thac0 = breakdown.base_thac0;
    attack.thac0 = combatant.thac0;
    using Source = AttackBonusSource;
    add_bonus(attack.hit_bonuses, Source::strength, breakdown.strength_to_hit);
    add_bonus(attack.hit_bonuses, Source::dexterity, breakdown.dexterity_to_hit);
    add_bonus(attack.hit_bonuses, Source::race_weapon_skill, breakdown.race_skill_to_hit);
    add_bonus(attack.hit_bonuses, Source::kender_hoopak, breakdown.hoopak_to_hit);
    add_bonus(attack.hit_bonuses, Source::enchantment, breakdown.enchantment_to_hit);
    add_bonus(attack.hit_bonuses, Source::ammunition, breakdown.ammunition_to_hit);
    add_bonus(attack.damage_bonuses, Source::strength, breakdown.strength_damage);
    add_bonus(attack.damage_bonuses, Source::enchantment, breakdown.enchantment_damage);
    add_bonus(attack.damage_bonuses, Source::ammunition, breakdown.ammunition_damage);
    attack.damage_bonus =
        breakdown.strength_damage + breakdown.enchantment_damage + breakdown.ammunition_damage;
    attack.small_medium = dice_of(combatant.attacks[0]);
    attack.large = dice_of(combatant.large_attack.value_or(combatant.attacks[0]));
    attack.attacks_per_two_rounds = combatant.attacks[0].rate_per_two_rounds;
    if (combatant.missile)
    {
        attack.range = combatant.missile->range;
        attack.missile_only = !combatant.missile->throwable;
        // A weapon with a missile to shoot or throw attacks at its rate of
        // fire, in melee too; a bow with no arrows strikes at the melee rate
        // (Session::begin_round; cbtacts.pas, RecalcAttacksLeft).
        if (combatant.missile->loaded)
        {
            attack.attacks_per_two_rounds = combatant.missile->rate_per_two_rounds;
        }
    }
    return attack;
}

namespace
{
// The combatant a fight would field: with its lasting conditions.
Combatant conditioned_combatant(const CharacterSheet &sheet, std::span<const CarriedItem> carried,
                                const VitalState &state)
{
    auto combatant = character_combatant(sheet, carried);
    std::ranges::copy(conditions_of(sheet, state), std::back_inserter(combatant.effects));
    return combatant;
}

bool has_effect(const Combatant &combatant, int code)
{
    return std::ranges::find(combatant.effects, code, &Effect::code) != combatant.effects.end();
}

// The saver with only the effects that pass `kept`.
template <typename Kept> Combatant with_effects(Combatant saver, Kept kept)
{
    std::erase_if(saver.effects,
                  [&kept](const Effect &effect)
                  {
                      return !kept(effect.code);
                  });
    return saver;
}
} // namespace

// A fight's squares a round before its script's modifier, which belongs to
// the place and not to the character: boots of speed double the movement
// (Session::squares_of_movement), then Haste doubles it and Slow halves it,
// the two cancelling (paced). Of the two only Haste outlasts a fight
// (lasting_condition).
int sheet_movement(const CharacterSheet &sheet, std::span<const CarriedItem> carried,
                   const VitalState &state)
{
    namespace effect = detail::effect;
    const auto mover = conditioned_combatant(sheet, carried, state);
    const bool secret = game_of(sheet.identity) == GoldBoxGame::secret_of_the_silver_blades;
    int squares = mover.movement;
    if ((secret && has_effect(mover, effect::boots_of_speed)) ||
        has_effect(mover, effect::speed_boots))
    {
        squares *= 2;
    }
    const bool hasted = has_effect(mover, effect::hasted);
    const bool slowed =
        has_effect(mover, effect::slowed) && !has_effect(mover, dark_queen_effect::free_action);
    return hasted && !slowed ? squares * 2 : slowed && !hasted ? squares / 2 : squares;
}

// What a saving throw counts whatever the harm (RollSavingThrow): the save
// bonus of the items readied and the saver's own modifier, with no caster
// and no Prayer, which belong to one harm and not to the character. Barkskin
// helps only against what is not magic, so the modifier is that against a
// spell's magic (element 8), which no other effect here reads. A natural 1
// fails and a natural 20 saves (makes_saving_throw), which bound the target.
std::array<SavingThrowDisplay, 5> sheet_saving_throws(const CharacterSheet &sheet,
                                                      std::span<const CarriedItem> carried,
                                                      const VitalState &state)
{
    namespace effect = detail::effect;
    const auto game = game_of(sheet.identity);
    const auto saver = conditioned_combatant(sheet, carried, state);
    // The saver with fewer of its effects, to tell each part of the modifier:
    // without the moon, as it is with no lasting condition, and with only
    // its race's Constitution effects.
    const auto is_moon = [](int code)
    {
        return code == death_knights_effect::casting_moon;
    };
    const auto moonless = with_effects(saver, std::not_fn(is_moon));
    const auto unconditioned =
        with_effects(character_combatant(sheet, carried), std::not_fn(is_moon));
    const auto hardy_only =
        with_effects(unconditioned,
                     [](int code)
                     {
                         return code == 90 || code == 97 || code == effect::hardy;
                     });
    constexpr int magic = 8;
    const auto modifier_of = [game](const Combatant &who, std::size_t stored)
    {
        return detail::saving_throw_modifier(who, static_cast<int>(stored), 0, magic, game, true);
    };
    const auto add = [](SavingThrowDisplay &row, SaveBonusSource source, int amount)
    {
        if (amount != 0)
        {
            row.sources.push_back({source, amount});
        }
    };
    // In the sheet's order, by the place each is stored at (Save).
    static constexpr std::array<std::pair<SavingThrow, Save>, 5> order{
        {{SavingThrow::paralysis_poison_death, Save::paralysis_poison_death},
         {SavingThrow::rod_staff_wand, Save::rod_staff_wand},
         {SavingThrow::petrification_polymorph, Save::petrification_polymorph},
         {SavingThrow::breath_weapon, Save::breath_weapon},
         {SavingThrow::spell, Save::spell}}};
    std::array<SavingThrowDisplay, 5> rows{};
    for (std::size_t at = 0; at < order.size(); ++at)
    {
        const auto stored = static_cast<std::size_t>(order[at].second);
        auto &row = rows[at];
        row.kind = order[at].first;
        row.base = saver.saving_throws[stored];
        const int whole = modifier_of(saver, stored), no_moon = modifier_of(moonless, stored),
                  own = modifier_of(unconditioned, stored),
                  constitution = modifier_of(hardy_only, stored);
        row.roll_bonus = saver.save_bonus + whole;
        add(row, SaveBonusSource::constitution, constitution);
        add(row, SaveBonusSource::items, saver.save_bonus + own - constitution);
        add(row, SaveBonusSource::conditions, no_moon - own);
        add(row, SaveBonusSource::moon, whole - no_moon);
        row.target = std::clamp(row.base - row.roll_bonus, 2, 20);
    }
    return rows;
}

std::optional<ThiefSkillDisplay> sheet_thief_skills(const CharacterSheet &sheet,
                                                    std::span<const CarriedItem> carried)
{
    const auto worn = worn_sheet(sheet, carried);
    const auto &numbers = original_numbers(worn);
    const bool thief = level_in(active_class_levels(numbers), ClassSlot::thief) > 0 ||
                       std::ranges::any_of(numbers.thief_skills,
                                           [](int chance)
                                           {
                                               return chance > 0;
                                           });
    return thief ? std::optional<ThiefSkillDisplay>{numbers.thief_skills} : std::nullopt;
}

std::vector<SpellListDisplay> sheet_spell_lists(const CharacterSheet &sheet,
                                                std::span<const CarriedItem> carried,
                                                std::span<const std::string> memorized)
{
    const auto worn = worn_sheet(sheet, carried);
    const auto &numbers = original_numbers(worn);
    const auto game = game_of(sheet.identity);

    struct List
    {
        SpellClass caster;
        ClassSlot slot;
        const std::array<int, 9> &slots;
    };

    const std::array<List, 3> lists{
        {{SpellClass::cleric, ClassSlot::cleric, numbers.cleric_slots},
         {SpellClass::druid, ClassSlot::druid, numbers.druid_slots},
         {SpellClass::magic_user, ClassSlot::magic_user, numbers.magic_user_slots}}};
    std::vector<SpellListDisplay> shown;
    for (const auto &list : lists)
    {
        SpellListDisplay display{
            std::string(class_slot_id(list.slot)),
            {"{class}", {{"class", std::string(class_slot_label(list.slot)), true}}, {}, {}},
            {},
            0};
        const bool mage = list.caster == SpellClass::magic_user;
        // Level 0 is a Krynn cleric's deity's gifts and their own slots
        // (slots_for); the other lists have none.
        const bool gifts = list.caster == SpellClass::cleric;
        for (int spell_level = gifts ? 0 : 1; spell_level <= 9; ++spell_level)
        {
            const int capacity = spell_level == 0
                                     ? numbers.deity_spell_slots[0]
                                     : list.slots[static_cast<std::size_t>(spell_level - 1)];
            SpellLevelDisplay level{spell_level, 0, capacity, {}};
            for (const auto &id : memorized)
            {
                const auto number = spell_number(id, game);
                const auto *known = number ? spell(*number, game) : nullptr;
                if (!known || known->caster_class != list.caster || known->level != level.level)
                {
                    continue;
                }
                ++level.used;
                const auto base = spell_id(*number);
                const auto same = std::ranges::find(level.spells, base, &MemorizedSpell::id);
                if (same != level.spells.end())
                {
                    ++same->copies;
                }
                else
                {
                    level.spells.push_back(
                        {base,
                         {"{spell}", {{"spell", std::string(known->name), true}}, {}, {}},
                         1});
                }
            }
            if (level.capacity > 0 || level.used > 0)
            {
                display.levels.push_back(std::move(level));
            }
        }
        // What the moon lets a mage memorize beyond its slots (spell_choice_options).
        if (mage && krynn_game(game))
        {
            display.bonus_spells = krynn_moon_allowance(numbers);
        }
        if (!display.levels.empty())
        {
            shown.push_back(std::move(display));
        }
    }
    return shown;
}
} // namespace opengold::original
