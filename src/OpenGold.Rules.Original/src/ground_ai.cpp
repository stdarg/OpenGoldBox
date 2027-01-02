#include "combat_session_impl.h"
#include "opengold/buck_rogers_ship_combat.h"

// Buck Rogers' combatai.pas EquipWeaponAndArmor and SelectAreaTarget.
namespace opengold::original::detail
{
namespace
{
constexpr int reach_limit = 9;

bool screening(std::uint8_t item)
{
    return item == ground_item::chaff || item == ground_item::mist;
}
} // namespace

Session::GroundAim Session::ground_ai_aim(const Fighter &f, std::size_t index)
{
    const auto &gear = f.ground->gear;
    const auto &item = gear.items[index];
    const auto &type = *type_of(item, gear.types);
    const auto weapon = static_cast<WeaponClass>(type.weapon_class);
    const int shape = weapon == WeaponClass::grenade           ? 1
                      : weapon == WeaponClass::rocket_launcher ? 2
                                                               : 3;
    const int range = ground_weapon_range(type, gear.items, gear.types);
    const int outer = std::min(range + shape, reach_limit);
    const int inner = outer - shape;
    const auto *target = find(f.lock);
    const bool screen = screening(item.type);
    const auto origin = range + shape > reach_limit && !screen && target ? target->cell : f.cell;
    // The seven native areaHalfWidths rows reduce to radius for the central
    // three, radius-1 at distance 2 and radius-2 at distance 3.
    std::array<std::array<std::int8_t, 2 * reach_limit + 1>, 2 * reach_limit + 1> scores{};
    for (const auto &unit : fighters_)
    {
        if (!unit.able() || !unit.ground || unit.ground->creature().enabled == 0)
        {
            continue;
        }
        const int dx = unit.cell.x - origin.x, dy = unit.cell.y - origin.y;
        if (std::abs(dx) > outer || std::abs(dy) > outer)
        {
            continue;
        }
        const bool ours = unit.side == f.side;
        int weight = !ours ? 1 : screen ? 4 : f.side == Side::party ? -12 : -2;
        if (screen && (ground_cloud_at(unit.cell, CloudMatter::chaff) ||
                       ground_cloud_at(unit.cell, CloudMatter::mist)))
        {
            weight = -1;
        }
        if ((item.type == ground_item::stun_grenade &&
             (unit.helpless() || unit.ground->has(ground_effect::stunned))) ||
            (item.type == ground_item::gas && unit.helpless()))
        {
            weight = 0;
        }
        for (int y = std::max(-inner, dy - shape); y <= std::min(inner, dy + shape); ++y)
        {
            const int half_width = shape - std::max(std::abs(y - dy) - 1, 0);
            for (int x = std::max(-inner, dx - half_width); x <= std::min(inner, dx + half_width);
                 ++x)
            {
                auto &score = scores[x + reach_limit][y + reach_limit];
                score = static_cast<std::int8_t>(score + weight);
            }
        }
    }
    GroundAim best;
    for (int x = -inner; x <= inner; ++x)
    {
        for (int y = -inner; y <= inner; ++y)
        {
            const int weight = scores[x + reach_limit][y + reach_limit];
            if (weight < best.weight || weight <= 0 || (weight == best.weight && roll(100) > 25))
            {
                continue;
            }
            const Cell aim{origin.x + x, origin.y + y};
            // Native accepts the last column and excludes the last row.
            if (!board_->contains(aim) || aim.y == board_->height - 1)
            {
                continue;
            }
            const auto line = ground_walk(aim, f.cell, range, true);
            if (line.reached && !line.chaff)
            {
                best = {aim, weight};
            }
        }
    }
    return best;
}

int Session::ground_ai_weapon_priority(const Fighter &f, std::size_t index, const Fighter &target,
                                       bool area)
{
    const auto &gear = f.ground->gear;
    const auto &item = gear.items[index];
    const auto &type = *type_of(item, gear.types);
    const auto weapon = static_cast<WeaponClass>(type.weapon_class);
    if ((weapon != WeaponClass::melee && item.quantity == 0) || (!area && hits_an_area(weapon)))
    {
        return 0;
    }
    int priority = type.dice_sides * type.dice_count + type.damage_bonus * 2;
    if (item.type == ground_item::sonic_stunner)
    {
        priority = target.ground->has(ground_effect::stunned) ? 0 : 12;
    }
    else if (item.type == ground_item::plasma || item.type == ground_item::rocket_launcher ||
             (item.type >= ground_item::gas && item.type <= ground_item::mist))
    {
        priority = 0;
        if (!screening(item.type) || (f.side == Side::opposition && !zero_gravity_))
        {
            const int weight = ground_ai_aim(f, index).weight;
            if (weight > 0)
            {
                switch (item.type)
                {
                case ground_item::chaff:
                    priority = roll(6) + 1;
                    break;
                case ground_item::mist:
                    priority = roll(6);
                    break;
                case ground_item::gas:
                    priority = 5;
                    break;
                case ground_item::dazzle_grenade:
                    priority = roll(10) + 10;
                    break;
                case ground_item::stun_grenade:
                    priority = roll(10) + 5;
                    break;
                case ground_item::plasma:
                    priority = 25;
                    break;
                case ground_item::rocket_launcher:
                    priority = 30;
                    break;
                }
                priority *= weight;
                if (priority > 128)
                {
                    priority = (priority >> 4) + 120;
                }
            }
        }
    }
    const auto &creature = gear.creature;
    priority += 3 * (specialization_level(creature, item.type) + item.plus);
    if (weapon == WeaponClass::melee)
    {
        const int strength = creature.abilities[static_cast<unsigned>(BuckRogersAbility::strength)];
        priority +=
            2 * (buck_rogers_strength_damage(strength) + buck_rogers_strength_to_hit(strength));
    }
    else
    {
        priority +=
            2 * buck_rogers_missile_adjustment(
                    creature.abilities[static_cast<unsigned>(BuckRogersAbility::dexterity)]);
    }
    // The DOS scorer returns a byte before its defenses shift the result.
    priority = static_cast<std::uint8_t>(priority * std::max(type.attacks_doubled / 2, 1));
    const auto line = ground_walk(f.cell, target.cell, 255, false);
    const auto &enemy = *target.ground;
    const auto defense = ground_numbers_of(target).armor_flags;
    if (weapon == WeaponClass::laser && (line.mist || enemy.has(ground_effect::immune_to_laser)))
    {
        priority >>= 3;
    }
    if (weapon == WeaponClass::microwave &&
        ((defense & armor_bit::body) || enemy.has(ground_effect::immune_to_microwave)))
    {
        priority >>= 3;
    }
    if (weapon == WeaponClass::rocket)
    {
        if (line.chaff)
        {
            priority >>= 3;
        }
        else if ((defense & armor_bit::ecm) || enemy.has(ground_effect::immune_to_rocket))
        {
            priority >>= 2;
        }
    }
    return priority;
}

bool Session::ground_ai_equip(Fighter &f, bool area)
{
    const auto *target = find(f.lock);
    if (!target || !target->ground)
    {
        return false;
    }
    auto &g = *f.ground;
    auto &items = g.gear.items;
    const auto &types = g.gear.types;
    const auto &creature = g.creature();
    const auto old_weapon = readied_weapon(items, types);
    const auto old_armor = readied_in_slot(items, types, gear_slot::armor);
    std::optional<std::size_t> weapon, armor, launcher;
    int priority =
        static_cast<std::uint8_t>(creature.unarmed_dice_count[0] * creature.unarmed_dice_sides[0] +
                                  2 * creature.unarmed_damage_bonus[0]);
    int best_armor = std::numeric_limits<int>::min();
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const auto &item = items[i];
        const auto *type = type_of(item, types);
        if (!type)
        {
            continue;
        }
        if (type->slot == gear_slot::weapon)
        {
            const int score = ground_ai_weapon_priority(f, i, *target, area);
            if (score > priority)
            {
                weapon = i;
                priority = score;
            }
        }
        else if (type->slot == gear_slot::armor && type->weapon_class + item.plus > best_armor)
        {
            armor = i;
            best_armor = type->weapon_class + item.plus;
        }
        else if (type->slot == gear_slot::grenade_launcher && !readied(item))
        {
            launcher = i;
        }
    }
    const auto switch_to = [&](std::optional<std::size_t> old, std::optional<std::size_t> next)
    {
        if (old)
        {
            items[*old].flags &= static_cast<std::uint8_t>(~buck_rogers::Item::readied);
        }
        if (next)
        {
            items[*next].flags |= buck_rogers::Item::readied;
        }
    };
    switch_to(old_armor, armor);
    switch_to(old_weapon, weapon);
    bool heavy =
        old_weapon != weapon && weapon && readying_ends_turn(*type_of(items[*weapon], types));
    if (!heavy && launcher && weapon && weapon_class_of(items, types) == WeaponClass::grenade &&
        !readied_in_slot(items, types, gear_slot::grenade_launcher))
    {
        items[*launcher].flags |= buck_rogers::Item::readied;
        heavy = readying_ends_turn(*type_of(items[*launcher], types));
    }
    if (heavy || old_weapon != weapon || old_armor != armor)
    {
        ground_recalculate_attacks(f);
    }
    if (heavy)
    {
        log({"{name} readies a heavy weapon.", {{"name", f.name}}});
        end_actions(f);
    }
    return heavy;
}

