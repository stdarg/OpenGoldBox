#include "combat_session_impl.h"
#include "camp_magic.h"
#include "effect_views.h"
#include "opengold/original_ammunition.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>

#include <ranges>
#include <span>
#include <string>
#include <utility>
#include <vector>

// A fight under the original rules, as Pool of Radiance's combat units play it
// (docs/CAMPAIGN-GUIDE.md, "Combat"): melee and missiles.
//
// Map of this file, top to bottom (combat_session_impl.h declares Session and
// lists its other files):
//   the round      begin_round, order_turns, next_actor, end_round
//   blows          make_attack, shoot, sweep, free_attacks, on_hit and what a
//                  hit brings: poison, paralyze, drain_levels
//   casting        begin_cast and aiming, then resolve_spell, whose switch gives
//                  each spell number its case; cast_generic does the ordinary
//                  ones, and cast_secret_spell, cast_darkness_spell and their
//                  neighbors the later games'
//   gear           rework_gear, equip_best, spend_item
//   areas          lightning_path, lay_cloud and what each cloud does
//   turning undead turn_undead and each game's own
//   effects        age_effects, expire, combat_start, round_end_effects
//   defenses       weapon_damage_defenses, saving_throw
//   morale, flight check_morale, attempt_flee, settle_outcome
//   movement       occupants_for, movement_inputs, grid_for
//   the interface  snapshot, legal_commands, the previews, submit
//   making a fight create_session, restore_session
namespace opengold::original::detail
{

// Whether two creatures stand side by side, any square of one next to any of the other's.
bool adjacent(const Fighter &a, const Fighter &b)
{
    const auto gap = [](int first, int size, int other_first, int other_size)
    {
        return std::max(
            {0, other_first - (first + size - 1), first - (other_first + other_size - 1)});
    };
    const int dx = gap(a.cell.x, a.footprint.width, b.cell.x, b.footprint.width);
    const int dy = gap(a.cell.y, a.footprint.height, b.cell.y, b.footprint.height);
    return std::max(dx, dy) == 1;
}

// The squares a creature covers.
std::vector<Cell> squares_of(const Fighter &f)
{
    return squares_of(f.cell, f.footprint);
}

// The original's distance between two creatures: a straight line's steps
// counted 2 straight and 3 diagonal, halved, between their nearest squares
// (charhlp.pas, CalcDistance; pathing.pas, NextPathStep).
int distance(const Fighter &a, const Fighter &b)
{
    int nearest = 1000;
    for (const auto from : squares_of(a))
    {
        for (const auto to : squares_of(b))
        {
            const int dx = std::abs(to.x - from.x), dy = std::abs(to.y - from.y);
            nearest = std::min(nearest, (2 * std::max(dx, dy) + std::min(dx, dy)) / 2);
        }
    }
    return nearest;
}

// Whether a line runs from a square of one creature to a square of the other
// that the ground does not block; creatures do not (pathing.pas, BuildTargetList).
bool sees(const rules::Battlefield &board, const Fighter &a, const Fighter &b, bool projectile)
{
    for (const auto from : squares_of(a))
    {
        for (const auto to : squares_of(b))
        {
            if (clear_line(board, from, to) &&
                (!projectile ||
                 !rules::first_wall(board, rules::square_midpoint(from), rules::square_midpoint(to),
                                    rules::WallGeometry::original_heights)))
            {
                return true;
            }
        }
    }
    return false;
}

// Whether Dispel Evil takes a creature for evil: by its alignment in Curse,
// by its record's flag in Secret and Gateway (effhndlr.pas, EffDispelEvil and
// EffDispelEvilTouch, in their reconstructions).
bool dispel_evil_takes(const Fighter &f, GoldBoxGame game)
{
    if (game == GoldBoxGame::secret_of_the_silver_blades ||
        game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return (f.numbers.traits & trait::dispel_evil) != 0;
    }
    const int alignment = f.numbers.alignment;
    return alignment == 2 || alignment == 5 || alignment == 8;
}

// Whether a giant-bane weapon bites on the defender, one its record flags
// for it (target flag bit 0): Secret's (its effect 75, EffHolyWater) or the
// kit's giant-slaying sword (fxcombat.c, fx_damage_vs_immunity1), each 6d6
// and the wielder's Strength bonus.
bool giant_bane_strikes(const Fighter &attacker, const Fighter &defender, GoldBoxGame game)
{
    const bool secret_bane =
        game == GoldBoxGame::secret_of_the_silver_blades && attacker.has(effect::giant_bane);
    return (secret_bane || attacker.has(effect::kit_giant_bane)) &&
           (defender.numbers.traits & trait::giant_bane) != 0;
}

// A weapon's bonus against the defender's creature type (its record's type
// byte), to the attack roll and the damage alike: a flame tongue's 1 against
// a regenerating creature (type 10), 2 against a cold-using or avian one (9
// and 12) and 3 against the undead (4); Pool of Radiance's undead slayer's 2
// against type 4; Curse's bane weapon's 3 against type 8 (effhndlr.pas,
// EffFlameTongue, EffUndeadSlayer and EffBaneWeapon).
int creature_type_bonus(const Fighter &attacker, const Fighter &defender)
{
    const int type = defender.numbers.creature_type;
    int bonus = 0;
    if (attacker.has(effect::flame_tongue))
    {
        bonus += type == 10 ? 1 : type == 9 || type == 12 ? 2 : type == 4 ? 3 : 0;
    }
    if (attacker.has(effect::undead_slayer) && type == 4)
    {
        bonus += 2;
    }
    if (attacker.has(effect::type_eight_bane) && type == 8)
    {
        bonus += 3;
    }
    return bonus;
}

// Whether a dragon slayer bites on the defender: Champions' on a dragon its
// record flags, Curse's on one of creature type 3 (EffDragonSlayer).
bool slays_dragon(const Fighter &attacker, const Fighter &defender)
{
    const bool champions_dragon = attacker.has(effect::dragon_slayer) &&
                                  (defender.numbers.traits & champions_dragon_trait) != 0;
    const bool curse_dragon =
        attacker.has(effect::curse_dragon_slayer) && defender.numbers.creature_type == 3;
    return champions_dragon || curse_dragon;
}

// Whether its blows are a hoopak's effect's: Champions' and Death Knights'
// (EffSetAttackDamage) or Dark Queen's (fx_fixed_dice_attack).
bool strikes_with_hoopak(const Fighter &attacker)
{
    return attacker.has(effect::hoopak_attack) || attacker.has(dkk_effect::fixed_attack);
}

// What the hoopak's effect does to its bearer's attack roll: it starts from
// the bearer's own THAC0 again, taking neither the weapon's plus nor the 2 a
// kender has with it, and adds Strength's bonus beside the target or
// Dexterity's from afar, of which the weapon itself gives neither
// (effhndlr.pas, EffSetAttackDamage; fxcombat.c, fx_fixed_dice_attack).
int hoopak_modifier(const Fighter &attacker, const Fighter &defender)
{
    if (!strikes_with_hoopak(attacker))
    {
        return 0;
    }
    constexpr int hoopak_type = 67, kender_race = 5, kender_skill = 2;
    const auto &numbers = attacker.numbers;
    const int plus = numbers.striker ? numbers.striker->plus : 0;
    const bool skilled = numbers.weapon_type == hoopak_type && numbers.race == kender_race;
    const int own_bonus =
        distance(attacker, defender) < 2
            ? strength_to_hit_bonus(numbers.strength, numbers.exceptional_strength)
            : numbers.initiative_bonus;
    return own_bonus - plus - (skilled ? kender_skill : 0);
}

// Haste doubles a creature's rates of movement and attacks and Slow halves
// them; together they cancel (effhndlr.pas, EffHasted, EffSlowed).
int paced(const Fighter &f, int rate)
{
    const bool hasted = f.has(effect::hasted),
               slowed = f.has(effect::slowed) && !f.has(dq_effect::free_action);
    if (hasted && !slowed)
    {
        return rate * 2;
    }
    return slowed && !hasted ? rate / 2 : rate;
}

// A caster's level for a spell: its cleric or magic-user level, 12 for an
// item's own power (magic.pas, GetCasterLevel). Curse and the games after it
// count a paladin's cleric spells at its level less 8 (Secret at its level),
// a ranger's druid spells at its level less 7 and its magic-user spells at
// its level less 8, and cast at level 6 for one with no cleric or magic-user
// levels that is no paladin above 8 nor ranger above 7.
int unaided_caster_level(const Fighter &caster, const Spell &spell, GoldBoxGame game)
{
    // From an item a spell is cast at level 6, an item's own power at 12
    // (magic.pas, GetCasterLevel).
    if (caster.using_item >= 0)
    {
        return spell.caster_class == SpellClass::item ? 12 : 6;
    }
    const auto level = [&caster](ClassSlot slot)
    {
        return level_in(caster.numbers.class_levels, slot);
    };
    if (spell.caster_class == SpellClass::item)
    {
        return 12;
    }
    if (krynn_game(game))
    {
        const auto *moon = caster.find_effect(dkk_effect::casting_moon);
        const int encoded = moon ? moon->strength : 3;
        return krynn_caster_level(caster.numbers.class_levels, spell.caster_class, encoded / 4,
                                  encoded % 4, game);
    }
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return level(spell.caster_class == SpellClass::cleric ? ClassSlot::cleric
                                                              : ClassSlot::magic_user);
    }
    const int paladin = level(ClassSlot::paladin), ranger = level(ClassSlot::ranger);
    if (level(ClassSlot::cleric) == 0 && level(ClassSlot::magic_user) == 0 && paladin < 9 &&
        ranger < 8)
    {
        return 6;
    }
    const int paladin_less = game == GoldBoxGame::secret_of_the_silver_blades ? 0 : 8;
    switch (spell.caster_class)
    {
    case SpellClass::cleric:
        return std::max(level(ClassSlot::cleric), paladin - paladin_less);
    case SpellClass::druid:
        return std::max(ranger - 7, 0);
    default:
        return std::max(level(ClassSlot::magic_user), ranger - 8);
    }
}

// The same with the levels Treasures' potion of spell enhancing adds.
int caster_level(const Fighter &caster, const Spell &spell, GoldBoxGame game)
{
    const bool aided =
        game == GoldBoxGame::treasures_of_the_savage_frontier && caster.has(empowered);
    return unaided_caster_level(caster, spell, game) + (aided ? empowered_levels : 0);
}

// A spell's range in squares at a level: a touch is 1 (magic.pas).
int spell_range(const Spell &spell, int level)
{
    if (spell.range_fixed == 255)
    {
        return 1;
    }
    const int range = (spell.range_fixed + spell.range_per_level * level) / spell.range_divisor;
    return range == 0 && spell.area != 0 ? 1 : range;
}

bool fireball_projectile(int spell)
{
    return spell == 47 || spell == 64 || spell == delayed_blast_spell;
}

bool can_aim_at_ground(const rules::Battlefield &board, Cell caster, Cell aim, int range,
                       bool fireball)
{
    if (!board.contains(aim) || doubled_distance(caster, aim) / 2 > range)
    {
        return false;
    }
    const auto wall_aim =
        board.at(aim) == rules::Terrain::obstacle ? std::optional{aim} : std::nullopt;
    return fireball || !first_blocked(board, caster, aim, wall_aim);
}

bool can_aim_at_ground(const rules::Battlefield &board, Cell caster, Cell aim, int range)
{
    return can_aim_at_ground(board, caster, aim, range, false);
}

// The original's doubled distance between two squares along a line: 2 a
// straight step, 3 a diagonal one (pathing.pas, NextPathStep).
int doubled_distance(Cell a, Cell b)
{
    const int dx = std::abs(a.x - b.x), dy = std::abs(a.y - b.y);
    return 2 * std::max(dx, dy) + std::min(dx, dy);
}

bool underwater_spell(int number)
{
    static constexpr std::array blocked{9, 47, 174, 315, 318, 324};
    return std::ranges::find(blocked, number) == blocked.end();
}

// The spells built so far; the rest are not offered yet.
bool spell_built(int number)
{
    static constexpr std::array built{
        26, 27, 36, 41, 46, 57, 58, 59, 60, 61, 62, 63, 64, 65, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
        12, 13, 15, 16, 17, 19, 20, 21, 23, 24, 25, 28, 29, 30, 32, 33, 35, 37, 38, 40, 42, 34, 43,
        44, 45, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56,
        // Curse's (spells.cpp, curse_spells).
        158, 166, 168, 169, 170, 171, 172, 173, 174, 176, 177, 178, 179, 180, 181, 182, 183, 184,
        185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200,
        native_elixir_youth,
        // Secret's (spells.cpp, secret_spells).
        236, 256, 263, 290, 296, 298, 310, 311, 312, 313, 314, 315, 316, 317,
        // Pools of Darkness's that are cast in fights (spells.cpp, darkness_spells).
        301, 303, 304, 308, 309, 318, 319, 320, 321, 322, 323, 324, 325, 326, 501, 502, 503, 504,
        505, 506, 507, native_power_strike, native_stone_gaze, treasures_jump,
        treasures_empowerment};
    return std::find(built.begin(), built.end(), number) != built.end();
}

Fighter *Session::find(EntityId id)
{
    return first_matching(fighters_, has_id(id));
}

const Fighter *Session::find(EntityId id) const
{
    return first_matching(fighters_, has_id(id));
}

void Session::log(Message message)
{
    if (log_.use_count() > 1)
    {
        log_ = std::make_shared<rules::SharedLog::Lines>(*log_);
    }
    log_->push_back({english(message), std::move(message)});
}

// A creature's movement in squares before Haste and Slow (cbtacts.pas,
// CalcCreatureMovement): the party's side moves by the script's modifier
// too, a byte that wraps, and a movement outside 1 to 96 is 1.
int Session::squares_of_movement(const Fighter &f) const
{
    int squares = f.numbers.movement;
    if (f.side == Side::party)
    {
        squares = (squares + party_move_modifier_) % 256;
    }
    return squares < 1 || squares > 96 ? 1 : squares;
}

// The half-moves it has this round: twice its movement, doubled by Haste and
// halved by Slow. The games with boots of speed double the squares left after
// those, and add their script's modifier (a signed byte) to a party member's
// last, where a sum below 1 is 1 (charhlp.pas, RecalcMovement; hero.c,
// calc_move). Free action spares a creature's attacks from Slow (paced), not
// its movement. Treasures' snow leaves three fifths of the half-moves and its
// rain two fifths.
int Session::half_moves_of(const Fighter &f) const
{
    int moves = 0;
    if (boots_double_movement(game_))
    {
        const int modifier =
            f.side == Side::party ? static_cast<std::int8_t>(party_move_modifier_ & 0xFF) : 0;
        const bool boots = f.has(effect::boots_of_speed) || f.has(effect::speed_boots);
        const int squares = whole_squares(f.numbers.movement,
                                          {f.has(effect::hasted), f.has(effect::slowed), boots});
        moves = 2 * (modifier != 0 ? std::max(squares + modifier, 1) : squares);
    }
    else
    {
        moves = paced(f, 2 * squares_of_movement(f));
    }
    if (!f.has(effect::weatherproof))
    {
        if (f.has(effect::snowbound))
        {
            moves = moves * 3 / 5;
        }
        else if (f.has(effect::rainbound))
        {
            moves = moves * 2 / 5;
        }
    }
    return underwater_ && !f.has(2150) ? moves / 3 : moves;
}

// Its movement in squares this round, as the original weighs flight and
// morale with it.
int Session::movement_of(const Fighter &f) const
{
    return half_moves_of(f) / 2;
}

// Every creature able to act rolls initiative: d6 with its Dexterity's
// missile adjustment, at least 1; a surprised one loses 6 in the first round,
// and a result outside 0 to 20 lets it not act (combat.pas, BeginRound).
void Session::begin_round()
{
    ++round_;
    if (buck_rogers())
    {
        ground_begin_round();
        return;
    }
    const bool ega_calendar =
        game_ == GoldBoxGame::champions_of_krynn || game_ == GoldBoxGame::death_knights_of_krynn;
    rules::CharacterSheet::Original calendar;
    if (ega_calendar)
    {
        const auto passed = static_cast<std::uint64_t>(round_ - 1);
        if (starting_time_minutes_ > std::numeric_limits<std::uint64_t>::max() - passed)
        {
            throw std::overflow_error("Combat calendar overflow");
        }
        krynn_calendar(calendar, krynn_calendar_day(starting_time_minutes_ + passed));
    }
    for (auto &f : fighters_)
    {
        if (ega_calendar)
        {
            if (auto *moon = f.find_effect(dkk_effect::casting_moon))
            {
                const int robe = moon->strength / 4;
                if (robe >= 1 && robe <= 3)
                {
                    moon->strength =
                        robe * 4 + calendar.krynn_moon_phases[static_cast<std::size_t>(robe - 1)];
                }
            }
        }
    }
    for (auto &f : fighters_)
    {
        f.initiative = 0;
        if (!f.able())
        {
            continue;
        }
        f.initiative = std::max(roll(6) + f.numbers.initiative_bonus, 1);
        if (round_ == 1 && f.surprised)
        {
            f.initiative -= 6;
            if (f.initiative < 0 || f.initiative > 20)
            {
                f.initiative = 0;
            }
        }
        // A Treasures vilstrak moves twice as far in the first round
        // (its 146, at condition 18).
        f.half_moves = f.has(effect::immobile)                     ? 0
                       : f.has(effect::quick_start) && round_ <= 1 ? 2 * half_moves_of(f)
                                                                   : half_moves_of(f);
        f.cast_allowed = true;
        f.item_use_allowed = true;
        f.using_item = -1;
        f.pending_spell = f.aiming = f.picks_left = 0;
        f.picked.clear();
        f.attack_phase = 1;
        f.sweep_budget = f.numbers.attack_level;
        for (std::size_t form = 0; form < f.attacks_left.size(); ++form)
        {
            f.attacks_left[form] = attacks_this_round(
                paced(f, f.numbers.attacks[form].rate_per_two_rounds), static_cast<int>(round_));
        }
        // A loaded missile weapon attacks at its own rate, no more often than
        // it has shots (cbtacts.pas, RecalcAttacksLeft).
        if (const auto &missile = f.numbers.missile; missile && missile->loaded)
        {
            f.attacks_left[0] = attacks_this_round(paced(f, missile->rate_per_two_rounds),
                                                   static_cast<int>(round_));
            if (!missile->needs_no_ammunition)
            {
                f.attacks_left[0] = std::min(f.attacks_left[0], std::max(missile->quantity, 1));
            }
        }
    }
    age_the_hasted();
    if (ordered_rounds())
    {
        order_turns();
    }
}

// Secret's order for the round: each creature in turn goes before the first
// already placed whose initiative is lower, or the same on a d2 of 1
// (combat.pas, OrderCreatures, in its reconstruction).
void Session::order_turns()
{
    turn_order_.clear();
    for (const auto &f : fighters_)
    {
        auto place = turn_order_.begin();
        while (place != turn_order_.end())
        {
            const int other = find(*place)->initiative;
            if (f.initiative > other || (f.initiative == other && roll(2) == 1))
            {
                break;
            }
            ++place;
        }
        turn_order_.insert(place, f.id);
    }
}

// A Secret caster who begins a spell moves back among those yet to act, past
// each whose initiative is higher than its own, or the same on a d2 of 1
// (cbtacts.pas, CastSpellCombat, in its reconstruction).
void Session::reorder_after_cast(Fighter &caster)
{
    auto place = turn_order_.begin();
    while (place != turn_order_.end())
    {
        const int other = find(*place)->initiative;
        if (other < caster.initiative || (other == caster.initiative && roll(2) != 1))
        {
            break;
        }
        ++place;
    }
    turn_order_.insert(place, caster.id);
}

bool Session::opposition_stands() const
{
    return std::ranges::any_of(fighters_,
                               [](const Fighter &fighter)
                               {
                                   return fighter.side == Side::opposition && fighter.able();
                               });
}

// The highest initiative left acts next; a tie goes to the higher of fresh
// d100 rolls (combat.pas, NextCreature). In Secret the next in the round's
// order still able to act does. With none left the round ends.
void Session::next_actor(bool settle_after_last_enemy)
{
    move_origin_.reset();
    actor_ = 0;
    while (outcome_ == rules::Outcome::ongoing)
    {
        // A spell can drop the last enemy as its caster's initiative comes
        // due. Settle before selecting another actor or bleeding out the dying.
        if (settle_after_last_enemy && !opposition_stands())
        {
            settle_outcome();
            return;
        }
        Fighter *best = nullptr;
        int best_tiebreak = 0;
        while (ordered_rounds() && !best && !turn_order_.empty())
        {
            auto *first = find(turn_order_.front());
            turn_order_.erase(turn_order_.begin());
            if (first->able() && first->initiative > 0)
            {
                best = first;
            }
        }
        for (auto &f : fighters_)
        {
            // Secret's, Darkness's and the kit's order has picked already.
            if (ordered_rounds() || !f.able() || f.initiative <= 0)
            {
                continue;
            }
            if (!best || f.initiative > best->initiative)
            {
                best = &f;
                best_tiebreak = roll(100);
            }
            else if (f.initiative == best->initiative)
            {
                const auto tiebreak = roll(100);
                // A full tie goes to the later creature (combat.pas, NextCreature).
                if (tiebreak >= best_tiebreak)
                {
                    best = &f;
                    best_tiebreak = tiebreak;
                }
            }
        }
        if (best)
        {
            // A turn starts afresh: no flanking counted and no guard kept
            // (combat.pas, the creature's turn).
            best->flank_count = best->flank_spread = 0;
            best->guarding = false;
            if (best->ground)
            {
                if (!ground_turn_starts(*best))
                {
                    continue;
                }
                actor_ = best->id;
                return;
            }
            // A helpless creature's turn ends as it starts (effhndlr.pas, the
            // helpless effects at TURN_START).
            // So does a stunned one's in Secret (Power Word Stun's 106, EffHelpless
            // at its ACTION_START), though it is not helpless.
            // And a dancing one's in Pools of Darkness (Otto's Irresistible
            // Dance's lost turn, EffClearGuard at TURN_START), and an entangled
            // one's in Death Knights and Dark Queen.
            if (best->helpless() || best->has(effect::stunned) || best->has(effect::dancing) ||
                entangled(*best))
            {
                end_actions(*best);
                continue;
            }
            // A holding bite or a drinking stirge spends its turn on its victim
            // (effhndlr.pas, ACTION_START).
            attached_turn(*best);
            curse_turn_start(*best);
            kit_turn_start(*best);
            champions_turn_start(*best);
            if (best->initiative <= 0 || !best->able() || check_morale(*best))
            {
                continue;
            }
            // Silence within a square stops its casting for the round
            // (effhndlr.pas, EffSilence at ACTION_START).
            if (silenced(*best) && best->cast_allowed)
            {
                best->cast_allowed = false;
                best->item_use_allowed = false;
                log({"{name} is silenced.", {{"name", best->name}}});
            }
            // Coughing stops casting too (effhndlr.pas, EffCoughing).
            if (best->has(effect::coughing) && best->cast_allowed)
            {
                best->cast_allowed = false;
                best->item_use_allowed = false;
                log({"{name} is coughing.", {{"name", best->name}}});
            }
            // A spell begun earlier in the round goes off now (combat.pas,
            // ManualControl): its targets are chosen as it does, unless its
            // player chose them as it began.
            if (best->pending_spell)
            {
                finish_cast(*best);
                if (best->initiative <= 0)
                {
                    continue;
                }
            }
            actor_ = best->id;
            return;
        }
        end_round();
    }
}

// The round ends: each dying creature bleeds a point and dies past 9 below 0
// (combat.pas, EndOfRound).
void Session::end_round()
{
    age_effects();
    settle_hammers();
    update_hostile_hit_points();
    round_end_effects();
    for (auto &f : fighters_)
    {
        breathe_cloud(f, true);
    }
    if (buck_rogers())
    {
        ground_end_round();
    }
    for (auto &f : fighters_)
    {
        if (!f.ground && f.condition == Condition::dying && ++f.overkill > 9)
        {
            f.condition = Condition::dead;
            log({"{name} dies of its wounds.", {{"name", f.name}}});
        }
    }
    settle_outcome();
    if (outcome_ == rules::Outcome::ongoing && has_round_limit() && round_ >= fight_end_round_)
    {
        end_quiet_fight();
    }
    if (outcome_ == rules::Outcome::ongoing)
    {
        join_arrivals();
        begin_round();
    }
}

// Those held back whose round has come join the fight where they would have
// stood, or on the free square nearest it (combat.pas,
// JoinDelayedCombatants; combatst.pas, JoinBattle). One with no room stays
// away.
void Session::join_arrivals()
{
    for (auto &f : fighters_)
    {
        if (f.arrival_round == 0 || static_cast<unsigned>(f.arrival_round) > round_)
        {
            continue;
        }
        f.arrival_round = 0;
        if (place_near(f, f.cell))
        {
            f.condition = Condition::okay;
            log({"{name} joins the battle.", {{"name", f.name}}});
        }
    }
}

// Puts the fighter on the open, free square nearest the wanted one, ring by
// ring; false, leaving it where it was, when there is none.
bool Session::place_near(Fighter &f, Cell wanted)
{
    // The squares its enemies can walk to: it is not shut away from them
    // (the original places it as the fight places its side, which never
    // leaves it walled in).
    const auto at = [this](Cell c)
    {
        return static_cast<std::size_t>(c.y * board_->width + c.x);
    };
    std::vector<bool> reached(static_cast<std::size_t>(board_->width * board_->height));
    std::vector<Cell> frontier;
    for (const auto &o : fighters_)
    {
        if (o.side != f.side && o.able() && board_->contains(o.cell))
        {
            reached[at(o.cell)] = true;
            frontier.push_back(o.cell);
        }
    }
    const bool enemies_stand = !frontier.empty();
    for (std::size_t n = 0; n < frontier.size(); ++n)
    {
        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                const Cell next{frontier[n].x + dx, frontier[n].y + dy};
                if (board_->contains(next) && !reached[at(next)] &&
                    !rules::blocks_movement(board_->at(next)))
                {
                    reached[at(next)] = true;
                    frontier.push_back(next);
                }
            }
        }
    }
    const auto fits = [&]
    {
        const auto squares = squares_of(f);
        return cell_free(f) &&
               std::all_of(squares.begin(), squares.end(),
                           [this](Cell c)
                           {
                               return board_->contains(c) && !rules::blocks_movement(board_->at(c));
                           }) &&
               (!enemies_stand || reached[at(f.cell)]);
    };
    const int reach = std::max(board_->width, board_->height);
    for (int ring = 0; ring <= reach; ++ring)
    {
        for (int dy = -ring; dy <= ring; ++dy)
        {
            for (int dx = -ring; dx <= ring; ++dx)
            {
                if (std::max(std::abs(dx), std::abs(dy)) != ring)
                {
                    continue;
                }
                f.cell = {wanted.x + dx, wanted.y + dy};
                if (fits())
                {
                    return true;
                }
            }
        }
    }
    f.cell = wanted;
    return false;
}

// Its actions end: no initiative, guard or movement left, though the attacks
// it has not made stay for a guard's strike or a free attack (charhlp.pas, EndActions).
void Session::end_actions(Fighter &fighter)
{
    fighter.initiative = 0;
    fighter.pending_spell = 0;
    fighter.guarding = false;
    fighter.half_moves = 0;
}

// Counts an attack on the defender for flanking: one more attacker, and the
// angle between its facing and the attack (0 to 4) added to its spread, mod 8
// (cbtacts.pas, NoteAttackDirection).
void Session::note_attack(const Fighter &attacker, Fighter &defender)
{
    ++defender.flank_count;
    int angle = (direction_toward(defender.cell, attacker.cell) - defender.direction + 8) % 8;
    if (angle > 4)
    {
        angle = 8 - angle;
    }
    defender.flank_spread = (defender.flank_spread + angle) % 8;
}

void Session::log_weapon_hit(const Fighter &attacker, const Fighter &defender, int damage,
                             const std::string &weapon, std::string dice, bool melee)
{
    Message hit{
        "{attacker} hits {name} for {damage}.",
        {{"attacker", attacker.name}, {"name", defender.name}, {"damage", std::to_string(damage)}}};
    if (attacker.side == Side::party && (attacker.record || attacker.ground))
    {
        hit.arguments.push_back(
            {"weapon_used", weapon.empty() ? "an unarmed strike" : weapon, true});
    }
    if (melee)
    {
        hit.arguments.push_back({"melee_attacker", std::to_string(attacker.id)});
    }
    hit.detail = std::move(dice);
    if (attacker.has(effect::paralyzing_strike) || defender.has(effect::aurak_invulnerable))
    {
        hit.arguments.push_back({"damage_dealt", "0"});
    }
    log(std::move(hit));
}

void Session::log_attack_roll(const Fighter &attacker, const Fighter &defender, int natural,
                              int armor_class, const AttackModifiers &modifiers)
{
    log({"{attacker} rolls {roll} on d20 against {name} (modifier {modifier}, total {total}, needs {needed} on the die).",
         {{"attacker", attacker.name},
          {"name", defender.name},
          {"roll", std::to_string(natural)},
          {"modifier", std::to_string(modifiers.total)},
          {"total", std::to_string(natural + modifiers.total)},
          {"needed", std::to_string(minimum_attack_roll(attacker.numbers.thac0, armor_class,
                                                        modifiers.total))}}});
    for (const auto &[source, amount] : modifiers.sources)
    {
        const auto signed_amount = (amount > 0 ? "+" : "") + std::to_string(amount);
        log({"{source} modifies the attack roll by {modifier}.",
             {{"source", std::string(source), true}, {"modifier", signed_amount}}});
    }
}

std::string Session::damage_roll_detail(std::span<const int> rolls, int sides, int modifier)
{
    if (rolls.empty())
    {
        return {};
    }
    std::string detail = " (" + std::to_string(rolls.size()) + "d" + std::to_string(sides) + ": ";
    int total = 0;
    for (std::size_t i = 0; i < rolls.size(); ++i)
    {
        if (i)
        {
            detail += " + ";
        }
        detail += std::to_string(rolls[i]);
        total += rolls[i];
    }
    if (modifier)
    {
        detail += (modifier > 0 ? ", + " : ", - ") + std::to_string(std::abs(modifier));
    }
    return detail + " = " + std::to_string(total + modifier) + ")";
}

int Session::roll_for_spell(const Fighter &caster, const Spell &known, int count, int sides,
                            int bonus)
{
    damage_dice_ = count;
    std::vector<int> rolls;
    int total = bonus;
    for (int die = 0; die < count; ++die)
    {
        const int result = roll(sides);
        rolls.push_back(result);
        total += result;
    }
    if (!rolls.empty())
    {
        log({"{name} rolls for {spell}{dice}.",
             {{"name", caster.name},
              {"spell", std::string(known.name), true},
              {"dice", damage_roll_detail(rolls, sides, bonus)}}});
    }
    return total;
}

// An attack (cbtacts.pas, MakeAttack and RollAttacks). The defender turns to
// face the attacker unless it is struck from behind or already attacked three
// times. A thief backstabs a defender attacked more than once from the side it
// faces away from, against its Armor Class from behind less 2, for its level
// div 4 + 2 times the damage; others strike from behind there once the attacks
// on it have spread wide. Attacks run from the attacker's current form down to
// the first until the defender goes down; with none left its actions end.
// Curse and Gateway turn the defender only for its first attacker, and their
// thief backstabs a defender of one square, in any armor, against its Armor
// Class from behind less 4, for (level - 1) div 4 + 2 times the damage.
bool Session::can_backstab(const Fighter &attacker, const Fighter &defender) const
{
    const bool later_backstab = treasures() || kit() || native_weighs_spells();
    const bool behind_its_back =
        defender.flank_count > 1 &&
        direction_toward(attacker.cell, defender.cell) == defender.direction;
    // Secret's thief backstabs only a defender of one square next to it,
    // Curse's and Gateway's one of one square (cbtacts.pas, IsBackstab).
    const bool one_square = defender.footprint.width == 1 && defender.footprint.height == 1;
    bool stabbable = true;
    if (curse_engine())
    {
        stabbable = one_square;
    }
    else if (secret_engine() || later_backstab)
    {
        stabbable = one_square && adjacent(attacker, defender);
    }
    return attacker.numbers.backstabs && behind_its_back && stabbable;
}

int Session::attack_armor(const Fighter &attacker, const Fighter &defender, bool from_behind,
                          bool backstab) const
{
    const bool later_backstab = treasures() || kit() || native_weighs_spells();
    const bool behind_its_back =
        defender.flank_count > 1 &&
        direction_toward(attacker.cell, defender.cell) == defender.direction;
    const bool behind = from_behind || (behind_its_back && defender.flank_spread > 4);
    // Shield keeps the front Armor Class at 3 or better (effhndlr.pas, EffShield).
    const int front = defender.has(effect::shield) ? std::min(defender.numbers.armor_class, 3)
                                                   : defender.numbers.armor_class;
    // Blindness leaves both Armor Classes 4 worse (effhndlr.pas, EffBlind);
    // coughing leaves the rear one 2 worse, no worse than 10, and the front as
    // bad (EffCoughing).
    // Faerie Fire leaves both 2 worse (Curse made them better, docs/CAMPAIGN-GUIDE.md, Bugs).
    // Pools of Darkness's dance leaves both 4 worse and Iron Skin 4 better
    // (effhndlr.pas, EffDancing, EffIronSkin). Secret's boots of speed leave
    // both 2 better, after Shield's (EffBootsOfSpeed, last of condition 11).
    const int sight_penalty = (defender.has(effect::blind) ? 4 : 0) + (defender.has(207) ? 2 : 0) +
                              (defender.has(effect::dancing) ? 4 : 0) -
                              (defender.has(effect::iron_skin) ? 4 : 0) -
                              (secret() && defender.has(effect::boots_of_speed) ? 2 : 0);
    const bool coughs = defender.has(effect::coughing);
    const int rear = coughs ? std::max(std::min(defender.numbers.rear_armor_class + 2, 10),
                                       defender.numbers.rear_armor_class)
                            : defender.numbers.rear_armor_class;
    // Secret, Curse and Gateway take 4 from the Armor Class from behind for a
    // backstab (RollAttacks).
    const int backstab_armor_class =
        rear + (secret_engine() || curse_engine() || later_backstab ? 4 : 2);
    return (backstab ? backstab_armor_class
            : behind ? rear
            : coughs ? rear
                     : front) +
           sight_penalty;
}

AttackModifiers Session::weapon_modifiers(const Fighter &attacker, const Fighter &defender) const
{
    auto modifiers = attack_modifiers(attacker, defender, game_);
    modifiers.add("Prayer", prayer_bonus(attacker));
    modifiers.add("Romance", love_modifier(attacker, defender));
    modifiers.add("Undead bane", undead_bane_bonus(attacker, defender));
    modifiers.add("Hoopak", hoopak_modifier(attacker, defender));
    modifiers.add("Protective aura", aura_protects(attacker, defender) ? -2 : 0);
    return modifiers;
}

void Session::make_attack(Fighter &attacker, Fighter &defender, bool from_behind, bool ranged,
                          bool swept)
{
    // The original counts its rounds from 0, so this round's is one less.
    fight_end_round_ = round_ - 1 + rounds_without_attacks;
    // Buck Rogers attacks are never made as from behind: the rear is found
    // from the defender's facing (cbtacts.pas RollAttacks).
    if (attacker.ground)
    {
        ground_attack(attacker, defender);
        return;
    }
    const auto missile = ranged ? missile_kind(attacker) : rules::Missile::none;
    const auto show_contact = [&](bool hit)
    {
        if (swept || missile != rules::Missile::none)
        {
            const bool dead =
                defender.condition == Condition::dead || defender.condition == Condition::gone;
            const int hp =
                defender.condition == Condition::dying ? -defender.overkill : defender.hit_points;
            auto &cues = swept ? sweep_cues_ : projectile_cues_;
            cues.push_back({attacker.id, defender.id, missile, attacker.cell, defender.cell,
                            attacker.footprint, defender.footprint, hit, hp, defender.able(), dead,
                            log_->size()});
        }
    };
    const bool later_backstab = treasures() || kit() || native_weighs_spells();
    const int turns_while_below = curse_engine() || later_backstab ? 2 : 3;
    if (defender.flank_count < turns_while_below && !from_behind)
    {
        defender.direction = direction_toward(defender.cell, attacker.cell);
    }
    attacker.direction = direction_toward(attacker.cell, defender.cell);
    attacker.lock = defender.id;
    attacker.facing_left = defender.cell.x < attacker.cell.x;
    const bool backstab = can_backstab(attacker, defender);
    const int armor_class = attack_armor(attacker, defender, from_behind, backstab);
    if (defender.helpless())
    {
        slay_helpless(attacker, defender);
        show_contact(true);
        return;
    }
    if (backstab)
    {
        log({"{attacker} backstabs {name}.",
             {{"attacker", attacker.name}, {"name", defender.name}}});
    }
    int primary_hits = 0;
    // The first attacks made at this defender, hit or miss (cbtacts.pas,
    // RollAttacks' attackCounts), which pick Kalistes' weapon.
    int primary_attacks = 0;
    for (int phase = attacker.attack_phase; phase >= 0 && defender.able(); --phase)
    {
        auto &left = attacker.attacks_left[static_cast<std::size_t>(phase)];
        auto attack = attacker.numbers.attacks[static_cast<std::size_t>(phase)];
        if (phase == 0 && defender.numbers.large && attacker.numbers.large_attack)
        {
            attack = *attacker.numbers.large_attack;
        }
        // Each attack is spent before it is rolled, so that what a hit carries
        // (a rake) may take over the rest.
        while (left > 0 && defender.able())
        {
            --left;
            attacker.attack_phase = phase;
            primary_attacks += phase == 0 ? 1 : 0;
            const auto natural = roll(20);
            // Attacking makes it visible (fxengine.pas, AttackRoll).
            while (attacker.has(effect::invisible))
            {
                attacker.remove(effect::invisible);
            }
            const auto modifiers = weapon_modifiers(attacker, defender);
            const int modifier = modifiers.total;
            log_attack_roll(attacker, defender, natural, armor_class, modifiers);
            // One made helpless partway through is hit by the rest (cbtacts.pas, RollAttacks).
            const bool aside = natural > 1 && turned_aside(defender);
            if ((aside || !attack_hits(natural, attacker.numbers.thac0, armor_class, modifier)) &&
                !defender.helpless())
            {
                Message miss{"{attacker} misses {name}.",
                             {{"attacker", attacker.name}, {"name", defender.name}}};
                if (!ranged)
                {
                    miss.arguments.push_back({"melee_attacker", std::to_string(attacker.id)});
                }
                log(std::move(miss));
                show_contact(false);
                continue;
            }
            // A Secret creature that swallows whole does so on a natural 20,
            // before the blow lands (EffSwallowWhole, at its damage).
            if (attacker.has(effect::swallows_whole) && natural == 20)
            {
                swallow_whole(attacker, defender);
                show_contact(true);
                continue;
            }
            std::vector<int> rolled;
            const auto roll_damage = [&](int count, int sides)
            {
                rolled.clear();
                int total = 0;
                for (int die = 0; die < count; ++die)
                {
                    const int value = roll(sides);
                    total += value;
                    rolled.push_back(value);
                }
                return total;
            };
            int damage_sides = std::max(attack.sides, 1);
            int damage_modifier = attack.modifier;
            auto damage = hit_damage(roll_damage(attack.dice, damage_sides), damage_modifier);
            // A giant-bane weapon's blow is 6d6 and the Strength bonus in
            // place of the weapon's own (EffHolyWater, at its damage).
            if (giant_bane_strikes(attacker, defender, game_))
            {
                damage_sides = 6;
                damage_modifier = strength_damage_bonus(attacker.numbers.strength,
                                                        attacker.numbers.exceptional_strength);
                damage = roll_damage(6, damage_sides) + damage_modifier;
            }
            // Pool's DOS CalcWeaponDamage uses thief level div 4 + 2. The
            // later tables use (level - 1) div 4 + 2. Secret multiplies after
            // effects on the blow, including a ranger's bonus.
            const int thief_level = attacker.numbers.thief_level;
            const int multiplier_level =
                game_ == GoldBoxGame::pool_of_radiance ? thief_level : thief_level - 1;
            const int backstab_multiple =
                native_weighs_spells() && thief_level == 0 ? 5 : multiplier_level / 4 + 2;
            if (backstab && !secret_engine() && !later_backstab)
            {
                damage *= backstab_multiple;
            }
            std::string weapon_name;
            if (attacker.side == Side::party && attacker.record)
            {
                const auto held = held_now(attacker);
                const auto weapon =
                    std::ranges::find_if(held,
                                         [](const Held &item)
                                         {
                                             return !item.gone && item.carried.item.readied() &&
                                                    item.carried.type.worn_location == 0;
                                         });
                if (weapon != held.end())
                {
                    weapon_name = weapon->name;
                }
            }
            const int before_defenses = damage;
            damage = weapon_damage_defenses(attacker, defender, damage, phase, primary_attacks,
                                            primary_hits);
            if (damage != before_defenses)
            {
                log({"{attacker}'s weapon effects and {name}'s defenses adjust damage from {before} to {after}.",
                     {{"attacker", attacker.name},
                      {"name", defender.name},
                      {"before", std::to_string(before_defenses)},
                      {"after", std::to_string(damage)}}});
            }
            if (backstab && (secret_engine() || later_backstab))
            {
                damage *= darkness() || later_backstab ? std::min(backstab_multiple, 5)
                                                       : backstab_multiple;
            }
            log_weapon_hit(attacker, defender, damage, weapon_name,
                           damage_roll_detail(rolled, damage_sides, damage_modifier), !ranged);
            primary_hits += phase == 0 ? 1 : 0;
            if (attacker.has(effect::paralyzing_strike))
            {
                damage = 0;
            }
            striker_ = attacker.id;
            // A flame tongue's blow is magical fire (EffFlameTongue).
            inflict(defender, damage, attacker.has(effect::flame_tongue) ? 9 : 0);
            striker_ = 0;
            // In Secret only a blow that did damage carries anything (RollAttacks).
            if (defender.able() && (damage > 0 || !secret_engine()))
            {
                // The original's attack roll, its bonuses in, a natural
                // 20 counting as 100 (cbtacts.pas, RollAttacks).
                on_hit(attacker, defender, phase, primary_hits, natural,
                       natural == 20 ? 100 : natural + modifier);
            }
            // Fire Touch burns what its bearer hits for 2d6, halved by a save
            // (effhndlr.pas, EffFireTouch); Pools of Darkness's fire with a hit
            // for 4d6 (EffFireDmg4d6).
            if (const auto *touch = attacker.find_effect(effect::fire_touch);
                touch && defender.able())
            {
                const bool saved = saving_throw(defender, Save::spell, 0, &attacker, 9);
                nonweapon_damage(defender, roll(6) + roll(6), 2, saved, 9, touch->strength, 318,
                                 false);
            }
            if (attacker.has(effect::fire_hit) && defender.able())
            {
                const bool saved = saving_throw(defender, Save::spell, 0, &attacker, 9);
                const int fire = roll(6) + roll(6) + roll(6) + roll(6);
                nonweapon_damage(defender, fire, 2, saved, 9, attacker.numbers.level, 0, false);
            }

            show_contact(true);

            // Native MakeAttack stops the remaining blows of a disabled
            // attacker. The triggering hit still lands after retaliation;
            // neither this form nor a later one can attack from death.
            // Curse's and Gateway's RollAttacks stopped only this form's,
            // so one a Fire Shield killed struck on with its other (an
            // obvious bug, fixed).
            if ((game_ == GoldBoxGame::dark_queen_of_krynn ||
                 game_ == GoldBoxGame::curse_of_the_azure_bonds || gateway()) &&
                !attacker.able())
            {
                attacker.attacks_left = {};
                break;
            }
        }
    }
    attacker.sweep_budget = 0;
    if (attacker.attacks() == 0)
    {
        end_actions(attacker);
    }
}

namespace
{
bool animal_invisibility_penalty(const Fighter &attacker, const Fighter &defender, GoldBoxGame game)
{
    if (!defender.has(269))
    {
        return false;
    }
    if (game == GoldBoxGame::curse_of_the_azure_bonds ||
        game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return attacker.numbers.creature_type == 19;
    }
    return (defender.numbers.traits & trait::animal_invisibility_mask) != 0 &&
           !defender.has(effect::see_invisible);
}
} // namespace

// What an attacker's and a defender's effects do to its attack roll
// (fxengine.pas, AttackRoll): Bless +1, Curse -1, an invisible defender 4
// harder, and a protected one 2 harder for an attacker of the alignment it is
// protected from. The original lost that 2 to a roll made after it (an
// obvious bug, fixed).
AttackModifiers attack_modifiers(const Fighter &attacker, const Fighter &defender, GoldBoxGame game)
{
    AttackModifiers modifiers;
    modifiers.add("Bless", attacker.has(effect::bless) ? 1 : 0);
    modifiers.add("Curse", attacker.has(effect::curse) ? -1 : 0);
    modifiers.add("Attacker's Aurak bonus", attacker.has(effect::aurak_combat_bonus) ? 2 : 0);
    modifiers.add("Defender's Aurak bonus", defender.has(effect::aurak_combat_bonus) ? -2 : 0);
    // Blindness and Bestow Curse take 4 from the attacker's rolls (effhndlr.pas, 33, 36).
    modifiers.add("Blindness", attacker.has(effect::blind) ? -4 : 0);
    modifiers.add("Invisibility to animals",
                  animal_invisibility_penalty(attacker, defender, game) ? -4 : 0);
    const int barkskin_effect = barkskin_spell_effect(game);
    modifiers.add("Barkskin", barkskin_effect != 0 && defender.has(barkskin_effect) ? -1 : 0);
    modifiers.add("Smoke", attacker.has(dkk_effect::smoked) ? -2 : 0);
    if (defender.has(dkk_effect::dispel_evil_ward) &&
        (attacker.numbers.traits & trait::dispel_evil))
    {
        modifiers.add("Dispel Evil", -7);
    }
    modifiers.add("Bestow Curse", attacker.has(effect::bestow_curse) ? -4 : 0);
    // The kit's 148, which a ghast's stench gives, takes 2 (effects.c); so
    // does Pools of Darkness's dragon fear (effhndlr.pas, EffDragonFeared).
    modifiers.add("Stench", attacker.has(effect::sickened) ? -2 : 0);
    modifiers.add("Venom", attacker.has(dq_effect::venomed) ? -1 : 0);
    modifiers.add("Dragon fear", attacker.has(effect::dragon_feared) ? -2 : 0);
    modifiers.add("Stench", attacker.has(effect::champions_sickened) ? -2 : 0);
    modifiers.add("Fear", attacker.has(effect::champions_afraid) ? -1 : 0);
    if (defender.has(effect::invisible) || defender.has(effect::dust))
    {
        modifiers.add("Defender invisibility", -4);
    }
    // A dwarf or gnome strikes its foes 1 better, and giants, bugbears and
    // gnolls strike it 4 worse (effhndlr.pas, 18, 26, 47, 48). The original
    // judged the giant by the defender's own target instead of the attacker,
    // reading eight names from its list of five (obvious bugs, fixed).
    const int foe = defender.numbers.kin, kind = attacker.numbers.kin;
    modifiers.add("Dwarf attack bonus", attacker.has(26) && (foe & kin::dwarf_foe) ? 1 : 0);
    modifiers.add("Gnome attack bonus", attacker.has(18) && (foe & kin::gnome_foe) ? 1 : 0);
    modifiers.add("Defense against giants", defender.has(47) && (kind & kin::giant) ? -4 : 0);
    modifiers.add("Defense against bugbears", defender.has(48) && (kind & kin::bugbear) ? -4 : 0);
    const int alignment = attacker.numbers.alignment;
    const bool evil = alignment == 2 || alignment == 5 || alignment == 8;
    const bool good = alignment == 0 || alignment == 3 || alignment == 6;
    if (evil && defender.has(effect::protection_from_evil))
    {
        modifiers.add("Protection from Evil", -2);
    }
    if (good && defender.has(effect::protection_from_good))
    {
        modifiers.add("Protection from Good", -2);
    }
    // Dispel Evil keeps the evil 7 worse off at its bearer (Curse, DispelEvil).
    modifiers.add("Dispel Evil", dispel_evil_takes(attacker, game) && defender.has(204) ? -7 : 0);
    // A giant-bane weapon strikes its quarry 1 better. The kit added the 1
    // after the roll, where it changed nothing (an obvious bug, fixed;
    // fxcombat.c, fx_damage_vs_immunity1).
    modifiers.add("Giant bane", giant_bane_strikes(attacker, defender, game) ? 1 : 0);
    modifiers.add("Dragon slayer", slays_dragon(attacker, defender) ? 2 : 0);
    modifiers.add("Creature-type bonus", creature_type_bonus(attacker, defender));
    return modifiers;
}

// The same checks serve the attack menu and the explanation when the
// player aims at an enemy the menu left out.
Session::AttackBlock Session::attack_block(const Fighter &attacker, const Fighter &target) const
{
    if (!can_target(attacker, target))
    {
        return AttackBlock::hidden;
    }
    const auto &missile = attacker.numbers.missile;
    const bool next_to = adjacent(attacker, target);
    if (!missile)
    {
        return next_to ? AttackBlock::none : AttackBlock::reach;
    }
    if (!missile->loaded)
    {
        return AttackBlock::no_ammunition;
    }
    if (!missile->throwable && enemy_next_to(attacker))
    {
        return AttackBlock::engaged;
    }
    if (next_to)
    {
        return AttackBlock::none;
    }
    if (underwater_ || gateway_underwater_)
    {
        return AttackBlock::underwater;
    }
    if (distance(attacker, target) > missile->range)
    {
        return AttackBlock::range;
    }
    return sees(board_.get(), attacker, target, true) ? AttackBlock::none : AttackBlock::wall;
}

// The attack the attacker can make on the target, if any (cbtacts.pas,
// AimTargetMenu).
std::optional<std::string> Session::attack_verb(const Fighter &attacker,
                                                const Fighter &target) const
{
    if (attack_block(attacker, target) != AttackBlock::none)
    {
        return std::nullopt;
    }
    if (adjacent(attacker, target))
    {
        return "melee";
    }
    return attacker.numbers.missile->thrown ? "throw" : "ranged";
}

std::optional<rules::Message> Session::ranged_target_refusal(EntityId id) const
{
    const auto *attacker = find(actor_);
    const auto *target = find(id);
    if (!attacker || !target || !target->able() || attacker->ground)
    {
        return std::nullopt;
    }
    if (attacker->attacks() <= 0)
    {
        return Message{"This character has already used their action.", {}};
    }
    switch (attack_block(*attacker, *target))
    {
    case AttackBlock::hidden:
        return Message{"This character cannot see that enemy well enough to target it.", {}};
    case AttackBlock::reach:
        return Message{"This character has no readied ranged weapon.", {}};
    case AttackBlock::no_ammunition:
        return Message{"The readied ranged weapon has no ammunition.", {}};
    case AttackBlock::engaged:
        return Message{"An adjacent enemy prevents this shot.", {}};
    case AttackBlock::underwater:
        return Message{"This weapon cannot shoot underwater.", {}};
    case AttackBlock::range:
        return Message{"That enemy is beyond the weapon's range.", {}};
    case AttackBlock::wall:
        return Message{"A wall or other solid terrain blocks this shot.", {}};
    case AttackBlock::none:
        return std::nullopt;
    }
    return std::nullopt;
}

bool Session::enemy_next_to(const Fighter &f) const
{
    return std::any_of(fighters_.begin(), fighters_.end(),
                       [&f](const Fighter &other)
                       {
                           return other.side != f.side && other.able() && adjacent(f, other);
                       });
}

rules::Missile Session::missile_kind(const Fighter &shooter) const
{
    const auto type = static_cast<std::size_t>(shooter.numbers.weapon_type);
    if (shooter.numbers.missile && shooter.numbers.missile->thrown)
    {
        // The Original games use two item tables. Both include ordinary darts
        // and some include the Dart of the Hornet's Nest.
        const bool dart =
            renumbers_item_types(game_) ? type == 5 || type == 66 : type == 9 || type == 100;
        return dart ? rules::Missile::dart : rules::Missile::axe;
    }
    if (shooter.numbers.missile && type < item_types_.size())
    {
        namespace bit = por::item_property;
        const auto &launcher = item_types_[type];
        if (launcher.has(bit::fires_arrows) || launcher.has(bit::fires_quarrels))
        {
            return rules::Missile::arrow;
        }
        if (launcher.has(bit::fires_ammunition))
        {
            return rules::Missile::stone;
        }
    }
    return rules::Missile::none;
}

// One that carries a launcher shows it while in hand and its other weapon when
// not; anything else keeps the look it was staged with.
rules::WeaponSetShown Session::weapon_set_in_use(const Fighter &f,
                                                 const std::vector<Held> &held) const
{
    if (f.numbers.missile && !f.numbers.missile->thrown && missile_kind(f) != rules::Missile::none)
    {
        return rules::WeaponSetShown::ranged;
    }
    const bool carries_launcher =
        std::ranges::any_of(held,
                            [](const Held &item)
                            {
                                constexpr int weapon_slot = 0;
                                const auto &type = item.carried.type;
                                return !item.gone && type.worn_location == weapon_slot &&
                                       type.has(por::item_property::fires_ammunition);
                            });
    return carries_launcher ? rules::WeaponSetShown::melee : rules::WeaponSetShown::staged;
}

// A missile attack spends a shot for each attack made (cbtacts.pas, MakeAttack).
// Throwing the last weapon leaves the hand empty. A launcher falls back to
// ordinary shots after it spends its enchanted stack.
void Session::shoot(Fighter &attacker, Fighter &target)
{
    // A Buck Rogers weapon spends its own rounds (ground_attack).
    if (attacker.ground)
    {
        make_attack(attacker, target, false);
        return;
    }
    const int before = attacker.attacks_left[0];
    make_attack(attacker, target, false, true);
    auto &missile = *attacker.numbers.missile;
    if (missile.needs_no_ammunition)
    {
        return;
    }
    const int shots = before - attacker.attacks_left[0];
    if (shots < std::max(missile.quantity, 1))
    {
        missile.quantity = std::max(missile.quantity - shots, 0);
        return;
    }
    if (!missile.thrown)
    {
        if (attacker.record && unlimited_launcher_ammunition(game_))
        {
            auto supplied = held_now(attacker);
            missile.loaded = false;
            missile.quantity = 0;
            rework_gear(attacker, supplied, held_now(attacker));
            attacker.readied_changed = true;
        }
        else
        {
            missile.loaded = false;
            missile.quantity = 0;
        }
        return;
    }
    auto &numbers = attacker.numbers;
    numbers.thac0 = missile.empty_handed_thac0;
    numbers.attacks[0] = missile.empty_handed_attack;
    numbers.backstabs = missile.empty_handed_backstabs;
    numbers.large_attack.reset();
    numbers.missile.reset();
    numbers.striker.reset();
    numbers.weapon_type = -1;
}

// BuildTargetList sorts the visible icons, including allies, before CountTargets
// filters for enemies. Each multi-square icon contributes its nearest visible pair.
std::vector<EntityId> Session::ranked_ids(std::span<const Cell> origin, int range,
                                          bool ground) const
{
    struct Target
    {
        EntityId id;
        int distance, direction;
    };

    std::vector<Target> targets;
    for (const auto &fighter : fighters_)
    {
        if (!fighter.able())
        {
            continue;
        }
        std::optional<Target> nearest;
        // BuildTargetList keeps the first shortest visible pair, visiting
        // the target's icon squares first and the mover's squares second.
        for (const auto to : squares_of(fighter))
        {
            for (const auto from : origin)
            {
                const LineWalk line(from, to);
                const int gap = 2 * line.major() + line.minor();
                if (gap > 2 * range + 1 || (nearest && gap >= nearest->distance))
                {
                    continue;
                }
                const bool visible = ground ? ground_walk(from, to, range, false).reached
                                            : clear_line(board_.get(), from, to);
                if (visible)
                {
                    nearest = Target{fighter.id, gap, direction_toward(from, to)};
                }
            }
        }
        if (nearest)
        {
            targets.push_back(*nearest);
        }
    }
    // SortTargets uses pairwise swaps. Its equal-distance direction rule
    // leaves some pairs unordered, so it is not a standard sort comparator.
    for (std::size_t i = 0; i < targets.size(); ++i)
    {
        for (std::size_t j = i + 1; j < targets.size(); ++j)
        {
            auto &a = targets[i];
            auto &b = targets[j];
            if (b.distance < a.distance || (b.distance == a.distance && b.direction < a.direction &&
                                            b.direction % 2 <= a.direction % 2))
            {
                std::swap(a, b);
            }
        }
    }
    std::vector<EntityId> order;
    for (const auto &target : targets)
    {
        order.push_back(target.id);
    }
    return order;
}

std::vector<Fighter *> Session::ranked_targets(const Fighter &source, int range)
{
    std::vector<Fighter *> targets;
    for (const auto id : ranked_ids(squares_of(source), range, source.ground.has_value()))
    {
        targets.push_back(find(id));
    }
    return targets;
}

// A fighter sweeps through level-0 enemies: when the defender is one, next to
// it, and more of them stand around it than it has attacks this round, it
// strikes each once, the defender first, up to its attack level (cbtacts.pas,
// SweepAttack).
bool Session::sweep(Fighter &attacker, Fighter &defender)
{
    // Pools and Treasures call MakeAttack directly for the chosen defender.
    if (darkness() || treasures() || attacker.attacks_left[0] >= attacker.sweep_budget ||
        defender.numbers.level != 0 || !adjacent(attacker, defender))
    {
        return false;
    }
    auto weak = ranked_targets(attacker, 1);
    std::erase_if(weak,
                  [&](const Fighter *f)
                  {
                      return f->side == attacker.side;
                  });
    const auto selected = std::ranges::find(weak, &defender);
    if (selected == weak.end())
    {
        return false;
    }
    std::iter_swap(weak.begin(), selected);
    std::erase_if(weak,
                  [](const Fighter *f)
                  {
                      return f->numbers.level != 0;
                  });
    if (static_cast<int>(weak.size()) <= attacker.attacks_left[0])
    {
        return false;
    }
    weak.resize(
        std::min<std::size_t>(weak.size(), static_cast<std::size_t>(attacker.sweep_budget)));
    log({"{attacker} sweeps.", {{"attacker", attacker.name}}});
    for (auto *target : weak)
    {
        note_attack(attacker, *target);
        attacker.attacks_left = {1, 0};
        attacker.attack_phase = 0;
        make_attack(attacker, *target, false, /*ranged=*/false, /*swept=*/true);
    }
    end_actions(attacker);
    return true;
}

// Each enemy next to the mover now but not after its step strikes once, as
// from behind, while the mover stays up: unless it no longer acts this round,
// has already been attacked and has the mover out of the five directions in
// front of it (cbtacts.pas, AttacksOfOpportunity). In Curse and Gateway the
// bearer of its ring of spell failure or dragon slayer (74 and 75) makes none.
void Session::free_attacks(Fighter &mover, Cell next)
{
    auto stepped = mover;
    stepped.cell = next;
    for (auto &enemy : fighters_)
    {
        if (!mover.able() || enemy.side == mover.side || !enemy.able() || enemy.helpless() ||
            enemy.has(effect::bite_hold) || enemy.has(effect::blood_drain) || entangled(enemy) ||
            enemy.has(effect::spell_failure) || enemy.has(effect::curse_dragon_slayer) ||
            !can_target(enemy, mover) || !adjacent(enemy, mover) || adjacent(enemy, stepped))
        {
            continue;
        }
        bool facing = false;
        for (int scan = enemy.direction + 6; scan <= enemy.direction + 10; ++scan)
        {
            facing = facing || leads_toward(enemy.cell, mover.cell, scan % 8);
        }
        if (enemy.initiative <= 0 && enemy.flank_count > 0 && !facing)
        {
            continue;
        }
        int phase = enemy.numbers.attacks[0].rate_per_two_rounds == 0 ? 1 : 0;
        for (int form = 0; form < 2; ++form)
        {
            if (enemy.attacks_left[static_cast<std::size_t>(form)] > 0)
            {
                phase = form;
            }
        }
        auto &left = enemy.attacks_left[static_cast<std::size_t>(phase)];
        left = std::max(left, 1);
        enemy.attack_phase = phase;
        // Native's final Aurak forms (its raw 210 and 213, both carrying 165)
        // strike no one leaving, after their attack is readied (cbaction.c).
        if (game_ == GoldBoxGame::dark_queen_of_krynn && enemy.has(effect::aurak_invulnerable))
        {
            continue;
        }
        log({"{attacker} strikes {name} leaving.",
             {{"attacker", enemy.name}, {"name", mover.name}}});
        make_attack(enemy, mover, true);
    }
}

// A guarding enemy the mover comes next to strikes it once and stops guarding
// (cbtacts.pas, GuardersAttack).
void Session::guards_strike(Fighter &mover)
{
    if (std::ranges::none_of(fighters_,
                             [&](const Fighter &f)
                             {
                                 return f.guarding && f.side != mover.side;
                             }))
    {
        return;
    }
    for (auto *target : ranked_targets(mover, 1))
    {
        if (!mover.able())
        {
            break;
        }
        auto &guard = *target;
        if (!guard.guarding || guard.side == mover.side || guard.helpless())
        {
            continue;
        }
        guard.guarding = false;
        if (guard.attacks() == 0)
        {
            continue;
        }
        note_attack(guard, mover);
        log({"{attacker} strikes from guard.", {{"attacker", guard.name}}});
        make_attack(guard, mover, false);
    }
}

// One step: the enemies left behind strike first, then the mover pays 2
// half-moves, or 3 on a diagonal, times the ground's cost, its flanking counts
// clear, and guards it comes next to strike (cbtacts.pas, CombatMoveCreature).
void Session::step_to(Fighter &mover, Cell next)
{
    // A Buck Rogers creature leaving an enemy is not struck for it; guards
    // strike it as it steps (cbtacts.pas CombatMoveCreature).
    if (!mover.ground)
    {
        free_attacks(mover, next);
        if (!mover.able())
        {
            mover.half_moves = 0;
            return;
        }
    }
    const auto price = grid_for(mover).step_price(mover.cell, next);
    if (!price || price->need > mover.half_moves)
    {
        mover.half_moves = 0;
        return;
    }
    mover.half_moves -= price->charge;
    mover.direction = direction_toward(mover.cell, next);
    mover.facing_left = next.x < mover.cell.x || (next.x == mover.cell.x && mover.facing_left);
    movement_cues_.push_back({mover.id, mover.cell, next, mover.facing_left});
    mover.cell = next;
    mover.flank_count = mover.flank_spread = 0;
    if (mover.ground)
    {
        ground_after_step(mover);
        return;
    }
    breathe_cloud(mover);
    guards_strike(mover);
    if (!mover.able())
    {
        mover.half_moves = 0;
    }
}

// Bandaging saves a dying party member next to the one bandaging (the user,
// 2026-11-12; the original reached any on the field).
bool Session::can_bandage(const Fighter &bandager, const Fighter &dying) const
{
    return bandager.side == Side::party && dying.side == Side::party &&
           dying.condition == Condition::dying && adjacent(bandager, dying);
}

// Exactly 0 Hit Points leaves a creature unconscious, below 0 dying, and
// more than 9 below 0 dead (charhlp.pas, InflictDamage).
void Session::inflict(Fighter &target, int damage, int element)
{
    if (target.ground)
    {
        ground_inflict(target, damage);
        return;
    }
    if (target.has(effect::aurak_invulnerable))
    {
        return;
    }
    // Any damage stops casting this round and loses a spell being cast
    // (cbtacts.pas, ProcessAttackResult).
    if (damage > 0)
    {
        target.cast_allowed = false;
        if (target.pending_spell || target.aiming)
        {
            lose_spell(target);
        }
    }
    if (target.hit_points >= damage)
    {
        target.hit_points -= damage;
        if (target.hit_points > 0)
        {
            return;
        }
        // The animated dead die at exactly 0 (charhlp.pas, InflictDamage).
        target.condition = target.has(effect::animated) ? Condition::dead : Condition::unconscious;
        log({target.condition == Condition::dead ? "{name} is killed."
                                                 : "{name} falls unconscious.",
             {{"name", target.name}}});
    }
    else
    {
        target.overkill = damage - target.hit_points;
        target.hit_points = 0;
        target.condition = target.overkill > 9 ? Condition::dead : Condition::dying;
        log({target.condition == Condition::dead ? "{name} is killed." : "{name} is dying.",
             {{"name", target.name}}});
    }
    target.initiative = 0;
    end_effects_at_zero(target);
    went_down(target, element);
}

// It loses the effects that end at 0 Hit Points; a hold or a drain it had
// lets its victim go (fxengine.pas, RemoveEffectsHp0).
void Session::end_effects_at_zero(Fighter &f)
{
    for (const auto code : effects_ending_at_zero)
    {
        if (code == effect::bite_hold || code == effect::blood_drain)
        {
            release(f, code);
            release(f, effect::engulfing);
            release(f, effect::hugging);
            release(f, effect::drinking_blood);
            release(f, effect::constricting);
            release(f, effect::squeezing);
        }
        else if ((code == effect::charm || code == effect::animated) && f.has(code))
        {
            const auto *node = f.find_effect(code);
            remove_with_handler(f, static_cast<std::size_t>(node - f.numbers.effects.data()));
        }
        else
        {
            // Training with the manual ends well however it ends, as its
            // handler runs (EffTrainManual).
            if (code == training_with_manual && game_ == GoldBoxGame::pool_of_radiance &&
                f.has(code))
            {
                finish_manual(f.numbers.effects);
            }
            f.remove(code);
        }
    }
    // Its effects at 0 Hit Points then play (fxengine.pas, condition
    // ZERO_HIT_POINTS); one gone off the field has none.
    if (f.condition != Condition::fled && f.condition != Condition::surrendered)
    {
        give_up_crystal(f);
        love_at_fall(f);
    }
}

// A hold or a drain ends: its victim, whose combat number its strength keeps,
// may move again.
void Session::release(Fighter &holder, int code)
{
    const auto *hold = holder.find_effect(code);
    if (!hold)
    {
        return;
    }
    if (auto *victim = find(static_cast<EntityId>(hold->strength)))
    {
        victim->remove(effect::immobile);
        victim->remove(effect::suffocating);
        if (code == effect::squeezing)
        {
            victim->remove(effect::held_still);
        }
    }
    holder.remove(code);
}

void Session::hold_fast(Fighter &holder, Fighter &victim, int hold, int victim_effect)
{
    holder.numbers.effects.push_back({hold, 0, static_cast<int>(victim.id), true});
    victim.numbers.effects.push_back({victim_effect, 0, 0, false});
    victim.half_moves = 0;
}

bool Session::readied_named(const Fighter &f, std::uint8_t slot, int word) const
{
    return std::ranges::any_of(held_now(f),
                               [slot, word](const Held &h)
                               {
                                   return !h.gone && h.carried.item.readied() &&
                                          h.carried.type.worn_location == slot &&
                                          std::ranges::find(h.carried.item.name_components, word) !=
                                              h.carried.item.name_components.end();
                               });
}

bool Session::weapon_named(const Fighter &f, int word) const
{
    constexpr std::uint8_t weapon_slot = 0;
    return readied_named(f, weapon_slot, word);
}

int Session::undead_bane_bonus(const Fighter &attacker, const Fighter &defender) const
{
    constexpr int vs_undead_word = 253, undead_type = 4;
    return gateway() && defender.numbers.creature_type == undead_type &&
                   weapon_named(attacker, vs_undead_word)
               ? 1
               : 0;
}

bool Session::armor_named(const Fighter &f, int word) const
{
    constexpr std::uint8_t armor_slot = 2;
    return readied_named(f, armor_slot, word);
}

// What a hit that leaves its target standing carries (cbtacts.pas, RollAttacks;
// effhndlr.pas). The original stacked a new hold at each hit of a holding
// bite; one hold at a time here (an obvious bug, fixed).
void Session::on_hit(Fighter &attacker, Fighter &defender, int phase, int primary_hits, int natural,
                     int attack_roll)
{
    if (champions() && phase == 0 && attacker.has(65) && defender.able())
    {
        poison(defender, 4);
    }
    const auto effects = phase == 0 ? std::span<const int>(primary_hit_effects)
                                    : std::span<const int>(secondary_hit_effects);
    for (const auto code : effects)
    {
        if (code == 0 || !attacker.has(code) || !defender.able())
        {
            continue;
        }
        // Gateway's poison rides only the first attack, its paralysis both;
        // the other games' the second only (effhndlr.pas, conditions 2 and 3).
        if (!champions() &&
            ((code == 64 && (phase == 0) != gateway()) || (code == 67 && phase == 0 && !gateway())))
        {
            continue;
        }
        switch (code)
        {
        case dkk_effect::stunning_hit:
            if (!saving_throw(defender, Save::petrification_polymorph, 0, &attacker))
            {
                (void)add_with_message(defender, {336, 3, 0, false}, false, false, 0,
                                       attacker.numbers.level, nullptr);
            }
            break;
        case dkk_effect::fire_touch:
        {
            // The damage is rolled before the save: as arguments of one call
            // their order would be the compiler's choice (ES.43).
            const int burn = roll(6) + roll(6);
            const bool saved = saving_throw(defender, Save::spell, 0, &attacker);
            nonweapon_damage(defender, burn, 2, saved, 0, 0, 0, false);
            break;
        }
        case effect::kapak_paralysis:
        case effect::paralyzing_strike:
            paralyze(defender, game_ == GoldBoxGame::dark_queen_of_krynn ? 10 : 100, 0);
            break;
        case effect::champions_ghoul_touch:
            if (defender.numbers.race != elf_race)
            {
                paralyze(defender, 100, 0);
            }
            break;
        case effect::slight_poison:
            poison(defender, 1);
            break;
        case 64:
            poison(defender, 0);
            break;
        case dq_effect::spore_touch:
            if (!defender.has(effect::disease_proof))
            {
                defender.numbers.effects.push_back({dq_effect::spore_infection, 1440, 255, true});
                log({"{name} is diseased.", {{"name", defender.name}}});
            }
            attacker.numbers.effects.push_back({2194, 0, 255, false});
            kill(attacker);
            break;
        case dq_effect::poison_bite:
            if (!saving_throw(defender, Save::paralysis_poison_death, 0, &attacker))
            {
                // This shipped post-hit handler rolls the extra d6 after
                // damage has already been applied; it does not strike again.
                (void)roll(6);
                (void)add_with_message(defender,
                                       {effect::paralysis, roll(6) + roll(6) + roll(6), 12, false},
                                       false, false, 0, 0, nullptr);
            }
            break;
        case dq_effect::mummy_touch:
            if (!defender.has(250) && !defender.has(dq_effect::rot_recovery))
            {
                defender.numbers.effects.push_back({dq_effect::rot_recovery, 14400, 255, true});
                defender.numbers.effects.push_back(
                    {effect::kit_rotting, 43200, roll(6) * 32 + 31, true});
                log({"{name} is diseased.", {{"name", defender.name}}});
            }
            break;
        case dq_effect::enchanted_paralysis:
            if (!saving_throw(defender, Save::spell, -4, &attacker))
            {
                (void)roll(6);
                (void)roll(6);
                (void)roll(6);
                paralyze(defender, 10, 0);
            }
            break;
        case dq_effect::venom_touch:
            if (!saving_throw(defender, Save::paralysis_poison_death, 0, &attacker))
            {
                defender.remove(dq_effect::venomed);
                defender.numbers.effects.push_back({dq_effect::venomed, roll(4), 255, false});
                log({"{name} is crippled by venom.", {{"name", defender.name}}});
            }
            break;
        case effect::drinks_blood:
            // A Gateway stirge takes hold on 1 to 4 of a d10 (cbtacts.pas,
            // AttackDrainBlood).
            if (roll(10) <= 4 && !attacker.has(effect::drinking_blood) &&
                !defender.has(effect::immobile))
            {
                hold_fast(attacker, defender, effect::drinking_blood, effect::immobile);
                log({"{attacker} attaches to {name}.",
                     {{"attacker", attacker.name}, {"name", defender.name}}});
            }
            break;
        case effect::constricts:
            // A Gateway squid's arms take hold on 1 to 4 of a d10
            // (cbtacts.pas, AttackConstrict).
            if (roll(10) <= 4 && !attacker.has(effect::constricting) &&
                !defender.has(effect::immobile))
            {
                hold_fast(attacker, defender, effect::constricting, effect::immobile);
                log({"{attacker} constricts {name}.",
                     {{"attacker", attacker.name}, {"name", defender.name}}});
            }
            break;
        case effect::charming_touch:
        {
            // A harpy's touch charms to its side unless saved against as a
            // spell (effhndlr.pas, EffCharmGaze; Treasures' EffHarpyTouch).
            if (defender.has(effect::charm))
            {
                break;
            }
            if (!saving_throw(defender, Save::spell, 0, &attacker))
            {
                defender.numbers.effects.push_back(
                    {effect::charm, 0, (attacker.side == Side::opposition ? 128 : 0) + 3, true});
                charm(defender, attacker.side);
                log({"{name} is charmed.", {{"name", defender.name}}});
            }
            break;
        }
        case effect::disease_touch:
            // Gateway's mummy's touch diseases unless saved against: Strength
            // and Hit Points waste away at once (EffDiseaseTouch).
            if (!saving_throw(defender, Save::paralysis_poison_death, 0, &attacker))
            {
                diseased_now(defender, attacker.numbers.level, false);
            }
            break;
        case effect::rat_disease:
            // A Treasures rat's bite diseases one time in 20 unless saved
            // against (EffRatDisease).
            if (roll(100) <= 5 && !defender.has(34) &&
                !saving_throw(defender, Save::paralysis_poison_death, 0, &attacker))
            {
                diseased_now(defender, attacker.numbers.level, true);
            }
            break;
        case effect::crushes:
            // A kampfult's hit holds its victim to be crushed, unless something
            // holds it already (EffCrush).
            if (!attacker.has(effect::squeezing) && !defender.has(effect::held_still))
            {
                hold_fast(attacker, defender, effect::squeezing, effect::held_still);
                log({"{name} is being crushed.", {{"name", defender.name}}});
            }
            break;
        case effect::grabs_2d8:
        case effect::grabs_4d5:
        case effect::grabs_6d4:
            // A yeti grabs on an attack roll of 20 or more one that nothing
            // holds already (T20GrabHelper).
            if (attack_roll >= 20 && !attacker.has(effect::squeezing) &&
                !defender.has(effect::held_still))
            {
                hold_fast(attacker, defender, effect::squeezing, effect::held_still);
                log({"{attacker} grabs {name}.",
                     {{"attacker", attacker.name}, {"name", defender.name}}});
            }
            break;
        case effect::swallows_on_twenty:
            // A Treasures remorhaz swallows on an attack roll of 20 or more,
            // after the blow (EffSwallowWhole).
            if (attack_roll >= 20)
            {
                swallow_whole(attacker, defender);
            }
            break;
        case effect::poison_touch:
            // Secret's poison rides the second attack form. A creature with
            // none (a centipede, a giant snake or spider, a medusa) would never
            // poison, so its first form carries it (an obvious bug, fixed).
            if (phase == 0 && attacker.numbers.attacks[1].rate_per_two_rounds > 0)
            {
                break;
            }
            poison(defender, 0);
            break;
        case effect::strong_poison_touch:
            poison(defender, -2);
            break;
        case effect::vorpal:
            // A primary blow on a natural 17 or more is the kit's critical
            // hit, which beheads but a creature proof against it (fxcore.c,
            // fx_attack_roll; fxcombat.c, fx_vorpal).
            if (natural >= 17 && (defender.numbers.traits & trait::beheading_proof) == 0)
            {
                kill(defender, "{name} is beheaded.");
            }
            break;
        case effect::ghoul_paralysis:
            // The kit's ghoul holds 10 rounds unless saved against, an elf
            // never (effects.c, fx_ghoul_paralysis).
            if (defender.numbers.race != elf_race)
            {
                paralyze(defender, 10, 0);
            }
            break;
        case effect::adjacent_paralysis:
            // The kit's second blow that holds one beside it 10 rounds
            // unless saved against (fx_adjacent_paralysis).
            if (distance(attacker, defender) < 2)
            {
                paralyze(defender, 10, 0);
            }
            break;
        case effect::fire_blow:
        {
            // The kit's burning second blow: 2d6 of magical fire, halved by
            // a save against spells (fxcombat.c, fx_fire_damage_2d6).
            const bool saved = saving_throw(defender, Save::spell, 0, &attacker, 9);
            nonweapon_damage(defender, roll(6) + roll(6), 2, saved, 9, attacker.numbers.level, 0,
                             false);
            break;
        }
        case effect::stone_touch:
            // A cockatrice's touch, saved against as petrification (EffFleshToStone).
            if (!saving_throw(defender, Save::petrification_polymorph, 0, &attacker))
            {
                turn_to_stone(defender);
            }
            break;
        case effect::ghoul_touch:
            // Held 10 rounds unless saved against (EffGhoulPara).
            paralyze(defender, 10, 0);
            break;
        case 65:
            poison(defender, 4);
            break;
        case 66:
            poison(defender, 2);
            break;
        case 70:
            poison(defender, -2);
            break;
        case 67:
            if (!spared_by_gateway_ghoul(attacker, defender))
            {
                paralyze(defender, roll(8) + roll(8), 0);
            }
            break;
        case 68:
            // Race 2 is the elf (half-elves are not spared).
            if (defender.numbers.race != 2)
            {
                paralyze(defender, 63, 0);
            }
            break;
        case 69:
            // The original passed -2 and its paralysis ignored it (an obvious bug, fixed).
            paralyze(defender, roll(9) + 10, -2);
            break;
        case 79:
            // Fire on a hit, 2d10 and magical (effhndlr.pas, EffFireTouch).
            nonweapon_damage(defender, roll(10) + roll(10), 0, false, 9, 0, 0, false);
            break;
        case 80:
            // Acid on a hit, 1d4 (EffAcidTouch).
            nonweapon_damage(defender, roll(4), 0, false, 16, 0, 0, false);
            break;
        case 85:
            drain_levels(defender, 1);
            break;
        case 86:
            drain_levels(defender, 2);
            break;
        case 87:
            // Mummy rot: no healing for 10 days, and death in 1d6 months
            // unless cured (effhndlr.pas, EffRotTouch).
            if (!defender.has(effect::rot) && !defender.has(effect::disease_proof))
            {
                defender.numbers.effects.push_back({effect::rot, 14400, 0, true});
                defender.numbers.effects.push_back(
                    {effect::mummy_rot, 43200, roll(6) * 16 + 15, true});
                log({"{name} is diseased.", {{"name", defender.name}}});
            }
            break;
        case effect::rot_touch:
            // The kit's mummy rot (effects.c, fx_disease_touch): no healing
            // for 10 days (its 215, the fight's 50), and rotting a month at a
            // time for 1d6 months, its strength the months by 32s, which
            // takes Charisma and at last the victim's life as time passes
            // (OriginalModule::pass_time). The kit also spared one that held
            // its effect 50, Pool of Radiance's rot's number, which is a hot
            // Fire Shield in the kit's (Bugs).
            if (!defender.has(effect::rot))
            {
                defender.numbers.effects.push_back({effect::rot, 14400, 255, true});
                defender.numbers.effects.push_back(
                    {effect::kit_rotting, 43200, roll(6) * 32 + 31, true});
                log({"{name} is diseased.", {{"name", defender.name}}});
            }
            break;
        case 76:
            // A stirge drinks 12 to 15 Hit Points' worth, its strength the
            // victim's, which cannot move meanwhile (effhndlr.pas, EffBloodAttach).
            attacker.numbers.effects.push_back(
                {effect::blood_drain, 12 * 16 + 15, static_cast<int>(defender.id), true});
            defender.numbers.effects.push_back({effect::immobile, 0, 0, false});
            defender.half_moves = 0;
            break;
        case 73:
            if (primary_hits == 2)
            {
                rake(attacker, defender);
            }
            break;
        case 345:
        {
            // Dispel Evil: an evil creature it strikes that fails its save is
            // sent away, and the spell ends (Curse, sp_dispel_evil).
            if (!dispel_evil_takes(defender, game_))
            {
                break;
            }
            if (saving_throw(defender, Save::spell, 0, &attacker))
            {
                log({"{name} resists dispel evil.", {{"name", defender.name}}});
                break;
            }
            log({"{name} is dispelled.", {{"name", defender.name}}});
            defender.condition = Condition::gone;
            defender.hit_points = 0;
            defender.initiative = 0;
            end_effects_at_zero(defender);
            went_down(defender);
            attacker.remove(204);
            attacker.remove(345);
            break;
        }
        case 322:
            // A dracolich's touch paralyzes for the fight (Curse, ovr013).
            paralyze(defender, 0, 0);
            break;
        case 323:
            // A cold touch, 2d8 of magical cold (Curse, ovr013).
            nonweapon_damage(defender, roll(8) + roll(8), 0, false, 10, 0, 0, false);
            break;
        case 296:
            // An owlbear hugs on an attack roll of 18 or more and holds its
            // victim (Curse, AffectOwlbearHugAttackCheck).
            // Gateway's owlbear never hugs one held already (AttackHug).
            if (natural >= 18 && !attacker.has(effect::hugging) &&
                (!gateway() || !defender.has(effect::immobile)))
            {
                attacker.numbers.effects.push_back(
                    {effect::hugging, 0, static_cast<int>(defender.id), true});
                defender.numbers.effects.push_back({effect::immobile, 0, 0, false});
                defender.half_moves = 0;
                log({"{attacker} hugs {name}.",
                     {{"attacker", attacker.name}, {"name", defender.name}}});
            }
            break;
        case dq_effect::constricting_touch:
            if (roll(10) > 4)
            {
                break;
            }
            [[fallthrough]];
        case 257:
            // A shambling mound whose two blows both hit engulfs its victim,
            // which suffocates in 2d4 of its turns (Curse, engulfs).
            // Gateway's on 1 to 4 of a d10 at each hit (its AttackEngulf).
            if ((gateway() ? roll(10) <= 4 : primary_hits == 2) &&
                !defender.has(effect::immobile) && !defender.has(effect::suffocating) &&
                !attacker.has(effect::engulfing) &&
                !(game_ == GoldBoxGame::dark_queen_of_krynn && defender.has(2150)))
            {
                attacker.numbers.effects.push_back(
                    {effect::engulfing, 0, static_cast<int>(defender.id), true});
                defender.numbers.effects.push_back({effect::immobile, 0, 0, false});
                defender.numbers.effects.push_back(
                    {effect::suffocating, 0, roll(4) + roll(4), false});
                defender.half_moves = 0;
                log({code == dq_effect::constricting_touch ? "{attacker} constricts {name}."
                                                           : "{attacker} engulfs {name}.",
                     {{"attacker", attacker.name}, {"name", defender.name}}});
            }
            break;
        case 77:
            if (defender.numbers.strength < 19 && !attacker.has(effect::bite_hold))
            {
                attacker.numbers.effects.push_back(
                    {effect::bite_hold, 0, static_cast<int>(defender.id), true});
                defender.numbers.effects.push_back({effect::immobile, 0, 0, false});
                defender.half_moves = 0;
                log({"{name} is held fast.", {{"name", defender.name}}});
            }
            break;
        default:
            break;
        }
    }
}

void Session::diseased_now(Fighter &victim, int level, bool lasting)
{
    constexpr int diseased = 34, wasting_strength = 43, wasting_hit_points = 44;
    if (lasting)
    {
        victim.numbers.effects.push_back({diseased, 0, level, false});
    }
    for (const int wasting : {wasting_strength, wasting_hit_points})
    {
        if (!victim.has(wasting))
        {
            victim.numbers.effects.push_back({wasting, 0, level, false});
        }
    }
    log({"{name} is diseased.", {{"name", victim.name}}});
}

namespace
{
// The effect whose strength its bearer adds to its save against poison, 0 in a
// game with none (effhndlr.pas, PoisonTarget; Dark Queen's fxcombat.c,
// fx_poison_attack): a creature's own poison in Secret, and Krynn's resistance.
int poison_resistance(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::secret_of_the_silver_blades:
        return effect::poison_touch;
    case GoldBoxGame::champions_of_krynn:
        return effect::champions_poison_resistance;
    case GoldBoxGame::death_knights_of_krynn:
        return dkk_effect::poison_resistance;
    case GoldBoxGame::dark_queen_of_krynn:
        return dq_effect::poison_resistance;
    default:
        return 0;
    }
}
} // namespace

// A poisoned touch kills unless saved against (save 0, paralysis and poison).
// One who resists poison saves better by the resistance's strength, against a
// strong poison with no penalty instead. The original added it up in a signed
// byte, so an item's 255 made the save 1 worse (an obvious bug, fixed).
// Death Knights' spares one immune to death magic (effhndlr.pas, PoisonTarget).
void Session::poison(Fighter &victim, int modifier)
{
    if (const auto *resistance = victim.find_effect(poison_resistance(game_)))
    {
        modifier = modifier < 0 ? 0 : modifier + resistance->strength;
    }
    if (saving_throw(victim, Save::paralysis_poison_death, modifier) ||
        (game_ == GoldBoxGame::death_knights_of_krynn &&
         (victim.numbers.traits & trait::immune_to_death_magic) != 0))
    {
        return;
    }
    log({"{name} is poisoned.", {{"name", victim.name}}});
    victim.numbers.effects.push_back({effect::poisoned, 0, 0, false});
    kill(victim);
}

void Session::paralyze(Fighter &victim, int minutes, int modifier)
{
    if (saving_throw(victim, Save::paralysis_poison_death, modifier))
    {
        return;
    }
    // These games add the paralysis with a message (ParalyzeTarget's
    // AddEffectWithMessage, fx_paralyze's fx_add_message), which asks the
    // victim's immunities and its resistance to magic first; the others add it
    // past them (AddEffect).
    if (secret_engine() || treasures() || kit() || game_ == GoldBoxGame::dark_queen_of_krynn)
    {
        // One who casts no spells has a caster's level of 6 (GetCasterLevel).
        constexpr int touch_level = 6;
        auto dice = fight_dice();
        if (refuses_effect(victim, effect::paralysis, 0, touch_level, nullptr, dice, true))
        {
            log({"{name} is unaffected.", {{"name", victim.name}}});
            return;
        }
    }
    log({"{name} is paralyzed.", {{"name", victim.name}}});
    victim.numbers.effects.push_back({effect::paralysis, minutes, 12, false});
}

// Turned to stone: out of the fight for good.
void Session::turn_to_stone(Fighter &victim)
{
    victim.condition = Condition::stoned;
    victim.hit_points = 0;
    victim.initiative = 0;
    log({"{name} is stoned.", {{"name", victim.name}}});
    end_effects_at_zero(victim);
    went_down(victim);
}

// A Secret remorhaz swallows its victim whole: dead at once (effhndlr.pas,
// EffSwallowWhole, in its reconstruction).
void Session::swallow_whole(Fighter &swallower, Fighter &victim)
{
    log({"{name} is swallowed whole.", {{"name", victim.name}}});
    victim.condition = Condition::dead;
    victim.hit_points = 0;
    victim.initiative = 0;
    end_effects_at_zero(victim);
    went_down(victim);
    log({roll(100) <= 50 ? "{name} belches in satisfaction." : "{victim} is digested instantly.",
         {{"name", swallower.name}, {"victim", victim.name}}});
}

namespace
{
// THAC0, the saving throws and the highest level follow a change of the
// class levels from those before it.
void follow_class_levels(Combatant &numbers, const ClassLevels &before, GoldBoxGame game)
{
    const auto &classes = numbers.class_levels;
    numbers.thac0 += thac0(classes, game) - thac0(before, game);
    const auto saves_before = saving_throws(before, game);
    const auto saves_after = saving_throws(classes, game);
    for (std::size_t save = 0; save < numbers.saving_throws.size(); ++save)
    {
        numbers.saving_throws[save] += saves_after[save] - saves_before[save];
    }
    numbers.level = *std::max_element(classes.begin(), classes.end());
}
} // namespace

// A level drain, no save (effhndlr.pas, EffDrainOne and EffDrainTwo). Each
// level takes the Hit Points of a level (its maximum over its levels) from
// its maximum and its current; one below level 2 is dead forever. Otherwise
// the class whose level took the most experience (the later on a tie) loses
// a level, its THAC0 and saving throws following the class tables, and one
// left with no Hit Points is killed. The original divided by zero for a
// creature without class levels, which loses its highest level's share here;
// and it kept the drained class's level as the highest, where the highest of
// its classes is kept here (both obvious bugs, fixed).
void Session::drain_levels(Fighter &victim, int levels)
{
    log({levels == 1 ? "{name} is drained a level." : "{name} is drained 2 levels.",
         {{"name", victim.name}}});
    auto &numbers = victim.numbers;
    if (uses_native_drain(game_) && numbers.native_progression)
    {
        for (int n = 0; n < levels && victim.condition != Condition::gone; ++n)
        {
            auto &progression = *numbers.native_progression;
            const auto loss = roll_native_drain(
                progression, numbers.class_levels, numbers.max_hit_points, numbers.constitution,
                progression.race, random_, game_, victim.record ? &*victim.record : nullptr);
            if (!loss)
            {
                break;
            }
            const auto before = numbers.class_levels;
            const int missing = std::max(0, numbers.max_hit_points - victim.hit_points);
            progression.peak_class_levels[loss->slot] =
                std::max(progression.peak_class_levels[loss->slot], loss->before_level);
            --numbers.class_levels[loss->slot];
            progression.rolled_hit_points =
                std::max(0, progression.rolled_hit_points - loss->rolled_hit_points);
            progression.experience = loss->experience;
            progression.previous_experience = loss->previous_experience;
            progression.previous_max_hit_points = loss->previous_max_hit_points;
            progression.drains.push_back(*loss);
            // The campaign's public dead-character maximum remains at least
            // one; the exact receipt still retains the source's full HP loss.
            numbers.max_hit_points = std::max(1, numbers.max_hit_points - loss->hit_points);
            victim.hit_points = loss->dead ? 0 : std::max(0, numbers.max_hit_points - missing);
            numbers.thac0 += thac0(numbers.class_levels, game_) - thac0(before, game_);
            const auto old_saves = saving_throws(before, game_);
            const auto new_saves = saving_throws(numbers.class_levels, game_);
            for (std::size_t save = 0; save < numbers.saving_throws.size(); ++save)
            {
                numbers.saving_throws[save] += new_saves[save] - old_saves[save];
            }
            numbers.level =
                *std::max_element(numbers.class_levels.begin(), numbers.class_levels.end());
            const auto attack_rate = [](const ClassLevels &classes)
            {
                const int warrior = std::max({level_in(classes, ClassSlot::fighter),
                                              level_in(classes, ClassSlot::paladin),
                                              level_in(classes, ClassSlot::monk)});
                const int ranger = level_in(classes, ClassSlot::ranger);
                return std::max(warrior > 12  ? 4
                                : warrior > 6 ? 3
                                              : 2,
                                ranger > 14  ? 4
                                : ranger > 7 ? 3
                                             : 2);
            };
            const int attack_change = attack_rate(numbers.class_levels) - attack_rate(before);
            numbers.attacks[0].rate_per_two_rounds =
                std::max(0, numbers.attacks[0].rate_per_two_rounds + attack_change);
            victim.attacks_left[0] =
                std::min(victim.attacks_left[0],
                         attacks_this_round(paced(victim, numbers.attacks[0].rate_per_two_rounds),
                                            static_cast<int>(round_)));

            if (!victim.keeps_spells)
            {
                trim_native_spells(numbers, game_);
            }

            if (loss->dead || victim.has(effect::animated))
            {
                victim.condition = Condition::gone;
                victim.hit_points = 0;
                victim.initiative = 0;
                log({"{name} is dead forever.", {{"name", victim.name}}});
                end_effects_at_zero(victim);
                return;
            }
            if (victim.hit_points == 0)
            {
                victim.condition = Condition::unconscious;
                victim.initiative = 0;
                end_effects_at_zero(victim);
                log({"{name} falls unconscious.", {{"name", victim.name}}});
            }
        }
        return;
    }
    for (int n = 0; n < levels && victim.condition != Condition::gone; ++n)
    {
        auto &classes = numbers.class_levels;
        const int total = std::accumulate(classes.begin(), classes.end(), 0);
        const int per_level = numbers.max_hit_points / std::max({total, numbers.level, 1});
        // One dead forever keeps the maximum it had, which the game weighs
        // as it takes its member back.
        if (numbers.level >= 2 && !victim.has(effect::animated))
        {
            numbers.max_hit_points = std::max(numbers.max_hit_points - per_level, 1);
        }
        victim.hit_points = std::max(victim.hit_points - per_level, 0);
        if (numbers.level < 2 || victim.has(effect::animated))
        {
            victim.condition = Condition::gone;
            victim.hit_points = 0;
            victim.initiative = 0;
            log({"{name} is dead forever.", {{"name", victim.name}}});
            end_effects_at_zero(victim);
            return;
        }
        std::size_t drained = classes.size();
        int most = -1;
        for (std::size_t slot = 0; slot < classes.size(); ++slot)
        {
            if (classes[slot] <= 0)
            {
                continue;
            }
            const int experience =
                experience_for_level(static_cast<ClassSlot>(slot), classes[slot], game_)
                    .value_or(0);
            if (experience >= most)
            {
                most = experience;
                drained = slot;
            }
        }
        if (drained < classes.size())
        {
            const auto before = classes;
            --classes[drained];
            follow_class_levels(numbers, before, game_);
            if (restoration_cast_in_fights(game_))
            {
                numbers.effects.insert(
                    numbers.effects.begin(),
                    {effect::drained_level, 0,
                     per_level * static_cast<int>(class_slot_count) + static_cast<int>(drained),
                     false});
            }
        }
        else
        {
            --numbers.level;
        }
        if (victim.hit_points == 0 && victim.condition != Condition::dead)
        {
            kill(victim);
            return;
        }
    }
}

// Restoration gives back the last level drained and the Hit Points that went
// with it; one with every level gains nothing (magic.pas, SpellRestoration).
void Session::restore_level(Fighter &target)
{
    const auto *lost = target.find_effect(effect::drained_level);
    if (!lost)
    {
        return;
    }
    constexpr int slots = static_cast<int>(class_slot_count);
    const int hit_points = lost->strength / slots;
    const auto slot = static_cast<std::size_t>(lost->strength % slots);
    target.remove(effect::drained_level);
    auto &numbers = target.numbers;
    const auto before = numbers.class_levels;
    ++numbers.class_levels[slot];
    follow_class_levels(numbers, before, game_);
    numbers.max_hit_points += hit_points;
    if (target.hit_points > 0)
    {
        target.hit_points += hit_points;
    }
    log({"{name} is restored.", {{"name", target.name}}});
}

// Casting (combat.pas, CastSpellCombat): a spell with a casting time takes it
// off the caster's initiative and goes off at its next turn this round; one
// without goes off now.
void Session::begin_cast(Fighter &caster, int spell_number)
{
    const auto &known = *game_spell(spell_number);
    const int delay = known.casting_time / 3;
    if (delay == 0)
    {
        start_aiming(caster, spell_number);
        return;
    }
    log({"{name} begins casting {spell}.",
         {{"name", caster.name}, {"spell", std::string(known.name), true}}});
    caster.pending_spell = spell_number;
    caster.chosen_aim.reset();
    caster.initiative = std::max(caster.initiative - delay, 1);
    if (ordered_rounds())
    {
        reorder_after_cast(caster);
    }
    actor_ = 0;
}

// Pool of Radiance uses the DOS timing: the delayed spell asks for its target
// when it comes due (#1383). The other campaigns can still aim ahead (#1251).
bool Session::may_plan_cast(const Fighter &caster, int spell_number) const
{
    const auto &known = *game_spell(spell_number);
    const int area = known.area & 0x0F;
    if (game_ == GoldBoxGame::pool_of_radiance || known.casting_time / 3 == 0 || area == 0 ||
        spell_number == fire_shield)
    {
        return false;
    }
    return (area >= 8 && area <= 14) || any_in_reach(caster, spell_number);
}

bool Session::any_in_reach(const Fighter &caster, int spell_number) const
{
    return std::ranges::any_of(fighters_,
                               [&](const Fighter &target)
                               {
                                   return reachable_by_spell(caster, target, spell_number);
                               });
}

void Session::plan_cast(Fighter &caster, int spell_number)
{
    const int area = game_spell(spell_number)->area & 0x0F;
    caster.planning_cast = true;
    caster.aiming = spell_number;
    caster.picked.clear();
    caster.blast_delay = -1;
    caster.picks_left = area <= 7 ? (area & 3) + 1 : 1;
}

int Session::cancel_plan(Fighter &caster) const
{
    caster.planning_cast = false;
    caster.picks_left = 0;
    caster.picked.clear();
    caster.blast_delay = -1;
    return std::exchange(caster.aiming, 0);
}

void Session::begin_planned_cast(Fighter &caster, SpellAim aim)
{
    move_origin_.reset();
    begin_cast(caster, cancel_plan(caster));
    caster.chosen_aim = std::move(aim);
}

void Session::finish_cast(Fighter &caster)
{
    const auto chosen = std::exchange(caster.chosen_aim, std::nullopt);
    start_aiming(caster, std::exchange(caster.pending_spell, 0));
    if (!chosen || !caster.aiming)
    {
        return;
    }
    const auto &known = *game_spell(caster.aiming);
    caster.blast_delay = chosen->blast_delay;
    if (chosen->targets.empty())
    {
        const int range = spell_range(known, caster_level(caster, known, game_));
        if (!blocked_lightning_aim(caster.aiming, chosen->cell) &&
            can_aim_at_ground(board_.get(), caster.cell, chosen->cell, range,
                              fireball_projectile(caster.aiming)))
        {
            resolve_spell(caster, within(chosen->cell, known.area & 7), chosen->cell);
        }
        return;
    }
    // Those still within reach stay picked; the player picks again for the rest.
    for (const auto id : chosen->targets)
    {
        if (reachable_by_spell(caster, *find(id), caster.aiming))
        {
            caster.picked.push_back(id);
        }
    }
    caster.picks_left = static_cast<int>(chosen->targets.size() - caster.picked.size());
    if (caster.picks_left == 0 || !any_in_reach(caster, caster.aiming))
    {
        picks_made(caster);
    }
}

// The creatures are picked: the spell goes off at them, or begins.
void Session::picks_made(Fighter &caster)
{
    const auto last = find(caster.picked.back())->cell;
    if (caster.planning_cast)
    {
        begin_planned_cast(caster, {last, caster.picked});
    }
    else
    {
        resolve_spell(caster, caster.picked, last);
    }
}

// Curse's ring of spell failure (its effect 74) spoils half its bearer's
// spells before they find a target (magic.pas, CastSpell): a memorized one is
// kept, an item's charge is spent, and the caster's actions end.
void Session::miscast(Fighter &caster)
{
    const int number = caster.aiming;
    log({"{name} miscasts {spell}.",
         {{"name", caster.name}, {"spell", std::string(game_spell(number)->name), true}}});
    if (caster.using_item >= 0)
    {
        spend_item(caster, caster.using_item, number);
        caster.using_item = -1;
    }
    caster.aiming = caster.picks_left = 0;
    end_actions(caster);
}

// A creature that leaves its square at once is free of whatever holds it
// there, in Treasures a squeeze too (its CANNOT_MOVE, 156).
void Session::leave_holds(Fighter &held)
{
    for (auto &other : fighters_)
    {
        for (const int hold :
             {effect::hugging, effect::engulfing, effect::bite_hold, effect::squeezing})
        {
            if (const auto *grip = other.find_effect(hold);
                grip && grip->strength == static_cast<int>(held.id))
            {
                release(other, hold);
            }
        }
    }
    held.remove(effect::immobile);
    if (game_ == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        held.remove(effect::held_still);
    }
}

// Treasures' jumping boots (viewchar.pas, UseJumpItem): to the free square
// aimed at, out of any hold. It takes no action. On a square no creature can
// stand on the original lost the jumper from the field (an obvious bug, fixed).
void Session::jump(Fighter &jumper, Cell to)
{
    const int item = jumper.using_item;
    jumper.using_item = -1;
    jumper.aiming = jumper.picks_left = 0;
    if (standing_at(to) || !board_->contains(to) || rules::blocks_movement(board_->at(to)))
    {
        log({"{name} cannot go there.", {{"name", jumper.name}}});
        return;
    }
    if (jumper.has(effect::immobile) || jumper.has(effect::held_still))
    {
        log({"{name} is free to move.", {{"name", jumper.name}}});
    }
    leave_holds(jumper);
    jumper.direction = direction_toward(jumper.cell, to);
    jumper.facing_left = to.x < jumper.cell.x;
    jumper.cell = to;
    log({"{name} jumps.", {{"name", jumper.name}}});
    spend_item(jumper, item, treasures_jump);
}

// Treasures' potion of spell enhancing (viewchar.pas, UseEffectItem;
// effhndlr.pas, EffEmpowered), which takes no action. The original wrote its
// 1d4 x 10 + 40 minutes through an empty pointer, so that it never ended (an
// obvious bug, fixed).
void Session::empower(Fighter &drinker)
{
    const int item = drinker.using_item;
    drinker.using_item = -1;
    if (drinker.has(empowered))
    {
        log({"{name} is already affected.", {{"name", drinker.name}}});
        return;
    }
    drinker.numbers.effects.push_back({empowered, roll(4) * 10 + 40, 255, true});
    log({"{name} is empowered.", {{"name", drinker.name}}});
    spend_item(drinker, item, treasures_empowerment);
}

// Choosing targets as the spell goes off (cbtacts.pas, SelectCombatTargets):
// a spell on the caster goes off at once; others wait for their aim.
void Session::abort_cast(Fighter &caster)
{
    if (caster.aiming == treasures_jump)
    {
        caster.aiming = caster.picks_left = 0;
        caster.using_item = -1;
        return;
    }
    log({"{name} aborts the spell.", {{"name", caster.name}}});
    // An item's aim given up ends the turn but spends nothing; the
    // original spent the charge (an obvious bug, fixed).
    if (caster.using_item >= 0)
    {
        caster.aiming = caster.picks_left = 0;
        caster.picked.clear();
        caster.using_item = -1;
    }
    else
    {
        lose_spell(caster);
    }
    end_actions(caster);
}

void Session::start_aiming(Fighter &caster, int spell_number)
{
    const auto &known = *game_spell(spell_number);
    const int area = known.area & 0x0F;
    caster.aiming = spell_number;
    caster.picked.clear();
    caster.blast_delay = -1;
    if (caster.has(effect::spell_failure) && roll(2) == 1)
    {
        miscast(caster);
        return;
    }
    // Fire Shield waits for its flames to be chosen (SpellFireShield).
    if (spell_number == fire_shield)
    {
        caster.picks_left = 0;
        return;
    }
    if (area == 0)
    {
        resolve_spell(caster, {caster.id}, caster.cell);
        return;
    }
    caster.picks_left = area <= 7 ? (area & 3) + 1 : 1;
    const auto choices = aiming_commands(caster);
    if (std::ranges::none_of(choices,
                             [](const auto &c)
                             {
                                 return !c.verb.starts_with("quick") && c.verb != "abort";
                             }))
    {
        abort_cast(caster);
    }
}

// Whether the caster can single out a creature for its spell: within range,
// in sight, and no veto (cbtacts.pas, AimTargetMenu). Healing reaches the
// downed but not the dead, Secret's Stone to Flesh a statue.
bool Session::reachable_by_spell(const Fighter &caster, const Fighter &target, int spell) const
{
    constexpr int druid_cure = 298;
    const auto &known = *game_spell(spell);
    const bool heals = spell == 3 || spell == heal || spell == druid_cure;
    const bool slows_poison =
        spell == 26 && target.has(effect::poisoned) && target.condition == Condition::dead;
    const bool unstones = spell == stone_to_flesh && target.condition == Condition::stoned;
    if (!(target.able() || (heals && target.downed()) || slows_poison || unstones) ||
        std::find(caster.picked.begin(), caster.picked.end(), target.id) != caster.picked.end())
    {
        return false;
    }
    return distance(caster, target) <= spell_range(known, caster_level(caster, known, game_)) &&
           sees(board_.get(), caster, target) && can_target(caster, target);
}

std::vector<rules::Command> Session::aiming_commands(const Fighter &caster) const
{
    std::vector<rules::Command> commands;
    const auto &known = *game_spell(caster.aiming);
    const int area = known.area & 0x0F;
    const auto command = [&](std::string verb)
    {
        rules::Command c;
        c.revision = revision_;
        c.actor = caster.id;
        c.verb = std::move(verb);
        c.label = std::string(known.name);
        c.item = static_cast<unsigned>(caster.aiming);
        return c;
    };
    if (caster.aiming == delayed_blast_spell && caster.blast_delay < 0)
    {
        // How many rounds it waits (the original's 1 to 50 segments, in tens).
        static constexpr std::array<const char *, 6> delays{"No delay",       "Delay 1 round",
                                                            "Delay 2 rounds", "Delay 3 rounds",
                                                            "Delay 4 rounds", "Delay 5 rounds"};
        for (std::size_t rounds = 0; rounds < delays.size(); ++rounds)
        {
            auto choice = command("blast_delay");
            choice.label = delays[rounds];
            choice.item = static_cast<unsigned>(rounds);
            commands.push_back(choice);
        }
    }
    else if (caster.aiming == fire_shield)
    {
        // The flames, hot or cold (SpellFireShield's menu).
        for (const auto flames : {Flames::hot, Flames::cold})
        {
            auto choice = command("flames");
            choice.label = flames == Flames::hot ? "Hot flames" : "Cold flames";
            choice.item = static_cast<unsigned>(flames);
            commands.push_back(choice);
        }
    }
    else if (area >= 8 && area <= 14)
    {
        // A square in range, with a clear line up to the aim point.
        const int range = spell_range(known, caster_level(caster, known, game_));
        for (int y = 0; y < board_->height; ++y)
        {
            for (int x = 0; x < board_->width; ++x)
            {
                const Cell cell{x, y};
                if (blocked_lightning_aim(caster.aiming, cell) ||
                    !can_aim_at_ground(board_.get(), caster.cell, cell, range,
                                       fireball_projectile(caster.aiming)))
                {
                    continue;
                }
                auto aim = command("aim");
                aim.destination = cell;
                commands.push_back(aim);
            }
        }
    }
    else
    {
        for (const auto &f : fighters_)
        {
            if (reachable_by_spell(caster, f, caster.aiming))
            {
                auto aim = command("aim");
                aim.target = f.id;
                aim.destination = f.cell;
                aim.intent = known.offensive ? rules::Intent::hostile : rules::Intent::friendly;
                commands.push_back(aim);
            }
        }
        if (!caster.picked.empty())
        {
            commands.push_back(command("aim_done"));
        }
    }
    if (caster.planning_cast)
    {
        commands.push_back(command("cast_later"));
        commands.push_back(command("cast_cancel"));
    }
    else
    {
        commands.push_back(command("abort"));
    }
    // The AI aims a spell that comes due on its turn (combat.pas, ManualControl),
    // but never jumps.
    if (caster.aiming != treasures_jump)
    {
        commands.push_back(command("quick"));
        if (!caster.planning_cast && caster.side == Side::party &&
            caster.numbers.morale < non_player && !caster.ground)
        {
            commands.push_back(command("quick_accurate"));
            commands.push_back(command("quick_accurate_magic"));
        }
    }
    return commands;
}

// Everyone standing within a radius of a square that a line from it reaches,
// allies and the caster too; the nearest first (cbtacts.pas, SelectCombatTargets).
std::vector<EntityId> Session::within(Cell aim, int radius) const
{
    std::vector<std::pair<int, EntityId>> found;
    for (const auto &f : fighters_)
    {
        if (!f.able())
        {
            continue;
        }
        if (const int gap = burst_gap(aim, f); in_burst(gap, radius))
        {
            found.emplace_back(gap, f.id);
        }
    }
    std::stable_sort(found.begin(), found.end(),
                     [](const auto &a, const auto &b)
                     {
                         return a.first < b.first;
                     });
    std::vector<EntityId> ids;
    for (const auto &[gap, id] : found)
    {
        ids.push_back(id);
    }
    return ids;
}

namespace
{
bool burst_reaches(const rules::Battlefield &board, Cell aim, Cell target)
{
    const auto wall_aim =
        board.at(aim) == rules::Terrain::obstacle ? std::optional{aim} : std::nullopt;
    return board.at(target) != rules::Terrain::obstacle &&
           !first_blocked(board, aim, target, wall_aim);
}

std::optional<CloudKind> spell_cloud(int number)
{
    switch (number)
    {
    case 34:
        return CloudKind::stinking;
    case 191:
        return CloudKind::deadly;
    case 301:
        return CloudKind::blades;
    default:
        return std::nullopt;
    }
}
} // namespace

// How far a burst at a square reaches to a creature: the doubled distance to
// the nearest of its squares a line from the square reaches, 1000 for none.
int Session::burst_gap(Cell aim, const Fighter &f) const
{
    int nearest = 1000;
    for (const auto square : squares_of(f))
    {
        if (burst_reaches(board_.get(), aim, square))
        {
            nearest = std::min(nearest, doubled_distance(aim, square));
        }
    }
    return nearest;
}

// The damage dice an area spell rolls once for all it reaches, by the
// caster's level (magic.pas): Fireball's and Lightning Bolt's level d6, Cone
// of Cold's level d4 and the level, Ice Storm's 3d10, a blast's 6d6, Delayed
// Blast Fireball's level d6 and the level, and a Necklace of Missiles' 3, 5
// or 7 d6 as its missile (1d3) falls; none for any other spell.
SpellDice Session::shared_dice(int number, int level, int necklace_missile)
{
    switch (number)
    {
    case 47:
    case 51:
        return {level, 6, 0};
    case 64:
        return {necklace_missile * 2 + 1, 6, 0};
    case 187:
        return {3, 10, 0};
    case 192:
        return {level, 4, level};
    case 198:
        return {6, 6, 0};
    case delayed_blast_spell:
        return {level, 6, level};
    default:
        return {};
    }
}

namespace
{
// The memorized copy of a spell is gone.
void forget_copy(Fighter &caster, int spell)
{
    auto &spells = caster.numbers.spells;
    const auto copy = std::ranges::find(spells, spell);

    if (copy != spells.end() && !caster.keeps_spells)
    {
        spells.erase(copy);
    }
}
} // namespace

// A spell lost: its memorized copy is gone (cbtacts.pas, ProcessAttackResult).
void Session::lose_spell(Fighter &caster)
{
    forget_copy(caster, caster.aiming ? caster.aiming : caster.pending_spell);

    if (caster.pending_spell || caster.aiming)
    {
        log({"{name} loses a spell.", {{"name", caster.name}}});
    }
    caster.pending_spell = caster.aiming = caster.picks_left = 0;
    caster.picked.clear();
}

namespace
{
// What a creature's class adds to its save against Feeblemind (magic.pas,
// SpellFeeblemind): a cleric saves 1 better, a magic-user 4 worse, and any
// other, one of several classes too, 2 worse. Secret's has its own changes,
// and takes no fighter, thief or monster (nothing). Its procedure never
// decides whether it takes a cleric, whose save it changes; it does here.
std::optional<int> feeblemind_save_change(const Fighter &target, GoldBoxGame game)
{
    const auto &levels = target.numbers.class_levels;
    const bool human = target.numbers.race == human_race;
    const auto highest =
        static_cast<std::size_t>(std::ranges::max_element(levels) - levels.begin());
    // A human has one class: another's levels are its earlier class's.
    const auto of = [&](ClassSlot slot)
    {
        return level_in(levels, slot) > 0 && (!human || highest == static_cast<std::size_t>(slot));
    };
    const bool cleric = of(ClassSlot::cleric), magic_user = of(ClassSlot::magic_user);
    const bool warrior_or_thief = of(ClassSlot::fighter) || of(ClassSlot::paladin) ||
                                  of(ClassSlot::ranger) || of(ClassSlot::thief);
    if (game != GoldBoxGame::secret_of_the_silver_blades)
    {
        const bool one_class = cleric != magic_user && !warrior_or_thief;
        return !one_class ? -2 : cleric ? 1 : -4;
    }
    if (magic_user)
    {
        return human ? -4 : -2;
    }
    if (of(ClassSlot::ranger))
    {
        const int level = level_in(levels, ClassSlot::ranger);
        return cleric || level >= 9 ? -2 : level == 8 ? -1 : 0;
    }
    if (cleric)
    {
        return 1;
    }
    if (of(ClassSlot::paladin))
    {
        return level_in(levels, ClassSlot::paladin) >= 9 ? -4 : 0;
    }
    return std::nullopt;
}
} // namespace

// The spell goes off at its targets (magic.pas, CastSpell): the caster turns
// to its aim and shows itself, the memorized copy is spent, and its actions end.
void Session::resolve_spell(Fighter &caster, std::vector<EntityId> targets, Cell aim, Flames flames)
{
    const int number = caster.aiming;
    const auto &known = *game_spell(number);

    std::optional<rules::GridPoint> impact;
    if (fireball_projectile(number))
    {
        const auto wall =
            rules::first_wall(board_.get(), rules::square_midpoint(caster.cell),
                              rules::square_midpoint(aim), rules::WallGeometry::original_heights);
        if (wall)
        {
            impact = wall->point;
            aim = wall->last_open;
            targets = within(aim, known.area & 7);
        }
    }
    const Restore<const Spell *> spell_before{resolving_spell_};
    resolving_spell_ = &known;
    const int level = caster_level(caster, known, game_);
    caster.aiming = caster.picks_left = 0;
    caster.picked.clear();
    if (aim != caster.cell)
    {
        caster.direction = direction_toward(caster.cell, aim);
        caster.facing_left = aim.x < caster.cell.x;
    }
    while (caster.has(effect::invisible))
    {
        caster.remove(effect::invisible);
    }
    const int item = caster.using_item;
    if (item >= 0)
    {
        spend_item(caster, item, number);
    }
    else
    {
        forget_copy(caster, number);
    }
    log({"{name} casts {spell}.",
         {{"name", caster.name}, {"spell", std::string(known.name), true}}});
    if (underwater_ && !underwater_spell(number))
    {
        log({"That has no effect underwater!", {}});
        end_actions(caster);
        return;
    }
    if (empty_spell(number, game_))
    {
        end_actions(caster);
        return;
    }
    rules::SpellCue cue{.caster = caster.id,
                        .spell = std::string(known.name),
                        .from = caster.cell,
                        .aim = aim,
                        .caster_size = caster.footprint,
                        .projectile_impact = impact};
    const auto outcome_of = [](const Fighter &fighter)
    {
        return std::tuple{fighter.hit_points, fighter.overkill, fighter.condition,
                          fighter.side,       fighter.cell,     fighter.numbers};
    };

    struct SpellTargetBefore
    {
        EntityId id;
        rules::SpellCue::Target position;
        decltype(outcome_of(caster)) outcome;
    };

    std::vector<SpellTargetBefore> before;
    before.reserve(fighters_.size());
    for (const auto &fighter : fighters_)
    {
        before.push_back({fighter.id, {fighter.cell, fighter.footprint}, outcome_of(fighter)});
    }
    const auto clouds_before = clouds_.size();
    const auto roll_dice = [this, &caster, &known](int count, int sides, int bonus = 0)
    {
        return roll_for_spell(caster, known, count, sides, bonus);
    };
    if (champions())
    {
        for (auto &id : targets)
        {
            const auto *target = find(id);
            if (target && target->has(effect::death_knight_reflects) &&
                ((known.area < 8 && roll(10) == 1) || known.area > 14))
            {
                log({"{name} reflects the spell.", {{"name", target->name}}});
                id = caster.id;
            }
        }
    }
    std::erase_if(targets,
                  [&](EntityId id)
                  {
                      const auto &target = *find(id);
                      if (!refuses_spell(target, number))
                      {
                          return false;
                      }
                      log({"{name} is unaffected.", {{"name", target.name}}});
                      return true;
                  });
    std::vector<EntityId> kept;
    switch (number)
    {
    case 505:
    case 1:
        // Bless: the caster's side, but not one with an enemy next to it.
        for (const auto id : targets)
        {
            const auto &f = *find(id);
            if (f.side == caster.side && !enemy_next_to(f))
            {
                kept.push_back(id);
            }
        }
        cast_generic(caster, number, level, kept, 0, 0);
        break;
    case 2:
        for (const auto id : targets)
        {
            if (find(id)->side != caster.side)
            {
                kept.push_back(id);
            }
        }
        cast_generic(caster, number, level, kept, 0, 0);
        break;
    case 3:
    case 298:
        // Cure Light Wounds (the cleric's, and Secret's druid's): 1d8, not
        // through rot; the dying stop bleeding but stay down (magic.pas, the cure).
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.has(effect::rot) || !(f.able() || f.downed()))
            {
                continue;
            }
            const auto healed =
                roll_wound_cure(number, game_, caster.record ? caster.record->deity : 0, random_);
            close_wounds(f, healed);
        }
        break;
    case 4:
        cast_generic(caster, number, level, targets, roll(8), 8);
        break;
    case 507:
    case 9:
        // Burning Hands: the caster's level in fire.
        cast_generic(caster, number, level, targets, level, 9);
        break;
    case 506:
    case 10:
        // Charm Person cannot take a creature of type above 1 or a large one
        // (magic.pas, the charm); Secret and Pools of Darkness judge by race
        // and flags instead (refuses_spell).
        for (const auto id : targets)
        {
            auto &f = *find(id);
            // Treasures' takes any but a monster its flags do not call a
            // person or one of more than a square (its SpellCharmPerson);
            // every character stands on one square (its chargen.pas), though
            // a tall one counts as large here.
            const bool refused =
                treasures() ? f.numbers.race == 0 &&
                                  ((f.numbers.traits & trait::person) == 0 || f.numbers.large)
                            : f.numbers.creature_type > 1 || f.numbers.large;
            if (!secret_engine() && !champions() && !kit() && refused)
            {
                log({"{name} is unaffected.", {{"name", f.name}}});
                continue;
            }
            // Treasures' frees one charmed already, with no save (its
            // SpellCharmPerson).
            if (treasures() && f.has(effect::charm))
            {
                const auto *node = f.find_effect(effect::charm);
                remove_with_handler(f, static_cast<std::size_t>(node - f.numbers.effects.data()));
                log({"{name} is uncharmed.", {{"name", f.name}}});
                continue;
            }
            kept.push_back(id);
        }
        cast_generic(caster, number, level, kept, 0, 0);
        break;
    case 15:
    {
        // Pool's SpellMagicMissile truncates the level before rolling; later
        // games grant the next missile at each odd level.
        const int missiles = game_ == GoldBoxGame::pool_of_radiance ? level / 2 : (level + 1) / 2;
        cast_generic(caster, number, level, targets, roll_dice(missiles, 4, missiles), 8);
        break;
    }
    case 20:
        cast_generic(caster, number, level, targets, roll(8) + level, 12);
        break;
    case 21:
        cast_sleep(level, aim);
        break;
    case 23:
    case 49:
    {
        // Hold Person: the fewer held, the harder to save, each in turn from
        // the last picked; a creature of type above 1 or a large one is not
        // held (magic.pas, the hold). In Secret and Pools of Darkness a
        // monster is never held, whatever its size (magic.pas, their
        // multi-target resolvers).
        const int count = static_cast<int>(targets.size());
        const int modifier = count == 1 ? (number == 23 ? -2 : -3) : count == 2 ? -1 : 0;
        for (const auto id : std::views::reverse(targets))
        {
            auto &f = *find(id);
            // Treasures' holds no monster either, and its size is no matter
            // (treasures_refuses_spell).
            const bool held_off = secret_engine() || treasures()
                                      ? f.numbers.race == 0
                                      : f.numbers.creature_type > 1 || f.numbers.large;
            if (held_off)
            {
                log({"{name} is unaffected.", {{"name", f.name}}});
                continue;
            }
            cast_generic(caster, number, level, {id}, 0, 0, modifier);
        }
        break;
    }
    case 32:
    {
        // Late games pack 1d4 images together with the caster level.
        const int minutes = known.minutes_fixed + known.minutes_per_level * level;
        const int images = roll(4);
        const int strength = mirror_image_strength(game_, images, level);
        add_with_message(caster, {effect::mirror_image, minutes, strength, false}, false, false, 0,
                         level, &known);
        break;
    }
    case 37:
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.has(effect::blind))
            {
                f.remove(effect::blind);
                log({"{name} can see.", {{"name", f.name}}});
            }
        }
        break;
    case 40:
        // Cause Disease lasts 1d6 x 10 minutes before the disease takes hold.
        cast_generic(caster, number, level, targets, 0, 0, 0, roll(6) * 10);
        break;
    case 42:
        // Prayer on the caster, or in Gateway on those it touches: its
        // strength keeps the caster's side in bit 4.
        for (const auto id : targets)
        {
            (void)add_with_message(*find(id),
                                   {effect::prayer, level,
                                    (caster.side == Side::opposition ? 0x10 : 0) + level, false},
                                   false, false, 0, level, &known);
        }
        break;
    case 504:
    case 43:
    case 189:
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.has(effect::bestow_curse))
            {
                f.remove(effect::bestow_curse);
                log({"{name} is un-cursed.", {{"name", f.name}}});
            }
            else
            {
                relieve_of_cursed_item(f);
            }
        }
        break;
    case 34:
    case 191:
        lay_cloud(caster, level, aim, *spell_cloud(number));
        break;
    case 26:
        for (const auto id : targets)
        {
            slow_poison(*find(id), level);
        }
        break;
    case 27:
    {
        // Snake Charm: every snake on the field, either side, whose Hit Points
        // the caster's own can pay for (magic.pas, the snake charm). Secret
        // and Pools of Darkness know a snake by its flags and pass over one
        // charmed already (SpellSnakeCharm).
        int pool = caster.hit_points;
        for (auto &f : fighters_)
        {
            const bool snake =
                (secret_engine() || champions())
                    ? (f.numbers.traits & trait::snake) && !f.has(effect::snake_charm)
                    : f.numbers.creature_type == 14;
            if (!f.able() || !snake || f.hit_points > pool)
            {
                continue;
            }
            pool -= f.hit_points;
            add_with_message(f, {effect::snake_charm, 0, level, false}, false, false, 0, level,
                             &known);
        }
        break;
    }
    case 36:
    case 190:
        animate_dead(caster, level);
        break;
    case 57:
        // A Potion of Speed cures Slow, or hastes for 5d4 rounds.
        if (caster.has(effect::slowed))
        {
            caster.remove(effect::slowed);
            log({"{name} is cured.", {{"name", caster.name}}});
        }
        else
        {
            add_with_message(caster, {effect::hasted, roll_dice(5, 4), 12, false}, false, false, 0,
                             level, &known);
        }
        break;
    case 58:
        // Keoghtum's Ointment: poison out (the dead stay dead), else disease,
        // else 1d4+8 healed.
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.has(effect::poisoned))
            {
                f.remove(effect::poisoned);
                f.remove(effect::slow_poison);
            }
            else if (f.has(effect::rot) || f.has(34) || f.has(43))
            {
                for (const int code :
                     {34, 43, 44, 31, effect::rot, effect::mummy_rot, effect::kit_rotting})
                {
                    f.remove(code);
                }
                log({"{name} is cured.", {{"name", f.name}}});
            }
            else if (f.able())
            {
                f.hit_points = std::min(f.hit_points + roll(4) + 8, f.numbers.max_hit_points);
                log({"{name} is healed.", {{"name", f.name}}});
            }
        }
        break;
    case 60:
        // A Javelin of Lightning: 1d6+20 at its mark, then a bolt of 3 squares
        // of 20 beyond it (magic.pas, SpellJavelinOfLightning). From Pools of
        // Darkness on, its mark takes the bolt's 20 too (spellfx.c,
        // javelin_lightning).
        lightning_at(aim, later_spell_clouds() ? 20 : roll(6) + 20, level);
        cue.area = lightning_path(caster.cell, aim, 3, 20, level, false);
        break;
    case 61:
        cast_generic(caster, number, level, targets, 0, 0, 0, roll_dice(5, 4));
        break;
    case 62:
        caster.hit_points =
            std::min(caster.hit_points + roll_dice(2, 4, 2), caster.numbers.max_hit_points);
        log({"{name} is healed.", {{"name", caster.name}}});
        break;
    case 63:
        // Dust of Disappearance for 2d10 x 10 rounds in a fight.
        cast_generic(caster, number, level, targets, 0, 0, 0, roll_dice(2, 10) * 10);
        break;
    case 64:
    {
        // A Necklace of Missiles: a fireball of 3, 5 or 7 dice.
        if (gateway_underwater_)
        {
            log({"Nothing happens.", {}});
            break;
        }
        const auto dice = shared_dice(number, level, roll(3));
        cast_generic(caster, number, level, fireball_reach(targets, aim),
                     roll_dice(dice.count, dice.sides, dice.bonus), 9);
        break;
    }
    case 65:
        // A Wand of Magic Missiles: 2d4+2, which Shield does not stop.
        cast_generic(caster, number, level, targets, roll_dice(2, 4, 2), 8);
        break;
    case 41:
    case 46:
        // Dispel Magic on everyone within a square of the aim. The original
        // dispelled the first of them once for each (an obvious bug, fixed).
        for (const auto id : targets)
        {
            dispel(*find(id), level);
        }
        break;
    case 51:
    {
        // Lightning Bolt: the caster's level in d6, one roll, at the aim and
        // then along a bolt of 8 squares in Pool of Radiance, 9 in Treasures
        // and 7 in the other games (magic.pas, SpellLightningBolt; the kit's
        // spellfx.c, spell_lightning_bolt). OpenGoldBox ran Pool of
        // Radiance's bolt in every game (Bugs).
        const auto dice = shared_dice(number, level);
        const int damage = roll_dice(dice.count, dice.sides, dice.bonus);
        if (underwater_)
        {
            cast_generic(caster, number, level, within(aim, 2), damage, 9);
            break;
        }
        if (game_ == GoldBoxGame::pool_of_radiance)
        {
            pool_lightning_walk(caster.cell, aim,
                                [&](Cell cell, EntityId target)
                                {
                                    cue.beam_path.push_back({cell, target != 0});
                                    if (target)
                                    {
                                        lightning_at(cell, damage, level);
                                    }
                                });
        }
        else
        {
            lightning_at(aim, damage, level);
            cue.area = lightning_path(caster.cell, aim, bolt_length(), damage, level, true);
        }
        break;
    }
    case 47:
    {
        // Fireball: the caster's level in d6, one roll for all, saved for half.
        if (gateway_underwater_)
        {
            log({"Nothing happens.", {}});
            break;
        }
        const auto dice = shared_dice(number, level);
        cast_generic(caster, number, level, fireball_reach(targets, aim),
                     roll_dice(dice.count, dice.sides, dice.bonus), 9);
        break;
    }
    case 178:
        // Entangle: out of doors, each that fails its save is held by the
        // plants (Curse's SpellEntangle); in a dungeon nothing grows.
        if (!outdoors_)
        {
            log({"Nothing happens.", {}});
            break;
        }
        for (const auto id : targets)
        {
            auto &target = *find(id);
            const bool saved = saving_throw(target, Save::spell, 0, &caster);
            (void)add_with_message(target, {336, known.minutes_fixed, level, false}, true, saved, 0,
                                   level, &known);
        }
        break;
    case 48:
    case 55:
    {
        // Haste the caster's side, or Slow its enemies, up to its level of
        // them, the nearest first; one under the opposite spell is only freed
        // of it (magic.pas, Haste and Slow).
        const bool haste = number == 48;
        for (const auto id : haste_slow_takes(caster, number, level, targets))
        {
            auto &f = *find(id);
            if (!haste && game_ == GoldBoxGame::dark_queen_of_krynn &&
                f.has(dq_effect::free_action))
            {
                continue;
            }
            const int opposite = haste ? effect::slowed : effect::hasted;
            if (f.has(opposite))
            {
                f.remove(opposite);
                log({"{name} is cured.", {{"name", f.name}}});
                continue;
            }
            cast_generic(caster, number, level, {id}, 0, 0);
        }
        break;
    }
    case 181:
        // Charm Monsters: Charm Person on any creature (Curse let it charm
        // only what Charm Person can, as it does Hold Monster).
        cast_generic(caster, number, level, targets, 0, 0);
        break;
    case 182:
    {
        // Confusion: at most 2d8 of those in its area.
        auto confused = targets;
        confused.resize(
            std::min<std::size_t>(confused.size(), static_cast<std::size_t>(roll(8) + roll(8))));
        cast_generic(caster, number, level, confused, 0, 0);
        break;
    }
    case 184:
        // Fear: those on a path 6 squares long and 3 wide that fail to save
        // are forced to flee while the fright lasts (SpellFear sets their
        // turned flag, which EffFear clears as the fright ends).
        for (const auto id : path_area(caster, aim, 6, 3))
        {
            auto &f = *find(id);
            if (!saving_throw(f, Save::spell, 0, &caster) &&
                add_with_message(f, {342, known.minutes_per_level * level, level, true}, false,
                                 false, 0, level, &known))
            {
                f.fleeing = f.turned = true;
            }
        }
        break;
    case 186:
        // Fumble: a failed save leaves it helpless, a made one slowed
        // (Curse, SpellFumble).
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (game_ == GoldBoxGame::dark_queen_of_krynn && f.has(dq_effect::free_action))
            {
                continue;
            }
            const int minutes = known.minutes_per_level * level;
            const bool saved = saving_throw(f, Save::spell, 0, &caster);
            // Native Fumble uses its own end-actions effect rather than
            // the earlier game's inherited Fumble effect.
            const int fumbled = game_ == GoldBoxGame::dark_queen_of_krynn ? effect::stunned : 31;
            (void)add_with_message(f, {saved ? effect::slowed : fumbled, minutes, level, false},
                                   false, false, 0, level, &known);
        }
        break;
    case 193:
        // Feeblemind: one feebleminded casts nothing and loses the spell it is
        // casting; the others stay memorized (effhndlr.pas, EffFeeblemind).
        for (const auto id : targets)
        {
            auto &f = *find(id);
            const auto save_change = feeblemind_save_change(f, game_);
            if (!save_change)
            {
                log({"{name} is unaffected.", {{"name", f.name}}});
                continue;
            }
            cast_generic(caster, number, level, {id}, 0, 0, *save_change);
            if (f.has(268))
            {
                f.cast_allowed = false;
                if (f.pending_spell != 0)
                {
                    lose_spell(f);
                }
            }
        }
        break;
    case 170:
        // Sticks to Snakes: those under 6 Hit Dice fight snakes for a while;
        // stronger ones smash them flat (Curse, SpellSticksToSnakes).
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.numbers.level >= 6)
            {
                log({"{name} smashes them flat.", {{"name", f.name}}});
                continue;
            }
            const int minutes = known.minutes_fixed + known.minutes_per_level * level;
            (void)add_with_message(f, {203, minutes, level, false}, false, false, 0, level, &known);
        }
        break;
    case 173:
    {
        // Dispel Evil: on the caster, whose blows send the evil away.
        const int minutes = known.minutes_fixed + known.minutes_per_level * level;
        (void)add_with_message(caster, {204, minutes, level, false}, false, false, 0, level,
                               &known);
        caster.numbers.effects.push_back({345, minutes, level, false});
        break;
    }
    case 185:
    {
        // Fire Shield, hot or cold as its caster chose (the AI and Quick at
        // random, hot on a d10 above 5), each with the shield that strikes
        // back (magic.pas, SpellFireShield: Curse's and Gateway's effect 143,
        // Secret's 112, Pools of Darkness's and Treasures' FIRE_SHIELD).
        const int minutes = known.minutes_fixed + known.minutes_per_level * level;
        const auto game = game_;
        const bool two_choices = game == GoldBoxGame::pools_of_darkness ||
                                 game == GoldBoxGame::treasures_of_the_savage_frontier ||
                                 game == GoldBoxGame::death_knights_of_krynn ||
                                 game == GoldBoxGame::dark_queen_of_krynn ||
                                 game == GoldBoxGame::unlimited_adventures;
        const bool hot = flames == Flames::random ? (two_choices ? roll(2) == 1 : roll(10) > 5)
                                                  : flames == Flames::hot;
        if (underwater_ && hot)
        {
            log({"That has no effect underwater!", {}});
            break;
        }
        (void)add_with_message(caster, {hot ? 250 : 254, minutes, level, false}, false, false, 0,
                               level, &known);
        caster.numbers.effects.push_back({effect::retaliating_shield, minutes, level, false});
        break;
    }
    case 183:
    {
        // Dimension Door: to the square aimed at, free of any hold.
        if (standing_at(aim) || !board_->contains(aim) || rules::blocks_movement(board_->at(aim)))
        {
            break;
        }
        leave_holds(caster);
        caster.cell = aim;
        log({"{name} teleports.", {{"name", caster.name}}});
        break;
    }
    case 158:
    case 171:
    case 199:
    {
        // Curse's cures (ovr023): Cure Serious Wounds 2d8+1, Cure Critical
        // Wounds 3d8+3, a healing power 2d4+2.
        const int healed =
            number == 199
                ? roll_dice(2, 4, 2)
                : roll_wound_cure(number, game_, caster.record ? caster.record->deity : 0, random_);
        if (!healed)
        {
            break;
        }
        for (const auto id : targets)
        {
            auto &f = *find(id);
            if (f.has(effect::rot) || !(f.able() || f.downed()))
            {
                continue;
            }
            close_wounds(f, healed);
        }
        break;
    }
    case 166:
    {
        // Mishakal's clerics wound for 2 more in Champions (magic.pas,
        // SpellCauseSeriousWounds).
        constexpr int mishakal = 4;
        const int more = game_ == GoldBoxGame::champions_of_krynn && caster.record &&
                                 caster.record->deity == mishakal
                             ? 2
                             : 0;
        cast_generic(caster, number, level, targets, roll_dice(2, 8) + 1 + more, 8);
        break;
    }
    case 172:
        cast_generic(caster, number, level, targets, roll_dice(3, 8) + 3, 8);
        break;
    case 174:
        // Flame Strike: 6d8 of fire.
        cast_generic(caster, number, level, targets, roll_dice(6, 8), 9);
        break;
    case 187:
        // Ice Storm: 3d10 of cold and magic, so magic resistance can turn it
        // (Curse's, Secret's, Gateway's and Treasures' magic.pas,
        // SpellIceStorm), of magic alone in Pools of Darkness and the kit
        // (its spellfx.c, spell_ice_storm).
        {
            auto dice = shared_dice(number, level);
            if (underwater_)
            {
                dice.count = 1;
            }
            cast_generic(caster, number, level, underwater_ ? within(aim, 3) : targets,
                         roll_dice(dice.count, dice.sides, dice.bonus), ice_storm_element());
            break;
        }
    case 192:
    {
        // Cone of Cold: the caster's level and as many d4 of cold and magic,
        // along a path two wide to half its level (magic.pas,
        // SpellConeOfCold; the kit's spellfx.c, spell_cone_of_cold).
        const auto dice = shared_dice(number, level);
        cue.area = path_squares(caster, aim, cone_length(level), 2);
        cast_generic(caster, number, level, path_area(caster, aim, cone_length(level), 2),
                     roll_dice(dice.count, dice.sides, dice.bonus), 10);
        break;
    }
    case 198:
    {
        // A blast (Curse's Wand of Defoliation, a monster's): 6d6 rolled for
        // each creature along a path to 3 squares; a plant takes it whole,
        // anything else always counts as saved, which takes none of it
        // (magic.pas, SpellConeBlast).
        constexpr int plant = 18;
        const auto dice = shared_dice(number, level);
        cue.area = path_squares(caster, aim, 3, 1);
        for (const auto id : path_area(caster, aim, 3, 1))
        {
            auto &target = *find(id);
            const int damage = roll_dice(dice.count, dice.sides, dice.bonus);
            nonweapon_damage(target, damage, game_spell(number)->save_result,
                             target.numbers.creature_type != plant, 8, level, number, false);
        }
        break;
    }
    case 194:
    {
        // Hold Monster: Hold Person's saves, on any creature (Curse let it
        // hold only what Hold Person can, docs/CAMPAIGN-GUIDE.md, Bugs).
        const int count = static_cast<int>(targets.size());
        const int modifier = count == 1 ? -3 : count == 2 ? -1 : 0;
        for (const auto id : std::views::reverse(targets))
        {
            cast_generic(caster, number, level, {id}, 0, 0, modifier);
        }
        break;
    }
    case 176:
    {
        // Slay Living: unless magic resistance turns it, a failed save
        // kills; a saved one takes 2d8+1 (ovr023, SpellSlayLiving).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            if (magic_resists(target, level, roll(100)))
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            if (!saving_throw(target, Save::spell, 0, &caster) &&
                (target.numbers.traits & trait::immune_to_death_magic) == 0)
            {
                log({"{name} is slain.", {{"name", target.name}}});
                kill(target);
                continue;
            }
            nonweapon_damage(target, roll_dice(2, 8) + 1, 0, false, 8, level, number, true);
        }
        break;
    }
    case 56:
        for (const auto id : targets)
        {
            restore_level(*find(id));
        }
        break;
    case 168:
        // Poison: the caster's touch poisons at once, unless what turns a
        // spell's effect away turns the poison attack (64) away (SpellPoison);
        // from Secret on, but for Champions and Death Knights, an image may
        // take it (fxengine.pas, condition 9).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            auto dice = fight_dice();
            if (refuses_effect(target, 64, 0, level, &known, dice, true))
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            const bool images_take_it =
                !curse() && (!champions() || game_ == GoldBoxGame::dark_queen_of_krynn);
            if (images_take_it && mirror_absorbs(target))
            {
                continue;
            }
            poison(target, 0);
        }
        break;
    case 12:
    case 13:
    case 35:
    case 59:
        cast_strength_spell(caster, number, level, targets);
        break;
    case 236:
    case 256:
    case 290:
    case 310:
    case 311:
    case 313:
    case 314:
    case 315:
    case 316:
    case 317:
        cast_secret_spell(caster, number, level, targets, aim);
        break;
    case native_elixir_youth:
    case 263:
        make_younger(caster);
        break;
    case 301:
    case 303:
    case 304:
    case 308:
    case 309:
    case 320:
    case 321:
    case 323:
    case 324:
    case 325:
    case 326:
        cast_darkness_spell(caster, number, level, targets, aim);
        break;
    case 322:
        // Mind Blank lasts a day (magic.pas, CalcSpellDuration).
        cast_generic(caster, number, level, targets, 0, 0, 0, 1440);
        break;
    case native_power_strike:
    case native_stone_gaze:
        cast_dark_queen_power(caster, number, level, targets);
        break;
    case 28:
        cast_generic(caster, number, level, targets, 0, 0);
        conjure_hammer(caster);
        break;
    default:
        cast_generic(caster, number, level, targets, 0, 0);
        break;
    }
    if (clouds_.size() > clouds_before)
    {
        for (std::size_t index = clouds_before; index < clouds_.size(); ++index)
        {
            std::ranges::copy(clouds_[index].covered_squares(), std::back_inserter(cue.area));
        }
    }
    else if (const int area = known.area & 15; cue.area.empty() && cue.beam_path.empty() &&
                                               damage_dice_ && !known.effect && area >= 8 &&
                                               area <= 14)
    {
        cue.area = spell_footprint(number, aim);
    }
    // A path can touch the face of a wall, but its cell is never filled by
    // the effect. The projectile's separate impact point draws that contact.
    std::erase_if(cue.area,
                  [&](Cell cell)
                  {
                      return board_->at(cell) == rules::Terrain::obstacle;
                  });
    if (cue.area.empty() && cue.beam_path.empty())
    {
        for (const auto &target : before)
        {
            const auto *after = find(target.id);
            if (!after || outcome_of(*after) != target.outcome)
            {
                cue.targets.push_back(target.position);
            }
        }
        for (const auto &after : fighters_)
        {
            if (std::ranges::find(before, after.id, &SpellTargetBefore::id) == before.end())
            {
                cue.targets.push_back({after.cell, after.footprint});
            }
        }
    }
    spell_cues_.push_back(std::move(cue));
    damage_dice_ = 0;
    settle_hammers();
    caster.using_item = -1;
    end_actions(caster);
}

// Haste ages its creature a year the first time it works on it, which a bit
// of its strength marks (effhndlr.pas, EffHasted): as the round's numbers are
// worked out (RecalcStats). A member's age is its marker's.
void Session::age_the_hasted()
{
    for (auto &f : fighters_)
    {
        auto *haste = f.find_effect(effect::hasted);
        if (!haste || (haste->strength & effect::hasted_aged) != 0)
        {
            continue;
        }
        haste->strength |= effect::hasted_aged;
        if (auto *age = f.find_effect(effect::age_in_years))
        {
            ++age->strength;
        }
        log({"{name} ages.", {{"name", f.name}}});
    }
}

namespace
{
// What the inventory counts of an item: a scroll the bits of its spells left,
// a charged item its charges, a stack its size, anything else one.
int held_count(const CarriedItem &c, GoldBoxGame game)
{
    const auto &bytes = c.item.effect_codes;
    if (original_scroll_type(game, c.item.type, c.type.worn_location))
    {
        int bits = 0;
        for (std::size_t at = 0; at < bytes.size(); ++at)
        {
            bits |= bytes[at] != 0 ? 1 << at : 0;
        }
        return bits;
    }
    if (bytes[1] > 0 && bytes[2] < 0x80 && bytes[0] > 0)
    {
        return bytes[0];
    }
    return std::max<int>(c.item.stack_size, 1);
}

std::optional<std::vector<Held>>
decode_party_equipment(std::span<const rules::CarriedEquipment> pack,
                       std::span<const por::ItemTemplate> item_types, GoldBoxGame game);

void set_readied(Held &held, bool readied)
{
    held.carried.item.readied_raw = readied ? 1 : 0;
    held.carried.item.raw[52] = held.carried.item.readied_raw;
}

// Readies an item last among the readied, or puts it away.
void place_readied(std::vector<Held> &held, std::size_t at, bool readied)
{
    int last = -1;
    for (const auto &other : held)
    {
        last = std::max(last, other.readied_order);
    }
    set_readied(held[at], readied);
    held[at].readied_order = readied ? last + 1 : -1;
}
} // namespace

// The items as the fight has left them: what each usable one has left, the
// shots its missile has left, and those used up (a spent charge's last, a
// thrown weapon gone from its hand).
std::vector<Held> Session::held_now(const Fighter &f) const
{
    auto held = f.held;
    if (!f.record)
    {
        return held;
    }
    std::vector<CarriedItem> worked;
    for (const int at : f.worked_from)
    {
        worked.push_back(held[static_cast<std::size_t>(at)].carried);
    }
    const auto &n = f.numbers;
    for (const auto &usable : usable_items(worked, game_))
    {
        auto &item =
            held[static_cast<std::size_t>(f.worked_from[static_cast<std::size_t>(usable.ordinal)])];
        const auto now = std::ranges::find(n.items, usable.ordinal, &UsableItem::ordinal);
        if (now == n.items.end())
        {
            item.gone = true;
            continue;
        }
        auto &raw = item.carried.item;
        for (std::size_t at = 0; now->scroll && at < now->spells.size(); ++at)
        {
            if (now->spells[at] == 0)
            {
                clear_scroll_entry(raw, static_cast<unsigned>(at), game_);
            }
        }
        if (!now->scroll && usable.charges > 0)
        {
            raw.effect_codes[0] = static_cast<std::uint8_t>(now->charges);
            raw.raw[60] = raw.effect_codes[0];
        }
        if (now->quantity > 0)
        {
            raw.stack_size = static_cast<std::uint8_t>(now->quantity);
            raw.raw[57] = raw.stack_size;
        }
    }
    // The missile's shots: a thrown weapon, or the arrows or quarrels its
    // launcher fires; a readied weapon gone from its hand was thrown.
    for (const int at : f.worked_from)
    {
        auto &weapon = held[static_cast<std::size_t>(at)];
        const auto &c = weapon.carried;
        if (!c.item.readied() || c.type.worn_location != 0)
        {
            continue;
        }
        if (n.weapon_type != c.item.type)
        {
            weapon.gone = true;
            continue;
        }
        const auto &missile = n.missile;
        if (!missile || missile->needs_no_ammunition)
        {
            continue;
        }
        for (const int shot_at : f.worked_from)
        {
            auto &shot = held[static_cast<std::size_t>(shot_at)];
            const bool shoots =
                missile->thrown
                    ? shot_at == at
                    : shot.carried.item.readied() &&
                          launcher_shoots(c.type, shot.carried.item.type, game_) &&
                          original_item::is_ammunition(game_, shot.carried.item) &&
                          original_item::has_ammunition_enchantment(game_, shot.carried.item);
            if (!shoots)
            {
                continue;
            }
            if (!missile->loaded)
            {
                shot.gone = true;
            }
            else if (missile->quantity > 0)
            {
                shot.carried.item.stack_size = static_cast<std::uint8_t>(missile->quantity);
                shot.carried.item.raw[57] = shot.carried.item.stack_size;
            }
            break;
        }
    }
    return held;
}

// A creature's numbers with these items, as RecalcStats works them out from
// its record, at the Strength it has now: a monster's with all it carries, a
// character's with those it has readied, in the order it readied them.
// `order` gets their places among the held.
Combatant Session::numbers_with(const Fighter &f, const std::vector<Held> &held,
                                std::vector<int> &order) const
{
    order.clear();
    for (std::size_t at = 0; at < held.size(); ++at)
    {
        const bool counted = f.weighs_unreadied || held[at].carried.item.readied();
        if (!held[at].gone && counted)
        {
            order.push_back(static_cast<int>(at));
        }
    }
    if (!f.weighs_unreadied)
    {
        std::ranges::stable_sort(order,
                                 [&held](int a, int b)
                                 {
                                     return held[static_cast<std::size_t>(a)].readied_order <
                                            held[static_cast<std::size_t>(b)].readied_order;
                                 });
    }
    std::vector<CarriedItem> items;
    for (const int at : order)
    {
        items.push_back(held[static_cast<std::size_t>(at)].carried);
    }
    auto record = *f.record;
    record.current_abilities.strength = static_cast<std::uint8_t>(f.numbers.strength);
    record.current_abilities.exceptional_strength =
        static_cast<std::uint8_t>(f.numbers.exceptional_strength);
    return combatant_from_record(record, items);
}

// The creature's numbers as its items change (charhlp.pas, RecalcStats;
// cbtacts.pas, RecalcAttacksLeft): what its items give changes by the
// difference, and what the fight has done to it (drained levels, effects,
// Strength) stays. One that has not attacked yet this round gets the new
// weapon's attacks; one that has keeps no more than that.
void Session::rework_gear(Fighter &f, const std::vector<Held> &before_held,
                          std::vector<Held> after_held) const
{
    std::vector<int> before_order, after_order;
    const auto before = numbers_with(f, before_held, before_order);
    const auto after = numbers_with(f, after_held, after_order);
    const auto attacks_with = [&](const Combatant &c)
    {
        const auto &missile = c.missile;
        if (missile && missile->loaded)
        {
            const int attacks = attacks_this_round(paced(f, missile->rate_per_two_rounds),
                                                   static_cast<int>(round_));
            return missile->needs_no_ammunition ? attacks
                                                : std::min(attacks, std::max(missile->quantity, 1));
        }
        return attacks_this_round(paced(f, c.attacks[0].rate_per_two_rounds),
                                  static_cast<int>(round_));
    };
    auto &n = f.numbers;
    n.thac0 += after.thac0 - before.thac0;
    n.armor_class += after.armor_class - before.armor_class;
    n.rear_armor_class += after.rear_armor_class - before.rear_armor_class;
    n.save_bonus += after.save_bonus - before.save_bonus;
    n.movement += after.movement - before.movement;
    n.attacks[0] = after.attacks[0];
    n.large_attack = after.large_attack;
    n.missile = after.missile;
    n.striker = after.striker;
    n.weapon_type = after.weapon_type;
    n.backstabs = after.backstabs;
    n.strength_counts = after.strength_counts;
    // A girdle or gauntlets readied give their Strength (RecalcAbility).
    if (after.natural_strength != before.natural_strength ||
        after.natural_exceptional_strength != before.natural_exceptional_strength)
    {
        n.strength = n.natural_strength = after.natural_strength;
        n.exceptional_strength = n.natural_exceptional_strength =
            after.natural_exceptional_strength;
    }
    // What an effect gives (Secret's reflection) stays.
    n.wards_gaze = after.wards_gaze || (n.wards_gaze && !before.wards_gaze);
    n.mirror = after.mirror || (n.mirror && !before.mirror);
    n.items = after.items;
    // An item put away takes the effect it gave, one readied lays its own
    // (ToggleItemEffect); the numbers worked from the items hold only theirs.
    for (const auto &given : before.effects)
    {
        if (std::ranges::find(after.effects, given.code, &Effect::code) == after.effects.end())
        {
            f.remove(given.code);
        }
    }
    for (const auto &given : after.effects)
    {
        if (!f.has(given.code))
        {
            n.effects.push_back(given);
        }
    }
    const int had = attacks_with(before), now = attacks_with(after);
    f.attacks_left[0] = f.attacks_left[0] >= had ? now : std::min(f.attacks_left[0], now);
    f.held = std::move(after_held);
    f.worked_from = std::move(after_order);
}

Session::GearSwap Session::swap_to_ready(const Fighter &f, const std::vector<Held> &held,
                                         std::size_t index) const
{
    const auto &chosen = held[index].carried;
    std::vector<std::size_t> places;
    std::vector<CarriedItem> readied;
    for (std::size_t at = 0; at < held.size(); ++at)
    {
        if (at != index && !held[at].gone && held[at].carried.item.readied())
        {
            places.push_back(at);
            readied.push_back(held[at].carried);
        }
    }

    const auto user = item_user(*f.record);
    if (const auto refusal = class_refusal(chosen, user, game_))
    {
        return {{}, Message{std::string(refusal_message(*refusal)), {}}};
    }

    GearSwap swap;
    auto in_the_way = items_in_the_way(chosen, readied, game_);
    std::ranges::sort(in_the_way, std::greater{});
    for (const auto at : in_the_way)
    {
        const auto &other = held[places[at]];
        if (other.carried.item.cursed_raw != 0)
        {
            return {
                {},
                Message{"{item} is cursed and cannot be put away.", {{"item", other.name, true}}}};
        }
        swap.put_away.push_back(places[at]);
        readied.erase(readied.begin() + static_cast<std::ptrdiff_t>(at));
    }
    if (const auto refusal = readying_refusal(chosen, readied, user, game_))
    {
        return {{}, Message{std::string(refusal_message(*refusal)), {}}};
    }
    if (too_heavy_a_boulder(chosen.item, f.numbers.strength, game_))
    {
        return {{}, Message{"Must have Giant Strength", {}}};
    }
    return swap;
}

// Readying an item, or putting one away, as the View menu does in a fight
// (viewchar.pas, ToggleReadyItem): it takes no action. The original has the
// player put away what is in the way first; here that is one change.
void Session::toggle_readied(Fighter &f, std::size_t index)
{
    const auto before = held_now(f);
    auto after = before;
    std::vector<std::size_t> put_away;
    const bool putting_away = after[index].carried.item.readied();
    if (!putting_away)
    {
        const auto burn =
            aligned_weapon_burn(after[index].carried.item, f.numbers.alignment, game_);
        if (burn)
        {
            constexpr int magic = 8;
            nonweapon_damage(f, *burn, 0, false, magic, 0, 0, false);
            return;
        }
        put_away = swap_to_ready(f, before, index).put_away;
        for (const auto at : put_away)
        {
            place_readied(after, at, false);
        }
    }
    else
    {
        put_away.push_back(index);
    }
    place_readied(after, index, !putting_away);
    rework_gear(f, before, std::move(after));
    f.readied_changed = true;
    // Pool of Radiance's hammer put away ends its spell (its special byte's
    // handler 137, EffHammerGone), as Secret's and the later games' do by
    // taking the effect the hammer gives; Curse's and Gateway's stay.
    const auto game = game_;
    const bool curse_engine = game == GoldBoxGame::curse_of_the_azure_bonds ||
                              game == GoldBoxGame::gateway_to_the_savage_frontier ||
                              game == GoldBoxGame::unlimited_adventures;
    const bool hammer_put_away = std::ranges::any_of(put_away,
                                                     [&f](std::size_t at)
                                                     {
                                                         return f.held[at].conjured;
                                                     });
    if (hammer_put_away && !curse_engine)
    {
        f.remove(effect::spiritual_hammer);
    }
    settle_hammers();
    if (!putting_away && stones_bearer(f.held[index].carried.item, game))
    {
        turn_to_stone(f);
    }
}

// Remove Curse on one with no Bestow Curse to lift (magic.pas,
// SpellRemoveCurse): it frees the creature of one cursed item.
void Session::relieve_of_cursed_item(Fighter &f)
{
    const auto relief = cursed_item_relief(game_);
    const auto before = held_now(f);
    const auto cursed = std::ranges::find_if(
        before,
        [relief](const Held &held)
        {
            const auto &item = held.carried.item;
            return !held.gone && item.cursed_raw != 0 &&
                   (item.readied() || relief != rules::CursedItemRelief::first_worn_put_away);
        });
    if (cursed == before.end())
    {
        return;
    }
    const auto at = static_cast<std::size_t>(cursed - before.begin());
    if (relief == rules::CursedItemRelief::first_uncursed)
    {
        auto &item = f.held[at].carried.item;
        item.cursed_raw = item.raw[54] = 0;
        if (!f.has(effect::item_uncursed))
        {
            f.numbers.effects.push_back({effect::item_uncursed, 0, 0, false});
        }
        log({"{name}'s item is un-cursed.", {{"name", f.name}}});
        return;
    }
    if (cursed->carried.item.readied())
    {
        toggle_readied(f, at);
    }
    log({"{name} has an item un-cursed.", {{"name", f.name}}});
}

// The caster of Spiritual Hammer gains its hammer while the spell lasts,
// unless it has one or carries 16 items (effhndlr.pas, EffSpiritualHammer).
void Session::conjure_hammer(Fighter &caster)
{
    const auto making = hammer_making(game_);
    if (!caster.record || !caster.has(effect::spiritual_hammer) ||
        making.type >= item_types_.size())
    {
        return;
    }
    const auto before = held_now(caster);
    const auto living = std::ranges::count_if(before,
                                              [](const Held &h)
                                              {
                                                  return !h.gone;
                                              });
    const bool has_one = std::ranges::any_of(before,
                                             [](const Held &h)
                                             {
                                                 return h.conjured && !h.gone;
                                             });
    if (has_one || living >= 16)
    {
        return;
    }
    Held hammer;
    hammer.carried.item = spiritual_hammer_record(game_);
    hammer.carried.type = item_types_[making.type];
    hammer.name = "Spiritual Hammer";
    hammer.conjured = true;
    hammer.start_count = 1;
    auto after = before;
    after.push_back(std::move(hammer));
    const std::size_t at = after.size() - 1;
    std::vector<CarriedItem> readied;
    bool armed = false;
    for (const auto &h : before)
    {
        if (!h.gone && h.carried.item.readied())
        {
            readied.push_back(h.carried);
            armed = armed || h.carried.type.worn_location == 0;
        }
    }
    const bool ready = making.readied_always || (making.readied_unarmed && !armed);
    if (ready && !readying_refusal(after[at].carried, readied, item_user(*caster.record), game_))
    {
        place_readied(after, at, true);
        caster.readied_changed = true;
    }
    rework_gear(caster, before, std::move(after));
    log({"{name} gains an item.", {{"name", caster.name}}});
}

// A hammer whose spell has ended is gone (EffSpiritualHammer, as its effect
// is removed).
void Session::settle_hammers()
{
    for (auto &f : fighters_)
    {
        const auto conjured = std::ranges::find_if(f.held,
                                                   [](const Held &h)
                                                   {
                                                       return h.conjured && !h.gone;
                                                   });
        if (conjured == f.held.end() || f.has(effect::spiritual_hammer))
        {
            continue;
        }
        const auto at = static_cast<std::size_t>(conjured - f.held.begin());
        const auto before = held_now(f);
        auto after = before;
        after[at].gone = true;
        if (after[at].carried.item.readied())
        {
            place_readied(after, at, false);
            f.readied_changed = true;
        }
        rework_gear(f, before, std::move(after));
    }
}

// What the original's AI makes of a weapon (combatai.pas, CalcWeaponPriority):
// its dice, 8 a plus, 2 a point of its damage bonus, 2 a shot beyond one for a
// launcher and 3 for one hand; holy water against undead is worth 8; none
// for one needing more hands than are free, an aligned weapon of another
// alignment, the Javelin of Lightning or a cursed weapon.
int Session::weapon_priority(const Fighter &f, const Held &weapon, int other_hands) const
{
    namespace bit = por::item_property;
    constexpr int holy_water = 85, aligned_weapon = 132, javelin_of_lightning = 83;
    const auto &type = weapon.carried.type;
    const auto &item = weapon.carried.item;
    const auto &damage = type.small_medium_damage;
    int priority = damage.count * damage.sides;
    priority += item.magic_bonus > 0 ? item.magic_bonus * 8 : 0;
    priority += damage.modifier > 0 ? damage.modifier * 2 : 0;
    const auto target = std::ranges::find(fighters_, f.lock, &Fighter::id);
    const bool pool_numbers = !secret() && !vga_engine(game_);
    if (pool_numbers && item.type == holy_water && f.lock && target != fighters_.end() &&
        target->numbers.undead_level > 0)
    {
        priority = 8;
    }
    if (type.has(bit::fires_ammunition))
    {
        priority += (type.rate_of_fire - 1) * 2;
    }
    priority += type.hands <= 1 ? 3 : 0;
    const bool other_alignment = item.effect_codes[2] == aligned_weapon &&
                                 (item.effect_codes[1] & 0xF) != f.numbers.alignment;
    if (type.hands + other_hands > 3 || other_alignment ||
        item.effect_codes[1] == javelin_of_lightning || item.cursed_raw != 0)
    {
        priority = 0;
    }
    return priority;
}

// The original's AI readies its best weapon and shield (combatai.pas,
// EquipWeaponAndArmor): its best missile weapon when it scores above half the
// best melee weapon's (its own blows set the bar), has something to shoot and
// is thrown with Strength or has no enemy next to it; else its best melee
// weapon; and the shield of the best plus its hands leave room for. A cursed
// item is never put away.
void Session::equip_best(Fighter &f)
{
    if (!f.record)
    {
        return;
    }
    namespace bit = por::item_property;
    constexpr std::uint8_t weapon_place = 0, shield_place = 1;
    const auto before = held_now(f);
    auto after = before;
    int other_hands = 0;
    std::optional<std::size_t> weapon, shield;
    for (std::size_t at = 0; at < after.size(); ++at)
    {
        const auto &c = after[at].carried;
        if (after[at].gone || !c.item.readied())
        {
            continue;
        }
        if (c.type.worn_location == weapon_place)
        {
            weapon = at;
        }
        else if (c.type.worn_location == shield_place)
        {
            shield = at;
        }
        else
        {
            other_hands += c.type.hands;
        }
    }
    const auto &unarmed = f.record->base_attacks[0].damage;
    int best_melee_score =
        unarmed.count * unarmed.sides + (unarmed.modifier > 0 ? unarmed.modifier * 2 : 0);
    int best_ranged_score = 1, best_shield_score = 0;
    std::optional<std::size_t> best_melee, best_ranged, best_shield;
    for (std::size_t at = 0; at < after.size(); ++at)
    {
        const auto &held = after[at];
        const auto &type = held.carried.type;
        const bool banked =
            std::ranges::any_of(f.numbers.effects,
                                [at](const Effect &power)
                                {
                                    return power.code == effect::baaz_banked_weapon &&
                                           power.strength == static_cast<int>(at + 1);
                                });
        if (held.gone || banked || class_refusal(held.carried, item_user(*f.record), game_) ||
            too_heavy_a_boulder(held.carried.item, f.numbers.strength, game_))
        {
            continue;
        }
        if (type.worn_location == weapon_place)
        {
            const int score = weapon_priority(f, held, other_hands);
            const bool launcher = type.has(bit::fires_ammunition);
            if ((launcher || type.has(bit::thrown)) && score > best_ranged_score)
            {
                best_ranged = at;
                best_ranged_score = score;
            }
            if (!launcher && score > best_melee_score)
            {
                best_melee = at;
                best_melee_score = score;
            }
        }
        else if (type.worn_location == shield_place)
        {
            const int plus = held.carried.item.magic_bonus;
            const int score = plus >= 0 ? plus + 1 : 0;
            if (score > best_shield_score)
            {
                best_shield = at;
                best_shield_score = score;
            }
        }
    }
    bool supplied = false, thrown_with_strength = false;
    if (best_ranged)
    {
        const auto &type = after[*best_ranged].carried.type;
        constexpr std::uint8_t sling = bit::fires_ammunition | bit::dexterity_missile;
        const auto ammunition = ammunition_types(game_);
        const auto readied_of = [&after](auto wanted)
        {
            return std::ranges::any_of(after,
                                       [wanted](const Held &h)
                                       {
                                           return !h.gone && h.carried.item.readied() &&
                                                  wanted(h.carried.item.type);
                                       });
        };
        const auto arrows = [&ammunition](std::uint8_t t)
        {
            return t == ammunition.arrows;
        };
        const auto quarrels = [&ammunition](std::uint8_t t)
        {
            return ammunition.shot_as_quarrel(t);
        };
        supplied = type.has(bit::thrown) || type.properties == sling ||
                   (type.has(bit::fires_ammunition) && unlimited_launcher_ammunition(game_)) ||
                   (type.has(bit::fires_arrows) && readied_of(arrows)) ||
                   (type.has(bit::fires_quarrels) && readied_of(quarrels));
        thrown_with_strength =
            type.range > 1 && type.has(bit::thrown) && type.has(bit::strength_bonus);
    }
    const bool shoots = best_ranged && !gateway_underwater_ &&
                        best_ranged_score > best_melee_score / 2 && supplied &&
                        (thrown_with_strength || !enemy_next_to(f));
    const auto chosen = shoots ? best_ranged : best_melee;
    const auto cursed = [&after](std::optional<std::size_t> at)
    {
        return at && after[*at].carried.item.cursed_raw != 0;
    };
    const auto ready = [&after](std::optional<std::size_t> at, bool readied)
    {
        if (at)
        {
            place_readied(after, *at, readied);
        }
    };
    if (weapon != chosen && !cursed(weapon))
    {
        ready(weapon, false);
        ready(chosen, true);
        weapon = chosen;
    }
    const int weapon_hands = weapon ? after[*weapon].carried.type.hands : 0;
    const int shield_hands = shield ? after[*shield].carried.type.hands : 0;
    if (other_hands + weapon_hands + shield_hands > 2)
    {
        // Too many hands: the shield goes, or the weapon when the shield is
        // cursed or there is none.
        ready(shield && !cursed(shield) ? shield : weapon, false);
    }
    else if (other_hands + weapon_hands < 2 && shield != best_shield && !cursed(shield))
    {
        ready(shield, false);
        ready(best_shield, true);
    }
    bool changed = false;
    for (std::size_t at = 0; at < after.size(); ++at)
    {
        changed = changed || after[at].carried.item.readied() != before[at].carried.item.readied();
    }
    if (changed)
    {
        rework_gear(f, before, std::move(after));
        f.readied_changed = true;
    }
}

// Compare the first legal shot or swing with each gear setup the player
// could ready this turn. Keep the original enemy and companion AI intact.
// A swing counts from a square the computer can walk the character to
// (ai_reach): the player's own Move passes allies, and the computer's does not.
std::optional<Cell> Session::equip_for_quick(Fighter &f, bool may_walk)
{
    if (!f.record || f.side != Side::party || f.numbers.morale >= non_player || f.fleeing)
    {
        return std::nullopt;
    }
    constexpr std::uint8_t weapon_slot = 0;
    const auto held = held_now(f);
    const auto is_ready = [](const Held &item)
    {
        return !item.gone && item.carried.item.readied();
    };
    namespace weapon_property = por::item_property;
    const auto available_weapon = [&](const Held &item)
    {
        return !item.gone && item.carried.type.worn_location == weapon_slot &&
               (is_ready(item) || (weapon_priority(f, item, 0) != 0 &&
                                   !class_refusal(item.carried, item_user(*f.record), game_)));
    };
    const auto ranged_weapon = [](const Held &item)
    {
        const auto &type = item.carried.type;
        return type.has(weapon_property::fires_ammunition) ||
               (type.has(weapon_property::thrown) && type.range > 1);
    };
    // Keep the existing all-melee tactics. An unarmed character with one
    // packed missile weapon must still compare its shot with an unarmed swing.
    if (std::ranges::none_of(held,
                             [&](const Held &item)
                             {
                                 return available_weapon(item) && ranged_weapon(item);
                             }))
    {
        return std::nullopt;
    }
    const bool may_move = may_walk && f.half_moves >= 2 && !f.ai_holds_position();
    const auto reach = ai_reach(f);
    std::optional<std::size_t> preferred;
    EntityId best_target{};
    Cell best_approach = f.cell;
    std::tuple<int, bool, bool, int> best_score{};
    const auto consider = [&](Fighter armed, std::optional<std::size_t> candidate)
    {
        if (armed.attacks() <= 0)
        {
            return;
        }
        for (const auto &other : fighters_)
        {
            if (other.side == f.side || !other.able() || !can_be_hurt(other) ||
                !can_target(f, other) || !sees(board_.get(), f, other))
            {
                continue;
            }
            const auto check_from = [&](Cell cell, int move_cost)
            {
                const bool moved = move_cost > 0;
                armed.cell = cell;
                const auto verb = attack_verb(armed, other);
                if (!verb || (moved && *verb != "melee") || !sees(board_.get(), armed, other))
                {
                    return;
                }
                Fighter aimed = other;
                const int turns =
                    curse_engine() || treasures() || kit() || native_weighs_spells() ? 2 : 3;
                if (aimed.flank_count < turns)
                {
                    aimed.direction = direction_toward(aimed.cell, armed.cell);
                }
                const auto *displaced = aimed.find_effect(effect::displacement);
                const bool deflects = displaced && (displaced->strength & effect::displaced) == 0;
                const int armor = attack_armor(armed, aimed, false, can_backstab(armed, aimed));
                const int bonus = weapon_modifiers(armed, aimed).total;
                const int chance =
                    aimed.helpless() ? 20
                    : deflects       ? 0
                                     : 21 - minimum_attack_roll(armed.numbers.thac0, armor, bonus);
                const auto score =
                    std::tuple{chance, !moved && *verb == "melee", !candidate, -move_cost};
                if (!best_target || score > best_score)
                {
                    best_score = score;
                    best_target = other.id;
                    preferred = candidate;
                    best_approach = cell;
                }
            };
            check_from(f.cell, 0);
            if (!may_move || (armed.numbers.missile && !armed.numbers.missile->throwable))
            {
                continue;
            }
            for (int y = other.cell.y - f.footprint.height;
                 y <= other.cell.y + other.footprint.height; ++y)
            {
                for (int x = other.cell.x - f.footprint.width;
                     x <= other.cell.x + other.footprint.width; ++x)
                {
                    const Cell from{x, y};
                    if (const auto cost = reach.cost_to(from); cost && *cost > 0)
                    {
                        check_from(from, *cost);
                    }
                }
            }
        }
    };

    consider(f, std::nullopt);
    for (std::size_t slot = 0; slot < held.size(); ++slot)
    {
        const auto &item = held[slot];
        if (!available_weapon(item) || is_ready(item) ||
            aligned_weapon_burn(item.carried.item, f.numbers.alignment, game_))
        {
            continue;
        }
        const bool banked =
            std::ranges::any_of(f.numbers.effects,
                                [slot](const Effect &power)
                                {
                                    return power.code == effect::baaz_banked_weapon &&
                                           power.strength == static_cast<int>(slot + 1);
                                });
        if (banked)
        {
            continue;
        }
        const auto swap = swap_to_ready(f, held, slot);
        if (swap.refusal)
        {
            continue;
        }
        auto loadout = held;
        for (const auto at : swap.put_away)
        {
            place_readied(loadout, at, false);
        }
        place_readied(loadout, slot, true);
        auto armed = f;
        rework_gear(armed, held, std::move(loadout));
        consider(armed, slot);
    }
    if (!best_target)
    {
        return std::nullopt;
    }
    if (preferred)
    {
        toggle_readied(f, *preferred);
    }
    f.lock = best_target;
    return best_approach;
}

// Youth (Secret's item power 63, SpellYouth): its user becomes 1d4+1 years
// younger, but not below 18.
void Session::make_younger(Fighter &user)
{
    constexpr int youngest = 18;
    const int years = roll(4) + 1;
    auto *age = user.find_effect(effect::age_in_years);
    if (age && age->strength - years < youngest)
    {
        age->strength = youngest;
        log({"{name} is now 18 years old.", {{"name", user.name}}});
        return;
    }
    if (age)
    {
        age->strength -= years;
    }
    log({"{name} becomes younger.", {{"name", user.name}}});
}

// Whether its armor keeps a caster from a magic-user's spell in a fight: a
// human with body armor readied, unless a ranger above level 8, its earlier
// levels counting while they count (its numbers' class levels; magic.pas,
// ClassCanCastSpell).
bool Session::armor_bars_spell(const Fighter &caster, int number) const
{
    const auto *known = game_spell(number);
    if (!class_bound_magic() || !known || known->caster_class != SpellClass::magic_user ||
        caster.numbers.race != human_race)
    {
        return false;
    }
    const bool armored = std::ranges::any_of(caster.held,
                                             [](const Held &item)
                                             {
                                                 return !item.gone && item.carried.item.readied() &&
                                                        item.carried.type.worn_location == 2;
                                             });
    return armored && level_in(caster.numbers.class_levels, ClassSlot::ranger) <= 8;
}

// Whether the reader is reading a scroll's spell, not using another item.
bool Session::scroll_in_use(const Fighter &reader) const
{
    if (reader.using_item >= bundle_ordinal)
    {
        return true;
    }
    const auto &items = reader.numbers.items;
    const auto item = std::ranges::find(items, reader.using_item, &UsableItem::ordinal);
    return item != items.end() && item->scroll;
}

namespace
{
// Ongoing fights retain the starting record and the levels currently left after drain.
por::CharacterRecord scroll_reader_profile(const Fighter &reader, GoldBoxGame game)
{
    auto profile = reader.record.value_or(por::CharacterRecord{});
    profile.game = game;
    profile.levels = reader.record ? live_scroll_levels(profile, reader.numbers.class_levels)
                                   : record_levels(reader.numbers.class_levels);
    return profile;
}
} // namespace

bool Session::reads_scroll(const Fighter &reader)
{
    const auto chance = scroll_read_chance(scroll_reader_profile(reader, game_));
    return chance == 100 || (chance && roll(100) <= static_cast<int>(chance));
}

// What using an item spends (viewchar.pas, UseItem): a scroll the spell read,
// gone with its last; a stack one of it; another item a charge, gone at 0.
// An item of no charges never runs out.
void Session::spend_item(Fighter &user, int ordinal, int number)
{
    if (ordinal >= bundle_ordinal)
    {
        const auto before = held_now(user);
        auto after = before;
        auto &held = after.at(static_cast<std::size_t>(ordinal - bundle_ordinal));
        const auto game = game_;
        const auto code = static_cast<unsigned>(native_spell(number, game));
        held.reveals_all |= user.has(effect::read_magic);
        held.reveals_cleric |= scroll_cleric(scroll_reader_profile(user, game));
        for (auto &child : held.linked_scrolls)
        {
            if (held.reveals_all || (held.reveals_cleric && child.carried.type.worn_location == 12))
            {
                child.carried.item.raw[53] = child.carried.item.hidden_name_words &= 0xf8;
            }
        }
        for (auto it = held.linked_scrolls.begin(); it != held.linked_scrolls.end(); ++it)
        {
            auto &raw = it->carried.item;
            auto &codes = raw.effect_codes;
            const auto slot = std::find_if(codes.rbegin(), codes.rend(),
                                           [code](auto b)
                                           {
                                               return (b & 0x7fU) == code;
                                           });
            if (slot == codes.rend())
            {
                continue;
            }
            clear_scroll_entry(raw, static_cast<unsigned>(slot.base() - codes.begin() - 1), game);
            held.spells_read.push_back(code);
            const auto was = held.linked_scrolls.size();
            if (std::ranges::none_of(codes,
                                     [](auto b)
                                     {
                                         return b != 0;
                                     }))
            {
                held.linked_scrolls.erase(it);
            }
            if (held.linked_scrolls.empty())
            {
                held.gone = true;
            }
            else if (held.linked_scrolls.size() == 1)
            {
                const bool ready = held.carried.item.readied();
                held.carried = held.linked_scrolls.front().carried;
                held.name = held.linked_scrolls.front().name;
                if (was == 1)
                {
                    set_readied(held, ready);
                }
            }
            else
            {
                held.carried.item.raw[57] = held.carried.item.stack_size =
                    static_cast<std::uint8_t>(held.linked_scrolls.size());
                held.name = "Bundle of " + std::to_string(held.linked_scrolls.size()) + " Scrolls";
            }
            if (held.gone || !held.carried.item.readied())
            {
                place_readied(after, ordinal - bundle_ordinal, false);
                user.readied_changed = true;
            }
            rework_gear(user, before, std::move(after));
            return;
        }
        return;
    }
    auto &items = user.numbers.items;
    const auto item = std::find_if(items.begin(), items.end(),
                                   [ordinal](const UsableItem &i)
                                   {
                                       return i.ordinal == ordinal;
                                   });
    if (item == items.end())
    {
        return;
    }
    if (item->scroll)
    {
        if (const auto read = std::find(item->spells.rbegin(), item->spells.rend(), number);
            read != item->spells.rend())
        {
            *read = 0;
        }
        if (item->spells == std::array<int, 3>{})
        {
            items.erase(item);
        }
        return;
    }
    if (item->charges <= 0)
    {
        return;
    }
    if (item->quantity > 1)
    {
        --item->quantity;
        return;
    }
    if (--item->charges == 0)
    {
        items.erase(item);
    }
}

// The creatures on a path from a caster through its aim, as Curse's area
// spells take them (ovr023, BuildAreaDamageTargets in its reconstruction): the
// aim is carried on the caster's way to max_range squares, kept where the
// caster can see, and every creature but the caster on the line back to it,
// and on one or two lines beside it when the path is that wide, is taken.
std::vector<EntityId> Session::path_area(const Fighter &caster, Cell aim, int max_range,
                                         int width) const
{
    std::vector<EntityId> found;
    for (const auto square : path_squares(caster, aim, max_range, width))
    {
        if (const auto id = standing_at(square);
            id && id != caster.id && std::ranges::find(found, id) == found.end())
        {
            found.push_back(id);
        }
    }
    return found;
}

// The squares of path_area's path, in the order it takes them: each line
// from its end back to the caster.
std::vector<Cell> Session::path_squares(const Fighter &caster, Cell aim, int max_range,
                                        int width) const
{
    static constexpr std::array<Cell, 8> beside{
        {{1, 0}, {1, 0}, {0, 1}, {0, 1}, {-1, 0}, {-1, 0}, {0, -1}, {0, -1}}};
    static constexpr std::array<Cell, 8> other_side{
        {{-1, 0}, {0, -1}, {0, -1}, {1, 0}, {1, 0}, {0, 1}, {0, 1}, {-1, 0}}};
    Cell end = aim;
    if (aim != caster.cell)
    {
        LineWalk out(caster.cell, {caster.cell.x + (aim.x - caster.cell.x) * max_range * 2,
                                   caster.cell.y + (aim.y - caster.cell.y) * max_range * 2});
        while (out.next() && board_->contains(out.at) &&
               board_->at(out.at) != rules::Terrain::obstacle)
        {
            if (out.distance <= LineWalk(caster.cell, aim).distance)
            {
                continue;
            }
            if (out.distance > max_range * 2)
            {
                break;
            }
            end = out.at;
        }
    }
    std::vector<Cell> squares;
    const auto gather = [&](Cell from)
    {
        if (!board_->contains(from))
        {
            return;
        }
        LineWalk back(from, caster.cell);
        do
        {
            squares.push_back(back.at);
        } while (back.next());
    };
    gather(end);
    const auto toward_caster = static_cast<std::size_t>(direction_toward(end, caster.cell));
    if (width > 1)
    {
        gather({end.x + beside[toward_caster].x, end.y + beside[toward_caster].y});
    }
    if (width > 2)
    {
        gather({end.x + other_side[toward_caster].x, end.y + other_side[toward_caster].y});
    }
    return squares;
}

// Whom Haste (48) or Slow takes among its targets: up to the caster's level of
// the caster's side or of its enemies, the nearest first (resolve_spell).
std::vector<EntityId> Session::haste_slow_takes(const Fighter &caster, int number, int level,
                                                const std::vector<EntityId> &targets) const
{
    const bool haste = number == 48;
    std::vector<EntityId> taken;
    for (const auto id : targets)
    {
        if (static_cast<int>(taken.size()) < level && (find(id)->side == caster.side) == haste)
        {
            taken.push_back(id);
        }
    }
    return taken;
}

// The original's resolver (magic.pas, ResolveSpell): each target saves if the
// spell allows, a touch must hit first, the one damage roll is shared, and the
// spell's effect is added through the immunities.
void Session::cast_generic(Fighter &caster, int number, int level,
                           const std::vector<EntityId> &targets, int damage, int element,
                           int save_modifier, int minutes)
{
    if (damage <= 0)
    {
        element = 0;
    }
    const auto &known = *game_spell(number);
    for (const auto id : targets)
    {
        auto &target = *find(id);
        bool saved = false;
        if (known.save_result != 0)
        {
            saved = saving_throw(target, static_cast<Save>(known.save_type), save_modifier, &caster,
                                 element);
        }
        if (game_ == GoldBoxGame::dark_queen_of_krynn && target.has(dq_effect::free_action) &&
            (number == 23 || number == 49 || number == 194))
        {
            saved = true;
        }
        if (number == 308 &&
            (darkness() || treasures() || kit() || game_ == GoldBoxGame::dark_queen_of_krynn))
        {
            saved = saved || (target.numbers.traits & trait::hold_animal) == 0 ||
                    (treasures() && (target.numbers.traits & trait::person) == 0);
        }
        if (known.range_fixed == 255)
        {
            if (!touch_hits(caster, target))
            {
                saved = true;
                damage = 0;
            }
        }
        if (damage > 0)
        {
            nonweapon_damage(target, damage, known.save_result, saved, element, level, number,
                             targets.size() == 1 && (known.area & 0x0F) < 8);
        }
        if (known.effect > 0 && target.condition != Condition::dead)
        {
            const int lasting =
                minutes >= 0 ? minutes : known.minutes_fixed + known.minutes_per_level * level;
            const int strength = known.effect == effect::charm
                                     ? (caster.side == Side::opposition ? 128 : 0) + level
                                     : level;
            if (add_with_message(target,
                                 {known.effect, lasting, strength, known.effect == effect::charm},
                                 known.save_result == 1, saved, element, level, &known) &&
                known.effect == effect::charm)
            {
                charm(target, caster.side);
            }
        }
    }
}

// The chance magic resistance resists a caster of this level: 15% at level
// 11 and 5 more a level above (50% for the stronger kind, 105); the original's
// byte wraps a chance below 0 to one that always resists (effhndlr.pas, 105, 106).
bool magic_resists(const Fighter &target, int caster_level, int roll_100)
{
    for (const auto &[code, base] : {std::pair{105, 50}, std::pair{106, 15}})
    {
        if (!target.has(code))
        {
            continue;
        }
        const int chance = base - (11 - caster_level) * 5;
        if (chance < 0 || roll_100 <= chance)
        {
            return true;
        }
    }
    // Curse's (305, 306) lessen with a higher caster's level, as AD&D's do
    // (ResistMagicPercent in its reconstruction).
    for (const auto &[code, base] : {std::pair{305, 50}, std::pair{306, 15}})
    {
        if (target.has(code) && roll_100 <= base + (11 - caster_level) * 5)
        {
            return true;
        }
    }
    // Secret's lessens as Curse's do, from the percent its record holds
    // (fxengine.pas, CheckSpellResistance, in its reconstruction).
    const int percent = target.numbers.magic_resistance;
    return percent > 0 && roll_100 <= percent + (11 - caster_level) * 5;
}

// Secret's spells a creature's race or flags refuse (magic.pas, in its
// reconstruction): Charm Person takes one of the player's races, or a monster
// its flags call a person; Charm Person or Mammal one they call a mammal; Slay
// Living and Death Spell cannot slay the unliving. Secret's own spells are
// numbered 200 higher in the rules (canonical_spell).
bool Session::refuses_spell(const Fighter &target, int number) const
{
    constexpr int charm_person = 10, slay_living = 176, charm_person_or_mammal = 296,
                  death_spell = 310;
    const bool native_vga = kit() || game_ == GoldBoxGame::dark_queen_of_krynn;
    if (native_vga && (number == charm_person || number == charm_person_or_mammal))
    {
        return (number == charm_person && target.numbers.large) ||
               (target.numbers.race == 0 && (target.numbers.traits & trait::mammal) == 0);
    }
    if (number == death_spell && (target.numbers.traits & trait::immune_to_death_magic) != 0)
    {
        return true;
    }
    if (champions() && (number == charm_person || number == 506))
    {
        // The native person flag admits humanoid monsters; draconians and
        // undead carry different type flags, and cannot be charmed as people.
        return target.numbers.large ||
               (target.numbers.race == 0 && (target.numbers.traits & trait::person) == 0);
    }
    if (treasures())
    {
        return treasures_refuses_spell(target, number);
    }
    if (!secret_engine())
    {
        return false;
    }
    const bool monster = target.numbers.race == 0;
    const int traits = target.numbers.traits;
    switch (number)
    {
    case charm_person:
        // Pools of Darkness's takes a monster its flags call a mammal, of
        // one square (its SpellCharmPerson).
        if (darkness())
        {
            return (monster && (traits & trait::mammal) == 0) || target.numbers.large;
        }
        return monster && (traits & trait::person) == 0;
    case charm_person_or_mammal:
        return monster && (traits & trait::mammal) == 0;
    case slay_living:
        return secret() && (traits & trait::unliving) != 0;
    case death_spell:
        return (traits & trait::unliving) != 0;
    default:
        return false;
    }
}

// Treasures' spells that take only a creature its flags call a person (bit 2
// of its "immunities", which every character has): Hold Person, Charm
// Monsters, Hold Monster and Mass Charm (its magic.pas, ApplyEffectToTargets
// and SpellMassCharm). Hold Person never takes a monster, flagged or not.
// Charm Person judges its targets itself (resolve_spell).
bool Session::treasures_refuses_spell(const Fighter &target, int number) const
{
    constexpr int cleric_hold_person = 23, mage_hold_person = 49, charm_monsters = 181,
                  hold_monster = 194, mass_charm = 320;
    const bool monster = target.numbers.race == 0;
    const bool person = (target.numbers.traits & trait::person) != 0;
    switch (number)
    {
    case cleric_hold_person:
    case mage_hold_person:
        return monster;
    case charm_monsters:
    case hold_monster:
    case mass_charm:
        return monster && !person;
    default:
        return false;
    }
}

// Whether a creature resists magic, by Pool of Radiance's or Curse's numbers
// or by its record in Secret.
bool resists_magic_at_all(const Fighter &target)
{
    return target.has(105) || target.has(106) || target.has(305) || target.has(306) ||
           target.numbers.magic_resistance > 0;
}

// Dark Queen's two item powers of its own (spellfx.c). A strike needs no attack
// roll and allows no save. One the gaze cannot harm still saves, and a
// reflecting target (its effect 72) turns the gaze on its user.
void Session::cast_dark_queen_power(Fighter &caster, int number, int level,
                                    const std::vector<EntityId> &targets)
{
    constexpr int reflects = 72, iron_golem = 79, gaze_proof = 126;
    const auto bears = [this](const Fighter &one, int code)
    {
        return one.has(canonical_effect(code, game_));
    };
    for (const auto id : targets)
    {
        auto &target = *find(id);
        if (number == native_power_strike)
        {
            nonweapon_damage(target, roll(6) + 9, 0, false, 0, level, number, true);
            continue;
        }
        Fighter *victim = &target;
        if (bears(target, reflects))
        {
            log({"{name} reflects it.", {{"name", target.name}}});
            victim = &caster;
        }
        const bool saved = saving_throw(*victim, Save::petrification_polymorph, 0, &caster);
        if (!saved && !bears(*victim, gaze_proof) && !bears(*victim, iron_golem))
        {
            turn_to_stone(*victim);
        }
    }
}

// Secret of the Silver Blades' own spells (magic.pas, in its reconstruction),
// by the rules' numbers (canonical_spell).
void Session::cast_secret_spell(Fighter &caster, int number, int level,
                                const std::vector<EntityId> &targets, Cell aim)
{
    constexpr int harm = 256, death_spell = 310, disintegrate = 311, flesh_to_stone = 314,
                  delayed_blast_fireball = 315, mass_invisibility = 316, power_word_stun = 317;
    constexpr int diseased = 34;
    const auto &known = *game_spell(number);
    const auto roll_dice = [this, &caster, &known](int count, int sides)
    {
        return roll_for_spell(caster, known, count, sides, 0);
    };
    switch (number)
    {
    case barkskin:
        if (barkskin_spell_effect(game_) != 0)
        {
            cast_generic(caster, number, level, targets, 0, 0);
            break;
        }
        // Secret's table casts Barkskin as Heal (spellFns[90]).
        [[fallthrough]];
    case heal:
        for (const auto id : targets)
        {
            heal_all_but_1d4(*find(id));
        }
        break;
    case harm:
        // Harm diseases its target and leaves it 1d4 Hit Points; Death
        // Knights' only harms (magic.pas, SpellHarm).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            if (game_ != GoldBoxGame::death_knights_of_krynn)
            {
                (void)add_with_message(target, {diseased, 0, level, false}, false, false, 8, level,
                                       &known);
            }
            if (target.hit_points > 4 || (!kit() && game_ != GoldBoxGame::dark_queen_of_krynn))
            {
                nonweapon_damage(target, target.hit_points - roll(4), 0, false, 8, level, number,
                                 false);
            }
        }
        break;
    case death_spell:
        cast_death_spell(targets);
        break;
    case disintegrate:
    case flesh_to_stone:
        // A failed save against spells slays outright, or turns to stone.
        for (const auto id : targets)
        {
            auto &target = *find(id);
            if (turns_aside_slaying(target) || saving_throw(target, Save::spell, 0, &caster))
            {
                continue;
            }
            if (number == disintegrate)
            {
                kill(target, "{name} disintegrates.");
                const auto game = game_;
                if (vga_engine(game) || game == GoldBoxGame::unlimited_adventures)
                {
                    target.equipment_destroyed = true;
                    if (target.record)
                    {
                        const auto before = held_now(target);
                        auto after = before;
                        for (auto &held : after)
                        {
                            held.gone = true;
                        }
                        rework_gear(target, before, std::move(after));
                    }
                    target.numbers.items.clear();
                    target.readied_changed = true;
                }
            }
            else
            {
                turn_to_stone(target);
            }
        }
        break;
    case stone_to_flesh:
        // A statue lives again with 1 Hit Point, where it stood.
        for (const auto id : targets)
        {
            auto &target = *find(id);
            // A Treasures stone guardian dies by it, and a stone golem
            // becomes flesh for two of its turns (SpellStoneToFlesh).
            if (target.has(effect::stone_to_flesh_kills) && target.able())
            {
                kill(target);
                continue;
            }
            if (auto *golem = target.find_effect(effect::stone_golem); golem && target.able())
            {
                const bool stone = golem->strength == effect::golem_stone;
                golem->strength = stone ? 1 : golem->strength;
                log({stone ? "{name} becomes flesh." : "{name} is still flesh.",
                     {{"name", target.name}}});
                continue;
            }
            const bool eyes =
                game_ == GoldBoxGame::dark_queen_of_krynn &&
                std::ranges::any_of(target.held,
                                    [](const Held &held)
                                    {
                                        return !held.gone && held.carried.item.readied() &&
                                               dark_queen_petrification_eyes(held.carried.item);
                                    });
            if (target.condition != Condition::stoned || eyes || !cell_free(target))
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            stand_up(target, 1, "{name} is no longer a statue.");
        }
        break;
    case delayed_blast_fireball:
        cast_delayed_blast(caster, level, targets, aim);
        break;
    case mass_invisibility:
    {
        // The caster's side, but not one with an enemy next to it.
        std::vector<EntityId> hidden;
        for (const auto id : targets)
        {
            const auto &target = *find(id);
            if (target.side == caster.side && !enemy_next_to(target))
            {
                hidden.push_back(id);
            }
        }
        cast_generic(caster, number, level, hidden, 0, 0);
        break;
    }
    case power_word_stun:
        // Stunned for 4d4 rounds at up to 30 Hit Points, 2d4 to 60 and 1d4
        // to 90; above that it is unaffected.
        for (const auto id : targets)
        {
            auto &target = *find(id);
            const int hit_points = target.hit_points;
            const int rounds = hit_points <= 30   ? roll_dice(4, 4)
                               : hit_points <= 60 ? roll_dice(2, 4)
                               : hit_points <= 90 ? roll(4)
                                                  : 0;
            if (rounds == 0)
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            (void)add_with_message(target, {effect::stunned, rounds, level, false}, false, false, 0,
                                   level, &known);
        }
        break;
    default:
        break;
    }
}

// The Strength spells (magic.pas, SpellEnlarge, SpellReduce, SpellStrength,
// SpellGiantStrength): each effect keeps the Strength it gives in its
// strength, by the original's encoding (strength_code).
void Session::cast_strength_spell(Fighter &caster, int number, int level,
                                  const std::vector<EntityId> &targets)
{
    constexpr int giant_strength = 59;
    const auto &known = *game_spell(number);
    const int minutes = known.minutes_fixed + known.minutes_per_level * level;
    const auto game = game_;
    for (const auto id : targets)
    {
        auto &target = *find(id);
        auto &n = target.numbers;
        if (number == reduce)
        {
            if (!target.has(effect::enlarged) || saving_throw(target, Save::spell, 0, &caster))
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            target.remove(effect::enlarged);
            log({"{name} has been reduced.", {{"name", target.name}}});
            recount_strength(target);
            continue;
        }
        const auto [base, exceptional] =
            number == enlarge ? enlarged_strength(level, game)
            : number == giant_strength
                ? std::pair{21, 0}
                : strengthened(n.strength, n.exceptional_strength, n.class_levels, game,
                               roll(strength_spell_die(n.class_levels, game)));
        const bool native_frost =
            number == giant_strength && game == GoldBoxGame::dark_queen_of_krynn;
        const int code = number == enlarge ? effect::enlarged
                         : native_frost    ? 113
                                           : effect::strengthened;
        // After Pool of Radiance, Enlarge and Strength lay nothing on one they
        // would not make stronger than its own Strength (magic.pas,
        // SpellEnlarge and SpellStrength; spellfx.c, spell_enlarge).
        const bool pool = game == GoldBoxGame::pool_of_radiance;
        const bool stronger =
            pool ? stronger_than(base, exceptional, n.strength, n.exceptional_strength)
                 : stronger_than(base, exceptional, n.natural_strength,
                                 n.natural_exceptional_strength);
        if (number != giant_strength && !pool && !stronger)
        {
            if (number == enlarge)
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
            }
            continue;
        }
        const int lasting = number == giant_strength ? 40 + roll(4) * 10 : minutes;
        auto dice = fight_dice();
        if (refuses_effect(target, code, 0, level, &known, dice, true))
        {
            log({"{name} is unaffected.", {{"name", target.name}}});
            continue;
        }
        add_strength_effect(n.effects, {code, lasting, strength_code(base, exceptional), false},
                            game);
        log({"{name} is affected by {spell}.",
             {{"name", target.name}, {"spell", std::string(known.name), true}}});
        recount_strength(target);
        if (stronger)
        {
            log({"{name} is stronger.", {{"name", target.name}}});
        }
    }
}

void Session::recount_strength(Fighter &f)
{
    recalculate_combat_strength(f.numbers, game_);
}

// Out of doors a fireball catches only those within 2 squares of its aim,
// not 3 (magic.pas, SpellFireball, outside 3D maps).
std::vector<EntityId> Session::fireball_reach(const std::vector<EntityId> &targets, Cell aim) const
{
    return outdoors_ ? within(aim, 2) : targets;
}

// Secret's Delayed Blast Fireball (SpellDelayedBlastFireball): with no delay
// it bursts at once, the caster's level and as many d6 of fire on all within
// 3 of the aim; with one it waits on its square for those rounds (effect 100,
// EffDelayedBlastFireball). The AI never delays it: the original asked anyone
// casting it, the computer's creatures too, for the delay.
void Session::cast_delayed_blast(Fighter &caster, int level, const std::vector<EntityId> &targets,
                                 Cell aim)
{
    constexpr int fire = 9, delayed_blast_fireball = 315;
    const int delay = std::max(caster.blast_delay, 0);
    caster.blast_delay = -1;
    if (delay == 0)
    {
        if (game_ == GoldBoxGame::dark_queen_of_krynn)
        {
            damage_dice_ = level;
        }
        const auto dice = shared_dice(delayed_blast_fireball, level);
        const int total = roll_sum(dice);
        cast_generic(caster, delayed_blast_fireball, level, targets, total, fire);
        return;
    }
    const int index =
        static_cast<int>(std::ranges::count(blasts_, caster.id, &DelayedBlast::caster));
    blasts_.push_back({caster.id, index, aim, level});
    caster.numbers.effects.push_back({effect::delayed_blast, delay, index, true});
    log({"{name} sets a delayed blast fireball.", {{"name", caster.name}}});
}

// The blast goes off on its square: everyone within 3 takes the caster's
// level and as many d6 of fire, half on a save against spells.
void Session::delayed_blast_goes_off(Fighter &caster, int index)
{
    constexpr int fire = 9, delayed_blast_fireball = 315;
    const auto blast = std::ranges::find_if(blasts_,
                                            [&](const DelayedBlast &b)
                                            {
                                                return b.caster == caster.id && b.index == index;
                                            });
    if (blast == blasts_.end())
    {
        return;
    }
    const auto set = *blast;
    blasts_.erase(blast);
    const int previous_dice = damage_dice_;
    if (game_ == GoldBoxGame::dark_queen_of_krynn)
    {
        damage_dice_ = set.level;
    }
    log({"Delayed Blast Fireball goes off.", {}});
    const auto dice = shared_dice(delayed_blast_fireball, set.level);
    const int total = roll_sum(dice);
    for (const auto id : within(set.cell, 3))
    {
        auto &target = *find(id);
        const bool saved = saving_throw(target, Save::spell, 0, &caster);
        nonweapon_damage(target, total, 2, saved, fire, set.level, delayed_blast_fireball, false);
    }
    if (game_ == GoldBoxGame::dark_queen_of_krynn)
    {
        damage_dice_ = previous_dice;
    }
}

// Heal (SpellHeal): disease, blindness and feeblemind cured, then every Hit
// Point but 1d4; one already that close to its maximum gains none.
void Session::heal_all_but_1d4(Fighter &target)
{
    bool cured = false;
    for (const int disease : {31, 34, 43, 44})
    {
        while (target.has(disease))
        {
            target.remove(disease);
            cured = true;
        }
    }
    if (cured)
    {
        log({"{name} is cured.", {{"name", target.name}}});
    }
    if (target.has(effect::blind))
    {
        target.remove(effect::blind);
        log({"{name} can see.", {{"name", target.name}}});
    }
    if (target.has(feebleminded))
    {
        target.remove(feebleminded);
        log({"{name} regains intellect.", {{"name", target.name}}});
    }
    const int short_of = roll(4);
    const int maximum = target.numbers.max_hit_points;
    if (target.hit_points + short_of <= maximum)
    {
        target.hit_points = maximum - short_of;
    }
    if (target.condition == Condition::dying)
    {
        target.condition = Condition::unconscious;
        target.overkill = 0;
    }
    log({"{name} is healed.", {{"name", target.name}}});
}

// Death Spell (SpellDeathSpell): 4d20 x 2 to spend on those in its area in
// turn, each costing by its level (1 at level 0, 2 at 1, 8 at 2 and 3, 16 at
// 4 and 5, 16 or 20 at 6 by whether its most Hit Points pass 51, 20 at 7 and
// 8, 162 above); each paid for drops dead. The unliving refuse it
// (refuses_spell).
void Session::cast_death_spell(const std::vector<EntityId> &targets)
{
    const int budget = (roll(20) + roll(20) + roll(20) + roll(20)) * 2;
    for (const auto id : death_spell_takes(targets, budget, true_most_hit_points))
    {
        kill(*find(id), "{name} drops dead.");
    }
}

// Pools of Darkness's own spells in a fight (magic.pas, in its
// reconstruction), by the rules' numbers (canonical_spell).
void Session::cast_darkness_spell(Fighter &caster, int number, int level,
                                  const std::vector<EntityId> &targets, Cell aim)
{
    constexpr int blade_barrier = 301, energy_drain = 303, destruction = 304, hold_animal = 308,
                  mass_charm = 320, irresistible_dance = 321, power_word_blind = 323,
                  meteor_swarm = 324, power_word_kill = 325, monster_summoning = 326;
    const auto &known = *game_spell(number);
    switch (number)
    {
    case blade_barrier:
        lay_cloud(caster, level, aim, *spell_cloud(number));
        break;
    case energy_drain:
        for (const auto id : targets)
        {
            drain_levels(*find(id), 1);
        }
        break;
    case destruction:
        // Gone for good, unless magic resistance turns it away or it is immune
        // to death magic (SpellDestruction).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            if (turns_aside_slaying(target) ||
                (target.numbers.traits & trait::immune_to_death_magic) != 0 ||
                (resists_magic_at_all(target) && magic_resists(target, level, roll(100))))
            {
                log({"{name} is unaffected.", {{"name", target.name}}});
                continue;
            }
            destroy(target);
            went_down(target);
        }
        break;
    case hold_animal:
    {
        // The fewer it holds, the harder they save: -4 for one, -2 for two,
        // -1 for three (SpellHoldAnimal).
        const auto count = targets.size();
        const int modifier = count == 1 ? -4 : count == 2 ? -2 : count == 3 ? -1 : 0;
        cast_generic(caster, number, level, targets, 0, 0, modifier);
        break;
    }
    case protection_from_fire:
        // A ranger gets the druid's protection, until it has taken 12 points
        // of fire a caster level; anyone else Resist Fire, with no end
        // (SpellProtectionFromFire).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            const bool ranger = level_in(target.numbers.class_levels, ClassSlot::ranger) > 0;
            (void)add_with_message(target,
                                   ranger ? Effect{effect::druid_fire_protection, 0, level, false}
                                          : Effect{effect::resist_fire, 0, 0, false},
                                   false, false, 0, level, &known);
        }
        break;
    case mass_charm:
        cast_mass_charm(caster, level, targets);
        break;
    case irresistible_dance:
        // A touch that must hit; the dance lasts 1d4+1 rounds
        // (SpellIrresistibleDance, CalcSpellDuration).
        for (const auto id : targets)
        {
            auto &target = *find(id);
            if (game_ == GoldBoxGame::dark_queen_of_krynn && target.has(dq_effect::free_action))
            {
                continue;
            }
            if (!touch_hits(caster, target))
            {
                continue;
            }
            (void)add_with_message(target, {effect::dancing, roll(4) + 1, level, false}, false,
                                   false, 0, level, &known);
        }
        break;
    case power_word_blind:
        cast_power_word_blind(targets);
        break;
    case meteor_swarm:
        cast_meteor_swarm(caster, level, aim);
        break;
    case power_word_kill:
        cast_power_word_kill(targets);
        break;
    case monster_summoning:
        summon_reserves(caster);
        break;
    default:
        break;
    }
}

// Mass Charm charms enemies of up to twice the caster's level in Hit Dice,
// each saving at -2; it passes over a large creature, the caster's side and,
// in Pools of Darkness, a monster its record does not call a person (bit 2 of
// its "immunities", which every character has; SpellMassCharm).
void Session::cast_mass_charm(Fighter &caster, int level, const std::vector<EntityId> &targets)
{
    const auto &known = *game_spell(320);
    for (const auto &[id, take] : mass_charm_takes(caster, level, targets))
    {
        auto &target = *find(id);
        if (take == MassCharmTake::unaffected)
        {
            log({"{name} is unaffected.", {{"name", target.name}}});
            continue;
        }
        if (take == MassCharmTake::passed_over)
        {
            continue;
        }
        const bool saved = saving_throw(target, Save::spell, -2, &caster);
        const int strength = (caster.side == Side::opposition ? 128 : 0) + level;
        if (add_with_message(target, {effect::charm, 0, strength, true}, true, saved, 0, level,
                             &known))
        {
            charm(target, caster.side);
        }
    }
}

// What Mass Charm does with each target in turn, until its Hit Dice are spent
// (cast_mass_charm).
std::vector<std::pair<EntityId, Session::MassCharmTake>>
Session::mass_charm_takes(const Fighter &caster, int level,
                          const std::vector<EntityId> &targets) const
{
    std::vector<std::pair<EntityId, MassCharmTake>> takes;
    const int limit = 2 * level;
    int total = 0;
    for (const auto id : targets)
    {
        if (total == limit)
        {
            break;
        }
        const auto &target = *find(id);
        const bool person =
            target.numbers.race != 0 || (target.numbers.traits & trait::person) != 0;
        const bool native_vga = kit() || game_ == GoldBoxGame::dark_queen_of_krynn;
        const bool refused = native_vga ? (target.numbers.traits & trait::mind_spell_target) == 0
                                        : ((darkness() && !person) || target.numbers.large);
        if (refused || target.side == caster.side)
        {
            takes.emplace_back(id, MassCharmTake::unaffected);
            continue;
        }
        const int cost = target.numbers.level;
        if (total + cost > limit)
        {
            takes.emplace_back(id, MassCharmTake::passed_over);
            continue;
        }
        total += cost;
        takes.emplace_back(id, MassCharmTake::tried);
    }
    return takes;
}

// Power Word Blind takes up to 100 maximum HP of targets in distance order.
void Session::cast_power_word_blind(const std::vector<EntityId> &targets)
{
    const auto &known = *game_spell(323);
    const auto blinded = blinded_by_word(targets, true_most_hit_points);
    // The DOS handler consumes a duration roll but passes the table duration
    // (zero, lasting until cured) to the effect installer.
    (void)roll(4);
    for (const auto id : blinded)
    {
        (void)add_with_message(*find(id), {effect::blind, known.minutes_fixed, 0, false}, false,
                               false, 0, 0, &known);
    }
}

// Meteor Swarm: four meteors land on the squares diagonal to the aim, or near
// them where the caster cannot see them (meteor_fall); each strikes all on its
// way for 10d4 and bursts on all within a square of where it lands for 10d4,
// halved by a save (SpellMeteorSwarm).
void Session::cast_meteor_swarm(Fighter &caster, int level, Cell aim)
{
    const int previous_dice = damage_dice_;
    if (game_ == GoldBoxGame::dark_queen_of_krynn)
    {
        damage_dice_ = 10;
    }
    constexpr int fire_and_magic = 9;
    const auto ten_d4 = [this]
    {
        return roll_sum(meteor_dice);
    };
    for (const auto offset : meteor_landings)
    {
        const auto [landing, struck] = meteor_fall(caster, aim, offset);
        for (const auto id : struck)
        {
            auto &target = *find(id);
            if (target.able())
            {
                nonweapon_damage(target, ten_d4(), 0, false, fire_and_magic, level, 324, false);
            }
        }
        for (const auto id : within(landing, 1))
        {
            auto &target = *find(id);
            if (target.able())
            {
                const bool saved = saving_throw(target, Save::spell, 0, &caster, fire_and_magic);
                nonweapon_damage(target, ten_d4(), 2, saved, fire_and_magic, level, 324, false);
            }
        }
    }
    if (game_ == GoldBoxGame::dark_queen_of_krynn)
    {
        damage_dice_ = previous_dice;
    }
}

// Where a meteor of Meteor Swarm lands, by its offset from the aim, and whom it
// strikes on its way there: everyone standing on its path but the caster and
// the one where it lands (cast_meteor_swarm). Where the caster cannot see the
// square, it tries the aim's column, then the square beside the aim, then its
// column again, and at last falls short, on the square in the way. A try at the
// column keeps the row the one before it left: a line's end becomes the square
// that blocked it (Pools of Darkness's magic.pas, TryAim; pathing.pas, WalkLine).
Session::MeteorFall Session::meteor_fall(const Fighter &caster, Cell aim, Cell offset) const
{
    MeteorFall fall{{aim.x + offset.x, aim.y + offset.y}, {}};
    const auto lands = [&]
    {
        if (!board_->contains(fall.landing))
        {
            return false;
        }
        const auto blocked = first_blocked(board_.get(), caster.cell, fall.landing);
        fall.landing = blocked.value_or(fall.landing);
        return !blocked;
    };
    bool landed = lands();
    if (!landed)
    {
        fall.landing.x = aim.x;
        landed = lands();
    }
    if (!landed)
    {
        fall.landing = {aim.x + offset.x, aim.y};
        landed = lands();
    }
    if (!landed)
    {
        fall.landing.x = aim.x;
        (void)lands();
    }
    LineWalk path(caster.cell, fall.landing);
    while (path.next())
    {
        const auto id = standing_at(path.at);
        if (id && id != caster.id && path.at != fall.landing &&
            std::ranges::find(fall.struck, id) == fall.struck.end())
        {
            fall.struck.push_back(id);
        }
    }
    return fall;
}

// Power Word Kill slays its first target of 11 to 60 most Hit Points, or
// else every one of 10 or fewer (SpellPowerWordKill).
void Session::cast_power_word_kill(const std::vector<EntityId> &targets)
{
    for (const auto id : slain_by_word(targets, true_most_hit_points))
    {
        if (auto &target = *find(id); !turns_aside_slaying(target, true))
        {
            kill(target, "{name} is slain.");
        }
    }
}

// Whether a spell that slays or petrifies outright is turned aside before
// its save (Secret's condition 9): an iron golem takes no spell, and an
// image takes it for its caster. Magic resistance does not turn it, as the
// original weighs resistance only against an effect or magical damage
// (CheckSpellResistance).
bool Session::turns_aside_slaying(Fighter &target, bool bypass_images)
{
    if (target.has(effect::iron_golem))
    {
        log({"{name} is unaffected.", {{"name", target.name}}});
        return true;
    }
    return !bypass_images && mirror_absorbs(target);
}

// An effect added as a spell adds it (fxengine.pas, AddEffectWithMessage): the
// target's immunities may nullify it, a save that negates refuses it, and an
// effect it has already is replaced by a longer or lasting one.
bool Session::add_with_message(Fighter &target, Effect added, bool negates, bool saved, int element,
                               int caster_level, const Spell *known, bool check_resistance)
{
    const int code = added.code;
    auto dice = fight_dice();
    if (refuses_effect(target, code, element, caster_level, known, dice, check_resistance) ||
        (negates && saved))
    {
        log({"{name} is unaffected.", {{"name", target.name}}});
        return false;
    }
    if (auto *old = target.find_effect(code);
        old && ((old->minutes != 0 && added.minutes > old->minutes) || added.minutes == 0))
    {
        target.remove(code);
    }
    target.numbers.effects.push_back(added);
    if (code == effect::sleep && target.condition == Condition::okay)
    {
        target.initiative = 0;
    }
    log({"{name} is affected by {spell}.",
         {{"name", target.name}, {"spell", std::string(known ? known->name : ""), true}}});
    return true;
}

// Whether a non-weapon harm does something else to the target than damage:
// an iron golem's, a flesh golem's and fire on one that fire heals
// (absorb_harm).
bool absorbs_harm(const Fighter &target, int element)
{
    return target.has(effect::iron_golem) || target.has(dkk_effect::flesh_golem) ||
           (target.has(dkk_effect::fire_heals) && (element & 1));
}

// Damage that is not a weapon's (fxengine.pas, InflictNonWeaponDamage): the
// target's resistances weigh it by its element (1 fire, 2 cold, 4
// electricity, 8 magic, 16 acid), then a save halves or negates it
// (defended_harm).
void Session::nonweapon_damage(Fighter &target, int damage, int save_result, bool saved,
                               int element, int caster_level, int spell_number, bool single_target)
{
    if (absorbs_harm(target, element))
    {
        absorb_harm(target, damage, element);
        return;
    }
    auto dice = fight_dice();
    const auto defended = defended_harm(target, damage, save_result, saved, element, caster_level,
                                        spell_number, single_target, damage_dice_, dice);
    if (defended.image_took_it)
    {
        lose_image(target);
    }
    if (auto *soak = target.find_effect(effect::druid_fire_protection);
        soak && (defended.soak_spent > 0 || defended.soak_ends))
    {
        soak->strength -= defended.soak_spent;
        if (defended.soak_ends)
        {
            target.remove(effect::druid_fire_protection);
        }
    }
    if (defended.unaffected)
    {
        log({"{name} is unaffected.", {{"name", target.name}}});
    }
    if (defended.grown > 0)
    {
        target.hit_points += defended.grown;
        log({"{name} grows.", {{"name", target.name}}});
    }
    if (defended.regenerates_soon)
    {
        target.numbers.effects.push_back({effect::regenerating_soon, 3, 0, true});
    }
    if (defended.damage <= 0)
    {
        return;
    }
    log({"{name} takes {damage}.",
         {{"name", target.name}, {"damage", std::to_string(defended.damage)}}});
    inflict(target, defended.damage, element);
}

// What an iron golem, a flesh golem or one that fire heals does with a
// non-weapon harm (absorbs_harm).
void Session::absorb_harm(Fighter &target, int damage, int element)
{
    if (target.has(effect::iron_golem))
    {
        iron_golem_absorbs(target, damage, element);
        return;
    }
    if (target.has(dkk_effect::flesh_golem))
    {
        if ((element & 4) && (element & 8))
        {
            target.hit_points = std::min(target.hit_points + std::max(damage_dice_, 0),
                                         target.numbers.max_hit_points);
            log({"{name} is healed.", {{"name", target.name}}});
        }
        else if ((element & 3) && (element & 8))
        {
            target.numbers.effects.push_back({effect::slowed, roll(6) + roll(6), 255, false});
            log({"{name} is slowed.", {{"name", target.name}}});
        }
        return;
    }
    if (element & 8)
    {
        target.hit_points = std::min(target.hit_points + damage, target.numbers.max_hit_points);
        log({"{name} is healed.", {{"name", target.name}}});
    }
}

// Secret's iron golem takes no damage but a weapon's (effhndlr.pas,
// EffIronGolem, in its reconstruction): magical fire heals it by the damage,
// up to its maximum, before any save; electricity slows it for 3 rounds.
void Session::iron_golem_absorbs(Fighter &golem, int damage, int element)
{
    if ((element & 1) && (element & 8))
    {
        golem.hit_points = std::min(golem.hit_points + damage, golem.numbers.max_hit_points);
        log({"{name} is healed.", {{"name", golem.name}}});
    }
    else if (element & 4)
    {
        golem.numbers.effects.push_back({effect::slowed, 3, 255, false});
        log({"{name} is slowed.", {{"name", golem.name}}});
    }
    else
    {
        log({"{name} is unaffected.", {{"name", golem.name}}});
    }
}

// A charmed creature fights for its charmer (effhndlr.pas, the charm).
void Session::charm(Fighter &target, Side charmer)
{
    target.own_side = target.side;
    target.side = charmer;
    target.fleeing = false;
}

// Sleep (magic.pas, the sleep): 4d4 levels' worth around the aim, the nearest
// first, allies too; a creature costs 1 up to level 1, 2 at 2, 4 at 3, 6 at 4,
// 10 at 5 for a monster and 20 otherwise, 20 from 6 up, spent before its
// immunities are tried. Those already asleep and the animated dead are
// passed over.
void Session::cast_sleep(int level, Cell aim)
{
    const int pool = roll(4) + roll(4) + roll(4) + roll(4);
    const auto &known = *game_spell(21);
    for (const auto id : sleep_takes(aim, pool))
    {
        add_with_message(*find(id), {effect::sleep, 5 * level, level, false}, false, false, 0,
                         level, &known);
    }
}

// Whom a Sleep of this pool of levels at a square puts to sleep, the
// nearest first (cast_sleep).
std::vector<EntityId> Session::sleep_takes(Cell aim, int pool) const
{
    std::vector<EntityId> taken;
    for (const auto id : ranked_ids(std::array{aim}, game_spell(21)->area & 7, false))
    {
        const auto &f = *find(id);
        if (f.has(effect::sleep) || f.has(effect::animated))
        {
            continue;
        }
        const int highest = f.numbers.level;
        const int cost = highest == 0 && game_ == GoldBoxGame::dark_queen_of_krynn ? 20
                         : highest <= 1                                            ? 1
                         : highest == 2                                            ? 2
                         : highest == 3                                            ? 4
                         : highest == 4                                            ? 6
                         : highest == 5 ? (f.numbers.race == 0 ? 10 : 20)
                                        : 20;
        if (cost > pool)
        {
            continue;
        }
        pool -= cost;
        taken.push_back(id);
    }
    return taken;
}

// Whether a carrier of Silence stands within a square of it, itself
// included (effhndlr.pas, EffSilence's aura).
bool Session::silenced(const Fighter &f) const
{
    return std::any_of(fighters_.begin(), fighters_.end(),
                       [&](const Fighter &carrier)
                       {
                           return carrier.able() && carrier.has(effect::silence) &&
                                  (carrier.id == f.id || distance(carrier, f) <= 1);
                       });
}

// Prayer: within 6 squares of the first one praying, in its sight, its own
// side gets +1 to attacks and saves and the other side -1 (effhndlr.pas,
// EffPrayer, EffAlliedPrayer).
int Session::prayer_bonus(const Fighter &f) const
{
    for (const auto &carrier : fighters_)
    {
        const auto *node = carrier.able() ? carrier.find_effect(effect::prayer) : nullptr;
        if (!node ||
            (carrier.id != f.id && (distance(carrier, f) > 6 || !sees(board_.get(), carrier, f))))
        {
            continue;
        }
        const Side praying = (node->strength & 0x10) ? Side::opposition : Side::party;
        return f.side == praying ? 1 : -1;
    }
    return 0;
}

// Protected by its own spell, or by a 10' radius one within a square of it
// (effhndlr.pas, 45 and 46).
bool Session::protected_from(const Fighter &f, int code, int aura) const
{
    if (f.has(code))
    {
        return true;
    }
    return std::any_of(fighters_.begin(), fighters_.end(),
                       [&](const Fighter &carrier)
                       {
                           return carrier.able() && carrier.has(aura) &&
                                  (carrier.id == f.id || distance(carrier, f) <= 1);
                       });
}

// An evil or good attacker 2 worse against one only a 10' radius protects
// (its own spell already counts in attack_modifier).
bool Session::aura_protects(const Fighter &attacker, const Fighter &defender) const
{
    const int alignment = attacker.numbers.alignment;
    const bool evil = alignment == 2 || alignment == 5 || alignment == 8;
    const bool good = alignment == 0 || alignment == 3 || alignment == 6;
    return (evil && !defender.has(effect::protection_from_evil) &&
            protected_from(defender, effect::protection_from_evil,
                           effect::protection_from_evil_aura)) ||
           (good && !defender.has(effect::protection_from_good) &&
            protected_from(defender, effect::protection_from_good,
                           effect::protection_from_good_aura));
}

// A mirror image takes the harm on 1d(images + 1) above 1, and is gone
// (effhndlr.pas, EffMirrorImage).
bool Session::mirror_absorbs(Fighter &target)
{
    const auto *images = target.find_effect(effect::mirror_image);
    auto dice = fight_dice();
    if (!images || !image_takes_it(*images, dice))
    {
        return false;
    }
    lose_image(target);
    return true;
}

// The image that took the harm is gone.
void Session::lose_image(Fighter &target)
{
    log({"{name} loses an image.", {{"name", target.name}}});
    auto *images = target.find_effect(effect::mirror_image);
    const int unit = mirror_image_unit(game_, images->strength);
    const int count = images->strength / unit;
    if (count <= 1)
    {
        target.remove(effect::mirror_image);
    }
    else
    {
        images->strength -= unit;
    }
}

// The creature standing on a square, 0 for none.
EntityId Session::standing_at(Cell cell) const
{
    for (const auto &f : fighters_)
    {
        const auto mine = squares_of(f);
        if (f.able() && std::find(mine.begin(), mine.end(), cell) != mine.end())
        {
            return f.id;
        }
    }
    return 0;
}

// Lightning strikes a square: one standing there saves against spells for
// half; a wall turns the bolt (magic.pas, LightningAttackAt). Lightning Bolt's
// is electricity and magic (element 12); a breath's is not a spell.
bool Session::lightning_at(Cell cell, int damage, int level, Save save, int element,
                           int spell_number)
{
    if (const auto id = standing_at(cell))
    {
        auto &target = *find(id);
        const bool saved = saving_throw(target, save, 0, nullptr, element);
        nonweapon_damage(target, damage, 2, saved, element, level, spell_number, false);
    }
    return turns_bolt(cell);
}

// Whether a bolt striking a square turns there: a wall stands on it.
bool Session::turns_bolt(Cell cell) const
{
    return board_->contains(cell) && board_->at(cell) == rules::Terrain::obstacle;
}

// The DOS cursor can aim Lightning Bolt just before a wall (cbtacts.pas,
// ManualAimCursor). The wall itself is a collision surface for the bolt.
bool Session::blocked_lightning_aim(int spell_number, Cell cell) const
{
    return game_ == GoldBoxGame::pool_of_radiance && spell_number == 51 && turns_bolt(cell);
}

// Whether a bolt's leg ends on a square (magic.pas, LightningPath): ground
// costing more than a plain step, such as a wall or Curse's rough dungeon
// floor (terrain 26). The board's own costs count where each leg pays only
// its own ground (bolt_legs_count_apart, and Treasures); where each pays all
// the bolt has walked, a leg ending on rough ground would shorten the bolt,
// so there only the terrain does.
bool Session::ends_bolt_leg(Cell cell) const
{
    if (!board_->contains(cell) || board_->at(cell) != rules::Terrain::open)
    {
        return true;
    }
    const auto square = static_cast<std::size_t>(cell.y * board_->width + cell.x);
    return (bolt_legs_count_apart() || treasures()) && !board_->move_cost.empty() &&
           board_->move_cost[square] > 1;
}

// The bolt runs on from the aim, away from the caster (magic.pas,
// LightningPath): each leg goes to the next creature, the field's edge (where
// the bolt ends), rough ground, or the end of its length; a wall turns it back
// past the caster, costing 8 more when the wall is within 4 squares of it.
// Each leg takes the whole distance walked so far from what is left, as Pool
// of Radiance counts it; Curse and the games after it take only the leg's own.
std::vector<Cell> Session::lightning_path(Cell origin, Cell aim, int length, int damage, int level,
                                          bool bounce, Save save, int element, int spell_number)
{
    std::vector<Cell> footprint{aim};
    const auto strike = [&](Cell cell)
    {
        if (std::ranges::find(footprint, cell) == footprint.end())
        {
            footprint.push_back(cell);
        }
        return lightning_at(cell, damage, level, save, element, spell_number);
    };
    bolt_walk(origin, aim, length, bounce, strike);
    return footprint;
}

// Stinking Cloud (magic.pas, SpellStinkingCloud): a cloud on the aim and the
// squares east, south-east and south of it, lasting the caster's level in
// rounds; those in it breathe it at once. Curse's Cloudkill (SpellCloudkill)
// lays its cloud on the aim and the eight squares around it.
void Session::lay_cloud(Fighter &caster, int level, Cell aim, CloudKind kind)
{
    // The caster's clouds of the kind before the last one laid, as the
    // original counts them.
    int index = 0;
    for (std::size_t n = 0; n + 1 < clouds_.size(); ++n)
    {
        index += clouds_[n].caster == caster.id && clouds_[n].kind == kind ? 1 : 0;
    }
    const auto cloud = cloud_over(caster.id, index, aim, kind);
    const auto squares = cloud.squares();
    // The later spell handlers save the first occurrence of each icon before
    // exposing anyone; its footprint can occupy several of the covered cells.
    std::vector<EntityId> occupants;
    // patchDirections starts at the center, then walks clockwise from east.
    // Keep the stored coverage indices compatible with existing checkpoints.
    static constexpr std::array<std::size_t, 9> clockwise{0, 5, 8, 7, 6, 4, 1, 2, 3};
    for (std::size_t n = 0; n < squares.size(); ++n)
    {
        const auto at = later_spell_clouds() && kind == CloudKind::deadly ? clockwise[n] : n;
        if (!cloud.covers[at])
        {
            continue;
        }
        const auto id = standing_at(squares[at]);
        if (id && (!later_spell_clouds() || std::ranges::find(occupants, id) == occupants.end()))
        {
            occupants.push_back(id);
        }
    }
    clouds_.push_back(cloud);
    if (kind == CloudKind::blades)
    {
        // The blades whirl three rounds a caster level, and those in them as
        // they rise may save (fxengine.pas, ConsiderTerrainEffects).
        caster.numbers.effects.push_back(
            {effect::blade_barrier, 3 * level, level + index * 16, true});
        log({"{name} raises a barrier of whirling blades.", {{"name", caster.name}}});
        for (const auto id : occupants)
        {
            cut_by_blades(*find(id), true);
        }
        return;
    }
    const bool stinking = kind == CloudKind::stinking;
    caster.numbers.effects.push_back(
        {stinking ? effect::stinking_cloud : effect::cloudkill, level, level + index * 16, true});
    log({stinking ? "{name} creates a noxious cloud." : "{name} creates a poisonous cloud.",
         {{"name", caster.name}}});
    for (const auto id : occupants)
    {
        breathe_cloud(*find(id));
    }
}

// A cloud of the kind laid at a square, covering its squares on the field
// that no wall stands on.
Cloud Session::cloud_over(EntityId caster, int index, Cell aim, CloudKind kind) const
{
    Cloud cloud{caster, index, aim, {}, kind};
    const auto squares = cloud.squares();
    for (std::size_t n = 0; n < squares.size(); ++n)
    {
        cloud.covers[n] =
            board_->contains(squares[n]) && board_->at(squares[n]) != rules::Terrain::obstacle;
    }
    return cloud;
}

bool Session::in_cloud(const Fighter &f, CloudKind kind) const
{
    const auto mine = squares_of(f);
    return std::any_of(clouds_.begin(), clouds_.end(),
                       [&mine, kind](const Cloud &cloud)
                       {
                           if (cloud.kind != kind)
                           {
                               return false;
                           }
                           const auto squares = cloud.squares();
                           for (std::size_t n = 0; n < squares.size(); ++n)
                           {
                               if (cloud.covers[n] &&
                                   std::find(mine.begin(), mine.end(), squares[n]) != mine.end())
                               {
                                   return true;
                               }
                           }
                           return false;
                       });
}

// In Secret and Pools of Darkness the undead and the unliving (the record's
// flag) breathe a stinking cloud unharmed (fxengine.pas,
// ConsiderTerrainEffects, in their reconstructions).
bool Session::breathes_clouds_freely(const Fighter &f) const
{
    return secret_engine() &&
           (f.numbers.undead_level > 0 || (f.numbers.traits & trait::unliving) != 0);
}

// What the clouds do to one in them (fxengine.pas, ConsiderTerrainEffects).
// The later engines skip Stinking Cloud at round end (EndOfRound, skipCloud).
void Session::breathe_cloud(Fighter &f, bool round_ends)
{
    if (!round_ends || !later_spell_clouds())
    {
        breathe_stinking_cloud(f);
    }
    if (later_spell_clouds())
    {
        breathe_darkness_cloudkill(f);
    }
    else
    {
        breathe_cloudkill(f);
    }
    cut_by_blades(f, false);
    if (f.able() && in_cloud(f, CloudKind::acid))
    {
        log({"{name} is burned by acid.", {{"name", f.name}}});
        nonweapon_damage(f, roll(6), 0, false, 16, 0, 0, false);
    }
}

// The level of the caster of the first cloud of the kind, for the magic
// resistance its harm meets; 12 once the caster is gone.
int Session::cloud_caster_level(CloudKind kind, int spell_number) const
{
    const auto cloud = std::find_if(clouds_.begin(), clouds_.end(),
                                    [kind](const Cloud &c)
                                    {
                                        return c.kind == kind;
                                    });
    const auto *caster = cloud != clouds_.end() ? find(cloud->caster) : nullptr;
    return caster ? caster_level(*caster, *game_spell(spell_number), game_) : 12;
}

// Pools of Darkness's Blade Barrier cuts one in it for 8d8, which magic
// resistance may turn away; only as the blades rise may it save
// (fxengine.pas, ConsiderTerrainEffects).
void Session::cut_by_blades(Fighter &f, bool may_save)
{
    if (!f.able() || !in_cloud(f, CloudKind::blades))
    {
        return;
    }
    const auto blades = std::find_if(clouds_.begin(), clouds_.end(),
                                     [](const Cloud &c)
                                     {
                                         return c.kind == CloudKind::blades;
                                     });
    const auto *caster = find(blades->caster);
    const int level = cloud_caster_level(CloudKind::blades, 301);
    if (resists_magic_at_all(f) && magic_resists(f, level, roll(100)))
    {
        log({"{name} is unaffected.", {{"name", f.name}}});
        return;
    }
    if (may_save && saving_throw(f, Save::spell, 0, caster))
    {
        return;
    }
    log({"{name} is cut by the blades.", {{"name", f.name}}});
    const int damage = roll_sum(blade_dice);
    nonweapon_damage(f, damage, 0, false, 0, level, 301, false);
}

// Cloudkill kills one of level 0 to 4 outright with its poison; one of level
// 5 saves against it at -4, one of level 6 at 0; one of a higher level breathes
// it unharmed.
void Session::breathe_cloudkill(Fighter &f)
{
    const int level = f.numbers.level;
    if (!f.able() || !in_cloud(f, CloudKind::deadly) || level > 6 ||
        (level >= 5 && saving_throw(f, Save::paralysis_poison_death, level == 5 ? -4 : 0)))
    {
        return;
    }
    log({"{name} is poisoned.", {{"name", f.name}}});
    f.numbers.effects.push_back({effect::poisoned, 0, 255, false});
    kill(f);
}

// Pools of Darkness's cloudkill (fxengine.pas, ConsiderTerrainEffects): one
// its record calls proof against poison breathes it unharmed; one of 0 to 4
// Hit Dice dies of its poison, one of 5 saves at -4, one of 6 at 0, and one
// of more takes 1d10, magical and poisonous.
void Session::breathe_darkness_cloudkill(Fighter &f)
{
    if (!f.able() || !in_cloud(f, CloudKind::deadly) ||
        (f.numbers.traits & trait::poison_proof) != 0)
    {
        return;
    }
    const int hit_dice = f.numbers.level;
    if (hit_dice > 6)
    {
        constexpr int magical_poison = 0x88;
        nonweapon_damage(f, roll(10), 0, false, magical_poison,
                         cloud_caster_level(CloudKind::deadly, 191), 191, false);
        return;
    }
    if (hit_dice >= 5 && saving_throw(f, Save::paralysis_poison_death, hit_dice == 5 ? -4 : 0))
    {
        return;
    }
    log({"{name} is poisoned.", {{"name", f.name}}});
    f.numbers.effects.push_back({effect::poisoned, 0, 255, false});
    kill(f);
}

bool Session::spared_stinking_cloud(const Fighter &f) const
{
    if (later_spell_clouds())
    {
        const auto game = game_;
        constexpr auto immunity =
            trait::unliving | trait::immune_to_death_magic | trait::poison_proof;
        // Older checkpoints can retain the native record even when the
        // derived combatant does not yet carry its immunity flags.
        return f.numbers.undead_level > 0 || f.has(effect::nausea) ||
               (f.numbers.traits & immunity) != 0 ||
               (f.record && (f.record->target_flags & 0x18) != 0) ||
               ((kit() || game == GoldBoxGame::dark_queen_of_krynn) &&
                f.has(canonical_effect(0x8F, game)));
    }
    return f.has(effect::coughing) || f.has(effect::nausea) || f.has(effect::animated) ||
           f.has(111) || f.has(125) || breathes_clouds_freely(f);
}

// fx_terrain_apply and ConsiderTerrainEffects: entering a cloud or receiving
// one in place rolls the save before the duration, then tries to add the
// effect. The later engines interrupt a pending spell when coughing takes hold.
void Session::breathe_stinking_cloud(Fighter &f)
{
    if (!f.able() || !in_cloud(f, CloudKind::stinking) || spared_stinking_cloud(f))
    {
        return;
    }
    const auto &known = *game_spell(34);
    const bool late = later_spell_clouds();
    const bool saved = saving_throw(f, Save::paralysis_poison_death, 0);
    const int duration = !saved || late ? roll(4) + 1 : 1;
    const auto *acting = find(actor_);
    const int level = late ? caster_level(acting ? *acting : f, known, game_) : 0;
    const bool check_resistance = !treasures() || acting != &f;
    const bool applied =
        add_with_message(f, {saved ? effect::coughing : effect::nausea, duration, 255, false},
                         false, saved, 0, level, &known, check_resistance);
    if (late && saved && applied && (f.pending_spell || f.aiming))
    {
        lose_spell(f);
        end_actions(f);
    }
}

// An effect ends before its time, its handler running as it goes: a charm
// lets go, the animated collapse, and the rest end as when their time runs out.
void Session::remove_with_handler(Fighter &f, std::size_t node)
{
    const auto ended = f.numbers.effects[node];
    f.numbers.effects.erase(f.numbers.effects.begin() + static_cast<std::ptrdiff_t>(node));
    if (ended.code == effect::charm)
    {
        f.side = f.own_side;
        return;
    }
    if (ended.code == effect::animated)
    {
        // It collapses, dead again, what it was before (effhndlr.pas, EffAnimateDead).
        if (game_ == GoldBoxGame::pool_of_radiance)
        {
            end_pool_animation(f.numbers);
            f.before_animation.reset();
        }
        else if (f.before_animation)
        {
            auto numbers = *f.before_animation;
            numbers.spells.clear();
            numbers.effects = f.numbers.effects;
            f.numbers = std::move(numbers);
            f.before_animation.reset();
        }
        f.side = f.own_side;
        f.condition = Condition::dead;
        f.hit_points = 0;
        f.initiative = 0;
        log({"{name} collapses.", {{"name", f.name}}});
        return;
    }
    if (ended.code == effect::enlarged || ended.code == effect::strengthened)
    {
        recount_strength(f);
    }
    if (ended.on_remove)
    {
        expire(f, ended);
    }
}

// Dispel Magic (magic.pas, the dispel): each effect of a strength below 255
// has its level in the strength's low 4 bits, and goes on a d100 within 50%,
// 5% more for each level the caster has above it or 2% less for each below.
void Session::dispel(Fighter &target, int level)
{
    bool any = false;
    // Mummy rot renews itself as it is taken away (EffMummyRot, EffRotNoHeal),
    // so only as many effects are tried as there are now: the original tried
    // the renewed again and could run the rot to its end (Bugs).
    auto untried = target.numbers.effects.size();
    for (std::size_t node = 0; untried > 0 && node < target.numbers.effects.size(); --untried)
    {
        const auto &e = target.numbers.effects[node];
        if (!dispellable(e))
        {
            ++node;
            continue;
        }
        if (roll(100) <= dispel_chance(e, level))
        {
            remove_with_handler(target, node);
            any = true;
            continue;
        }
        ++node;
    }
    if (any)
    {
        log({"{name} is dispelled.", {{"name", target.name}}});
    }
}

// Whether Dispel Magic may take an effect: one of a strength below 255, but
// never OpenGoldBox's own marks (a creature's age, a drained level, lost
// Charisma, an item uncursed), nor in Treasures love, a kampfult's crushing, a
// stone golem's or a yeti's grab (its magic.pas, SpellDispelMagic).
bool Session::dispellable(const Effect &e) const
{
    const bool treasures_kept =
        treasures() && (e.code == effect::in_love || e.code == effect::crushes ||
                        (e.code >= effect::stone_golem && e.code <= effect::grabs_6d4));
    return e.code != effect::age_in_years && e.code != effect::drained_level &&
           e.code != effect::item_uncursed && e.code != ua_cure_allowance &&
           e.code != charisma_rotted && !treasures_kept && e.strength < 255;
}

// The percent chance Dispel Magic of a caster's level takes an effect: 50,
// 5 more for each level the caster has above the effect's (its strength's
// low 4 bits, or Native's low 5) or 2 less for each below.
int Session::dispel_chance(const Effect &e, int caster_level) const
{
    return dispel_percent(game_, caster_level, e.strength);
}

// Animate Dead (magic.pas, the animation): up to the caster's level of the
// dead of creature type 0, either side, whose squares are free, rise whole
// for the caster as undead (level 2) moving 6, sweeping no one, their spells
// forgotten; the animated die at exactly 0 Hit Points.
void Session::animate_dead(Fighter &caster, int level)
{
    int left = level;
    for (auto &f : fighters_)
    {
        if (left <= 0 || f.condition != Condition::dead || f.numbers.creature_type != 0 ||
            f.has(effect::animated) || !cell_free(f))
        {
            continue;
        }
        --left;
        f.before_animation = f.numbers;
        f.own_side = f.side;
        f.side = caster.side;
        if (game_ == GoldBoxGame::pool_of_radiance)
        {
            apply_pool_animation(f.numbers, f.numbers.morale >= non_player);
        }
        else
        {
            f.numbers.undead_level = 2;
            f.numbers.movement = 6;
            f.numbers.attack_level = 0;
            f.numbers.spells.clear();
            f.numbers.creature_type = 4;
        }
        f.condition = Condition::okay;
        f.hit_points = f.numbers.max_hit_points;
        f.overkill = 0;
        f.initiative = 0;
        f.numbers.effects.push_back(
            {effect::animated, 0, (f.own_side == Side::opposition ? 16 : 0) + level, true});
        log({"{name} is animated.", {{"name", f.name}}});
    }
}

// Slow Poison (magic.pas, the slow poison): one poisoned, even killed by it,
// stands again with at least 1 Hit Point while the spell lasts, losing a point
// every 10 minutes but never the last; when it wears off still poisoned, it dies.
void Session::slow_poison(Fighter &target, int level)
{
    if (!target.has(effect::poisoned) || target.has(effect::animated))
    {
        return;
    }
    target.hit_points = std::max(target.hit_points, 1);
    target.numbers.effects.push_back({effect::slow_poison, 60 * level, 255, true});
    log({"{name} is affected by {spell}.",
         {{"name", target.name}, {"spell", std::string(game_spell(26)->name), true}}});
    revive(target);
    target.numbers.effects.push_back({effect::slow_poison_tick, 10, 255, true});
}

// The poisoned dead stand when their square is free, or try again a minute
// later (effhndlr.pas, EffDelayedRevival).
void Session::revive(Fighter &f)
{
    if (f.condition == Condition::okay)
    {
        return;
    }
    if (cell_free(f))
    {
        stand_up(f, std::max(f.hit_points, 1), "{name} gets back up.");
        return;
    }
    f.numbers.effects.push_back({effect::revival, 1, 255, true});
}

// The roll a cleric needs to turn undead, by the undead's level (1 skeleton to
// 10 vampire) and the cleric's level (1 to 8, 9 to 13, 14 up): above 0 it
// turns, 0 destroys, below 0 destroys on that much or more, 99 never
// (cbtacts.pas, CombatTurnUndead).
// Pools of Darkness's goes on to undead of levels 11 to 13 (its
// turnUndeadTable); the earlier games turn none above 10.
constexpr std::array<std::array<int, 10>, 13> turning_table{{
    {10, 7, 4, 1, 1, 0, 0, -1, -1, -1},
    {13, 10, 7, 1, 1, 0, 0, 0, -1, -1},
    {16, 13, 10, 4, 1, 1, 0, 0, 0, -1},
    {19, 16, 13, 7, 4, 1, 1, 0, 0, -1},
    {20, 19, 16, 10, 7, 4, 1, 1, 0, 0},
    {99, 20, 19, 13, 10, 7, 4, 1, 1, 0},
    {99, 99, 20, 16, 13, 10, 7, 4, 1, 0},
    {99, 99, 99, 20, 16, 13, 10, 7, 4, 1},
    {99, 99, 99, 99, 20, 16, 13, 10, 7, 1},
    {99, 99, 99, 99, 99, 20, 16, 13, 10, 4},
    {99, 99, 99, 99, 99, 99, 20, 16, 13, 10},
    {99, 99, 99, 99, 99, 99, 99, 19, 16, 10},
    {99, 99, 99, 99, 99, 99, 99, 20, 19, 13},
}};

namespace
{
int cleric_or_paladin_turning_level(const Fighter &actor)
{
    const auto &levels = actor.numbers.class_levels;
    int cleric = level_in(levels, ClassSlot::cleric),
        paladin = level_in(levels, ClassSlot::paladin);
    if (actor.record && actor.record->game == GoldBoxGame::unlimited_adventures &&
        actor.record->race == 7)
    {
        // The kit's class_level takes the larger of the current and active
        // previous class. The current class must first exceed the change level.
        const auto now = std::ranges::find_if(levels,
                                              [](int level)
                                              {
                                                  return level > 0;
                                              });
        if (now != levels.end() && *now > actor.record->level_at_class_change)
        {
            cleric = std::max<int>(cleric, actor.record->levels_before_class_change.cleric);
            paladin = std::max<int>(paladin, actor.record->levels_before_class_change.paladin);
        }
    }
    return std::max(cleric, paladin - 2);
}
} // namespace

// Turning undead, once a fight (cbtacts.pas, CombatTurnUndead): one d20 for
// the whole attempt against up to 1d12 undead enemies in sight, the lowest
// first and the nearest of those; each it beats is turned, or destroyed, and
// the first it fails ends the attempt. Destruction goes on to at least six.
// The cleric's actions end.
void Session::turn_undead(Fighter &cleric)
{
    if (treasures())
    {
        treasures_turn_undead(cleric);
        return;
    }
    if (darkness() || champions() || kit())
    {
        darkness_turn_undead(cleric);
        return;
    }
    cleric.tried_turning = true;
    log({"{name} turns undead.", {{"name", cleric.name}}});
    const int level = (gateway() || game_ == GoldBoxGame::pool_of_radiance)
                          ? cleric_or_paladin_turning_level(cleric)
                          : level_in(cleric.numbers.class_levels, ClassSlot::cleric);
    const auto column = static_cast<std::size_t>(level <= 8 ? level - 1 : level <= 13 ? 8 : 9);
    int budget = roll(12);
    int at_least = 6;
    const int natural = roll(20);
    bool any = false;
    while (budget > 0)
    {
        Fighter *target = nullptr;
        for (auto &f : fighters_)
        {
            if (f.side == cleric.side || !f.able() || f.turned || f.numbers.undead_level < 1 ||
                f.numbers.undead_level > 10 || !sees(board_.get(), cleric, f))
            {
                continue;
            }
            if (!target || f.numbers.undead_level < target->numbers.undead_level ||
                (f.numbers.undead_level == target->numbers.undead_level &&
                 distance(cleric, f) < distance(cleric, *target)))
            {
                target = &f;
            }
        }
        if (!target)
        {
            break;
        }
        const int need =
            turning_table[static_cast<std::size_t>(target->numbers.undead_level - 1)][column];
        if (natural < std::abs(need))
        {
            break;
        }
        any = true;
        if (need > 0)
        {
            log({"{name} is turned.", {{"name", target->name}}});
            if (gateway())
            {
                put_out_of_play(*target, Condition::fled);
            }
            else
            {
                target->turned = true;
            }
        }
        else
        {
            destroy(*target);
        }
        at_least = std::max(at_least - 1, 0);
        --budget;
        if (budget == 0 && at_least > 0 && need < 0)
        {
            budget = 1;
        }
    }
    if (!any)
    {
        log({"Nothing happens.", {}});
    }
    end_actions(cleric);
}

namespace
{
// Champions' gdconsts.pas indexes the actual turning level, with no level brackets.
constexpr std::array<std::array<int, 13>, 12> champions_turning_table{
    {{10, 7, 4, 1, 1, 0, 0, -1, -1, -1, -1, -1, -1},
     {13, 10, 7, 1, 1, 0, 0, 0, -1, -1, -1, -1, -1},
     {16, 13, 10, 4, 1, 1, 0, 0, 0, 0, 0, 0, 0},
     {19, 16, 13, 7, 4, 1, 1, 0, 0, 0, 0, 0, 0},
     {20, 19, 16, 10, 7, 4, 1, 1, 0, 0, 0, 0, 0},
     {99, 20, 19, 13, 10, 7, 4, 1, 1, 1, 1, 1, 1},
     {99, 99, 20, 16, 13, 10, 7, 4, 1, 1, 1, 1, 1},
     {99, 99, 99, 20, 16, 13, 10, 7, 4, 4, 4, 4, 4},
     {99, 99, 99, 99, 20, 16, 13, 10, 7, 7, 7, 7, 7},
     {99, 99, 99, 99, 99, 20, 16, 13, 10, 10, 10, 10, 10},
     {99, 99, 99, 99, 99, 99, 20, 16, 13, 10, 10, 10, 10},
     {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99}}};

int champions_cleric_level(const Fighter &f)
{
    const auto &levels = f.numbers.class_levels;
    const int cleric = level_in(levels, ClassSlot::cleric);
    constexpr int native_human = 6;
    if (!f.record || f.record->race != native_human)
    {
        return cleric;
    }
    const auto current = std::ranges::find_if(levels,
                                              [](int level)
                                              {
                                                  return level > 0;
                                              });
    return cleric + (current != levels.end() && *current > f.record->level_at_class_change
                         ? f.record->levels_before_class_change.cleric
                         : 0);
}
} // namespace

// Pools of Darkness's turning (cbtacts.pas, CombatTurnUndead and
// FindTurnUndeadTarget): its column is the better of the cleric's level and
// the paladin's less 2 (to 8, 9 to 13, 14 up), less the area's penalty
// (rules::Encounter::turning_penalty), which may leave none to turn with.
// One d20 for the attempt. The undead enemy in sight of the highest level not
// above the last one tried comes first, the nearest of those; one the roll
// beats is turned off the field or destroyed, and one it fails sends the
// attempt on to the levels below. The first one tried sets how many it may
// affect: 1d6+6 where it would be destroyed past doubt, else 1d12.
// Destruction goes on to at least six. The turner's actions end.
void Session::darkness_turn_undead(Fighter &cleric)
{
    // Older EGA checkpoints saved a spent attempt as a boolean.
    cleric.turn_attempts =
        std::max(cleric.turn_attempts, static_cast<int>(cleric.tried_turning)) + 1;
    log({"{name} turns undead.", {{"name", cleric.name}}});
    const bool ega_champions = game_ == GoldBoxGame::champions_of_krynn;
    const bool ega_krynn = ega_champions || game_ == GoldBoxGame::death_knights_of_krynn;
    const int deity_bonus = champions() && cleric.record && cleric.record->deity == 2 ? 2 : 0;
    const int best =
        (ega_champions ? champions_cleric_level(cleric) : cleric_or_paladin_turning_level(cleric)) +
        deity_bonus;
    const int full_column = best <= 8 ? best : best <= 13 ? 9 : 10;
    const int column = ega_champions ? best : std::max(0, full_column - turning_penalty_);
    std::optional<int> budget;
    if (ega_champions)
    {
        budget = roll(12);
    }
    const int natural = roll(20);
    int highest = static_cast<int>(turning_table.size());
    int at_least = 6;
    bool any = false;
    while (!budget || *budget > 0)
    {
        Fighter *target = nullptr;
        if (ega_krynn)
        {
            for (const auto id : krynn_target_order(board_.get(), fighters_, cleric, 255, true))
            {
                auto *candidate = find(id);
                const int rank = candidate->numbers.undead_level;
                if (!candidate->turned && rank > 0 && rank <= highest &&
                    (!target || rank > target->numbers.undead_level))
                {
                    target = candidate;
                }
            }
        }
        else
        {
            for (auto &f : fighters_)
            {
                const int undead = f.numbers.undead_level;
                if (f.side == cleric.side || !f.able() || f.turned || undead < 1 ||
                    undead > highest || !sees(board_.get(), cleric, f))
                {
                    continue;
                }
                if (!target || undead > target->numbers.undead_level ||
                    (undead == target->numbers.undead_level &&
                     distance(cleric, f) < distance(cleric, *target)))
                {
                    target = &f;
                }
            }
        }
        if (!target)
        {
            break;
        }
        highest = target->numbers.undead_level;
        int need = 99;
        if (ega_champions)
        {
            if (highest <= static_cast<int>(champions_turning_table.size()) && column > 0 &&
                column <= 13)
            {
                need = champions_turning_table[highest - 1][column - 1];
            }
        }
        else if (column > 0)
        {
            need = turning_table[highest - 1][column - 1];
        }
        if (!budget)
        {
            budget = need < 0 ? roll(6) + 6 : roll(12);
        }
        if (natural < std::abs(need))
        {
            --highest;
            continue;
        }
        any = true;
        if (need > 0)
        {
            log({"{name} is turned.", {{"name", target->name}}});
            put_out_of_play(*target, Condition::fled);
        }
        else
        {
            destroy(*target);
        }
        at_least = std::max(at_least - 1, 0);
        --*budget;
        if (*budget == 0 && at_least > 0 && need < 0)
        {
            budget = 1;
        }
    }
    if (!any)
    {
        log({"Nothing happens.", {}});
    }
    end_actions(cleric);
}

// Whether the creature may turn undead now: one with cleric levels, once a
// fight (combat.pas, CombatMenu), but in Secret, which has no turning. In
// Treasures a cleric or a paladin past level 2, as many times a fight as
// the undead the fight began with (its combat.pas, CombatMenu; eclvm.pas,
// LOAD MONSTER's undeadCount). In Pools of Darkness a cleric or a paladin past
// level 2, as often as the fight's LOAD MONSTERs brought undead
// (turnUndeadLimit).
bool Session::may_turn(const Fighter &f, bool computer) const
{
    const auto &levels = f.numbers.class_levels;
    const auto game = game_;
    if (game == GoldBoxGame::champions_of_krynn || game == GoldBoxGame::death_knights_of_krynn)
    {
        if (std::max(f.turn_attempts, static_cast<int>(f.tried_turning)) >= turning_tries_ ||
            std::ranges::none_of(fighters_,
                                 [](const Fighter &other)
                                 {
                                     return other.numbers.undead_level > 0;
                                 }))
        {
            return false;
        }
        const int cleric = level_in(levels, ClassSlot::cleric);
        if (game == GoldBoxGame::death_knights_of_krynn)
        {
            return cleric > 0 || level_in(levels, ClassSlot::paladin) > 2;
        }
        // Champions' Quick compares the old cleric level directly with the threshold;
        // the player's menu instead asks EarlierClassActive about the new class.
        if (computer)
        {
            return cleric > 0 || (f.record && f.record->levels_before_class_change.cleric >
                                                  f.record->level_at_class_change);
        }
        return champions_cleric_level(f) > 0;
    }
    if (gateway() || game == GoldBoxGame::pool_of_radiance)
    {
        return cleric_or_paladin_turning_level(f) > 0 && !f.tried_turning;
    }
    if (darkness() || kit() || game == GoldBoxGame::dark_queen_of_krynn)
    {
        const int attempts = std::max(f.turn_attempts, static_cast<int>(f.tried_turning));
        return cleric_or_paladin_turning_level(f) > 0 && attempts < turning_tries_;
    }
    if (!treasures())
    {
        return level_in(levels, ClassSlot::cleric) > 0 && !f.tried_turning && !secret();
    }
    const auto undead = std::ranges::count_if(fighters_,
                                              [](const Fighter &o)
                                              {
                                                  return o.numbers.undead_level > 0;
                                              });
    return (level_in(levels, ClassSlot::cleric) > 0 || level_in(levels, ClassSlot::paladin) > 2) &&
           f.turn_attempts < undead;
}

// Treasures' table (its gdconsts.pas, turnUndeadTable): undead levels 1 to
// 13, by the turning column 0 (none) to 10, read as turning_table.
constexpr std::array<std::array<int, 11>, 13> treasures_turning_table{{
    {99, 10, 7, 4, 1, 1, 0, 0, -1, -1, -1},
    {99, 13, 10, 7, 1, 1, 0, 0, 0, -1, -1},
    {99, 16, 13, 10, 4, 1, 1, 0, 0, 0, -1},
    {99, 19, 16, 13, 7, 4, 1, 1, 0, 0, -1},
    {99, 20, 19, 16, 10, 7, 4, 1, 1, 0, 0},
    {99, 99, 20, 19, 13, 10, 7, 4, 1, 1, 0},
    {99, 99, 99, 20, 16, 13, 10, 7, 4, 1, 0},
    {99, 99, 99, 99, 20, 16, 13, 10, 7, 4, 1},
    {99, 99, 99, 99, 99, 20, 16, 13, 10, 7, 1},
    {99, 99, 99, 99, 99, 99, 20, 16, 13, 10, 4},
    {99, 99, 99, 99, 99, 99, 99, 20, 16, 13, 10},
    {99, 99, 99, 99, 99, 99, 99, 99, 19, 16, 10},
    {99, 99, 99, 99, 99, 99, 99, 99, 20, 19, 13},
}};

// The strongest undead enemy in sight, not turned, of a level no higher
// than given, the nearest of equals (its cbtacts.pas, FindTurnUndeadTarget).
Fighter *Session::strongest_undead(const Fighter &turner, int highest_level)
{
    Fighter *target = nullptr;
    for (auto &f : fighters_)
    {
        const int level = f.numbers.undead_level;
        if (f.side == turner.side || !f.able() || f.turned || level < 1 || level > highest_level ||
            !sees(board_.get(), turner, f))
        {
            continue;
        }
        if (!target || level > target->numbers.undead_level ||
            (level == target->numbers.undead_level &&
             distance(turner, f) < distance(turner, *target)))
        {
            target = &f;
        }
    }
    return target;
}

// Treasures' turning (its cbtacts.pas, CombatTurnUndead): its column is the
// cleric level or the paladin level less 2, whichever is more, 9 from 9 to
// 13 and 10 from 14. One d20 is rolled against the strongest undead in sight
// first; each it beats is turned or destroyed, up to 1d12, or 1d6+6 when
// the first is destroyed, destruction going on to at least six; a roll it
// fails sends it to the weaker undead. The turner's actions end. (The area's
// turning penalty, its cell 0Fh, no Treasures script sets.)
void Session::treasures_turn_undead(Fighter &turner)
{
    ++turner.turn_attempts;
    log({"{name} turns undead.", {{"name", turner.name}}});
    const auto &levels = turner.numbers.class_levels;
    int column =
        std::max(level_in(levels, ClassSlot::cleric), level_in(levels, ClassSlot::paladin) - 2);
    if (column > 8)
    {
        column = column < 14 ? 9 : 10;
    }
    column = std::max(column, 0);
    constexpr int strongest = 13;
    int highest_level = strongest, at_least = 6, left = -1;
    const int natural = roll(20);
    bool any = false;
    while (left != 0)
    {
        auto *target = strongest_undead(turner, highest_level);
        if (!target)
        {
            break;
        }
        const int need =
            treasures_turning_table[static_cast<std::size_t>(target->numbers.undead_level - 1)]
                                   [static_cast<std::size_t>(column)];
        if (left < 0)
        {
            left = need < 0 ? roll(6) + 6 : roll(12);
        }
        if (natural < std::abs(need))
        {
            --highest_level;
            continue;
        }
        any = true;
        if (need > 0)
        {
            target->turned = true;
            log({"{name} is turned.", {{"name", target->name}}});
        }
        else
        {
            destroy(*target);
        }
        at_least = std::max(at_least - 1, 0);
        --left;
        if (left == 0 && at_least > 0 && need < 0)
        {
            left = 1;
        }
    }
    if (!any)
    {
        log({"Nothing happens.", {}});
    }
    end_actions(turner);
}

void Session::destroy(Fighter &victim)
{
    victim.condition = Condition::gone;
    victim.hit_points = 0;
    victim.initiative = 0;
    log({"{name} is destroyed.", {{"name", victim.name}}});
    end_effects_at_zero(victim);
}

void Session::close_wounds(Fighter &f, int healed)
{
    f.hit_points = std::min(f.hit_points + healed, f.numbers.max_hit_points);
    if (f.condition == Condition::dying)
    {
        f.condition = Condition::unconscious;
        f.overkill = 0;
    }
    log({"{name} is healed.", {{"name", f.name}}});
}

bool Session::touch_hits(const Fighter &caster, const Fighter &target)
{
    const int natural = roll(20);
    auto modifiers = attack_modifiers(caster, target, game_);
    modifiers.add("Romance", love_modifier(caster, target));
    log_attack_roll(caster, target, natural, target.numbers.armor_class, modifiers);
    if (attack_hits(natural, caster.numbers.thac0, target.numbers.armor_class, modifiers.total))
    {
        return true;
    }
    log({"{attacker} misses {name}.", {{"attacker", caster.name}, {"name", target.name}}});
    return false;
}

std::optional<std::size_t> Session::loose_weapon(const Fighter &f) const
{
    constexpr std::uint8_t weapon_slot = 0;
    const auto held = held_now(f);
    const auto weapon =
        std::ranges::find_if(held,
                             [](const Held &item)
                             {
                                 return !item.gone && !item.conjured &&
                                        item.carried.item.readied() &&
                                        item.carried.item.cursed_raw == 0 &&
                                        item.carried.type.worn_location == weapon_slot;
                             });
    return weapon == held.end() ? std::nullopt
                                : std::optional(static_cast<std::size_t>(weapon - held.begin()));
}

void Session::bank_weapon(Fighter &loser, std::size_t at, Message message)
{
    toggle_readied(loser, at);
    loser.numbers.effects.push_back(
        {effect::baaz_banked_weapon, 0, static_cast<int>(at + 1), false});
    log(std::move(message));
}

// Killed outright, whatever its Hit Points.
void Session::kill(Fighter &victim, std::string_view message)
{
    if (victim.has(effect::aurak_invulnerable))
    {
        return;
    }
    victim.condition = Condition::dead;
    victim.hit_points = 0;
    victim.initiative = 0;
    log({std::string(message), {{"name", victim.name}}});
    end_effects_at_zero(victim);
    went_down(victim);
}

// Both claws hit: two rakes of 2d4 with the rear claws, then its actions end
// (cbtacts.pas, RearClawRake).
void Session::rake(Fighter &attacker, Fighter &victim)
{
    auto &rear = attacker.numbers.attacks[1];

    {
        const Restore<AttackForm> own{rear};
        rear = {rear.rate_per_two_rounds, 2, 4, rear.modifier};
        attacker.attacks_left = {0, 2};
        attacker.attack_phase = 1;
        log({"{attacker} rakes {name}.", {{"attacker", attacker.name}, {"name", victim.name}}});
        make_attack(attacker, victim, false);
    }

    attacker.attacks_left = {0, 0};
    end_actions(attacker);
}

// At its turn's start a creature holding a victim bites it from behind with
// 3d4, and a stirge drinks 1d4 from its victim; either spends its turn. A
// stirge that has drunk its fill lets go and flies off (effhndlr.pas, 74 and 75).
void Session::attached_turn(Fighter &f)
{
    // One engulfed suffocates when its count runs out (Curse, Suffocates).
    if (auto *air = f.find_effect(effect::suffocating); air && f.able() && --air->strength <= 0)
    {
        log({"{name} suffocates.", {{"name", f.name}}});
        f.remove(effect::suffocating);
        kill(f);
        return;
    }

    // A shambling mound crushes its engulfed victim with two blows of 2d8;
    // an owlbear squeezes its hugged one with one (Curse; its owlbear's
    // squeeze was never called, docs/CAMPAIGN-GUIDE.md, Bugs).
    // Gateway's owlbear squeezes with two (its BiteAndHold), its stirge
    // drinks with two blows of 1d4, and its squid squeezes with two of 1d2
    // (its 156 was never called, docs/CAMPAIGN-GUIDE.md, Bugs).
    struct Squeeze
    {
        int code, blows, sides;
    };

    for (const auto &[code, blows, sides] :
         {Squeeze{effect::engulfing, 2, 8}, Squeeze{effect::hugging, gateway() ? 2 : 1, 8},
          Squeeze{effect::drinking_blood, 2, 4}, Squeeze{effect::constricting, 2, 2}})
    {
        const auto *hold = f.find_effect(code);
        if (!hold)
        {
            continue;
        }
        auto *victim = find(static_cast<EntityId>(hold->strength));
        if (!f.able() || !victim || !victim->able())
        {
            release(f, code);
            continue;
        }
        auto &blow = f.numbers.attacks[0];

        {
            const Restore<AttackForm> own{blow};
            blow = {blow.rate_per_two_rounds, sides == 8 ? 2 : 1, sides, 0};
            f.attacks_left = {blows, 0};
            f.attack_phase = 0;
            make_attack(f, *victim, false);
        }

        end_actions(f);
        if (!victim->able())
        {
            release(f, code);
        }
        return;
    }
    // A Treasures kampfult crushes its victim for 5, a yeti squeezes for
    // 2d8, 4d5 or 6d4 (EffKampfultCrush, T20GrabHelper).
    if (const auto *hold = f.find_effect(effect::squeezing))
    {
        auto *victim = find(static_cast<EntityId>(hold->strength));
        if (!f.able() || !victim || !victim->able())
        {
            release(f, effect::squeezing);
            return;
        }
        const int damage = f.has(effect::crushes)     ? 5
                           : f.has(effect::grabs_6d4) ? roll_sum(6, 4)
                           : f.has(effect::grabs_4d5) ? roll_sum(4, 5)
                                                      : roll_sum(2, 8);
        log({"{attacker} squeezes {name} for {damage}.",
             {{"attacker", f.name}, {"name", victim->name}, {"damage", std::to_string(damage)}}});
        inflict(*victim, damage);
        end_actions(f);
        if (!victim->able())
        {
            release(f, effect::squeezing);
        }
        return;
    }
    if (const auto *hold = f.find_effect(effect::bite_hold))
    {
        auto *victim = find(static_cast<EntityId>(hold->strength));
        if (!f.able() || !victim || !victim->able())
        {
            release(f, effect::bite_hold);
        }
        else
        {
            auto &bite = f.numbers.attacks[0];

            {
                const Restore<AttackForm> own{bite};
                bite = {bite.rate_per_two_rounds, 3, 4, bite.modifier};
                f.attacks_left = {1, 0};
                f.attack_phase = 0;
                make_attack(f, *victim, true);
            }

            end_actions(f);
            if (!victim->able())
            {
                release(f, effect::bite_hold);
            }
        }
    }
    if (const auto *drain = f.find_effect(effect::blood_drain))
    {
        auto *victim = find(static_cast<EntityId>(drain->strength));
        if (!f.able() || !victim || !victim->able())
        {
            release(f, effect::blood_drain);
            return;
        }
        const int damage = roll(4);
        log({"{attacker} drinks {name}'s blood for {damage}.",
             {{"attacker", f.name}, {"name", victim->name}, {"damage", std::to_string(damage)}}});
        inflict(*victim, damage);
        end_actions(f);
        auto *left = f.find_effect(effect::blood_drain);
        if (left && victim->able() && left->minutes / 16 > damage)
        {
            left->minutes -= damage * 16;
            return;
        }
        release(f, effect::blood_drain);
        if (f.able() && victim->able())
        {
            f.turned = true;
        }
    }
}

// An attack on a helpless creature is one blow of its Hit Points and 5 more,
// which leaves it dying 5 below 0; the attacker's attacks are spent
// (cbtacts.pas, RollAttacks).
void Session::slay_helpless(Fighter &attacker, Fighter &defender)
{
    log({"{attacker} slays the helpless {name}.",
         {{"attacker", attacker.name}, {"name", defender.name}}});
    inflict(defender, defender.hit_points + 5);
    attacker.attacks_left = {0, 0};
    attacker.sweep_budget = 0;
    end_actions(attacker);
}

// A round is a minute: every creature's timed effects age by one, and those
// with a minute or less left end (fxengine.pas, the clock's advance).
void Session::age_effects()
{
    for (auto &f : fighters_)
    {
        auto &effects = f.numbers.effects;
        std::vector<Effect> ended;
        std::erase_if(effects,
                      [&ended](const Effect &e)
                      {
                          if (e.minutes == 1)
                          {
                              ended.push_back(e);
                          }
                          return e.minutes == 1;
                      });
        for (auto &e : effects)
        {
            e.minutes = e.minutes > 1 ? e.minutes - 1 : e.minutes;
        }
        for (const auto &e : ended)
        {
            expire(f, e);
        }
    }
}

// Whether Death Knights' and Dark Queen's Entangle or stunning hit holds it:
// its turn ends as it starts (effhndlr.pas, EffEndActions at TURN_START;
// effects.c, fx_entangled) and it strikes no one who leaves it. The other
// games' held still lose their movement alone.
bool Session::entangled(const Fighter &f) const
{
    return (game_ == GoldBoxGame::death_knights_of_krynn ||
            game_ == GoldBoxGame::dark_queen_of_krynn) &&
           f.has(effect::held_still);
}

// A month of mummy rot ends inside a fight (effhndlr.pas, EffMummyRot; the
// kit's and Dark Queen's effects.c, fx_rotting): it takes 2 Charisma, which
// comes off the sheet after the fight, and its last month its victim's life.
void Session::rot_a_month(Fighter &f, const Effect &ended)
{
    if (!f.able() && !f.downed())
    {
        return;
    }
    auto &effects = f.numbers.effects;
    if (auto *taken = f.find_effect(charisma_rotted))
    {
        taken->strength += rot_charisma_a_month;
    }
    else
    {
        effects.push_back({charisma_rotted, 0, rot_charisma_a_month, false});
    }
    const int one_month = mummy_rot_of(game_).month_strength;
    if (ended.strength / one_month > 1)
    {
        effects.push_back({ended.code, rot_month_minutes, ended.strength - one_month, true});
        return;
    }
    log({"{name} dies from disease.", {{"name", f.name}}});
    put_out_of_play(f, Condition::gone);
}

// The Manual of Bodily Health's study, training and hourly healing go on
// through a fight (effhndlr.pas, EffTrainStart, EffTrainManual and
// EffConRegeneration).
void Session::manual_moves_on(Fighter &f, int code)
{
    constexpr int lasting_strength = 255;
    auto &effects = f.numbers.effects;
    if (code == studying_manual)
    {
        effects.push_back({training_with_manual, manual_training_minutes, lasting_strength, true});
        return;
    }
    if (code == training_with_manual)
    {
        finish_manual(effects);
        return;
    }
    effects.push_back({constitution_heals, constitution_heals_minutes, lasting_strength, true});
    if (f.able())
    {
        f.hit_points = std::min(f.hit_points + 1, f.numbers.max_hit_points);
    }
}

// An effect whose time ran out, by its handler (effhndlr.pas): a troll's
// regeneration starts 3 rounds after its first wound; one fighting on past
// its death falls dead; a troll comes back with all its Hit Points when its
// square is free, or tries again a minute later.
void Session::expire(Fighter &f, const Effect &ended)
{
    switch (ended.code)
    {
    case cured_this_week:
        if (game_ == GoldBoxGame::unlimited_adventures)
        {
            const int level = level_in(f.numbers.class_levels, ClassSlot::paladin);
            renew_ua_cure_allowance(f.numbers.effects, level);
        }
        break;
    case dq_effect::green_fire:
        if (f.downed())
        {
            kill(f, "{name} is engulfed by green fire!");
        }
        else if (f.able() && f.hit_points < f.numbers.max_hit_points)
        {
            const int damage = dark_queen_green_fire_damage(roll(8), f.numbers.effects, random_);
            inflict(f, damage);
            if (f.hit_points <= 0)
            {
                kill(f, "{name} is engulfed by green fire!");
            }
            else
            {
                f.numbers.effects.push_back({dq_effect::green_fire, 1, 255, true});
            }
        }
        break;
    case dq_effect::spore_infection:
        kill(f, "{name} dies from disease.");
        break;
    case effect::rot:
    case dq_effect::rot_recovery:
        if (!f.able() && !f.downed())
        {
            break;
        }
        f.numbers.effects.push_back({ended.code, 14400, ended.strength, true});
        f.hit_points = std::min(f.hit_points + 1, f.numbers.max_hit_points);
        break;
    case effect::mummy_rot:
    case effect::kit_rotting:
        rot_a_month(f, ended);
        break;
    case studying_manual:
    case training_with_manual:
    case constitution_heals:
        if (game_ == GoldBoxGame::pool_of_radiance)
        {
            manual_moves_on(f, ended.code);
        }
        break;
    case effect::acid_pool_timer:
        std::erase_if(clouds_,
                      [&f](const Cloud &cloud)
                      {
                          return cloud.caster == f.id && cloud.kind == CloudKind::acid;
                      });
        log({"The acid drains away.", {}});
        break;
    case effect::aurak_transformation_timer:
        aurak_final_form(f, false);
        break;
    case effect::aurak_explosion:
        draconian_explosion(f, 3, true);
        break;
    case effect::delayed_blast:
        delayed_blast_goes_off(f, ended.strength);
        break;
    case effect::enlarged:
    case effect::strengthened:
        recount_strength(f);
        break;
    case 113:
        if (game_ == GoldBoxGame::dark_queen_of_krynn)
        {
            recount_strength(f);
        }
        break;
    case 342:
        // Fear ends: nothing forces it to flee and it is the player's again
        // (effhndlr.pas, EffFear, as the effect is removed; forced_quick).
        f.fleeing = f.turned = false;
        break;
    case effect::charm:
        // The kit calls the charm removal handler when its timer expires (fx_charm).
        if (kit())
        {
            f.side = f.own_side;
        }
        break;
    case 337:
        // Berserk ends: it is back on its own side.
        f.side = f.own_side;
        break;
    case effect::regenerating_soon:
        f.numbers.effects.push_back({effect::regeneration, 0, 0, false});
        break;
    case effect::fighting_on:
        if (f.able())
        {
            f.condition = Condition::dead;
            f.hit_points = 0;
            f.initiative = 0;
            log({"{name} falls dead.", {{"name", f.name}}});
        }
        break;
    case effect::slow_poison_tick:
        // Slow Poison costs a point every 10 minutes, never the last
        // (effhndlr.pas, EffSlowPoisonHit).
        if (f.hit_points > 1)
        {
            --f.hit_points;
        }
        f.numbers.effects.push_back({effect::slow_poison_tick, 10, 255, true});
        break;
    case effect::slow_poison:
        // Still poisoned when it wears off, it dies (EffSlowPoisonEnd).
        f.remove(effect::slow_poison_tick);
        if (f.has(effect::poisoned) && f.condition != Condition::dead)
        {
            log({"{name} dies from poison.", {{"name", f.name}}});
            kill(f);
        }
        break;
    case effect::revival:
        revive(f);
        break;
    case effect::stinking_cloud:
    case effect::cloudkill:
    case effect::blade_barrier:
    {
        // The caster's cloud of this kind and number clears (effhndlr.pas,
        // EffClearStinkingCloud; Curse's EffClearCloudkill).
        const auto kind = ended.code == effect::cloudkill       ? CloudKind::deadly
                          : ended.code == effect::blade_barrier ? CloudKind::blades
                                                                : CloudKind::stinking;
        const auto cloud = std::find_if(clouds_.begin(), clouds_.end(),
                                        [&](const Cloud &c)
                                        {
                                            return c.caster == f.id && c.kind == kind &&
                                                   c.index == ended.strength / 16;
                                        });
        if (cloud != clouds_.end())
        {
            clouds_.erase(cloud);
            log({"The air clears a little.", {}});
        }
        break;
    }
    case effect::troll_return:
        if (f.condition == Condition::okay)
        {
            break;
        }
        if (cell_free(f))
        {
            stand_up(f, f.numbers.max_hit_points, "{name} rises again.");
        }
        else
        {
            f.numbers.effects.push_back({effect::troll_return, 1, 0, true});
        }
        break;
    default:
        break;
    }
}

// At a fight's start (combatst.pas, COMBAT_START): the weather that slows it
// is told, which every fighter holds; one that fights on while
// down may stand; a mummy's fear grips its enemies once; displacement is
// ready; camouflage and a ring of invisibility hide; a dragon frightens.
void Session::combat_start()
{
    if (fighters_.front().has(effect::snowbound))
    {
        log({"Battle in snow! Movement restricted.", {}});
    }
    else if (fighters_.front().has(effect::rainbound))
    {
        log({"Battle in rain! Movement restricted.", {}});
    }
    bool feared = false;
    for (auto &f : fighters_)
    {
        if (!summoning_ground_.empty() && f.arrival_round == gated_reserve_round)
        {
            continue;
        }
        // Native raw151 has a registered handler but no resident trigger;
        // keep its inherent metadata instead of starting the older game's counter.
        if (champions() && game_ != GoldBoxGame::dark_queen_of_krynn)
        {
            if (auto *power = f.find_effect(effect::aurak_energy))
            {
                power->strength = 3;
            }
        }
        // What its lasting effects make of its Strength (a Strength spell cast
        // in camp, a disease's wasting).
        if (f.has(effect::enlarged) || f.has(effect::strengthened) ||
            f.has(effect::strength_wasted))
        {
            recount_strength(f);
        }
        // Curse's alias starts every fight invisible (add_affect_19).
        if (f.has(338) && !f.has(effect::invisible))
        {
            f.numbers.effects.push_back({effect::invisible, 255, 255, false});
        }
        // Gateway's fight start fires neither (its condition 8).
        if (f.has(effect::fights_while_down) && !gateway())
        {
            went_down(f);
        }
        if (f.has(effect::mummy_fear) && !feared)
        {
            feared = true;
            // The first mummy's fear is the only one: every mummy loses its own.
            for (auto &other : fighters_)
            {
                other.remove(effect::mummy_fear);
            }
            const auto enemies = std::count_if(fighters_.begin(), fighters_.end(),
                                               [&f](const Fighter &other)
                                               {
                                                   return other.side != f.side;
                                               });
            for (auto &other : fighters_)
            {
                if (other.side == f.side || !other.able())
                {
                    continue;
                }
                // Paralysis by fear: saved against with +1 for a side of 6
                // or more and +2 for a human; immunity to paralysis spares
                // (effhndlr.pas, EffMummyFear).
                const int modifier = (enemies >= 6 ? 1 : 0) + (other.numbers.race == 7 ? 2 : 0);
                if (other.has(109) || other.has(111) || other.has(125) ||
                    saving_throw(other, Save::paralysis_poison_death, modifier))
                {
                    log({"{name} is unaffected.", {{"name", other.name}}});
                    continue;
                }
                other.numbers.effects.push_back({effect::paralysis, roll(4), 12, false});
                log({"{name} is paralyzed with fear.", {{"name", other.name}}});
            }
        }
        if (auto *displacement = f.find_effect(effect::displacement))
        {
            displacement->strength &= ~effect::displaced;
        }
        if (f.has(effect::camouflage) && roll(100) <= 95)
        {
            f.numbers.effects.push_back({effect::invisible, 1, 12, false});
        }
        // A ring of invisibility hides its wearer for the round (effhndlr.pas,
        // EffRenewInvisibility): Secret's Dreadlord starts every fight unseen.
        // Gateway's ring first hides at the round's end.
        if (f.has(effect::renew_invisibility) && !gateway())
        {
            f.numbers.effects.push_back({effect::invisible, 1, 12, false});
        }
        if (champions() && f.has(effect::champions_dragon_fear) && f.able())
        {
            for (auto &other : fighters_)
            {
                if (other.side == f.side || !other.able() || other.has(effect::fearless) ||
                    other.has(effect::fear) || other.has(effect::champions_afraid))
                {
                    continue;
                }
                if (other.numbers.level <= 3)
                {
                    if (add_with_message(other, {effect::fear, 0, 255, true}, false, false, 0,
                                         f.numbers.level, game_spell(184)))
                    {
                        other.turned = true;
                    }
                }
                else if (!saving_throw(other, Save::spell, 0, &f))
                {
                    other.numbers.effects.push_back({effect::champions_afraid, 0, 255, false});
                    log({"{name} is afraid.", {{"name", other.name}}});
                }
            }
        }
        // A Secret dragon's fear grips the weaker of its enemies (EffDragonFear).
        if (f.has(effect::dragon_fear) && f.able())
        {
            dragon_fear(f);
        }
        // A Pools of Darkness dragon's, tried by both of the original's
        // conditions of a fight's start (combatst.pas, CombatStart, and
        // combat.pas, CombatMain), so one that saves once faces it again.
        if (f.has(effect::darkness_dragon_fear) && f.able())
        {
            darkness_dragon_fear(f);
            darkness_dragon_fear(f);
        }
        if (frightening_surprise_ && f.has(effect::frightens_on_surprise))
        {
            frighten_on_surprise(f);
        }
    }
}

// A Treasures yeti's fear when it surprises (effhndlr.pas, EffFrightenAura,
// as a fight starts with the script's cell 54h set): each able enemy that
// fails a save against petrification, unless afraid already, is frightened
// and flees.
void Session::frighten_on_surprise(const Fighter &yeti)
{
    for (auto &f : fighters_)
    {
        if (f.side == yeti.side || !f.able() ||
            saving_throw(f, Save::petrification_polymorph, 0, &yeti) || f.has(effect::fear))
        {
            continue;
        }
        f.numbers.effects.push_back({effect::fear, 2, 255, true});
        f.turned = true;
        log({"{name} is frightened.", {{"name", f.name}}});
    }
}

// At a round's end, after effects age (combat.pas, EndOfRound): regeneration
// heals 3; camouflage hides again, 95 times in 100, and a ring of invisibility
// every time; displacement is ready for the next round.
void Session::round_end_effects()
{
    for (auto &f : fighters_)
    {
        if (f.has(effect::regeneration))
        {
            f.hit_points = std::min(f.hit_points + 3, f.numbers.max_hit_points);
        }
        // Gateway's Vaalgamon regenerates 1 (EffRegenerateOne).
        const bool native_regeneration =
            game_ != GoldBoxGame::dark_queen_of_krynn ||
            std::ranges::any_of(fighters_,
                                [](const Fighter &other)
                                {
                                    return other.side == rules::Side::opposition && other.able();
                                });
        if (f.has(effect::regenerates_one) && native_regeneration &&
            f.hit_points < f.numbers.max_hit_points)
        {
            f.hit_points = std::min(f.hit_points + 1, f.numbers.max_hit_points);
        }
        if (f.has(effect::camouflage) && roll(100) <= 95)
        {
            f.numbers.effects.push_back({effect::invisible, 1, 12, false});
        }
        if (f.has(effect::renew_invisibility))
        {
            f.numbers.effects.push_back({effect::invisible, 1, 12, false});
        }
        if (auto *displacement = f.find_effect(effect::displacement))
        {
            displacement->strength &= ~effect::displaced;
        }
    }
}

// A creature just gone down (fxengine.pas, HIT_POINTS_ZERO): one that fights
// on while down stands again, dying less than 6 below 0 or unconscious, with
// 6 less its wounds, for 1d4+1 rounds; a troll downed by anything but fire or
// acid (any weapon but a flame tongue) comes back in 3d6 rounds (EffTrollBurn).
void Session::went_down(Fighter &f, int element)
{
    if (f.has(dq_effect::spore_burst))
    {
        f.remove(dq_effect::spore_burst);
        if (!f.has(2194))
        {
            log({"{name} explodes.", {{"name", f.name}}});
            for (const auto id : within(f.cell, 2))
            {
                auto &other = *find(id);
                if (other.id == f.id || !other.able() || other.has(2183))
                {
                    continue;
                }
                const bool saved = saving_throw(other, Save::rod_staff_wand, 0, &f);
                const int damage = roll_sum(6, 6);
                nonweapon_damage(other, damage, 2, saved, 0, 0, 0, false);
            }
        }
    }
    if (f.has(dq_effect::ice_explosion))
    {
        f.remove(dq_effect::ice_explosion);
        log({"{name} explodes.", {{"name", f.name}}});
        const int damage = roll(10) + roll(10) + roll(10);
        for (const auto id : within(f.cell, 2))
        {
            auto &other = *find(id);
            if (other.id != f.id && other.able())
            {
                nonweapon_damage(other, damage, 0, false, 8, 12, 187, false);
            }
        }
    }
    if (f.has(dq_effect::meteor_explosion))
    {
        f.remove(dq_effect::meteor_explosion);
        log({"{name} explodes.", {{"name", f.name}}});
        cast_meteor_swarm(f, 12, f.cell);
    }

    if (champions())
    {
        if (f.has(effect::baaz_disarm))
        {
            auto *attacker = find(striker_);
            if (attacker && attacker->record && distance(*attacker, f) <= 1 &&
                roll(20) >= attacker->record->current_abilities.dexterity - 3)
            {
                if (const auto weapon = loose_weapon(*attacker))
                {
                    bank_weapon(*attacker, *weapon,
                                {"{name} loses a weapon in the Baaz's stone body.",
                                 {{"name", attacker->name}}});
                }
            }
        }
        if (f.has(effect::kapak_acid))
        {
            f.remove(effect::kapak_acid);
            Cloud pool;
            pool.caster = f.id;
            pool.corner = f.cell;
            pool.covers[0] = true;
            pool.kind = CloudKind::acid;
            clouds_.push_back(pool);
            put_out_of_play(f, Condition::gone);
            f.numbers.effects.push_back({effect::acid_pool_timer, roll(6), 0, true});
            log({"{name} dissolves into acid.", {{"name", f.name}}});
            return;
        }
        if (f.has(effect::aurak_madness))
        {
            f.remove(effect::aurak_madness);
            stand_up(f, 20, "{name} rises in a frenzy.");
            f.numbers.spells.clear();
            f.numbers.effects.push_back({effect::aurak_transformation, 0, 255, false});
            f.numbers.effects.push_back({effect::aurak_immolation, 0, 255, false});
            f.numbers.effects.push_back({effect::aurak_combat_bonus, 0, 255, false});
            f.numbers.effects.push_back({effect::aurak_transformation_timer, 6, 255, true});
            return;
        }
        if (f.has(effect::aurak_transformation))
        {
            aurak_final_form(f, true);
            return;
        }
        if (f.has(effect::bozak_explosion))
        {
            draconian_explosion(f, 1, false);
            return;
        }
    }
    if (f.has(effect::fights_while_down) &&
        ((f.condition == Condition::dying && f.overkill < 6) ||
         f.condition == Condition::unconscious) &&
        cell_free(f))
    {
        const int hit_points = f.condition == Condition::dying ? 6 - f.overkill : 6;
        f.remove(effect::fights_while_down);
        stand_up(f, hit_points, "{name} gets back up.");
        f.numbers.effects.push_back({effect::fighting_on, roll(4) + 1, 0, true});
        return;
    }
    constexpr int fire = 0x01, acid = 0x10;
    if (f.has(effect::troll_burn) && !f.able() && !f.has(effect::troll_return) &&
        (element & (fire | acid)) == 0)
    {
        f.numbers.effects.push_back({effect::troll_return, roll(6) + roll(6) + roll(6), 0, true});
    }
}

// magic.pas and spellfx.c walk the roster from its head, looking north then
// clockwise around each anchor. At the end they try the caster once more.
void Session::summon_reserves(Fighter &caster)
{
    auto reserve = std::ranges::find(fighters_, gated_reserve_round, &Fighter::arrival_round);
    int placed = 0;
    const auto try_anchor = [&](Cell anchor)
    {
        for (unsigned dir = 0; dir < 8 && placed < 2 && reserve != fighters_.end() &&
                               reserve->arrival_round == gated_reserve_round;
             ++dir)
        {
            const Cell cell{anchor.x + step_x[dir], anchor.y + step_y[dir]};
            if (!board_->contains(cell) ||
                !summoning_ground_[static_cast<std::size_t>(cell.y * board_->width + cell.x)])
            {
                continue;
            }
            const auto before = reserve->cell;
            reserve->cell = cell;
            const bool fits = std::ranges::all_of(
                squares_of(*reserve),
                [&](Cell square)
                {
                    return board_->contains(square) && !rules::blocks_movement(board_->at(square));
                });
            if (!fits || !cell_free(*reserve))
            {
                reserve->cell = before;
                continue;
            }
            reserve->side = reserve->own_side = caster.side;
            reserve->arrival_round = 0;
            stand_up(*reserve, reserve->numbers.max_hit_points, "{name} gates in.");
            ++reserve;
            ++placed;
        }
    };
    if (!summoning_ground_.empty() && reserve != fighters_.end())
    {
        for (const auto &anchor : fighters_)
        {
            if (anchor.arrival_round == gated_reserve_round || placed == 2 ||
                reserve == fighters_.end() || reserve->arrival_round != gated_reserve_round)
            {
                break;
            }
            try_anchor(anchor.cell);
        }
        if (placed < 2)
        {
            try_anchor(caster.cell);
        }
    }
    if (!placed)
    {
        log({"{name}'s summons is not answered.", {{"name", caster.name}}});
    }
}

bool Session::cell_free(const Fighter &f) const
{
    const auto mine = squares_of(f);
    return std::none_of(fighters_.begin(), fighters_.end(),
                        [&](const Fighter &other)
                        {
                            if (other.id == f.id || other.condition == Condition::dead ||
                                other.condition == Condition::fled ||
                                other.condition == Condition::surrendered ||
                                other.condition == Condition::gone ||
                                (!downed_monsters_block() &&
                                 game_ == GoldBoxGame::pool_of_radiance &&
                                 other.side == Side::opposition && other.downed()))
                            {
                                return false;
                            }
                            const auto theirs = squares_of(other);
                            return std::any_of(mine.begin(), mine.end(),
                                               [&theirs](Cell c)
                                               {
                                                   return std::find(theirs.begin(), theirs.end(),
                                                                    c) != theirs.end();
                                               });
                        });
}

// Back on its feet, without turns this round (its initiative is spent).
void Session::stand_up(Fighter &f, int hit_points, std::string_view message)
{
    f.condition = Condition::okay;
    f.hit_points = hit_points;
    f.overkill = 0;
    f.initiative = 0;
    log({std::string(message), {{"name", f.name}}});
}

namespace
{
// Whether one that blinks is out of reach: in Pool of Radiance before it has
// acted this round, in every later game once it has (effhndlr.pas,
// EffBlinking). The later games' creatures bring their own effect, 237.
bool blinked_out(const Fighter &f, GoldBoxGame game)
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return f.has(effect::blink) && f.initiative > 0;
    }
    return (f.has(effect::blink) || f.has(237)) && f.initiative <= 0;
}
} // namespace

// Whether the attacker may single out the target (cbtacts.pas, CanTarget): not
// an invisible one unless it sees the invisible, not one that has blinked out,
// and nothing that holds up a mirror or holy symbol to a gazing monster.
bool can_target(const Fighter &attacker, const Fighter &target, GoldBoxGame game)
{
    if (target.has(effect::invisible) && !attacker.has(effect::see_invisible))
    {
        return false;
    }
    if (blinked_out(target, game))
    {
        return false;
    }
    // Invisibility to animals: an animal that cannot see the invisible
    // cannot single it out (Curse, AffectInvisToAnimals).
    if (animal_invisibility_penalty(attacker, target, game) &&
        (game == GoldBoxGame::secret_of_the_silver_blades ||
         ((game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier) &&
          !attacker.has(effect::see_invisible))))
    {
        return false;
    }
    // Dust of Disappearance hides it even from one that sees the invisible
    // (effhndlr.pas, EffDustDisappear).
    if (target.has(effect::dust))
    {
        return false;
    }
    return !(attacker.has(effect::gaze_block) && target.numbers.wards_gaze);
}

// An attack roll a defender turns aside, even a natural 20 (fxengine.pas,
// ATTACK_ROLL_DEF): one that has blinked out, and a displaced one the first
// attack each round. The original readied
// displacement only at the fight's start, so it turned aside one attack a
// fight; once a round here, as its own notes say (an obvious bug, fixed).
bool Session::turned_aside(Fighter &defender)
{
    if (blinked_out(defender, game_))
    {
        return true;
    }
    auto *displacement = defender.find_effect(effect::displacement);
    if (displacement && (displacement->strength & effect::displaced) == 0)
    {
        displacement->strength |= effect::displaced;
        return true;
    }
    return false;
}

// Pools of Darkness's Kalistes strikes the first six attacks of each attack
// she makes with six weapons in turn (effhndlr.pas, EffMultiAttackNewWeapons): each
// blow does its weapon's dice, 4 more and her Strength's bonus, in place of
// what her record's dice did, and names the weapon. Her further attacks, and
// any of her second form, keep their damage, as the original's count of first
// attacks picks no weapon for them.
int Session::six_weapons_blow(const Fighter &attacker, int primary_attacks, int damage)
{
    struct Weapon
    {
        int dice, sides;
        std::string_view name;
    };

    static constexpr std::array<Weapon, 6> weapons{{{1, 10, "Two-Handed Sword +4"},
                                                    {2, 4, "Bastard Sword +4"},
                                                    {1, 8, "Long Sword +4"},
                                                    {1, 8, "Scimitar +4"},
                                                    {1, 4, "Dagger +4"},
                                                    {1, 6, "Spear +4"}}};
    if (primary_attacks < 1 || primary_attacks > static_cast<int>(weapons.size()))
    {
        return damage;
    }
    const auto &weapon = weapons[static_cast<std::size_t>(primary_attacks - 1)];
    int blow =
        4 + strength_damage_bonus(attacker.numbers.strength, attacker.numbers.exceptional_strength);
    for (int die = 0; die < weapon.dice; ++die)
    {
        blow += roll(weapon.sides);
    }
    log({"{attacker} strikes with a {weapon}.",
         {{"attacker", attacker.name}, {"weapon", std::string(weapon.name)}}});
    return std::max(blow, 0);
}

// What the defender's effects make of a weapon's damage, in the original's
// order (effhndlr.pas, WEAPON_DAMAGE_DEFENDER): evading missiles and boulders
// from afar, a troll's regeneration beginning, halving by weapon class or
// magic, weapons that cannot harm it, and oil or holy water.
int Session::weapon_damage_defenses(Fighter &attacker, Fighter &defender, int damage, int phase,
                                    int primary_attacks, int &primary_hits)
{
    if (attacker.has(dq_effect::green_fire_touch) &&
        !saving_throw(defender, Save::spell, 0, &attacker) && !defender.has(dq_effect::green_fire))
    {
        defender.numbers.effects.push_back({dq_effect::green_fire, 1, 255, true});
        log({"{name} is turning to green fire!", {{"name", defender.name}}});
    }
    if (defender.has(dq_effect::anemone_acid) && distance(attacker, defender) <= 1 && damage <= 15)
    {
        log({"{name} is squirted by anemone's acid!", {{"name", attacker.name}}});
        nonweapon_damage(attacker, roll(4) + roll(4) + roll(4), 0, false, 256, 0, 0, false);
    }
    const auto &striker = attacker.numbers.striker;
    const int plus = striker ? striker->plus : 0;
    const bool silver = striker && striker->silver;
    const int weapon_class = striker ? striker->weapon_class : 0;
    const bool piercing = (weapon_class & 0x01) != 0, bludgeoning = (weapon_class & 0x80) != 0;
    const auto evades = [&](int chance)
    {
        if (distance(attacker, defender) <= 1 || roll(100) > chance)
        {
            return false;
        }
        log({"{name} avoids it.", {{"name", defender.name}}});
        // The original took the hit from the primary attacks' count whatever
        // attack it was, wrapping below 0 (an obvious bug, fixed).
        if (phase == 0 && primary_hits > 0)
        {
            --primary_hits;
        }
        return true;
    };
    if (attacker.has(dq_effect::underwater_weapons) && !attacker.has(2150) && striker)
    {
        damage = attacker.numbers.missile ? 0
                 : weapon_class != 0 ? std::min(damage, attacker.numbers.attacks[0].modifier + 1)
                                     : damage;
    }
    // A hoopak's effect sets its blow: 1d6+2 and the Strength bonus beside its
    // target, 1d4+1 from afar, and its plus (Krynn's effhndlr.pas,
    // EffSetAttackDamage; Dark Queen's fxcombat.c, fx_fixed_dice_attack).
    if (strikes_with_hoopak(attacker))
    {
        damage = plus + (distance(attacker, defender) < 2
                             ? roll(6) + 2 +
                                   strength_damage_bonus(attacker.numbers.strength,
                                                         attacker.numbers.exceptional_strength)
                             : roll(4) + 1);
    }
    // A black pudding's acid spends the blow on the armor it eats (the kit's
    // 186), as the attacker's effects come before the defender's.
    if (attacker.has(effect::eats_armor) && eat_armor(attacker, defender))
    {
        damage = 0;
    }
    // Curse's rakshasa (its effect 130) struck by a banishing quarrel is gone
    // for good (effhndlr.pas, EffBanishByWeapon).
    constexpr int banished_by_quarrel = 330;
    if (defender.has(banished_by_quarrel) && striker && striker->banishing)
    {
        log({"{name} is banished.", {{"name", defender.name}}});
        put_out_of_play(defender, Condition::gone);
        return 0;
    }
    // Pools of Darkness's rakshasa struck by a blessed bolt is slain
    // (effhndlr.pas, EffBlessedBoltKills), as the kit's by its quarrel of
    // slaying (effects.c, fx_slain_by_type).
    if (defender.has(effect::slain_by_blessed_bolt) && striker && striker->blessed_bolt)
    {
        kill(defender, "{name} is slain.");
        return 0;
    }
    // Ray of Enfeeblement takes a quarter of the attacker's damage (effhndlr.pas, EffEnfeeble).
    if (attacker.has(effect::enfeebled))
    {
        damage -= damage / 4;
    }
    if (attacker.has(dq_effect::disruption))
    {
        if (defender.numbers.traits & dq_effect::disruption_double_trait)
        {
            damage *= 2;
        }
        else if ((defender.has(dq_effect::disintegrating_ray) && roll(2) == 1) ||
                 defender.numbers.undead_level > 0)
        {
            log({"{name} is disrupted.", {{"name", defender.name}}});
            put_out_of_play(defender, Condition::gone);
            return 0;
        }
    }
    if (attacker.has(dq_effect::dragon_slayer) &&
        (defender.numbers.traits & champions_dragon_trait))
    {
        damage = defender.has(504)
                     ? damage + 6
                     : roll(12) + roll(12) + roll(12) + 6 +
                           strength_damage_bonus(attacker.numbers.strength,
                                                 attacker.numbers.exceptional_strength);
    }
    // A dragon slayer's blow at a dragon is three times one d12, 4 and the
    // Strength bonus, whatever the weapon's own (EffDragonSlayer).
    if (slays_dragon(attacker, defender))
    {
        damage =
            3 * roll(12) + 4 +
            strength_damage_bonus(attacker.numbers.strength, attacker.numbers.exceptional_strength);
    }
    damage += creature_type_bonus(attacker, defender) + undead_bane_bonus(attacker, defender);
    if (champions())
    {
        const bool dragon = (defender.numbers.traits & champions_dragon_trait) != 0;
        if (dragon && attacker.has(effect::dragonlance))
        {
            damage = attacker.hit_points;
        }
        if (attacker.has(effect::reptile_bane) &&
            (defender.numbers.traits & champions_reptile_trait))
        {
            damage += 3;
        }
        // Champions' mace disrupts the undead its flag names and strikes others
        // it names twice as hard; Death Knights' strikes all it names so, and
        // disrupts every other undead (effhndlr.pas, EffDisruption).
        if (attacker.has(effect::mace_disruption))
        {
            const bool named = (defender.numbers.traits & trait::unliving) != 0;
            const bool undead = defender.numbers.undead_level > 0;
            const bool champions_mace = game_ == GoldBoxGame::champions_of_krynn;
            if (undead && named == champions_mace)
            {
                log({"{name} is disrupted.", {{"name", defender.name}}});
                put_out_of_play(defender, Condition::gone);
                return 0;
            }
            damage *= named ? 2 : 1;
        }
    }
    // Pools of Darkness's dragon fear takes 2 from a blow (EffDragonFeared).
    if (attacker.has(effect::dragon_feared))
    {
        damage = std::max(damage - 2, 0);
    }
    if (attacker.has(dkk_effect::smoked))
    {
        damage = std::max(0, damage - 2);
    }
    if (attacker.has(effect::six_weapons))
    {
        damage = six_weapons_blow(attacker, primary_attacks, damage);
    }
    // Mirror images take blows too, as the manual says; the original let them
    // take only a spell's (an obvious bug, fixed).
    if (mirror_absorbs(defender))
    {
        damage = 0;
    }
    if (defender.has(104) && attacker.numbers.weapon_type >= 0 && evades(60))
    {
        damage = 0;
    }
    // Protection from Normal Missiles: no harm from a mundane weapon from afar
    // (effhndlr.pas, EffProtNormalMissiles).
    if (defender.has(effect::missile_protection) && striker && plus == 0 &&
        attacker.numbers.weapon_type >= 0 && evades(100))
    {
        damage = 0;
    }
    const int boulder = attacker.numbers.weapon_type;
    if (defender.has(120) && (boulder == 87 || boulder == 88) && evades(50))
    {
        damage = 0;
    }
    if (defender.has(effect::troll_heal) && !defender.has(effect::regeneration) &&
        !defender.has(effect::regenerating_soon))
    {
        defender.numbers.effects.push_back({effect::regenerating_soon, 3, 0, true});
    }
    if (defender.has(115) && striker && (weapon_class == 0 || piercing))
    {
        damage /= 2;
    }
    if (defender.has(116) && plus > 0)
    {
        damage /= 2;
    }
    // Gateway's option has its stone golem need a weapon of +2 or better.
    const bool too_weak = gateway_golem_needs_plus_two(defender) ? plus < 2 : plus == 0;
    if (defender.has(119) && too_weak && (attacker.numbers.race > 0 || attacker.numbers.level < 4))
    {
        damage = 0;
    }
    // Secret's: an iron golem takes harm only from a weapon of +3 or better,
    // and a giant slug none from a bludgeoning one (effhndlr.pas,
    // EffNeedMagicWeapon and EffHalfBash, in its reconstruction).
    if (defender.has(dkk_effect::needs_plus_three) && (!striker || plus < 3) &&
        (attacker.numbers.race > 0 || attacker.numbers.level < 4))
    {
        damage = 0;
    }
    if (defender.has(effect::needs_plus_three) && (!striker || plus < 3))
    {
        damage = 0;
    }
    if (defender.has(effect::bashing_proof) && striker && bludgeoning)
    {
        damage = 0;
    }
    // Pools of Darkness's crushing weapon does half (effhndlr.pas,
    // EffHalfDmgCrush); its weapons below +3 and +4 and its need of a +2
    // weapon are the kit's, below (EffLuckStone, EffHalfDmgWeaponLt3,
    // EffNeedPlus2).
    if (defender.has(effect::halves_crushing) && striker && bludgeoning)
    {
        damage /= 2;
    }
    // The kit's (effects.c): a weapon below +3 or +4 does half (80, 81); one
    // below +2 nothing, nor a creature's bare blows unless a monster's of 7
    // Hit Dice or more (125); and a black pudding takes nothing from any
    // blow (193).
    if (defender.has(effect::halved_below_plus_three) && striker && plus < 3)
    {
        damage /= 2;
    }
    if (defender.has(effect::halved_below_plus_four) && striker && plus < 4)
    {
        damage /= 2;
    }
    // A Fire Shield returns twice the damage of an adjacent weapon as
    // magic, before the blow lands (effhndlr.pas, EffZapAttacker).
    // A returned magical hit is not another weapon attack, so shields
    // cannot recursively return one another's retaliation.
    if (defender.has(effect::retaliating_shield) && damage > 0 && distance(attacker, defender) < 2)
    {
        const int returned = damage > std::numeric_limits<int>::max() / 2
                                 ? std::numeric_limits<int>::max()
                                 : damage * 2;
        log({"{name}'s Fire Shield strikes {attacker}.",
             {{"name", defender.name}, {"attacker", attacker.name}}});
        nonweapon_damage(attacker, returned, 0, false, 8, 0, 0, false);
    }
    // The kit's need of a weapon of +n (fx_need_plus): one below it does
    // nothing, nor bare blows but a monster's of (n - 1) * 2 + 5 Hit Dice or
    // more: +1 (103), +2 (125), +3 (60).
    const auto turns_aside = [&](int needed)
    {
        const bool strong_monster =
            attacker.numbers.race == 0 && attacker.numbers.level >= (needed - 1) * 2 + 5;
        return striker ? plus < needed : !strong_monster;
    };
    if ((defender.has(effect::needs_plus_one) && turns_aside(1)) ||
        (defender.has(effect::needs_plus_two) && turns_aside(2)) ||
        (defender.has(effect::needs_plus_three_kit) && turns_aside(3)))
    {
        damage = 0;
    }
    if (defender.has(effect::blow_proof))
    {
        damage = 0;
    }
    if (defender.has(dq_effect::mundane_blows_fail) && distance(attacker, defender) <= 1 &&
        (!striker || plus == 0))
    {
        damage = 0;
    }
    // A Treasures stone golem, while stone, takes nothing from a weapon
    // below +2 (EffSlowAura, LimitDamageByResistance).
    if (const auto *golem = defender.find_effect(effect::stone_golem);
        golem && golem->strength == effect::golem_stone && turns_aside(2))
    {
        damage = 0;
    }
    if (defender.has(123))
    {
        damage = plus > 0 ? damage : silver ? damage / 2 : 0;
    }
    if (defender.has(96) && plus == 0 && !silver)
    {
        damage = 0;
    }
    if (defender.has(94) && striker && (piercing || bludgeoning))
    {
        damage /= 2;
    }
    // Curse's defenses (ovr013): normal weapons do nothing and +1 or +2
    // half (260); every blow does half (281); a piercing one 1 (285).
    // Gateway's holy water harms such a mummy in full (its
    // EffRequirePlusThreeWeapon).
    const bool holy_water_blow = gateway() && attacker.numbers.weapon_type == 85;
    if (defender.has(260) && !holy_water_blow)
    {
        damage = plus == 0 ? 0 : plus < 3 ? damage / 2 : damage;
    }
    if (defender.has(281))
    {
        damage /= 2;
    }
    // Gateway's and Treasures' weapons of Icewind Dale and of stonecutting do
    // double to the creatures they bane, and their glacier armor turns half a
    // fire creature's blow (EffVulnerableToIcewindDale,
    // EffVulnerableToStonecutting, EffGlacierArmor): name words 144, 250 and
    // 137 in Gateway, 127, 129 and 128 in Treasures.
    const bool frontier = gateway() || treasures();
    if (frontier && defender.has(effect::icewind_dale_harms) &&
        weapon_named(attacker, gateway() ? 144 : 127))
    {
        damage *= 2;
    }
    if (frontier && defender.has(effect::stonecutting_harms) &&
        weapon_named(attacker, gateway() ? 250 : 129))
    {
        damage *= 2;
    }
    if (frontier && attacker.has(effect::glacier_halves) &&
        armor_named(defender, gateway() ? 137 : 128))
    {
        damage /= 2;
    }
    // A Treasures stone guardian takes a quarter from an edge or a point,
    // and nothing from a weapon whose type may be thrown, even one swung
    // (EffResistItemTypes). The original reads that type of no item for a
    // bare blow (Bugs).
    if (defender.has(effect::quarter_from_edges) && striker && weapon_class <= 1)
    {
        damage /= 4;
    }
    if (defender.has(effect::quarter_from_edges) && striker && striker->thrown)
    {
        damage = 0;
    }
    if (defender.has(285) && weapon_class == 1)
    {
        damage = std::min(damage, 1);
    }
    // A ranger adds its level against giants (Curse, AffectRangerVsGiant); in
    // Secret and Pools of Darkness against the creatures its flags name, and
    // in the kit those its monster types do, from next to them
    // (EffRangerDamageBonus; the kit's effects.c, 105). Gateway and the EGA
    // Krynn games use bit 08h at any distance (EffRangerDamageBonus).
    const auto game = game_;
    const bool flag_at_any_range = gateway() || game == GoldBoxGame::champions_of_krynn ||
                                   game == GoldBoxGame::death_knights_of_krynn;
    const bool ranger_foe =
        secret_engine() || kit() || game_ == GoldBoxGame::dark_queen_of_krynn
            ? (defender.numbers.traits & trait::ranger_foe) && adjacent(attacker, defender)
        : flag_at_any_range ? (defender.numbers.traits & trait::ranger_foe) != 0
                            : (defender.numbers.kin & kin::giant) != 0;
    if (attacker.has(334) && ranger_foe && damage > 0)
    {
        damage += level_in(attacker.numbers.class_levels, ClassSlot::ranger);
    }
    // A salamander's heat adds 1d6 unless the target resists fire (303).
    if (attacker.has(303) && damage > 0 && !defender.has(effect::resist_fire) &&
        !defender.has(254) && !defender.has(61) && !defender.has(effect::fire_resistance_ring))
    {
        damage += roll(6);
    }
    // A flask of oil burns a mummy for 3d8; holy water burns the undead for 1d6+1.
    if (defender.has(122) && attacker.numbers.weapon_type == 86)
    {
        damage = roll(8) + roll(8) + roll(8);
    }
    // The kit's holy water is its item type 36h (effects.c,
    // fx_weapon_type36_damage).
    const int holy_water = kit() ? 0x36 : 85;
    if (defender.has(117) && attacker.numbers.weapon_type == holy_water)
    {
        damage = roll(6) + 1;
    }
    if (defender.has(dq_effect::disarming_body) && attacker.record &&
        distance(attacker, defender) <= 1 && damage > 0 && damage % 3 == 0 &&
        roll(20) >= attacker.record->current_abilities.dexterity - 3)
    {
        const auto weapon = loose_weapon(attacker);
        const auto held = held_now(attacker);
        if (weapon && !(held[*weapon].carried.item.type == 6 &&
                        held[*weapon].carried.item.name_components[2] == 121))
        {
            bank_weapon(attacker, *weapon, {"{name} loses a weapon.", {{"name", attacker.name}}});
        }
    }
    return damage;
}

// A black pudding's blow eats into the armor its target has readied (the
// kit's effects.c, 186): a plus at a time, banded and plate mail (the kit's
// item types 23h and 24h) to -1 and other armor to 0, then dissolves it.
// Whether there was armor to eat, which takes the blow's harm.
bool Session::eat_armor(const Fighter &pudding, Fighter &target)
{
    constexpr std::uint8_t armor_slot = 2, banded_mail = 0x23, plate_mail = 0x24;
    if (!target.record)
    {
        return false;
    }
    const auto before = held_now(target);
    auto after = before;
    bool eaten = false;
    for (auto &held : after)
    {
        auto &armor = held.carried.item;
        if (held.gone || !armor.readied() || held.carried.type.worn_location != armor_slot)
        {
            continue;
        }
        eaten = true;
        const int lowest = armor.type == banded_mail || armor.type == plate_mail ? -1 : 0;
        if (armor.magic_bonus > lowest)
        {
            --armor.magic_bonus;
            armor.raw[50] = static_cast<std::uint8_t>(armor.magic_bonus);
            log({"{name} is dissolving {target}'s armor!",
                 {{"name", pudding.name}, {"target", target.name}}});
        }
        else
        {
            held.gone = true;
            log({"{name} dissolves {target}'s armor!",
                 {{"name", pudding.name}, {"target", target.name}}});
        }
    }
    if (eaten)
    {
        rework_gear(target, before, std::move(after));
        if (!target.has(effect::armor_eaten))
        {
            target.numbers.effects.push_back({effect::armor_eaten, 0, 0, false});
        }
    }
    return eaten;
}

// A saving throw (fxengine.pas, RollSavingThrow): its natural roll
// (save_die), judged by saves_with.
bool Session::saving_throw(const Fighter &f, Save save, int modifier, const Fighter *caster,
                           int element)
{
    auto dice = fight_dice();
    const int natural = save_die(f, dice);
    int bonus = 0;
    const bool saved = saves_with(f, natural, save, modifier, caster, element, false, &bonus);
    const auto side = f.has(effect::charm) ? f.own_side : f.side;
    if (side != Side::party && std::ranges::none_of(fighters_,
                                                    [&](const Fighter &viewer)
                                                    {
                                                        return viewer.side == Side::party &&
                                                               viewer.able() &&
                                                               can_target(viewer, f) &&
                                                               sees(board_.get(), viewer, f);
                                                    }))
    {
        return saved;
    }
    if (f.has(effect::dancing))
    {
        log({"{name} fails the saving throw while dancing.", {{"name", f.name}}});
        return saved;
    }
    static constexpr std::array names{"Paralysis, poison or death", "Petrification or polymorph",
                                      "Rod, staff or wand", "Breath weapon", "Spell"};
    const auto category = static_cast<std::size_t>(save);
    const auto detail =
        side == Side::party
            ? "{name} rolls {roll} on d20 for {save} (modifier {modifier}, total {total}, needs {needed}) and {result}."
            : "{name} rolls {roll} on d20 for {save} (modifier {modifier}, total {total}) and {result}.";
    log({detail,
         {{"name", f.name},
          {"save", names.at(category), true},
          {"roll", std::to_string(natural)},
          {"modifier", std::to_string(bonus)},
          {"total", std::to_string(natural + bonus)},
          {"needed", std::to_string(f.numbers.saving_throws.at(category))},
          {"result", saved ? "succeeds" : "fails", true}}});
    return saved;
}

// The chance a saving throw saves, each way its natural roll falls weighed.
double Session::save_chance(const Fighter &f, Save save, int modifier, const Fighter *caster,
                            int element, bool spell_uses_spell_save) const
{
    double chance = 0;
    each_way<bool>(
        [&](auto &&draw)
        {
            return saves_with(f, save_die(f, draw), save, modifier, caster, element,
                              spell_uses_spell_save);
        },
        [&](double way, bool saved)
        {
            chance += saved ? way : 0;
        });
    return chance;
}

// Whether a saving throw of this natural roll saves: a natural 1 fails and a
// natural 20 saves; otherwise the roll with the creature's save bonus and the
// modifier must reach its number for the save. A total below 0 fails, where
// the original's byte wrapped it to a success (an obvious bug, fixed).
bool makes_saving_throw(const Combatant &saver, GoldBoxGame game, int natural, Save save,
                        int modifier, const SaveSurroundings &around, int *rolled_bonus)
{
    modifier += around.prayer + (around.warded_from_caster ? 2 : 0);
    const int bonus =
        saver.save_bonus + saving_throw_modifier(saver, save, modifier, around.element, game,
                                                 around.spell_uses_spell_save);
    if (rolled_bonus)
    {
        *rolled_bonus = bonus;
    }
    if (natural == 1 || natural == 20)
    {
        return natural == 20;
    }
    const auto has = [&saver](int code)
    {
        return std::ranges::find(saver.effects, code, &Effect::code) != saver.effects.end();
    };
    // Immunity to paralysis and poison makes those saves (effhndlr.pas, 111 and 125).
    if (save == Save::paralysis_poison_death && (has(111) || has(125)))
    {
        return true;
    }
    const int total = natural + bonus;
    return total >= 0 && total >= saver.saving_throws[static_cast<std::size_t>(save)];
}

// A saving throw in a fight: the saver's surroundings are the Prayer it is
// in and whether a protection wards it against the caster's alignment.
bool Session::saves_with(const Fighter &f, int natural, Save save, int modifier,
                         const Fighter *caster, int element, bool spell_uses_spell_save,
                         int *rolled_bonus) const
{
    SaveSurroundings around{.prayer = prayer_bonus(f),
                            .element = element,
                            .spell_uses_spell_save =
                                spell_uses_spell_save ||
                                (resolving_spell_ && resolving_spell_->save_type == 4)};
    if (caster)
    {
        const int alignment = caster->numbers.alignment;
        const bool evil = alignment == 2 || alignment == 5 || alignment == 8;
        const bool good = alignment == 0 || alignment == 3 || alignment == 6;
        around.warded_from_caster = (evil && protected_from(f, effect::protection_from_evil,
                                                            effect::protection_from_evil_aura)) ||
                                    (good && protected_from(f, effect::protection_from_good,
                                                            effect::protection_from_good_aura));
    }
    return makes_saving_throw(f.numbers, game_, natural, save, modifier, around, rolled_bonus);
}

// The opposition's Hit Points left, those of the creatures still fighting
// against the whole of every one's, rounded down to a step of 5.
void Session::update_hostile_hit_points()
{
    int left = 0, whole = 0;
    for (const auto &f : fighters_)
    {
        if (f.side != Side::opposition || f.arrival_round == gated_reserve_round)
        {
            continue;
        }
        left += f.able() ? f.hit_points : 0;
        whole += f.numbers.max_hit_points;
    }
    if (whole > 0)
    {
        hostile_hit_points_percent_ = left * 20 / whole * 5;
    }
}

int Session::highest_enemy_movement(const Fighter &f) const
{
    int highest = 0;
    for (const auto &other : fighters_)
    {
        if (other.side != f.side && other.able())
        {
            highest = std::max(highest, movement_of(other));
        }
    }
    return highest;
}

namespace
{
// Bless adds 5 to a morale and Curse takes 5, never below 0, which fails
// (effhndlr.pas, EffBless and EffCurse at MORALE_CHECK). 0 stays 0.
int blessed_morale(const Fighter &f, int morale)
{
    if (morale == 0)
    {
        return 0;
    }
    morale += f.has(effect::bless) ? 5 : 0;
    return f.has(effect::curse) ? std::max(morale - 5, 0) : morale;
}

// A creature's own morale (combatai.pas, CheckMorale): twice its NPC byte's
// low 7 bits, 0 past 102.
int own_morale(const Fighter &f)
{
    const int morale = static_cast<int>(f.numbers.morale & 0x7F) * 2;
    return blessed_morale(f, morale > 102 ? 0 : morale);
}

// Its own morale holds while it is at least the share of its Hit Points lost.
bool holds_own_morale(const Fighter &f)
{
    const int morale = own_morale(f);
    return morale != 0 && morale >= 100 - f.hit_points * 100 / f.numbers.max_hit_points;
}

// The opposition's Hit Points left, as a morale the effects adjust.
int opposition_morale(const Fighter &f, int hostile_hit_points_percent)
{
    return blessed_morale(f, hostile_hit_points_percent);
}
} // namespace

// The morale a creature's last check weighed, which the original kept for
// its moves (combatai.pas, CheckMorale's curMorale): its own when that held,
// else the opposition's.
int Session::checked_morale(const Fighter &f) const
{
    return holds_own_morale(f) ? own_morale(f) : opposition_morale(f, hostile_hit_points_percent_);
}

// An NPC ally the computer plays steps only while its morale and a d100
// together reach the opposition's Hit Points left (combatai.pas, AiMoveStep;
// aiturn.c in Dark Queen and the kit), even to flee. Pool's NPCs step
// freely, as do the party's own characters and its enemies.
bool Session::npc_dares_step(const Fighter &f)
{
    if (game_ == GoldBoxGame::pool_of_radiance || f.side != Side::party || f.ground ||
        f.numbers.morale < non_player)
    {
        return true;
    }
    return hostile_hit_points_percent_ <= checked_morale(f) + roll(100);
}

// A creature whose morale counts checks it as its turn starts (combatai.pas,
// CheckMorale): it holds while its morale (twice the byte's low 7 bits, 0
// past 102) is at least the share of its Hit Points it has lost; an enemy of
// the party also holds while the opposition's Hit Points left are at least
// 100 less the encounter's morale. Broken, it runs when no enemy is faster,
// gives up when its Intelligence is 6 or more, and otherwise fights on. It
// may rally at its next turn. True when it surrendered.
bool Session::check_morale(Fighter &f)
{
    f.fleeing = false;
    // Gateway's black dragon gives up below 20 Hit Points when the last of
    // its side (effhndlr.pas, EffSurrender, at MORALE_CHECK).
    if (f.has(effect::surrenders_when_last) && f.hit_points < 20 &&
        std::ranges::none_of(
            fighters_,
            [&f](const Fighter &other)
            {
                return other.id != f.id && other.side == f.side && other.able();
            }))
    {
        put_out_of_play(f, Condition::surrendered);
        log({"{name} surrenders.", {{"name", f.name}}});
        return true;
    }
    release(f, effect::bite_hold);
    release(f, effect::blood_drain);
    release(f, effect::drinking_blood);
    release(f, effect::constricting);
    release(f, effect::squeezing);
    if (f.turned)
    {
        f.fleeing = true;
        log({"{name} is forced to flee.", {{"name", f.name}}});
        return false;
    }
    // Only the computer's turns check morale (combatai.pas, CombatAiControl):
    // not a player character's, nor a led NPC's (native_leadership).
    if (f.ground ? f.ground->creature().companion == 0
                 : f.numbers.morale < non_player || f.has(dq_effect::led_by_leader))
    {
        return false;
    }
    // A charmed creature never breaks (effhndlr.pas, the charm at MORALE_CHECK).
    if (f.has(effect::charm))
    {
        return false;
    }
    if (holds_own_morale(f))
    {
        return false;
    }
    const int group = opposition_morale(f, hostile_hit_points_percent_);
    if (group != 0 && group >= 100 - static_cast<int>(morale_threshold_) &&
        f.side == Side::opposition)
    {
        return false;
    }
    if (highest_enemy_movement(f) <= movement_of(f) && (!gateway() || f.numbers.intelligence >= 3))
    {
        f.fleeing = true;
        log({"{name} flees in panic.", {{"name", f.name}}});
        return false;
    }
    if (f.numbers.intelligence > 5)
    {
        // Buck's CheckMorale sends a team companion away with its Hit Points.
        // An opposing companion instead becomes unconscious at zero.
        const bool leaves_team = f.ground && f.side == Side::party;
        put_out_of_play(f, leaves_team ? Condition::fled : Condition::surrendered);
        if (f.ground)
        {
            auto &creature = f.ground->creature();
            creature.hit_points = static_cast<std::uint16_t>(f.hit_points);
            set_status(creature,
                       leaves_team ? BuckRogersStatus::fleeing : BuckRogersStatus::unconscious);
        }
        log({"{name} surrenders.", {{"name", f.name}}});
        return true;
    }
    return false;
}

// Off the field (fxengine.pas, PutOutOfPlayWithStatus): one that gave up has
// no Hit Points left; one that got away keeps its own. Its actions end.
void Session::put_out_of_play(Fighter &f, Condition condition)
{
    f.condition = condition;
    if (condition != Condition::fled)
    {
        f.hit_points = 0;
    }
    f.fleeing = false;
    end_actions(f);
    end_effects_at_zero(f);
}

// Stepping off the field (cbtacts.pas, AttemptFlee): it gets away with no
// enemy in sight, or with more movement than the fastest enemy, or on a 1 in
// 2 when they tie. Its actions end either way.
void Session::attempt_flee(Fighter &f)
{
    const bool watched =
        std::any_of(fighters_.begin(), fighters_.end(),
                    [this, &f](const Fighter &other)
                    {
                        return other.side != f.side && other.able() && sees(board_.get(), f, other);
                    });
    const int fastest = highest_enemy_movement(f);
    const int own = movement_of(f);
    const bool away = !watched || fastest < own || (fastest == own && roll(2) == 1);
    if (away)
    {
        put_out_of_play(f, Condition::fled);
        log({"{name} got away.", {{"name", f.name}}});
        if (escape_ends_fight_ && f.side == Side::party && f.numbers.morale < non_player)
        {
            end_fight_by_escape(f);
        }
        return;
    }
    log({"{name} cannot get away.", {{"name", f.name}}});
    end_actions(f);
}

// One member's escape ends Gateway's maze fights (cbtacts.pas, AttemptFlee in
// combat mode 1): the party leaves by the side it ran off, and the monsters
// left stay behind, worth nothing.
void Session::end_fight_by_escape(const Fighter &escaped)
{
    escape_side_ = escaped.cell.y <= 0                    ? 0U
                   : escaped.cell.x >= board_->width - 1  ? 1U
                   : escaped.cell.y >= board_->height - 1 ? 2U
                                                          : 3U;
    for (auto &f : fighters_)
    {
        if (f.side == Side::opposition && f.condition == Condition::okay)
        {
            put_out_of_play(f, Condition::fled);
        }
    }
    settle_outcome();
}

// The squares just off the field next to a creature on its edge.
std::vector<Cell> Session::off_field_steps(const Fighter &f) const
{
    std::vector<Cell> steps;
    for (const auto square : squares_of(f))
    {
        for (int direction = 0; direction < 8; ++direction)
        {
            const Cell step{square.x + step_x[static_cast<std::size_t>(direction)],
                            square.y + step_y[static_cast<std::size_t>(direction)]};
            if (!board_->contains(step) &&
                std::find(steps.begin(), steps.end(), step) == steps.end())
            {
                steps.push_back(step);
            }
        }
    }
    return steps;
}

// A side with no one left able to fight has lost. When the party wins, its
// dying members wake unconscious (postcbt.pas).
void Session::settle_outcome()
{
    const auto side_standing = [this](Side side)
    {
        return std::any_of(fighters_.begin(), fighters_.end(),
                           [side](const Fighter &f)
                           {
                               return f.side == side && f.able();
                           });
    };
    // Only the party's own characters keep it from defeat; its NPCs, the
    // creatures with the NPC flag, cannot (postcbt.pas, DetermineCombatResults).
    const auto own_character = [](const Fighter &f)
    {
        return f.side == Side::party && f.numbers.morale < non_player;
    };
    const bool own_got_away = std::ranges::any_of(fighters_,
                                                  [&own_character](const Fighter &f)
                                                  {
                                                      return own_character(f) &&
                                                             f.condition == Condition::fled &&
                                                             f.arrival_round == 0;
                                                  });
    const bool own_standing = std::ranges::any_of(fighters_,
                                                  [&own_character](const Fighter &f)
                                                  {
                                                      return own_character(f) && f.able();
                                                  });
    // With none of the party left fighting, it fled when one of its own
    // characters got away, and is defeated otherwise. Gateway's fight ends so
    // as soon as none of its own characters stands (combat.pas, CountTeams'
    // eligible count); the other games' NPCs fight on alone.
    if (!side_standing(Side::party) || (gateway() && !own_standing))
    {
        outcome_ = own_got_away ? rules::Outcome::fled : rules::Outcome::defeat;
    }
    else if (!side_standing(Side::opposition))
    {
        // NPCs alone cannot carry a beaten party to victory, nor can Pool's
        // animated members. A Buck Rogers fight has its companions instead.
        if (own_standing || own_got_away || is_buck_rogers(game_))
        {
            win_fight();
        }
        else
        {
            outcome_ = rules::Outcome::defeat;
        }
    }
    if (outcome_ != rules::Outcome::ongoing)
    {
        // A frenzy ends with the fight, and the party plays the lover again
        // (postcbt.pas, DetermineCombatResults).
        for (auto &f : fighters_)
        {
            if (auto *love = f.find_effect(effect::in_love);
                love && love->strength == effect::frenzied_love)
            {
                love->strength = 0;
                if (f.numbers.morale == animated_player)
                {
                    f.numbers.morale = 0;
                }
            }
        }
        actor_ = 0;
        // A Buck Rogers fight ends with the new commands' statuses back to
        // okay, and no one blind, helpless or stunned (combat.pas
        // CombatDoneCleanup).
        for (auto &f : fighters_)
        {
            if (f.ground)
            {
                auto &creature = f.ground->creature();
                if (status_of(creature) >= BuckRogersStatus::dodging)
                {
                    set_status(creature, BuckRogersStatus::okay);
                }
                std::erase_if(f.ground->gear.effects,
                              [](const GroundEffect &e)
                              {
                                  return e.code == ground_effect::blind ||
                                         e.code == ground_effect::scared ||
                                         e.code == ground_effect::dizzy ||
                                         e.code == ground_effect::helpless ||
                                         e.code == ground_effect::stunned;
                              });
            }
            else if (f.side == Side::party)
            {
                remove_finished_imported_effects(f.numbers.effects, game_);
            }
        }
        log({outcome_ == rules::Outcome::victory ? "The party wins the fight."
             : outcome_ == rules::Outcome::fled  ? "The party has fled."
                                                 : "The party is defeated.",
             {}});
    }
}

// The party wins, and its dying members wake unconscious (postcbt.pas,
// DetermineCombatResults).
void Session::win_fight()
{
    outcome_ = rules::Outcome::victory;
    woken_by_win_.clear();
    for (auto &f : fighters_)
    {
        if (f.side == Side::party && f.condition == Condition::dying)
        {
            woken_by_win_.emplace_back(f.id, f.overkill);
            f.condition = Condition::unconscious;
            f.overkill = 0;
        }
    }
}

// Every game but Buck Rogers asks whether to continue after the enemies go
// down. A quiet fight's round limit and Gateway's maze exits skip the choice.
bool Session::may_continue_battle() const
{
    return outcome_ == rules::Outcome::victory && !buck_rogers() && !round_limit_reached_ &&
           !escape_ends_fight_;
}

// Yes to "Continue Battle": the fight goes on into a new round, and those the
// win woke are dying again, as the original ends the fight only on No.
void Session::continue_battle()
{
    outcome_ = rules::Outcome::ongoing;
    for (const auto &[id, overkill] : std::exchange(woken_by_win_, {}))
    {
        if (auto *f = find(id); f && f->condition == Condition::unconscious)
        {
            f->condition = Condition::dying;
            f->overkill = overkill;
        }
    }
    log({"The party fights on.", {}});
    join_arrivals();
    begin_round();
    next_actor();
}

// A fight in which no one has attacked for 15 rounds ends (combat.pas,
// EndOfRound). With some of the party still on its feet the original counts
// it won (postcbt.pas, DetermineCombatResults: a member okay wins the
// fight); the monsters still standing leave the field, worth neither
// experience nor treasure, as the original pays only for those put down
// (DetermineLootExp).
void Session::end_quiet_fight()
{
    round_limit_reached_ = true;
    log({"No one has attacked for 15 rounds, and the fight ends.", {}});
    win_fight();
    actor_ = 0;
    log({"The party wins the fight.", {}});
}

std::vector<rules::Occupant> occupants_for(std::span<const Fighter> fighters, const Fighter &mover,
                                           GoldBoxGame game, bool downed_monsters_block)
{
    std::vector<rules::Occupant> occupants;

    for (const auto &f : fighters)
    {
        if (f.id == mover.id || f.condition == Condition::dead || f.condition == Condition::fled ||
            f.condition == Condition::surrendered || f.condition == Condition::gone ||
            f.condition == Condition::stoned)
        {
            continue;
        }

        if (f.side == Side::opposition && f.downed())
        {
            if (downed_monsters_block)
            {
                occupants.push_back({f.cell, true, false, false, f.footprint});
                continue;
            }

            if (game == GoldBoxGame::pool_of_radiance)
            {
                continue;
            }
        }

        occupants.push_back({f.cell, f.side != mover.side, !f.able(), f.downed(), f.footprint});
    }

    return occupants;
}

MovementInputs Session::movement_inputs(const Fighter &mover) const
{
    auto occupants = occupants_for(fighters_, mover, game_, downed_monsters_block());
    const auto step_rules =
        original_movement() ? rules::StepRules::original : rules::StepRules::standard;

    // Named first: GCC 16 misreports vectors built inside a temporary aggregate.
    MovementInputs inputs{board_, mover.cell, mover.footprint, std::move(occupants), step_rules};
    return inputs;
}

namespace
{
[[nodiscard]] rules::MovementGrid grid_of(const MovementInputs &inputs)
{
    return rules::MovementGrid(inputs.board, inputs.origin, inputs.occupants, false, false, false,
                               inputs.footprint, half_moves, inputs.step_rules);
}
} // namespace

rules::MovementGrid Session::grid_for(const Fighter &mover) const
{
    return grid_of(movement_inputs(mover));
}

namespace
{
// A scroll's spells not yet read, a bit for each of its record's spell bytes.
int unread_spells(const UsableItem &scroll)
{
    int bits = 0;
    for (std::size_t at = 0; at < scroll.spells.size(); ++at)
    {
        if (scroll.spells[at] != 0)
        {
            bits |= 1 << at;
        }
    }
    return bits;
}
} // namespace

rules::Snapshot Session::build_snapshot() const
{
    rules::Snapshot state;
    state.identity = identity_;
    state.revision = revision_;
    state.round = round_;
    if (game_ == GoldBoxGame::death_knights_of_krynn)
    {
        // EndOfRound advances one minute, including a fight's final round.
        const auto finished =
            round_ - (round_ > 0 && outcome_ == rules::Outcome::ongoing ? 1U : 0U);
        state.elapsed_milliseconds = static_cast<std::uint64_t>(finished) * 60000;
    }
    state.actor = actor_;
    state.outcome = outcome_;
    state.escape_side = escape_side_;
    state.crystal = crystal_;
    state.romance = romance_;
    state.round_limit_reached = round_limit_reached_;
    state.battle_may_continue = may_continue_battle();
    state.allies_attacked = allies_attacked_;
    state.battlefield = board_.get();
    state.log_entries = rules::SharedLog(log_);
    // Buck Rogers chaff and aerosol mist are shown where they lie, as the
    // original draws its clouds: the player must see what stops a launched
    // missile or grenade (ground_launch) and some shots (CalcWeaponDamage).
    for (const auto &cloud : ground_clouds_)
    {
        if (cloud.matter == CloudMatter::chaff || cloud.matter == CloudMatter::mist)
        {
            std::ranges::copy(cloud.squares(), std::back_inserter(state.obscured));
        }
    }
    for (const auto &cloud : clouds_)
    {
        if (cloud.kind == CloudKind::stinking || cloud.kind == CloudKind::deadly)
        {
            const auto covered = cloud.covered_squares();
            std::ranges::copy(covered, std::back_inserter(state.obscured));
            if (cloud.kind == CloudKind::stinking)
            {
                std::ranges::copy(covered, std::back_inserter(state.stinking_clouds));
            }
        }
    }
    std::vector<const Fighter *> order;
    for (const auto &f : fighters_)
    {
        order.push_back(&f);
    }
    std::stable_sort(order.begin(), order.end(),
                     [](const Fighter *a, const Fighter *b)
                     {
                         return a->initiative > b->initiative;
                     });
    for (const auto *f : order)
    {
        rules::CombatantView view;
        view.id = f->id;
        view.equipment_destroyed = f->equipment_destroyed;
        view.name = f->name;
        view.definition = f->definition;
        view.side = f->side;
        view.cell = f->cell;
        view.footprint = f->footprint;
        view.facing_left = f->facing_left;
        view.hit_points = f->condition == Condition::dying ? -f->overkill : f->hit_points;
        view.max_hit_points = f->numbers.max_hit_points;
        view.armor_class = f->numbers.armor_class;
        view.initiative = f->initiative;
        // Half-moves are 5 feet each on the original's 10-foot squares.
        view.movement_feet = f->half_moves * 5 / 2;
        view.action = f->id == actor_;
        view.conscious = f->able();
        view.dead = f->condition == Condition::dead || f->condition == Condition::gone;
        view.status = f->condition == Condition::dead          ? "dead"
                      : f->condition == Condition::dying       ? "dying"
                      : f->condition == Condition::unconscious ? "unconscious"
                      : f->condition == Condition::fled
                          ? (f->arrival_round == gated_reserve_round ? "waiting" : "fled")
                      : f->condition == Condition::surrendered ? "surrendered"
                      : f->condition == Condition::gone        ? "gone"
                      : f->condition == Condition::stoned      ? "stoned"
                      : game_ == GoldBoxGame::pool_of_radiance && f->has(pool_animation)
                          ? "animated"
                      : f->helpless() ? "helpless"
                                      : "";
        view.fled = f->condition == Condition::fled;
        view.surrendered = f->condition == Condition::surrendered;
        view.panicked = f->fleeing;
        if (!f->ground)
        {
            view.status_effects = effect_views(f->numbers.effects);
        }
        // What outlasts the fight: its Hit Points (one that got away keeps
        // them), death, and its numbers as the fight left them (levels
        // drained, effects still running), for the game to keep.
        const bool keeps = f->condition == Condition::okay || f->condition == Condition::fled;
        // A statue stays one until Stone to Flesh (status PETRIFIED).
        // The computer plays an NPC ally until a leader hands it to the
        // player (forced_quick, native_leadership). Leadership takes a Buck
        // Rogers companion off the computer's control for the fight
        // (ground_begin_round).
        const bool led_companion = f->ground && f->side == Side::party &&
                                   f->ground->creature().companion != 0 &&
                                   !f->ground->computer_plays;
        view.player_controls_ally =
            (f->side == Side::party && f->has(dq_effect::led_by_leader)) || led_companion;
        view.computer_plays = forced_quick(*f) || (f->ground && f->ground->computer_plays);
        view.persistent = {
            keeps ? f->hit_points : 0, view.dead, remembered_encodings_[f->id].of(f->numbers),
            f->condition == Condition::stoned ? std::string(stoned_description)
            : keeps && game_ == GoldBoxGame::pool_of_radiance && f->has(pool_animation)
                ? std::string(animated_description)
            : f->condition == Condition::gone && party_repair_game(game_)
                ? std::string(gone_description)
                : std::string(),
            f->keeps_spells};
        // A Buck Rogers creature shows its ascending Armor Class and its
        // record's status, and leaves its record and items as the fight left
        // them: Hit Points, injury, rounds and readied gear
        // (decode_ground_record).
        if (f->ground)
        {
            const auto &gear = f->ground->gear;
            if (const auto weapon = readied_weapon(gear.items, gear.types))
            {
                view.weapon_in_hand_name = item_name(gear.items[*weapon], item_words_);
            }
            auto &armor_name = view.armor_in_use_name.emplace();
            if (const auto armor = readied_in_slot(gear.items, gear.types, gear_slot::armor))
            {
                armor_name = item_name(gear.items[*armor], item_words_);
            }
            const auto status = status_of(f->ground->creature());
            view.armor_class = ground_numbers_of(*f).armor_class[0];
            view.max_hit_points = f->ground->creature().hit_point_maximum;
            view.hit_points = f->hit_points;
            view.dead = status == BuckRogersStatus::dead || status == BuckRogersStatus::gone;
            view.status = status == BuckRogersStatus::comatose   ? "comatose"
                          : status == BuckRogersStatus::poisoned ? "poisoned"
                                                                 : view.status;
            view.persistent = {f->hit_points, view.dead, encode_ground_record(f->ground->gear),
                               std::string()};
            state.combatants.push_back(std::move(view));
            continue;
        }
        view.ranged_missile = missile_kind(*f);
        // What is left of a party member's items, for the game to trim its
        // inventory to: an item gone is 0, a scroll the bits of its spells
        // not read.
        if (f->record)
        {
            // What it carries as the fight has left it: each item whose
            // count changed, and the items readied when the fight changed
            // which.
            const auto held = held_now(*f);
            const auto readied_in = [&held](int location)
            {
                return std::ranges::find_if(held,
                                            [location](const auto &item)
                                            {
                                                return !item.gone && item.carried.item.readied() &&
                                                       item.carried.type.worn_location == location;
                                            });
            };
            constexpr int weapon_slot = 0, shield_slot = 1;
            if (const auto weapon = readied_in(weapon_slot); weapon != held.end())
            {
                view.weapon_in_hand = por::original_item_key(weapon->carried.item);
                view.weapon_in_hand_name = weapon->name;
            }
            view.shield_off = readied_in(shield_slot) == held.end();
            view.weapon_set_shown = weapon_set_in_use(*f, held);
            std::vector<std::pair<int, std::uint64_t>> readied;
            for (const auto &item : held)
            {
                // A hammer the fight conjured outlasts it with its spell
                // (EffSpiritualHammer), as an item the member carries.
                if (!item.inventory_id && item.conjured && !item.gone)
                {
                    view.items_gained.push_back({por::original_item_key(item.carried.item),
                                                 item.name, item.carried.item.readied()});
                    continue;
                }
                if (!item.inventory_id)
                {
                    continue;
                }
                if (item.was_bundle() && !item.spells_read.empty())
                {
                    unsigned remaining = 0;
                    for (const auto &child : item.linked_scrolls)
                    {
                        remaining += static_cast<unsigned>(
                            std::ranges::count_if(child.carried.item.effect_codes,
                                                  [](auto b)
                                                  {
                                                      return b != 0;
                                                  }));
                    }
                    view.bundle_uses.push_back({item.inventory_id, remaining, item.spells_read,
                                                item.reveals_all, item.reveals_cleric});
                }
                const int left = item.gone ? 0 : held_count(item.carried, game_);
                if (!item.was_bundle() && left != item.start_count)
                {
                    view.item_uses_left.emplace_back(item.inventory_id,
                                                     static_cast<unsigned>(left));
                }
                if (!item.gone && item.carried.item.readied())
                {
                    readied.emplace_back(item.readied_order, item.inventory_id);
                }
                // Armor a black pudding has eaten into keeps the plus it has left.
                if (!item.gone && f->has(effect::armor_eaten) &&
                    item.carried.type.worn_location == 2)
                {
                    view.item_pluses.emplace_back(item.inventory_id, item.carried.item.magic_bonus);
                }
                if (f->has(effect::item_uncursed) && item.carried.item.cursed_raw == 0)
                {
                    view.uncursed_items.push_back(item.inventory_id);
                }
            }
            if (f->readied_changed)
            {
                std::ranges::sort(readied);
                auto &ids = view.readied_items.emplace();
                for (const auto &[readied_order, id] : readied)
                {
                    ids.push_back(id);
                }
            }
            state.combatants.push_back(std::move(view));
            continue;
        }
        for (const auto &[ordinal, id] : f->item_ids)
        {
            const auto &items = f->numbers.items;
            const auto usable = std::ranges::find(items, ordinal, &UsableItem::ordinal);
            const int left = usable == items.end() ? 0
                             : usable->scroll      ? unread_spells(*usable)
                             : usable->charges > 0 ? usable->charges
                                                   : std::max(usable->quantity, 1);
            view.item_uses_left.emplace_back(id, static_cast<unsigned>(left));
        }
        if (f->shot_item)
        {
            const auto &missile = f->numbers.missile;
            const int left = missile && missile->loaded ? std::max(missile->quantity, 1) : 0;
            view.item_uses_left.emplace_back(f->shot_item, static_cast<unsigned>(left));
        }
        state.combatants.push_back(std::move(view));
    }
    return state;
}

std::vector<rules::Command> Session::legal_commands() const
{
    std::vector<rules::Command> commands;
    if (may_continue_battle())
    {
        rules::Command fight_on;
        fight_on.revision = revision_;
        fight_on.verb = "continue_battle";
        commands.push_back(fight_on);
        return commands;
    }
    const auto *actor = find(actor_);
    if (outcome_ != rules::Outcome::ongoing || !actor)
    {
        return commands;
    }
    if (actor->aiming)
    {
        return aiming_commands(*actor);
    }
    if (actor->ground)
    {
        return ground_commands(*actor);
    }
    // A lover in a frenzy fights under the computer's control (EffInLove), as
    // a berserker does (EffBerserk).
    if (forced_quick(*actor))
    {
        rules::Command quick;
        quick.revision = revision_;
        quick.actor = actor_;
        quick.verb = "quick";
        commands.push_back(quick);
        return commands;
    }

    const auto reach = movement_reach(actor_);

    // Reserve for a move to each square plus a typical number of other commands.
    // A large fight may still grow the list.
    constexpr std::size_t typical_other_commands = 32;
    commands.reserve(reach.size() + typical_other_commands);

    for (const auto &cell : reach)
    {
        rules::Command move;
        move.revision = revision_;
        move.actor = actor_;
        move.verb = "move";
        move.destination = cell;
        commands.push_back(std::move(move));
    }

    if (actor->attacks() > 0)
    {
        for (const auto &f : fighters_)
        {
            // A creature down is out of the fight (charhlp.pas, InflictDamage
            // clears its enabled flag) and is no target. The party's side may
            // strike its own too, which the original's Attack Ally asks first
            // (cbtacts.pas, CheckAttackAlly; the game asks, then calls
            // turn_against_party).
            const bool own_side = f.side == actor->side;
            if (f.id == actor->id || !f.able() || (own_side && actor->side != Side::party))
            {
                continue;
            }
            if (auto verb = attack_verb(*actor, f))
            {
                rules::Command attack;
                attack.revision = revision_;
                attack.actor = actor_;
                attack.target = f.id;
                attack.verb = std::move(*verb);
                attack.intent = rules::Intent::hostile;
                attack.equipped_attack = true;
                commands.push_back(attack);
            }
        }
    }
    // The Done menu (combat.pas, DoneMenu): Guard, Delay, Bandage and ending its actions.
    const auto offer = [&commands, actor, this](std::string verb, EntityId target = 0)
    {
        rules::Command command;
        command.revision = revision_;
        command.actor = actor->id;
        command.verb = std::move(verb);
        command.target = target;
        commands.push_back(command);
    };
    if (move_origin_)
    {
        offer("undo_move");
    }
    if (game_ == GoldBoxGame::pool_of_radiance &&
        level_in(actor->numbers.class_levels, ClassSlot::paladin) > 0 && !actor->planning_cast)
    {
        constexpr int detect_evil_range = 6; // Six ten-foot squares.
        for (const auto &target : fighters_)
        {
            if (target.id != actor->id && target.able() &&
                distance(*actor, target) <= detect_evil_range && sees(board_.get(), *actor, target))
            {
                offer("detect_evil", target.id);
            }
        }
    }
    // Cast, while it may and has a spell ready for a fight (combat.pas, CombatMenu).
    if (actor->cast_allowed && !silenced(*actor) && !actor->has(effect::no_magic))
    {
        std::vector<int> offered_spells;
        for (const int number : actor->numbers.spells)
        {
            const auto *known = game_spell(number);
            if (known && known->when != 0 && spell_built(number) &&
                (!underwater_ || underwater_spell(number)) && !armor_bars_spell(*actor, number) &&
                std::find(offered_spells.begin(), offered_spells.end(), number) ==
                    offered_spells.end())
            {
                offered_spells.push_back(number);
                rules::Command cast;
                cast.revision = revision_;
                cast.actor = actor->id;
                cast.verb = "cast";
                cast.item = static_cast<unsigned>(number);
                cast.label = std::string(known->name);
                commands.push_back(cast);
                if (may_plan_cast(*actor, number))
                {
                    cast.verb = "cast_at";
                    commands.push_back(cast);
                }
            }
        }
    }
    // Use, for a readied item with a spell or power for a fight; a scroll's
    // spells once it is known, or by Read Magic, or a cleric's scroll for a
    // cleric (viewchar.pas, UseItemMenu; magic.pas, the scroll).
    const bool magic_blocks_item_use =
        (darkness() || game_ == GoldBoxGame::dark_queen_of_krynn) && actor->has(effect::no_magic);
    if (actor->item_use_allowed && !silenced(*actor) && !magic_blocks_item_use)
    {
        const auto game = game_;
        bool cleric = level_in(actor->numbers.class_levels, ClassSlot::cleric) > 0;
        std::optional<por::CharacterRecord> reader;
        bool armored = false;
        if (actor->record && (std::ranges::any_of(actor->numbers.items, &UsableItem::scroll) ||
                              std::ranges::any_of(actor->held, &Held::was_bundle)))
        {
            reader = scroll_reader_profile(*actor, game);
            cleric = scroll_cleric(*reader);
        }
        if (reader &&
            (game == GoldBoxGame::secret_of_the_silver_blades ||
             game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures))
        {
            std::vector<CarriedItem> worn;
            for (const auto &h : actor->held)
            {
                if (!h.gone && h.carried.item.readied())
                {
                    worn.push_back(h.carried);
                    armored |= h.carried.type.worn_location == 2;
                }
            }
            reader->current_abilities = abilities_with_items(*actor->record, worn);
        }
        const auto offer_item = [&](const UsableItem &item)
        {
            const bool readable = !item.scroll || item.identified ||
                                  actor->has(effect::read_magic) || (cleric && item.slot == 12);
            if (!item.readied || !readable)
            {
                return;
            }
            for (const int number : item.spells)
            {
                const auto *known = game_spell(number);
                if (known && reader && item.scroll &&
                    !scroll_entry_usable(*reader, *known, armored))
                {
                    if (game == GoldBoxGame::secret_of_the_silver_blades)
                    {
                        break;
                    }
                    continue;
                }
                if (!known || known->when == 0 || !spell_built(number))
                {
                    continue;
                }
                rules::Command use;
                use.revision = revision_;
                use.actor = actor->id;
                use.verb = "use";
                use.item = encode_item_use(
                    {static_cast<unsigned>(item.ordinal), static_cast<unsigned>(number)});
                const auto ordinal = static_cast<std::size_t>(item.ordinal);
                if (item.ordinal >= bundle_ordinal)
                {
                    use.inventory_id = actor->held[ordinal - bundle_ordinal].inventory_id;
                }
                else if (actor->record && ordinal < actor->worked_from.size())
                {
                    use.inventory_id = actor->held[actor->worked_from[ordinal]].inventory_id;
                }
                use.label = std::string(known->name);
                commands.push_back(use);
                if (!item.scroll)
                {
                    break;
                }
            }
        };
        for (const auto &item : actor->numbers.items)
        {
            const auto n = static_cast<std::size_t>(item.ordinal);
            if (n < actor->worked_from.size() && actor->held[actor->worked_from[n]].was_bundle())
            {
                continue;
            }
            offer_item(item);
        }
        for (std::size_t at = 0; at < actor->held.size(); ++at)
        {
            const auto &held = actor->held[at];
            if (held.gone || !held.carried.item.readied())
            {
                continue;
            }
            for (const auto &child : held.linked_scrolls)
            {
                for (auto entry : usable_items(std::span(&child.carried, 1), game_))
                {
                    entry.ordinal = bundle_ordinal + static_cast<int>(at);
                    entry.readied = true;
                    offer_item(entry);
                }
            }
        }
    }
    // Ready, for an item a party member carries and may ready, and put away,
    // for one readied that is not cursed (viewchar.pas, ToggleReadyItem).
    if (actor->record)
    {
        const auto held = held_now(*actor);
        for (std::size_t at = 0; at < held.size(); ++at)
        {
            const auto &item = held[at];
            const bool is_readied = item.carried.item.readied();
            const bool banked =
                std::ranges::any_of(actor->numbers.effects,
                                    [at](const Effect &power)
                                    {
                                        return power.code == effect::baaz_banked_weapon &&
                                               power.strength == static_cast<int>(at + 1);
                                    });
            if (item.gone || banked || (!item.inventory_id && !item.conjured) ||
                (is_readied ? item.carried.item.cursed_raw != 0
                            : swap_to_ready(*actor, held, at).refusal.has_value()))
            {
                continue;
            }
            rules::Command toggle;
            toggle.revision = revision_;
            toggle.actor = actor_;
            toggle.verb = is_readied ? "unready" : "ready";
            toggle.item = static_cast<unsigned>(at);
            toggle.label = item.name;
            toggle.inventory_id = item.inventory_id;
            commands.push_back(toggle);
        }
    }
    // Guard needs a weapon that strikes next to it (combat.pas, DoneMenu).
    if (!actor->numbers.missile || actor->numbers.missile->throwable)
    {
        offer("guard");
    }
    offer("delay");
    // Quick: the original's AI plays its turn (combat.pas, TurnOnAuto); a party
    // member's also with its spells, as with the party's Quick magic on.
    offer("quick");
    if (actor->numbers.morale < non_player)
    {
        offer("quick_magic");
        if (actor->side == Side::party)
        {
            offer("quick_accurate");
            offer("quick_accurate_magic");
        }
    }
    // Turn, once a fight for one with cleric levels (combat.pas, CombatMenu).
    // Secret has no turning (its CombatMenu offers none).
    if (may_turn(*actor))
    {
        offer("turn");
    }
    if (champions() && actor->numbers.race == 5 &&
        std::ranges::none_of(fighters_,
                             [](const Fighter &fighter)
                             {
                                 return fighter.has(effect::kender_yelled);
                             }))
    {
        offer("yell");
    }
    for (const auto &f : fighters_)
    {
        if (can_bandage(*actor, f))
        {
            offer("bandage", f.id);
        }
    }
    // Stepping off the field offers to flee, with a step left (combat.pas, MoveMenu).
    if (actor->half_moves >= 2)
    {
        for (const auto step : off_field_steps(*actor))
        {
            rules::Command flee;
            flee.revision = revision_;
            flee.actor = actor->id;
            flee.verb = "flee";
            flee.destination = step;
            commands.push_back(flee);
        }
    }
    offer("end");
    return commands;
}

std::optional<std::vector<Cell>> Session::preview_area(const rules::Command &command,
                                                       Cell center) const
{
    if (command.revision != revision_ || command.verb != "aim" || command.target ||
        command.destination != center)
    {
        return std::nullopt;
    }
    const auto *caster = find(command.actor);
    if (!caster || !caster->aiming)
    {
        return std::nullopt;
    }
    const auto &spell = *game_spell(caster->aiming);
    const bool projectile = fireball_projectile(caster->aiming);
    if (blocked_lightning_aim(caster->aiming, center) ||
        !can_aim_at_ground(board_.get(), caster->cell, center,
                           spell_range(spell, caster_level(*caster, spell, game_)), projectile))
    {
        return std::nullopt;
    }
    if (projectile)
    {
        const auto wall = rules::first_wall(board_.get(), rules::square_midpoint(caster->cell),
                                            rules::square_midpoint(center),
                                            rules::WallGeometry::original_heights);
        if (wall)
        {
            center = wall->last_open;
        }
    }
    return spell_footprint(caster->aiming, center);
}

std::vector<Cell> Session::spell_footprint(int number, Cell center) const
{
    if (const auto kind = spell_cloud(number))
    {
        return cloud_over(0, 0, center, *kind).covered_squares();
    }
    const int radius =
        outdoors_ && (number == 47 || number == 64) ? 2 : game_spell(number)->area & 7;
    return burst_squares(center, radius);
}

std::vector<Cell> Session::burst_squares(Cell center, int radius) const
{
    std::vector<Cell> cells;
    for (int y = 0; y < board_->height; ++y)
    {
        for (int x = 0; x < board_->width; ++x)
        {
            const Cell square{x, y};
            if (in_burst(doubled_distance(center, square), radius) &&
                burst_reaches(board_.get(), center, square))
            {
                cells.push_back(square);
            }
        }
    }
    return cells;
}

std::vector<rules::MovePreview> Session::move_previews() const
{
    std::vector<rules::MovePreview> moves;
    for (const auto &command : legal_commands())
    {
        if (command.verb == "move")
        {
            moves.push_back({command.destination});
        }
    }
    if (moves.empty())
    {
        return moves;
    }
    // Keep the actual fighter and its undo state intact. Use the same
    // attack offers as the combat menu, including Buck Rogers ground combat.
    auto preview = *this;
    auto &mover = *preview.find(actor_);
    mover.half_moves = 0;
    for (auto &move : moves)
    {
        mover.cell = move.destination;
        move.can_attack = std::ranges::any_of(preview.legal_commands(),
                                              [&](const rules::Command &c)
                                              {
                                                  if (c.verb != "melee" && c.verb != "ranged" &&
                                                      c.verb != "throw")
                                                  {
                                                      return false;
                                                  }
                                                  const auto *target = preview.find(c.target);
                                                  return target && target->side != mover.side;
                                              });
    }
    return moves;
}

std::vector<Cell> Session::movement_path(EntityId id, Cell destination) const
{
    const auto *actor = find(id);
    return actor ? grid_for(*actor).reachable(actor->half_moves).path_to(destination)
                 : std::vector<Cell>{};
}

std::vector<Cell> Session::movement_reach(EntityId id) const
{
    std::vector<Cell> cells;
    const auto *mover = find(id);
    if (!mover || id != actor_ || mover->half_moves <= 0)
    {
        return cells;
    }
    auto inputs = movement_inputs(*mover);
    const int budget = mover->half_moves;
    auto &remembered = remembered_reaches_[id];

    if (remembered && remembered->budget == budget && remembered->inputs == inputs)
    {
        return remembered->cells;
    }

    const auto reach = grid_of(inputs).reachable(budget);

    for (int y = 0; y < board_->height; ++y)
    {
        for (int x = 0; x < board_->width; ++x)
        {
            if (reach.cost_to({x, y}))
            {
                cells.push_back({x, y});
            }
        }
    }
    // Named first: GCC 16 misreports vectors built inside a temporary aggregate.
    RememberedReach kept{std::move(inputs), budget, cells};
    remembered = std::make_shared<const RememberedReach>(std::move(kept));
    return cells;
}

std::vector<rules::GearRefusal> Session::gear_refusals() const
{
    const auto *actor = find(actor_);
    if (!actor || !actor->record)
    {
        return {};
    }
    std::vector<rules::GearRefusal> refusals;
    const auto held = held_now(*actor);
    for (std::size_t at = 0; at < held.size(); ++at)
    {
        const auto &item = held[at];
        if (item.gone || !item.inventory_id)
        {
            continue;
        }
        if (!item.carried.item.readied())
        {
            if (auto refusal = swap_to_ready(*actor, held, at).refusal)
            {
                refusals.push_back({item.inventory_id, std::move(*refusal)});
            }
        }
        else if (item.carried.item.cursed_raw != 0)
        {
            refusals.push_back(
                {item.inventory_id,
                 Message{"{item} is cursed and cannot be put away.", {{"item", item.name, true}}}});
        }
    }
    return refusals;
}

bool Session::can_change_pack(EntityId member) const
{
    const auto *actor = find(member);
    return outcome_ == rules::Outcome::ongoing && member == actor_ && actor && actor->record &&
           !actor->ground && actor->side == Side::party && actor->able() && !actor->aiming &&
           !actor->planning_cast && !forced_quick(*actor) && !may_continue_battle();
}

bool Session::replace_party_inventory(EntityId member,
                                      std::span<const rules::CarriedEquipment> pack)
{
    if (!can_change_pack(member))
    {
        return false;
    }
    auto replacement = decode_party_equipment(pack, item_types_, game_);
    if (!replacement)
    {
        return false;
    }

    take_pack(*find(member), std::move(*replacement));
    move_origin_.reset();
    ++revision_;
    forget_snapshot();
    return true;
}

void Session::take_pack(Fighter &member, std::vector<Held> pack) const
{
    const auto before = held_now(member);

    // An item the fight made is not in the campaign's pack until the fight ends.
    std::ranges::copy_if(before, std::back_inserter(pack),
                         [](const auto &item)
                         {
                             return item.conjured && !item.inventory_id && !item.gone;
                         });

    rework_gear(member, before, std::move(pack));
    member.readied_changed = true;
}

#ifndef PRODUCTION_BUILD
namespace
{
// A lasting testing grant readies every spell of the fighter's classes, and
// keeps them ready.
void keep_granted_spells(Fighter &f, const rules::VitalState &state, GoldBoxGame game)
{
    f.keeps_spells = state.spells_always_ready;

    if (f.keeps_spells)
    {
        f.numbers.spells = class_list_spells(f.numbers.class_levels, game);
    }
}
} // namespace

bool Session::take_changed_member(const rules::Participant &changed)
{
    auto *found = find(changed.id);

    if (outcome_ != rules::Outcome::ongoing || !found || !changed.state)
    {
        return false;
    }

    auto &fighter = *found;

    // A Buck Rogers member is its record, which the campaign keeps as the
    // fight leaves it.
    if (fighter.ground)
    {
        auto gear = decode_ground_record(changed.character_profile);

        if (!gear)
        {
            return false;
        }

        fighter.ground->gear = std::move(*gear);
        fighter.hit_points = fighter.ground->creature().hit_points;
        ground_refresh(fighter);
        ++revision_;
        forget_snapshot();
        return true;
    }

    const auto profile = Combatant::decode(changed.character_profile, game_);
    auto record = decode_fight_record(changed.character_record);
    auto pack = decode_party_equipment(changed.inventory, item_types_, game_);

    // An item in use is known by its place in the pack, which would change; and
    // one raised from the dead is not the character it was.
    if (!fighter.record || fighter.using_item >= 0 || fighter.has(effect::animated) ||
        fighter.has(pool_animation) || !profile || !record || !pack)
    {
        return false;
    }

    record->npc_flag = fighter.record->npc_flag;
    fighter.record = std::move(*record);
    take_pack(fighter, std::move(*pack));

    // What its levels give. What the fight did to these numbers, such as a
    // prayer's THAC0, stays.
    auto &numbers = fighter.numbers;
    const auto levels_before = std::exchange(numbers.class_levels, profile->class_levels);
    follow_class_levels(numbers, levels_before, game_);
    numbers.max_hit_points = profile->max_hit_points;
    numbers.attack_level = profile->attack_level;
    numbers.thief_level = profile->thief_level;

    if (fighter.able())
    {
        fighter.hit_points = changed.state->hit_points;
    }

    // The campaign keeps the member's memorized spells, and the drains of a
    // game that lists them, with the numbers the fight last left it.
    if (const auto kept = carried_state(changed.state->resources, game_).last_fight)
    {
        numbers.spells = kept->spells;
        numbers.native_progression = kept->native_progression;
    }

    keep_granted_spells(fighter, *changed.state, game_);

    if (fighter.id == actor_)
    {
        move_origin_.reset();
    }

    ++revision_;
    forget_snapshot();
    return true;
}
#endif

bool Session::submit(const rules::Command &command)
{
    const auto legal = legal_commands();
    const bool offered =
        std::any_of(legal.begin(), legal.end(),
                    [&command](const rules::Command &c)
                    {
                        return c.revision == command.revision && c.actor == command.actor &&
                               c.verb == command.verb && c.target == command.target &&
                               c.item == command.item &&
                               ((c.verb != "move" && c.verb != "flee" && c.verb != "aim" &&
                                 c.verb != "launch" && c.verb != "land") ||
                                c.destination == command.destination);
                    });
    if (!offered)
    {
        return false;
    }
    forget_snapshot();
    movement_cues_.clear();
    projectile_cues_.clear();
    sweep_cues_.clear();
    spell_cues_.clear();
    if (command.verb == "continue_battle")
    {
        ++revision_;
        continue_battle();
        return true;
    }
    const bool may_end_now = offers_continue_immediately() && opposition_stands();
    auto &actor = *find(actor_);
    // Choosing a target spends nothing, so the move can still be undone.
    const bool planning =
        command.verb == "cast_at" || (actor.planning_cast && !command.verb.starts_with("quick"));
    if (command.verb != "move" && command.verb != "undo_move" && !planning)
    {
        move_origin_.reset();
    }
    if (actor.ground && ground_submit(actor, command))
    {
    }
    else if (command.verb == "move")
    {
        if (!actor.ground && original_movement() && !move_origin_)
        {
            move_origin_ =
                MoveOrigin{actor.cell, actor.half_moves, actor.direction, actor.facing_left};
        }
        // Step by step along the cheapest path, which free attacks and guards may cut short.
        for (const auto cell : movement_path(actor.id, command.destination))
        {
            if (!actor.able() || actor.half_moves <= 0)
            {
                break;
            }
            step_to(actor, cell);
        }
        // As the move menu closes, less than a straight step is nothing
        // (combat.pas, the move menu).
        if (original_movement() && actor.half_moves < 2)
        {
            actor.half_moves = 0;
            // These three Move menus leave automatically after the last step.
            if (curse_engine() || game_ == GoldBoxGame::pool_of_radiance)
            {
                move_origin_.reset();
            }
        }
        if (!actor.able() || actor.helpless() || outcome_ != rules::Outcome::ongoing)
        {
            move_origin_.reset();
        }
    }
    else if (command.verb == "undo_move")
    {
        const auto start = *std::exchange(move_origin_, std::nullopt);
        actor.half_moves = start.half_moves;
        actor.direction = start.direction;
        actor.facing_left = start.facing_left;
        // The native Dark Queen move_menu forces the final blazing Aurak east.
        if (game_ == GoldBoxGame::dark_queen_of_krynn &&
            (actor.has(dq_effect::blazing_aurak) ||
             (actor.has(effect::aurak_invulnerable) && !actor.has(effect::aurak_zap))))
        {
            actor.direction = 2;
            actor.facing_left = false;
        }
        if (actor.cell == start.cell || grid_for(actor).can_stop_at(start.cell))
        {
            actor.cell = start.cell;
        }
        else
        {
            end_actions(actor);
        }
    }
    else if (command.verb == "melee")
    {
        auto &target = *find(command.target);
        note_attack(actor, target);
        if (!sweep(actor, target))
        {
            make_attack(actor, target, false);
        }
    }
    else if (command.verb == "ranged" || command.verb == "throw")
    {
        auto &target = *find(command.target);
        note_attack(actor, target);
        shoot(actor, target);
    }
    else if (command.verb == "yell")
    {
        kender_yell(actor);
    }
    else if (command.verb == "detect_evil")
    {
        const auto &target = *find(command.target);
        const auto alignment = target.numbers.alignment;
        log({alignment == 2 || alignment == 5 || alignment == 8
                 ? "{name} detects evil in {target}."
                 : "{name} detects no evil in {target}.",
             {{"name", actor.name}, {"target", target.name}}});
    }
    else if (command.verb == "turn")
    {
        turn_undead(actor);
    }
    else if (command.verb == "cast")
    {
        begin_cast(actor, static_cast<int>(command.item));
    }
    else if (command.verb == "use")
    {
        // An item's spell goes off at once (viewchar.pas, UseItem). A
        // scroll misread spends its spell and the reader's actions.
        const auto use = decode_item_use(command.item);
        actor.using_item = static_cast<int>(use.ordinal);
        log({"{name} uses an item.", {{"name", actor.name}}});
        const int number = static_cast<int>(use.power);
        if (scroll_in_use(actor) && !reads_scroll(actor))
        {
            log({"{name} oops!", {{"name", actor.name}}});
            spend_item(actor, actor.using_item, number);
            actor.using_item = -1;
            end_actions(actor);
        }
        else if (number == treasures_empowerment)
        {
            empower(actor);
        }
        else if (number == treasures_jump)
        {
            // No spell, so a ring of spell failure does not spoil it.
            actor.aiming = number;
            actor.picks_left = 1;
        }
        else
        {
            start_aiming(actor, number);
        }
    }
    else if (command.verb == "aim")
    {
        const auto &known = *game_spell(actor.aiming);
        const int area = known.area & 0x0F;
        if (actor.aiming == treasures_jump)
        {
            jump(actor, command.destination);
        }
        else if (area >= 8 && area <= 14 && actor.planning_cast)
        {
            begin_planned_cast(actor, {command.destination, {}, actor.blast_delay});
        }
        else if (area >= 8 && area <= 14)
        {
            const int radius = area & 7;
            resolve_spell(actor, within(command.destination, radius), command.destination);
        }
        else
        {
            actor.picked.push_back(command.target);
            if (--actor.picks_left <= 0)
            {
                picks_made(actor);
            }
        }
    }
    else if (command.verb == "blast_delay")
    {
        actor.blast_delay = static_cast<int>(command.item);
    }
    else if (command.verb == "flames")
    {
        resolve_spell(actor, {actor.id}, actor.cell, static_cast<Flames>(command.item));
    }
    else if (command.verb == "aim_done")
    {
        picks_made(actor);
    }
    else if (command.verb == "cast_at")
    {
        plan_cast(actor, static_cast<int>(command.item));
    }
    else if (command.verb == "cast_later")
    {
        move_origin_.reset();
        begin_cast(actor, cancel_plan(actor));
    }
    else if (command.verb == "cast_cancel")
    {
        cancel_plan(actor);
    }
    else if (command.verb == "abort")
    {
        abort_cast(actor);
    }
    else if (command.verb == "flee")
    {
        attempt_flee(actor);
    }
    else if (command.verb == "quick" || command.verb == "quick_magic" ||
             command.verb == "quick_accurate" || command.verb == "quick_accurate_magic")
    {
        // A led NPC put on Quick stays the computer's for the rest of the
        // fight, as Space hands back only those without the NPC flag
        // (combat.pas, ManualControl), and its turn under the computer
        // checks its morale (combatai.pas, CombatAiControl).
        const bool was_led = actor.has(dq_effect::led_by_leader);
        actor.remove(dq_effect::led_by_leader);
        if (!was_led || !check_morale(actor))
        {
            const bool magic = command.verb.ends_with("_magic");
            const bool accurate = command.verb.starts_with("quick_accurate");
            ai_turn(actor, magic, accurate);
        }
    }
    else if (command.verb == "ready" || command.verb == "unready")
    {
        toggle_readied(actor, command.item);
    }
    else if (command.verb == "guard")
    {
        end_actions(actor);
        actor.guarding = true;
        log({"{name} takes a defensive stance.", {{"name", actor.name}}});
    }
    else if (command.verb == "delay")
    {
        // It acts again later this round, at initiative 1; in Secret and Pools
        // of Darkness, last of all (combat.pas, ManualControl, in their
        // reconstructions).
        actor.initiative = 1;
        if (ordered_rounds())
        {
            turn_order_.push_back(actor.id);
        }
        actor_ = 0;
    }
    else if (command.verb == "bandage")
    {
        auto &dying = *find(command.target);
        dying.condition = Condition::unconscious;
        dying.overkill = 0;
        log({"{name} is bandaged.", {{"name", dying.name}}});
        end_actions(actor);
    }
    else
    {
        end_actions(actor);
    }
    ++revision_;
    // Ask before advancing to another party turn. If the player has already
    // chosen to fight on, a round with no standing enemies plays out normally.
    if (outcome_ == rules::Outcome::ongoing && may_end_now && !opposition_stands())
    {
        settle_outcome();
        return true;
    }
    // A creature in a jetpack's flight lands before its turn goes on.
    const bool flying = actor_ != 0 && actor.ground && actor.ground->flying && actor.able();
    if (outcome_ == rules::Outcome::ongoing && (actor_ == 0 || !actor.aiming) && !flying &&
        (actor_ == 0 || actor.initiative == 0 || !actor.able() ||
         (actor.half_moves == 0 && actor.attacks() == 0 && !move_origin_)))
    {
        next_actor(may_end_now);
        if (outcome_ == rules::Outcome::ongoing && may_end_now && !opposition_stands())
        {
            settle_outcome();
        }
    }
    return true;
}

// Yes to "Attack Ally" (cbtacts.pas, CheckAttackAlly): the scripts hear that
// the party attacked its own (ATTACKED_ALLIES), and each NPC still on its feet
// turns hostile and drops its target.
void Session::turn_against_party(const std::vector<EntityId> &turning)
{
    forget_snapshot();
    allies_attacked_ = true;
    for (const auto id : turning)
    {
        if (auto *f = find(id); f && f->condition == Condition::okay)
        {
            f->side = Side::opposition;
            f->lock = 0;
        }
    }
    ++revision_;
}

// Alt+X under STING on a party member's turn (combat.pas, ManualControl;
// cbtacts.pas, VictoryCheat): each enemy still on the field drops dead, no
// effect of its death running, and every creature's actions end, so the
// round ends with the party's win.
bool Session::sting_victory()
{
    const auto *actor = find(actor_);
    if (game_ != GoldBoxGame::pool_of_radiance || outcome_ != rules::Outcome::ongoing || !actor ||
        actor->side != Side::party)
    {
        return false;
    }
    forget_snapshot();
    log({"The Gods intervene!", {}});
    for (auto &f : fighters_)
    {
        const bool on_the_field = f.condition == Condition::okay ||
                                  f.condition == Condition::unconscious ||
                                  f.condition == Condition::dying;
        if (f.side == Side::opposition && on_the_field)
        {
            f.condition = Condition::dead;
            f.hit_points = 0;
        }
        end_actions(f);
    }
    ++revision_;
    next_actor();
    return true;
}

namespace
{
// The counts a party member's inventory keeps, which its profile's items
// leave out: its usable items' charges or stacks, and how many of what its
// missile shoots it has.
void take_counts(Fighter &f, const std::vector<rules::CarriedEquipment> &inventory,
                 const Content &content)
{
    for (const auto &carried : inventory)
    {
        const auto record = por::item_of_original_key(carried.definition);
        if (carried.equipment_index < 0 || !record)
        {
            continue;
        }
        const int count = static_cast<int>(carried.quantity);
        for (auto &usable : f.numbers.items)
        {
            if (usable.ordinal != carried.equipment_index)
            {
                continue;
            }
            f.item_ids.emplace_back(usable.ordinal, carried.inventory_id);
            if (usable.charges > 0)
            {
                usable.charges = count;
            }
            else
            {
                usable.quantity = count > 1 ? count : 0;
            }
        }
        auto &missile = f.numbers.missile;
        if (!missile || missile->needs_no_ammunition || f.shot_item || f.numbers.weapon_type < 0 ||
            static_cast<std::size_t>(f.numbers.weapon_type) >= content.item_types.size())
        {
            continue;
        }
        const auto &launcher = content.item_types[static_cast<std::size_t>(f.numbers.weapon_type)];
        const bool shot =
            missile->thrown ? record->type == f.numbers.weapon_type
                            : launcher_shoots(launcher, record->type, content.game) &&
                                  original_item::is_ammunition(content.game, *record) &&
                                  original_item::has_ammunition_enchantment(content.game, *record);
        if (shot)
        {
            f.shot_item = carried.inventory_id;
            missile->quantity = count > 1 ? count : 0;
        }
    }
}

std::optional<std::vector<Held>>
decode_party_equipment(std::span<const rules::CarriedEquipment> pack,
                       std::span<const por::ItemTemplate> item_types, GoldBoxGame game)
{
    std::vector<Held> held;
    for (const auto &carried : pack)
    {
        const auto item = por::item_of_original_key(carried.definition);
        if (!item || item->type >= item_types.size())
        {
            if (carried.equipment_index >= 0)
            {
                return std::nullopt;
            }
            continue;
        }
        Held h{{*item, item_types[item->type]}, carried.inventory_id, carried.name};
        for (const auto &child : carried.linked_scrolls)
        {
            auto raw = por::item_of_original_key(child.definition);
            if (item->type != 73 || !raw || (raw->type != 39 && raw->type != 40) ||
                raw->type >= item_types.size() || child.readied > 255 || child.quantity > 255)
            {
                throw std::runtime_error("Invalid scroll bundle");
            }
            raw->raw[52] = raw->readied_raw = static_cast<std::uint8_t>(child.readied);
            raw->raw[57] = raw->stack_size = static_cast<std::uint8_t>(child.quantity);
            h.linked_scrolls.push_back({{*raw, item_types[raw->type]}, child.name});
        }
        // A hammer an earlier fight conjured goes as its spell does.
        h.conjured = is_spiritual_hammer(*item, game);
        const auto count = static_cast<int>(carried.quantity);
        if (count > 0 && !original_scroll_type(game, item->type, h.carried.type.worn_location) &&
            item->effect_codes[1] > 0 && item->effect_codes[2] < 0x80 && item->effect_codes[0] > 0)
        {
            h.carried.item.raw[60] = h.carried.item.effect_codes[0] =
                static_cast<std::uint8_t>(count);
        }
        else if ((count > 1 || item->stack_size > 0) && held_count(h.carried, game) != count &&
                 !original_scroll_type(game, item->type, h.carried.type.worn_location))
        {
            h.carried.item.stack_size = static_cast<std::uint8_t>(count);
            h.carried.item.raw[57] = h.carried.item.stack_size;
        }
        set_readied(h, carried.equipment_index >= 0);
        h.readied_order = carried.equipment_index;
        h.start_count = held_count(h.carried, game);
        held.push_back(std::move(h));
    }
    return held;
}

// What a party member readies from in the fight: its record and carried items.
void take_gear(Fighter &f, const rules::Participant &p, const Content &content)
{
    auto record = decode_fight_record(p.character_record);
    if (!record)
    {
        return;
    }
    auto decoded = decode_party_equipment(p.inventory, content.item_types, content.game);
    if (!decoded)
    {
        return;
    }
    auto held = std::move(*decoded);
    std::vector<int> order;
    for (std::size_t at = 0; at < held.size(); ++at)
    {
        if (held[at].readied_order >= 0)
        {
            order.push_back(static_cast<int>(at));
        }
    }
    std::ranges::sort(order,
                      [&held](int a, int b)
                      {
                          return held[static_cast<std::size_t>(a)].readied_order <
                                 held[static_cast<std::size_t>(b)].readied_order;
                      });
    f.record = std::move(*record);
    f.held = std::move(held);
    f.worked_from = std::move(order);
}

// What a monster readies from: its record and all it carries, as its
// numbers were worked out from them.
void take_monster_gear(Fighter &f, const MonsterGear &gear, GoldBoxGame game)
{
    f.record = gear.record;
    f.weighs_unreadied = true;
    for (std::size_t at = 0; at < gear.carried.size(); ++at)
    {
        Held h{gear.carried[at]};
        if (at < gear.item_names.size())
        {
            h.name = gear.item_names[at];
        }
        h.readied_order = h.carried.item.readied() ? static_cast<int>(at) : -1;
        h.start_count = held_count(h.carried, game);
        f.held.push_back(std::move(h));
        f.worked_from.push_back(static_cast<int>(at));
    }
}

// What the difficulty does to a creature as its fight begins
// (rules::OriginalStrength). A thrown weapon's empty-handed THAC0 moves with
// its THAC0, for when the last one is thrown.
void strengthen(Combatant &numbers, const rules::OriginalStrength &strength)
{
    if (strength.hit_points_percent != 100)
    {
        const auto scaled = [percent = static_cast<int>(strength.hit_points_percent)](int points)
        {
            return std::max(points * percent / 100, 1);
        };
        numbers.hit_points = scaled(numbers.hit_points);
        numbers.max_hit_points = scaled(numbers.max_hit_points);
    }
    numbers.thac0 -= strength.to_hit;
    if (numbers.missile)
    {
        numbers.missile->empty_handed_thac0 -= strength.to_hit;
    }
    numbers.armor_class -= strength.armor_class_bonus;
    numbers.rear_armor_class -= strength.armor_class_bonus;
}

// What a fight takes from its game's content, a new fight and a restored one
// alike.
void apply_content(Session &session, const Content &content, bool gazes_played)
{
    session.know_item_words(content.buck_rogers_item_words);
    session.play_gazes(gazes_played);
    session.move_as_the_original(content.original_movement);
    session.follow_gateway_options(content);
    session.limit_party_area_spells(content.party_spell_limits);
}
} // namespace

std::unique_ptr<rules::CombatSession> create_session(rules::Identity identity,
                                                     rules::Encounter encounter, std::uint64_t seed,
                                                     const Content &content, bool gazes_played)
{
    std::vector<Fighter> fighters;
    std::vector<std::string> enemy_types;
    const auto count_enemy = [&](const rules::Participant &p, const Fighter &f)
    {
        if (f.side == Side::opposition && f.condition == Condition::okay)
        {
            enemy_types.push_back(p.opposition_type.empty() ? f.name : p.opposition_type);
        }
    };
    // The party's own members, who fight from their profiles.
    std::vector<rules::EntityId> members;
    for (auto &p : encounter.participants)
    {
        Fighter f;
        f.id = p.id;
        f.name = std::move(p.name);
        f.definition = p.definition;
        f.side = p.side;
        f.cell = p.cell;
        f.footprint = p.footprint;
        f.facing_left = p.facing_left;
        f.starting_facing = p.facing;
        f.surprised = p.surprised;
        if (is_buck_rogers(game_of(identity)))
        {
            f.ground = ground_fighter(p, f.name);
            f.hit_points = f.ground->creature().hit_points;
            f.numbers = ground_combatant(*f.ground,
                                         ground_numbers(f.ground->creature(), f.ground->gear.items,
                                                        f.ground->gear.types, false));
            const auto status = status_of(f.ground->creature());
            f.condition = status == BuckRogersStatus::dead || status == BuckRogersStatus::gone
                              ? Condition::dead
                          : f.hit_points <= 0 || !can_act(status) ? Condition::unconscious
                                                                  : Condition::okay;
            count_enemy(p, f);
            fighters.push_back(std::move(f));
            continue;
        }
        if (!p.character_profile.empty())
        {
            const auto numbers = Combatant::decode(p.character_profile, content.game);
            if (!numbers)
            {
                throw std::runtime_error("A party member has no original-rules profile: " + f.name);
            }
            f.numbers = *numbers;
            members.push_back(f.id);
            take_counts(f, p.inventory, content);
            take_gear(f, p, content);
            // A member the game marks as an NPC fights with the flag and its
            // morale in its record, as ADD NPC writes them (eclvm.pas,
            // EclAddNpc).
            if (p.npc_byte)
            {
                f.numbers.morale = *p.npc_byte;
                if (f.record)
                {
                    f.record->npc_flag = *p.npc_byte;
                }
            }
            // A member's last fight left it the spells it had not cast, which
            // it keeps until a day's rest memorizes them again, and the
            // conditions that outlast fights and rests (lasting_condition).
            if (p.state && !p.state->resources.empty())
            {
                const auto carried = carried_state(p.state->resources, content.game);
                if (carried.last_fight)
                {
                    f.numbers.spells = carried.last_fight->spells;
                    if (content.game == GoldBoxGame::pool_of_radiance &&
                        std::ranges::find(carried.conditions, pool_animation, &Effect::code) !=
                            carried.conditions.end())
                    {
                        apply_pool_animation(f.numbers,
                                             carried.last_fight->morale == pool_animated_npc);
                    }
                }
                // The saved list is authoritative, including repeated records of one type.
                std::erase_if(f.numbers.effects,
                              [&](const Effect &derived)
                              {
                                  return std::ranges::any_of(carried.conditions,
                                                             [&](const Effect &kept)
                                                             {
                                                                 return kept.saved_native_id &&
                                                                        kept.code == derived.code;
                                                             });
                              });
                for (const auto &kept : carried.conditions)
                {
                    if (kept.saved_native_id ||
                        std::ranges::find(f.numbers.effects, kept.code, &Effect::code) ==
                            f.numbers.effects.end())
                    {
                        f.numbers.effects.push_back(kept);
                    }
                }
            }

#ifndef PRODUCTION_BUILD
            if (p.state)
            {
                keep_granted_spells(f, *p.state, content.game);
            }
#endif
        }
        else if (const auto found = content.bestiary.find(p.definition);
                 found != content.bestiary.end())
        {
            f.numbers = found->second;
            if (p.npc_byte)
            {
                f.numbers.morale = *p.npc_byte;
            }
            if (const auto gear = content.gear.find(p.definition); gear != content.gear.end())
            {
                take_monster_gear(f, gear->second, content.game);
            }
        }
        else
        {
            throw std::runtime_error("No original-rules record for " + p.definition);
        }
        if (content.game == GoldBoxGame::dark_queen_of_krynn)
        {
            for (const auto &effect : f.numbers.effects)
            {
                if (dark_queen_effect::unimplemented(effect.code))
                {
                    throw std::runtime_error(
                        "Dark Queen effect " +
                        std::to_string(effect.code - dark_queen_effect::offset) +
                        " is not implemented yet");
                }
            }
        }
        strengthen(f.numbers, p.original_strength);
        f.hit_points = p.state ? p.state->hit_points : f.numbers.hit_points;
        if (p.state && p.state->dead)
        {
            f.condition = Condition::dead;
        }
        else if (p.state && p.state->description == stoned_description)
        {
            f.condition = Condition::stoned;
            f.hit_points = 0;
        }
        else if (f.hit_points <= 0)
        {
            f.condition = p.state && p.state->description == dying_description
                              ? Condition::dying
                              : Condition::unconscious;
            f.hit_points = 0;
        }
        else if (p.summoning_reserve)
        {
            f.condition = Condition::fled;
            f.arrival_round = gated_reserve_round;
            f.numbers.morale |= 0x32;
        }
        else if (p.arrival_round > 0)
        {
            f.condition = Condition::fled;
            f.arrival_round = static_cast<int>(p.arrival_round);
        }
        else if (game_of(identity) == GoldBoxGame::champions_of_krynn && f.record &&
                 f.record->status == 9)
        {
            // The native REMOVED status is a gated reserve. Sir Lebaum's
            // four ghasts wait off the arena until his power brings them in.
            f.condition = Condition::fled;
            f.arrival_round = gated_reserve_round;
        }
        count_enemy(p, f);
        fighters.push_back(std::move(f));
    }
    // In a "no magic" fight every fighter holds the bar, so it lasts as the
    // fight's effects are kept.
    if (encounter.no_magic)
    {
        for (auto &f : fighters)
        {
            f.numbers.effects.push_back({effect::no_magic, 0, 0, false});
        }
    }
    // So does the weather.
    if (encounter.weather != rules::Weather::clear)
    {
        const int code =
            encounter.weather == rules::Weather::snow ? effect::snowbound : effect::rainbound;
        for (auto &f : fighters)
        {
            f.numbers.effects.push_back({code, 0, 0, false});
        }
    }
    // A creature fighting beside the party, not in it, without a morale of
    // its own takes the encounter's (combatst.pas, InitCreatureCombatData,
    // notPcNpc); the party's NPCs keep their own.
    const auto threshold = std::min(encounter.morale, 100U);
    for (auto &f : fighters)
    {
        const auto own = f.numbers.morale & 0x7F;
        if (f.side == Side::party && f.numbers.morale >= non_player && (own == 0 || own > 102) &&
            std::ranges::find(members, f.id) == members.end())
        {
            // The original stored the threshold unhalved, so an ally's morale
            // was twice the encounter's and failed every check from 52 up (an
            // obvious bug, fixed).
            f.numbers.morale = non_player + threshold / 2;
        }
    }
    // Named before it is handed over: GCC reads a vector built inside a
    // temporary aggregate as perhaps uninitialized.
    FightSetup setup{
        .identity = std::move(identity),
        .board = std::move(encounter.battlefield),
        .fighters = std::move(fighters),
        .opening_opposition = rules::opening_opposition(enemy_types),
        .seed = seed,
        .morale = threshold,
        .outdoors = encounter.outdoors,
        .escape_ends_fight = encounter.escape_ends_fight,
        .party_facing = encounter.party_facing,
        .party_move_modifier = encounter.party_move_modifier,
        .crystals = encounter.crystals,
        .frightening_surprise = encounter.frightening_surprise,
        .turning_tries = encounter.turning_tries,
        .turning_penalty = encounter.turning_penalty,
        .time_minutes = encounter.time_minutes,
        .zero_gravity = encounter.zero_gravity,
        .underwater = content.game == GoldBoxGame::dark_queen_of_krynn && encounter.underwater,
        .gateway_underwater =
            content.game == GoldBoxGame::gateway_to_the_savage_frontier && encounter.underwater,
        .summoning_ground = std::move(encounter.summoning_ground),
    };
    auto session = std::make_unique<Session>(std::move(setup));
    session->know_item_types(content.item_types);
    apply_content(*session, content, gazes_played);
    session->pair_lovers(std::move(encounter.romance));
    return session;
}

std::unique_ptr<rules::CombatSession> restore_session(rules::Identity identity,
                                                      std::string_view checkpoint,
                                                      const Content &content, bool gazes_played)
{
    auto session = Session::restored(std::move(identity), checkpoint, content);
    apply_content(*session, content, gazes_played);
    return session;
}

} // namespace opengold::original::detail
