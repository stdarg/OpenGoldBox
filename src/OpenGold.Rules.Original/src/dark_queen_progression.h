#ifndef OPENGOLD_DARK_QUEEN_PROGRESSION_H
#define OPENGOLD_DARK_QUEEN_PROGRESSION_H

#include "dark_queen_rules.h"
#include "death_knights_effects.h"
#include "opengold/dice.h"
#include "opengold/original_combat.h"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <optional>

namespace opengold::original
{
inline constexpr std::array native_class_order{
    ClassSlot::cleric, ClassSlot::monk,       ClassSlot::fighter, ClassSlot::paladin,
    ClassSlot::ranger, ClassSlot::magic_user, ClassSlot::thief};

[[nodiscard]] inline KrynnOrders native_orders(const NativeProgression &progression)
{
    KrynnOrders orders{};
    orders.knight = progression.knight_order;
    orders.deity = progression.deity;
    orders.robe = progression.robe_order;
    return orders;
}

inline bool uses_native_drain(GoldBoxGame game)
{
    return game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures;
}

// Shared by PROGRAM 3 and combat. The choice retains each roll, so replay
// never rolls again and Restoration can recover the XP that was actually lost.
[[nodiscard]] inline std::optional<NativeDrainReceipt>
roll_native_drain(const NativeProgression &progression, const ClassLevels &levels, int maximum,
                  int constitution, int race, RandomState &random,
                  GoldBoxGame game = GoldBoxGame::dark_queen_of_krynn,
                  const por::CharacterRecord *record = nullptr)
{
    std::optional<ClassSlot> chosen;
    int active = 0;
    const auto threshold = [&](ClassSlot slot, int level)
    {
        const auto xp =
            game == GoldBoxGame::dark_queen_of_krynn
                ? dark_queen_experience_for_level(slot, level, native_orders(progression))
                : experience_for_level(slot, level, game);
        return std::max(0, xp.value_or(0));
    };
    for (const auto slot : native_class_order)
    {
        const auto at = static_cast<std::size_t>(slot);
        const int level = levels[at];
        active += level > 0 || progression.peak_class_levels[at] > 0 ? 1 : 0;
        if (level > 0 && (!chosen || level > level_in(levels, *chosen) ||
                          (level == level_in(levels, *chosen) &&
                           threshold(slot, level) < threshold(*chosen, level))))
        {
            chosen = slot;
        }
    }
    if (!chosen)
    {
        return std::nullopt;
    }
    const auto slot = *chosen;
    const int before = level_in(levels, slot);
    auto after = levels;
    --after[static_cast<std::size_t>(slot)];
    const bool kit = game == GoldBoxGame::unlimited_adventures;
    const int dual = kit && record ? record->level_at_class_change : 0;
    const bool adjust_hp = before - 1 >= dual;
    int rolled = 0;
    if (adjust_hp && before == 2 && (slot == ClassSlot::monk || slot == ClassSlot::ranger))
    {
        const int sides = slot == ClassSlot::monk ? 10 : 8;
        const int first = roll_die(random, sides) + roll_die(random, sides);
        const int second = roll_die(random, sides) + roll_die(random, sides);
        rolled = std::max(first, second);
    }
    else if (adjust_hp && before > 1)
    {
        const std::array trained{slot};
        rolled = roll_training_hit_dice(after, trained, game, random);
    }
    int raw_loss = adjust_hp ? std::max(1, rolled / active) : 0;
    int hp_loss = raw_loss;
    static constexpr std::array<int, class_slot_count> dice_caps{10, 0, 10, 10, 11, 12, 11, 10};
    if (adjust_hp && before > 1 && before - 1 < dice_caps[static_cast<std::size_t>(slot)])
    {
        const int dice =
            before == 2 && (slot == ClassSlot::monk || slot == ClassSlot::ranger) ? 2 : 1;
        const int bonus =
            constitution_hit_point_bonus(static_cast<Profession>(slot), constitution, game) * dice;
        hp_loss += (kit ? static_cast<std::uint8_t>(bonus) : bonus) / active;
    }
    const bool no_levels = std::ranges::none_of(after,
                                                [](int level)
                                                {
                                                    return level > 0;
                                                });
    // The Hit Point bounds below never read the gender, so a non-binary
    // character, saved as not female, loses no more and no less.
    const ModifiedCharacter remaining{
        static_cast<Race>(race), progression.female ? Gender::female : Gender::male,
        static_cast<Profession>(progression.profession), after, native_orders(progression)};
    int bound = no_levels ? 0 : modify_hit_point_maximum(remaining, constitution, game);
    if (dual > 0 && record)
    {
        // hp_floor counts the earlier class in full. The new class contributes
        // only the hit dice and fixed HP beyond the level of the change.
        const auto &old = record->levels_before_class_change;
        const ClassLevels previous{old.cleric, old.druid, old.fighter, old.paladin,
                                   old.ranger, old.mage,  old.thief,   old.monk};
        auto contribution = remaining;
        contribution.levels = previous;
        const int earlier = modify_hit_point_maximum(contribution, constitution, game);
        contribution.levels = {};
        level_in(contribution.levels, slot) = dual;
        const int new_floor = modify_hit_point_maximum(contribution, constitution, game);
        bound = earlier + std::max(0, bound - new_floor);
    }
    int hp_after = maximum;
    if (adjust_hp)
    {
        if (kit)
        {
            // charview.c, hp_adjust: the two quantities are bytes. If the
            // remaining maximum would exceed hp_floor, both losses grow.
            bound = static_cast<std::uint8_t>(bound);
            const auto bonus = static_cast<std::uint8_t>(hp_loss - raw_loss);
            auto amount = static_cast<std::uint8_t>(hp_loss);
            if (maximum - amount > bound)
            {
                amount = static_cast<std::uint8_t>(maximum - bound);
                raw_loss = static_cast<std::uint8_t>(amount - bonus);
            }
            hp_after = std::max(0, maximum - amount);
        }
        else
            hp_after = std::max(0, std::min(maximum - hp_loss, bound));
    }
    const unsigned upper = before <= 1 ? 0U : static_cast<unsigned>(threshold(slot, before));
    const unsigned lower = before <= 2 ? 0U : static_cast<unsigned>(threshold(slot, before - 1));
    return NativeDrainReceipt{static_cast<unsigned>(slot),
                              maximum - hp_after,
                              raw_loss,
                              lower + (upper - lower) / 2,
                              no_levels || hp_after == 0,
                              before,
                              std::max(progression.previous_experience, progression.experience),
                              std::max(progression.previous_max_hit_points, maximum)};
}

// The source forgets memorized copies that no longer fit after each loss.
inline void trim_native_spells(Combatant &body, GoldBoxGame game)
{
    if (!body.native_progression)
    {
        return;
    }
    const auto &p = *body.native_progression;
    if (game == GoldBoxGame::unlimited_adventures)
    {
        const auto slots = caster_slots(body.class_levels, p.wisdom, body.intelligence, game);
        std::map<std::pair<SpellClass, int>, int> taken;
        std::erase_if(body.spells,
                      [&](int number)
                      {
                          const auto *known = spell(number, game);
                          if (!known || known->level < 1 || known->level > 9)
                              return true;
                          const auto &row = known->caster_class == SpellClass::cleric ? slots.cleric
                                            : known->caster_class == SpellClass::druid
                                                ? slots.druid
                                                : slots.magic_user;
                          return ++taken[{known->caster_class, known->level}] >
                                 row[known->level - 1];
                      });
        return;
    }
    const auto slots =
        dark_queen_base_slots(body.class_levels, p.wisdom, body.intelligence, native_orders(p));
    int moon = 0;
    for (const auto &effect : body.effects)
    {
        if (effect.code == death_knights_effect::casting_moon)
        {
            const int phase = effect.strength % 4;
            moon = phase == 1 || phase == 2 ? phase : 0;
        }
    }
    std::map<std::pair<SpellClass, int>, int> taken;
    int extra = 0;
    std::erase_if(body.spells,
                  [&](int number)
                  {
                      const auto *known = spell(number, GoldBoxGame::dark_queen_of_krynn);
                      if (!known)
                      {
                          return true;
                      }
                      int base = 0;
                      if (known->caster_class == SpellClass::cleric && known->level == 0)
                      {
                          base = level_in(body.class_levels, ClassSlot::cleric) > 0 && p.deity != 6
                                     ? (p.deity == 4  ? 3
                                        : p.deity > 0 ? 1
                                                      : 0)
                                     : 0;
                      }
                      else if (known->level >= 1 && known->level <= 9)
                      {
                          const auto row = known->caster_class == SpellClass::cleric  ? 0U
                                           : known->caster_class == SpellClass::druid ? 1U
                                                                                      : 3U;
                          base = slots[row][static_cast<std::size_t>(known->level - 1)];
                      }
                      if (++taken[{known->caster_class, known->level}] <= base)
                      {
                          return false;
                      }
                      return known->caster_class != SpellClass::magic_user || base == 0 ||
                             ++extra > moon;
                  });
}
} // namespace opengold::original
#endif