// AiMoveAttack uses the marked enemy to decide when to shoot; area weapons
// then choose their own square, which need not contain a combatant.
bool Session::ground_ai_move_attack(Fighter &f)
{
    ground_monster_specials(f);
    if (f.initiative > 0 && f.side == Side::party && ground_has_patient(f))
    {
        ground_aid(f);
        end_actions(f);
    }
    int last_direction = 8, stuck = 0;
    for (int pass = 0; pass < 20 && f.able() && f.initiative > 0; ++pass)
    {
        if (f.fleeing)
        {
            while (f.half_moves > 0 && f.initiative > 0 && f.able() &&
                   ai_step(f, last_direction, stuck))
            {
            }
            if (!f.able() || f.initiative <= 0)
            {
                return true;
            }
        }
        auto &gear = f.ground->gear;
        const auto weapon = readied_weapon(gear.items, gear.types);
        const int range = readied_weapon_range(gear.items, gear.types);
        const bool area = weapon && hits_an_area(weapon_class_of(gear.items, gear.types));
        Fighter *target = find(f.lock);
        if (target)
        {
            const auto way = ground_walk(f.cell, target->cell, range, false);
            if (!target->able() || target->side == f.side || !can_target(f, *target) ||
                !way.reached || (f.half_moves >= 4 && range <= way.distance && !area))
            {
                target = nullptr;
            }
        }
        if (!target)
        {
            const auto nearby = enemies_within(f, f.half_moves > 4 ? 1 : range, true);
            if (nearby.empty())
            {
                if (!acquire_target(f, 255, TargetChoice::strict, TargetLock::keep) ||
                    !ai_step(f, last_direction, stuck))
                {
                    if (f.initiative > 0)
                    {
                        finish_round(f);
                    }
                    return true;
                }
                continue;
            }
            const auto pick = static_cast<std::size_t>(roll(static_cast<int>(nearby.size())) - 1);
            target = find(nearby[pick]);
        }
        if (area)
        {
            const auto aim = ground_ai_aim(f, *weapon);
            if (aim.weight > 0)
            {
                f.direction = direction_toward(f.cell, aim.cell);
                f.facing_left = aim.cell.x < f.cell.x;
                ground_launch(f, aim.cell);
                return true;
            }
            if (ground_ai_equip(f, false))
            {
                return true;
            }
            continue;
        }
        note_attack(f, *target);
        f.fought = true;
        f.routing = false;
        ground_attack(f, *target);
        if (f.attacks() <= 0 || f.initiative <= 0)
        {
            end_actions(f);
            return true;
        }
        if (!target->able())
        {
            return false;
        }
    }
    if (f.initiative > 0)
    {
        finish_round(f);
    }
    return true;
}
} // namespace opengold::original::detail
