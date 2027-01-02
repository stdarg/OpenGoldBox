#include "champions_rules.h"
#include "combat_session.h"
#include "dark_queen_effects.h"
#include "dark_queen_progression.h"
#include "dark_queen_rules.h"
#include "death_knights_effects.h"
#include "effect_views.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_upkeep.h"
#include "death_knights_rules.h"
#include "history_entries.h"
#include "opengold/dice.h"
#include "opengold/original.h"
#include "opengold/dark_queen_records.h"
#include "opengold/original_class_facts.h"
#include "opengold/original_combat.h"
#include "opengold/original_spells.h"
#include "camp_magic.h"
#include "check_dice.h"
#include "rules_module.h"
#include "sheet_display.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// The original rules as the rules module the game's fights and party run
// through (docs/CAMPAIGN-GUIDE.md, plan step 4). A fight and a character's
// numbers in it are built; camp, magic, training and the temple come with the
// plan's later steps, and say so until then.
//
// The original rules as the campaign uses them outside a fight.
// Map of this file, top to bottom:
//   OriginalModule  the class, after the helpers that turn a sheet into the
//                   original's record
//   fights          create, restore, character_profile
//   gear            equipment_info to weapon_attack
//   spells chosen   spell_choice_options, check_preparations
//   checks          ability_check, roll_ability_check
//   advancement     train_at_hall, advancement_options, take_advancement,
//                   drain_character, change_class, aging and raising
//   time and rest   recover, end_rest, pass_time, elapse, clock_changes
//   temples, harm   temple_service, hazard_attack
//   camp magic      camp_actions, use_camp_action, potions, scrolls
// The tables and formulas are in original_rules.cpp and the games' own files, a
// fight in combat_session.cpp, camp spells' effects in camp_magic.cpp.
namespace opengold::original
{
namespace
{

using namespace rules;
using namespace history;

// Where an item type is readied (ITEMS byte 0, C_Equip): a weapon, a
// shield, armor; gauntlets to boots in their own places, rings two at most
// (readying_refusal).
constexpr std::uint8_t weapon_place = 0, shield_place = 1, armor_place = 2;

} // namespace

// A sheet's original numbers, which only a character made under the original
// rules has.
const CharacterSheet::Original &original_numbers(const CharacterSheet &sheet)
{
    if (!sheet.original)
    {
        throw std::invalid_argument("This character was not made under the original rules");
    }
    return *sheet.original;
}

std::string_view refusal_message(ReadyRefusal refusal)
{
    switch (refusal)
    {
    case ReadyRefusal::wrong_class:
        return "Wrong Class";
    case ReadyRefusal::kender_only:
        return "Usable Only By Kender";
    case ReadyRefusal::wrong_magical_order:
        return "Wrong Magical Order";
    case ReadyRefusal::thief_level_too_low:
        return "Thief Level Too Low";
    case ReadyRefusal::place_taken:
        return "Already using another item there";
    case ReadyRefusal::hands_full:
        return "Your hands are full!";
    }
    return "Wrong Class";
}

namespace
{

KrynnOrders krynn_orders(const CharacterSheet &sheet)
{
    const auto &n = original_numbers(sheet);
    return {n.deity, n.robe_order, n.knight_order};
}

std::optional<int> class_experience(const CharacterSheet &sheet, ClassSlot slot, int level)
{
    const auto game = game_of(sheet.identity);
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        return dark_queen_experience_for_level(slot, level, krynn_orders(sheet));
    }
    if (game == GoldBoxGame::death_knights_of_krynn)
    {
        return death_knights_experience_for_level(slot, level, krynn_orders(sheet));
    }
    return game == GoldBoxGame::champions_of_krynn
               ? champions_experience_for_level(slot, level, krynn_orders(sheet))
               : experience_for_level(slot, level, game);
}

// The classes the character would train in at a hall with this much
// experience, before Curse and Gateway pick one of them (ready_classes).
std::vector<ClassSlot> classes_with_experience(const CharacterSheet &sheet, unsigned experience)
{
    const auto &numbers = original_numbers(sheet);
    const auto capped = std::min<unsigned>(experience, std::numeric_limits<int>::max());
    const auto game = game_of(sheet.identity);
    auto ready = classes_ready_to_train(static_cast<Race>(numbers.race), numbers.class_levels,
                                        sheet.scores, static_cast<int>(capped), game);
    if (krynn_game(game))
    {
        ready.clear();
        for (std::size_t at = 0; at < class_slot_count; ++at)
        {
            const auto slot = static_cast<ClassSlot>(at);
            const auto level = numbers.class_levels[at];
            const auto needed = class_experience(sheet, slot, level + 1);
            const auto limit =
                game == GoldBoxGame::dark_queen_of_krynn
                    ? std::optional<int>{dark_queen_level_limit(static_cast<Race>(numbers.race),
                                                                slot, krynn_orders(sheet))}
                    : racial_level_limit(static_cast<Race>(numbers.race), slot, sheet.scores, game);
            if (level > 0 && needed && *needed <= static_cast<int>(capped) &&
                (!limit || level < *limit))
            {
                ready.push_back(slot);
            }
        }
    }
    return ready;
}

// The classes the character trains at one visit to a hall. Curse and Gateway
// train one: the ready class whose next level needs the most experience (their
// TrainingMenu, which read every class at the last one's level; each is read
// at its own here, docs/CAMPAIGN-GUIDE.md, Bugs).
std::vector<ClassSlot> ready_classes(const CharacterSheet &sheet, unsigned experience)
{
    auto ready = classes_with_experience(sheet, experience);
    const auto game = game_of(sheet.identity);
    if (ready.size() > 1 && trains_one_class_a_visit(game))
    {
        const auto &numbers = original_numbers(sheet);
        const auto needed = [&](ClassSlot slot)
        {
            return experience_for_level(slot, level_in(numbers.class_levels, slot) + 1, game)
                .value_or(0);
        };
        const auto most = *std::ranges::max_element(ready, {}, needed);
        ready = {most};
    }
    return ready;
}

// Each class the character has levels in and why it gains none now, for its
// sheet: the tests ready_classes makes, one class at a time, so a class reads
// "ready" here exactly when a hall could train it. Curse and Gateway
// train one ready class a visit; the others stay ready.
std::vector<AdvancementRow> advancement_rows(const CharacterSheet &sheet, unsigned experience)
{
    const auto &numbers = original_numbers(sheet);
    const auto capped = std::min<unsigned>(experience, std::numeric_limits<int>::max());
    const auto game = game_of(sheet.identity);
    const auto race = static_cast<Race>(numbers.race);
    // The levels its fights count: an earlier class's too once it counts again.
    const auto counting = active_class_levels(numbers);
    std::vector<AdvancementRow> rows;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const auto slot = static_cast<ClassSlot>(at);
        const int level = numbers.class_levels[at], earlier = numbers.earlier_class_levels[at];
        if (level == 0 && earlier == 0)
        {
            continue;
        }
        const std::string label(krynn_game(game) && slot == ClassSlot::monk
                                    ? std::string_view("Knight")
                                    : class_slot_label(slot));
        AdvancementRow row{std::string(class_slot_id(slot, game)),
                           {"{class}", {{"class", label, true}}, {}, {}},
                           level > 0 ? level : earlier,
                           counting[at] > level ? AdvancementState::earlier_class_counting
                                                : AdvancementState::earlier_class_dormant,
                           {},
                           {}};
        if (level > 0)
        {
            const auto needed = class_experience(sheet, slot, level + 1);
            const auto orders = krynn_orders(sheet);
            const bool native = game == GoldBoxGame::dark_queen_of_krynn;
            const auto limit = native
                                   ? std::optional<int>{dark_queen_level_limit(race, slot, orders)}
                                   : racial_level_limit(race, slot, sheet.scores, game);
            const auto cap = krynn_game(game) ? std::nullopt : class_level_cap(slot, game);
            // Dark Queen's Sword knight stops at its order's level, which the
            // Rose passes (dark_queen_level_limit); a Rose knight's and an
            // unlimited class's 40 is the table's end.
            const bool order_stops = native && slot == ClassSlot::monk && orders.knight == 2;
            // The first cause that holds names the stop: no further level,
            // then the game's cap, which no race passes, then the race or order.
            row.state = !needed                    ? AdvancementState::table_end
                        : cap && level >= *cap     ? AdvancementState::game_cap
                        : limit && level >= *limit ? (order_stops ? AdvancementState::order_limit
                                                                  : AdvancementState::race_limit)
                        : *needed <= static_cast<int>(capped) ? AdvancementState::ready
                                                              : AdvancementState::needs_experience;
            if (needed && (row.state == AdvancementState::ready ||
                           row.state == AdvancementState::needs_experience))
            {
                row.next_level_experience = static_cast<unsigned>(*needed);
                row.experience_needed =
                    static_cast<unsigned>(std::max(0, *needed - static_cast<int>(capped)));
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

// Pool of Radiance's choice of the class Restoration raises (magic.pas,
// SpellRestoration): scanning the classes in order, any the character has
// that its race's limit lets rise, the next taking the place of the one
// chosen when its level is no higher and its next level needs less
// experience. Unlike the later games, the drained class itself plays no part.
std::optional<ClassSlot> pool_restored_class(const CharacterSheet &sheet)
{
    const auto &numbers = original_numbers(sheet);
    const auto race = static_cast<Race>(numbers.race);
    int lowest_level = std::numeric_limits<int>::max();
    int least_needed = std::numeric_limits<int>::max();
    std::optional<ClassSlot> chosen;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const auto slot = static_cast<ClassSlot>(at);
        const int level = numbers.class_levels[at];
        const auto needed = experience_for_level(slot, level + 1, GoldBoxGame::pool_of_radiance);
        const auto limit =
            racial_level_limit(race, slot, sheet.scores, GoldBoxGame::pool_of_radiance);
        if (level > 0 && level <= lowest_level && needed && *needed < least_needed &&
            (!limit || level < *limit))
        {
            lowest_level = level;
            least_needed = *needed;
            chosen = slot;
        }
    }
    return chosen;
}

// What Restoration would give back (magic.pas, SpellRestoration): a level of
// the class below its peak whose next level needs the least experience (the
// later class on a tie; Pool of Radiance chooses its own way,
// pool_restored_class), with the drained Hit Points' share of each level
// lost; nothing when no class is below its peak.
std::optional<Restoration> restoration_of(const CharacterSheet &sheet)
{
    const auto &numbers = original_numbers(sheet);
    const auto game = game_of(sheet.identity);
    int levels_lost = 0, drained_classes = 0;
    int least_needed = std::numeric_limits<int>::max();
    std::optional<ClassSlot> chosen;
    static constexpr std::array canonical_order{
        ClassSlot::cleric, ClassSlot::druid,      ClassSlot::fighter, ClassSlot::paladin,
        ClassSlot::ranger, ClassSlot::magic_user, ClassSlot::thief,   ClassSlot::monk};
    const auto order = game == GoldBoxGame::dark_queen_of_krynn
                           ? std::span<const ClassSlot>{native_class_order}
                           : std::span<const ClassSlot>{canonical_order};
    for (const auto slot : order)
    {
        const auto at = static_cast<std::size_t>(slot);
        const int level = numbers.class_levels[at], peak = numbers.peak_class_levels[at];
        drained_classes += peak > 0 ? 1 : 0;
        if (level >= peak)
        {
            continue;
        }
        levels_lost += peak - level;
        const int needed =
            (game == GoldBoxGame::dark_queen_of_krynn ? class_experience(sheet, slot, level + 1)
                                                      : experience_for_level(slot, level + 1, game))
                .value_or(std::numeric_limits<int>::max());
        if (needed <= least_needed)
        {
            least_needed = needed;
            chosen = slot;
        }
    }
    if (chosen && game == GoldBoxGame::pool_of_radiance)
    {
        chosen = pool_restored_class(sheet);
    }
    if (!chosen)
    {
        return std::nullopt;
    }
    const int missing_hit_points =
        uses_native_drain(game) && numbers.native_previous_max_hit_points > 0
            ? std::max(0, numbers.native_previous_max_hit_points - sheet.hit_points)
            : numbers.drained_hit_points;
    const int hit_points = missing_hit_points / levels_lost;
    const int restored_level = level_in(numbers.class_levels, *chosen) + 1;
    Restoration result{*chosen, hit_points,
                       restored_rolled_hit_points(*chosen, restored_level, hit_points,
                                                  sheet.scores[Ability::constitution],
                                                  drained_classes, game),
                       std::nullopt};
    if (uses_native_drain(game) && numbers.native_previous_max_hit_points > 0)
    {
        const auto current = static_cast<unsigned>(std::max(0, numbers.experience));
        result.native_experience = levels_lost == 1 && current < numbers.native_previous_experience
                                       ? numbers.native_previous_experience
                                       : static_cast<unsigned>(std::max(0, least_needed));
    }
    return result;
}

// The slots a character has for a spell's class and level.
int slots_for(const CharacterSheet::Original &numbers, const Spell &known)
{
    if (known.caster_class == SpellClass::cleric && known.level == 0)
    {
        return numbers.deity_spell_slots[0];
    }
    const auto &slots = known.caster_class == SpellClass::cleric  ? numbers.cleric_slots
                        : known.caster_class == SpellClass::druid ? numbers.druid_slots
                                                                  : numbers.magic_user_slots;
    return known.level >= 1 && known.level <= static_cast<int>(slots.size())
               ? slots[static_cast<std::size_t>(known.level - 1)]
               : 0;
}

// Forgets the memorized spells a character has no slots left for, the first
// memorized kept. A mage keeps the moon's extra spells as well, except where
// the game gives them only at a spell level the mage has slots of.
template <typename Entry, typename NumberOf>
void trim_to_slots(std::vector<Entry> &spells, const NumberOf &number_of,
                   const CharacterSheet::Original &numbers, GoldBoxGame game)
{
    const int moon = krynn_game(game) ? krynn_moon_allowance(numbers) : 0;
    std::map<std::pair<SpellClass, int>, int> taken;
    int extra = 0;
    std::erase_if(spells,
                  [&](const Entry &entry)
                  {
                      const auto *known = spell(number_of(entry), game);
                      if (!known)
                      {
                          return true;
                      }
                      const int base = slots_for(numbers, *known);
                      if (++taken[{known->caster_class, known->level}] <= base)
                      {
                          return false;
                      }
                      return known->caster_class != SpellClass::magic_user ||
                             (base == 0 && game != GoldBoxGame::champions_of_krynn) ||
                             ++extra > moon;
                  });
}

// Marks a character for the level the game gives back (lasting_changes).
void mark_restoring(const CharacterSheet &sheet, VitalState &state)
{
    change_conditions(sheet, state,
                      [](std::vector<Effect> &effects)
                      {
                          if (std::ranges::find(effects, restoring, &Effect::code) == effects.end())
                          {
                              effects.push_back({restoring, 0, 0, false});
                          }
                      });
}

// The classes whose items a character may use: its current ones, and a
// dual-class human's earlier one once it is below the highest level it has
// (classcal.pas, RecalcClassStats).
ClassLevels usable_class_levels(const CharacterSheet::Original &numbers)
{
    auto levels = numbers.class_levels;
    const int highest = *std::ranges::max_element(numbers.class_levels);
    for (std::size_t at = 0; at < levels.size(); ++at)
    {
        const int earlier = numbers.earlier_class_levels[at];
        levels[at] += earlier > 0 && earlier < highest ? earlier : 0;
    }
    return levels;
}

// What the original's ready check reads of the character (item_user).
ItemUser sheet_item_user(const CharacterSheet &sheet)
{
    const auto &numbers = original_numbers(sheet);
    const auto game = game_of(sheet.identity);
    return {usability_of(usable_class_levels(numbers), game),
            record_race(static_cast<Race>(numbers.race), game),
            static_cast<unsigned>(numbers.robe_order),
            level_in(numbers.class_levels, ClassSlot::thief)};
}

// The sheet's numbers that follow from its class levels, worked out again.
void recount_levels(CharacterSheet &sheet)
{
    auto &numbers = *sheet.original;
    // A dual-class human's earlier class counts once its new class has
    // passed it (classcal.pas, RecalcClassStats and RecalcSpellSlots).
    const auto levels = active_class_levels(numbers);
    const auto game = game_of(sheet.identity);
    numbers.thac0 = thac0(levels, game);
    numbers.saving_throws = saving_throws(levels, game);
    numbers.thief_skills =
        thief_skills(static_cast<Race>(numbers.race), level_in(levels, ClassSlot::thief),
                     sheet.scores[Ability::dexterity], game);
    const auto slots = caster_slots(levels, sheet.scores[Ability::wisdom],
                                    sheet.scores[Ability::intelligence], game);
    numbers.cleric_slots = slots.cleric;
    numbers.druid_slots = slots.druid;
    numbers.magic_user_slots = slots.magic_user;
    std::vector<int> learned;
    for (const int number : numbers.known_spells)
    {
        if (spell(number)->caster_class == SpellClass::magic_user)
        {
            learned.push_back(number);
        }
    }
    numbers.known_spells = known_spells(levels, sheet.scores[Ability::wisdom], learned, game);
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        recalculate_dark_queen_numbers(numbers, sheet.scores);
    }
    else if (game == GoldBoxGame::death_knights_of_krynn)
    {
        recalculate_death_knights_numbers(numbers, sheet.scores);
    }
    else if (game == GoldBoxGame::champions_of_krynn)
    {
        recalculate_champions_numbers(numbers, sheet.scores);
    }
}

// A character's record as the original keeps one, from its sheet: what
// RecalcStats starts from before the items (chargen.pas sets these at
// creation). Its coins are the party's, which OpenGoldBox shares, so they
// weigh nothing here (docs/PROJECT-REFERENCE.md).
por::CharacterRecord character_record(const CharacterSheet &sheet)
{
    const auto &original = original_numbers(sheet);
    const auto score = [&sheet](Ability ability)
    {
        return static_cast<std::uint8_t>(std::clamp(sheet.scores[ability], 0, 255));
    };
    por::CharacterRecord record;
    // The record reads its spells and items by its game's numbers.
    record.game = game_of(sheet.identity);
    record.name = sheet.name;
    // The items its classes may use (chargen.pas, the item limits).
    record.item_limit = usability_of(usable_class_levels(original), record.game);
    const int highest = *std::ranges::max_element(original.class_levels);
    record.current_abilities = {score(Ability::strength),
                                score(Ability::intelligence),
                                score(Ability::wisdom),
                                score(Ability::dexterity),
                                score(Ability::constitution),
                                score(Ability::charisma),
                                static_cast<std::uint8_t>(original.exceptional_strength)};
    record.abilities = record.current_abilities;
    // Characters' blows take Strength; a fighter above level 6 strikes three
    // times in two rounds (chargen.pas, ClassCal). In Secret a fighter or
    // paladin strikes four times above level 12, a ranger above 14
    // (classcal.pas, RecalcClassStats).
    record.strength_bonus_flag_raw = 1;
    const int attacks = melee_attack_rate(active_class_levels(original), game_of(sheet.identity));
    record.base_attacks[0] = {static_cast<std::uint8_t>(attacks), {1, 2, 0}};
    record.base_thac0 = original.thac0;
    record.base_armor_class = 10;
    record.max_hit_points = static_cast<std::uint8_t>(std::clamp(sheet.hit_points, 1, 255));
    record.base_movement = 12;
    const auto &t = original.saving_throws;
    record.saves = {static_cast<std::uint8_t>(t[0]), static_cast<std::uint8_t>(t[1]),
                    static_cast<std::uint8_t>(t[2]), static_cast<std::uint8_t>(t[3]),
                    static_cast<std::uint8_t>(t[4])};
    // The record keeps the current levels and, apart, the earlier ones and
    // the level at the change of class, as the original's does.
    record.levels = record_levels(original.class_levels);
    record.levels_before_class_change = record_levels(original.earlier_class_levels);
    record.level_at_class_change = static_cast<std::uint8_t>(original.level_at_class_change);
    record.highest_level_raw = static_cast<std::uint8_t>(highest);
    // The original's race numbers run from 1 (dwarf) to 7 (human).
    record.race =
        static_cast<std::uint8_t>(record_race(static_cast<Race>(original.race), record.game));
    record.deity = static_cast<std::uint8_t>(original.deity);
    record.robe_order = static_cast<std::uint8_t>(original.robe_order);
    record.knight_order = static_cast<std::uint8_t>(original.knight_order);
    record.alignment = static_cast<std::uint8_t>(original.alignment);
    record.icon_size_raw =
        stands_two_squares_tall(static_cast<Race>(original.race), record.game) ? 2 : 1;
    for (const auto &id : sheet.prepared_spells)
    {
        if (const auto number = spell_number(id, game_of(sheet.identity)))
        {
            // As the game's own record holds it (canonical_spell undone).
            const int own = native_spell(*number, record.game);
            if (own > 0)
            {
                record.memorized_spells.push_back(static_cast<std::uint8_t>(own));
            }
        }
    }
    return record;
}

// The memorized magic-user spells a character has slots for, the first
// memorized first: those past the slots a Ring of Wizardry put away leaves
// are not cast (the original forgot them as the ring came off,
// docs/PROJECT-REFERENCE.md). Only the games whose rings double slots trim them;
// Dark Queen's moons give slots of their own, so its spells are kept whole.
std::vector<std::string> spells_with_slots(const CharacterSheet &sheet)
{
    const auto game = game_of(sheet.identity);
    static constexpr std::array ring_games{GoldBoxGame::curse_of_the_azure_bonds,
                                           GoldBoxGame::gateway_to_the_savage_frontier,
                                           GoldBoxGame::champions_of_krynn,
                                           GoldBoxGame::secret_of_the_silver_blades,
                                           GoldBoxGame::treasures_of_the_savage_frontier,
                                           GoldBoxGame::pools_of_darkness,
                                           GoldBoxGame::unlimited_adventures};
    if (std::ranges::find(ring_games, game) == ring_games.end())
    {
        return sheet.prepared_spells;
    }
    std::map<int, int> memorized;
    const int moon =
        game == GoldBoxGame::champions_of_krynn ? krynn_moon_allowance(*sheet.original) : 0;
    int bonus_used = 0;
    std::vector<std::string> kept;
    for (const auto &id : sheet.prepared_spells)
    {
        const auto number = spell_number(id, game);
        const auto *known = number ? spell(*number, game) : nullptr;
        if (known && known->caster_class == SpellClass::magic_user &&
            ++memorized[known->level] > slots_for(*sheet.original, *known) && ++bonus_used > moon)
        {
            continue;
        }
        kept.push_back(id);
    }
    return kept;
}

} // namespace

CharacterSheet worn_sheet(const CharacterSheet &sheet, std::span<const CarriedItem> carried)
{
    if (!sheet.original)
    {
        return sheet;
    }
    const auto game = game_of(sheet.identity);
    auto worn = sheet;
    auto &numbers = *worn.original;
    const auto scores = abilities_with_items(character_record(sheet), carried);
    worn.scores[Ability::strength] = scores.strength;
    worn.scores[Ability::intelligence] = scores.intelligence;
    worn.scores[Ability::wisdom] = scores.wisdom;
    worn.scores[Ability::dexterity] = scores.dexterity;
    worn.scores[Ability::constitution] = scores.constitution;
    worn.scores[Ability::charisma] = scores.charisma;
    numbers.exceptional_strength = scores.exceptional_strength;
    const auto helper = thief_skill_item(carried, game);
    if (helper != ThiefSkillItem::none ||
        worn.scores[Ability::dexterity] != sheet.scores[Ability::dexterity])
    {
        numbers.thief_skills =
            thief_skills(static_cast<Race>(numbers.race),
                         level_in(active_class_levels(numbers), ClassSlot::thief),
                         worn.scores[Ability::dexterity], game, helper);
    }
    numbers.magic_user_slots = magic_user_slots_with_items(numbers.magic_user_slots, carried, game);
    worn.prepared_spells = spells_with_slots(worn);
    return worn;
}

namespace
{

NativeProgression native_progression_of(const CharacterSheet &sheet)
{
    const auto &n = original_numbers(sheet);
    NativeProgression p;
    p.profession = n.profession;
    p.race = n.race;
    p.knight_order = n.knight_order;
    p.deity = n.deity;
    p.robe_order = n.robe_order;
    p.wisdom = sheet.scores[Ability::wisdom];
    p.female = sheet.gender == "Female";
    p.rolled_hit_points = n.rolled_hit_points;
    p.previous_max_hit_points = n.native_previous_max_hit_points;
    p.experience = static_cast<unsigned>(std::max(0, n.experience));
    p.previous_experience = n.native_previous_experience;
    p.peak_class_levels = n.peak_class_levels;
    return p;
}

} // namespace

// The Constitution saves against poison (90) and against spells and wands
// (97), and the elf's and half-elf's resistance to sleep and charm (107,
// 124). A dwarf's and a gnome's bonus against their foes (26, 18), their
// defense against giants (47), and a gnome's against bugbears (48).
// Every game's manual promises a dwarf and a halfling resistance to poison,
// so every game gives the save against poison (the owner, 2026-12-20). In
// the originals, Secret, Pools of Darkness and Treasures give it to no one
// (their chargen.pas), nor does Unlimited Adventures (the kit's create.c,
// race_start); Curse and Gateway add the Constitution to the number to roll
// instead of to the roll (classcal.pas, RecalcSaves), a slip that makes the
// save worse. Secret gives a gnome no defense against giants, nor does
// Unlimited Adventures, whose gnome strikes its foes (its effect 7) as the
// gnome's 18 does.
std::vector<int> innate_race_effects(int race, GoldBoxGame game)
{
    constexpr int dwarf = 1, elf = 2, gnome = 3, half_elf = 4, halfling = 5;
    constexpr int dwarf_attack = 26, gnome_attack = 18, giant_defense = 47, bugbear_defense = 48;
    std::vector<int> effects;
    const bool secret_or_kit = game == GoldBoxGame::secret_of_the_silver_blades ||
                               game == GoldBoxGame::unlimited_adventures;
    if (krynn_game(game))
    {
        if (race == dwarf || race == halfling)
        {
            effects.push_back(494); // Constitution against poison, spells and wands.
        }
        if (race == halfling) // The canonical combat race of a kender.
        {
            effects.push_back(492); // Fearless.
        }
        if (race == dwarf)
        {
            effects.push_back(dwarf_attack);
            effects.push_back(giant_defense);
        }
        if (race == elf)
        {
            effects.push_back(107);
        }
        if (race == half_elf)
        {
            effects.push_back(124);
        }
    }
    else
    {
        if (race == dwarf || race == halfling)
        {
            effects.push_back(90);
        }
        if (race == dwarf || race == halfling || race == gnome)
        {
            effects.push_back(97);
        }
        if (race == dwarf)
        {
            effects.push_back(dwarf_attack);
        }
        if (race == gnome)
        {
            effects.push_back(gnome_attack);
            effects.push_back(bugbear_defense);
        }
        if (race == dwarf || (race == gnome && !secret_or_kit))
        {
            effects.push_back(giant_defense);
        }
        if (race == elf)
        {
            effects.push_back(107);
        }
        if (race == half_elf)
        {
            effects.push_back(124);
        }
    }
    return effects;
}

bool stands_two_squares_tall(Race race, GoldBoxGame game)
{
    // In the six Realms games chargen.pas sets iconDimensions (Curse's
    // iconDim, Gateway's cgIconDim) to 1. Only the drawn iconSize varies
    // by race. The party rebuilds this record from the sheet for each fight.
    if (realms_game(game) || krynn_game(game))
    {
        return false;
    }
    const bool short_folk = race == Race::dwarf || race == Race::gnome || race == Race::halfling ||
                            race == Race::mountain_dwarf || race == Race::hill_dwarf ||
                            race == Race::kender;
    return !short_folk;
}

namespace
{
// The levels Restoration cast in the coming fight would give back, in the
// order it would (drained_level).
void mark_drained_levels(const CharacterSheet &sheet, Combatant &numbers)
{
    auto drained = sheet;
    for (int level = 0; level < original_numbers(sheet).drained_levels; ++level)
    {
        const auto given_back = restoration_of(drained);
        if (!given_back)
        {
            return;
        }
        numbers.effects.push_back({drained_level, 0,
                                   given_back->hit_points * static_cast<int>(class_slot_count) +
                                       static_cast<int>(given_back->slot),
                                   false});
        ++level_in(drained.original->class_levels, given_back->slot);
        drained.original->drained_hit_points -= given_back->hit_points;
    }
}
} // namespace

// A character's numbers with its readied items, as the original works them
// out at the start of every fight and turn (charhlp.pas, RecalcStats), and
// the innate effects each race gets at creation (chargen.pas).
Combatant character_combatant(const CharacterSheet &sheet, std::span<const CarriedItem> carried,
                              CombatantBreakdown *breakdown)
{
    // Its own scores, which its items change as the record's (abilities_with_items),
    // and the spells it has slots for with them.
    auto memorizing = sheet;
    const auto worn = worn_sheet(sheet, carried);
    memorizing.prepared_spells = worn.prepared_spells;
    memorizing.original->saving_throws = worn.original->saving_throws;
    auto c = combatant_from_record(character_record(memorizing), carried, {}, breakdown);
    if (game_of(sheet.identity) == GoldBoxGame::unlimited_adventures)
    {
        c.traits |= trait::mammal | trait::mind_spell_target; // create.c:1641
    }
    if (uses_native_drain(game_of(sheet.identity)))
    {
        c.native_progression = native_progression_of(sheet);
    }
    if (game_of(sheet.identity) == GoldBoxGame::dark_queen_of_krynn)
    {
        // Creation gives every hero immunity bit 2 (create.c, 1394), which a
        // charm or hold may take; the sheet keeps no immunities of its own.
        c.traits |= trait::mind_spell_target;
    }
    const auto innate = [&c](int code)
    {
        c.effects.push_back({code, 0, 255, false});
    };
    if (krynn_game(game_of(sheet.identity)))
    {
        const auto &n = *sheet.original;
        const auto marker =
            std::ranges::find(c.effects, death_knights_effect::casting_moon, &Effect::code);
        if (marker != c.effects.end())
        {
            marker->strength =
                4 * n.robe_order + n.krynn_moon_phases[static_cast<std::size_t>(n.robe_order - 1)];
        }
    }
    for (const int code : innate_race_effects(c.race, game_of(sheet.identity)))
    {
        innate(code);
    }
    // Curse's paladin is protected from evil, and its ranger strikes giants
    // harder (createPlayer in its reconstruction).
    if (protected_from_evil(c.class_levels))
    {
        constexpr int protection_from_evil = 8, protection_from_evil_aura = 45, disease_proof = 676;
        if (game_of(sheet.identity) == GoldBoxGame::pool_of_radiance)
        {
            innate(protection_from_evil_aura);
            innate(disease_proof);
        }
        else
        {
            innate(protection_from_evil);
        }
    }
    if (level_in(c.class_levels, ClassSlot::ranger) > 0)
    {
        innate(334);
    }
    // Its age, which Haste and Youth change in a fight (age_in_years).
    c.effects.push_back({age_in_years, 0, original_numbers(sheet).age, false});
    if (restoration_cast_in_fights(game_of(sheet.identity)))
    {
        mark_drained_levels(sheet, c);
    }
    return c;
}

namespace
{

class OriginalModule final : public RulesModule, public SheetDisplayRules
{
  public:
    explicit OriginalModule(Content content) : content_(std::move(content))
    {
    }

    [[nodiscard]] std::unique_ptr<RulesModule> clone() const override
    {
        return std::make_unique<OriginalModule>(*this);
    }

    [[nodiscard]] Identity identity() const override;
    [[nodiscard]] std::unique_ptr<CombatSession> create(Encounter encounter,
                                                        std::uint64_t seed) const override;
    [[nodiscard]] std::unique_ptr<CombatSession>
    restore(std::string_view checkpoint) const override;
    [[nodiscard]] CharacterProfile character_profile(const CharacterSheet &,
                                                     std::span<const std::string>) const override;
    [[nodiscard]] std::optional<bool>
    script_has_effect(const CharacterProfile &, const VitalState &, unsigned) const override;
    [[nodiscard]] EquipmentInfo equipment_info(std::string_view) const override;
    [[nodiscard]] unsigned carrying_capacity_pounds(const CharacterSheet &) const override;
    [[nodiscard]] InventoryLoad inventory_load(const CharacterSheet &sheet,
                                               std::span<const std::string> gear, unsigned carried,
                                               std::string_view record) const override;
    [[nodiscard]] bool can_use_item(const CharacterSheet &, std::string_view) const override;
    [[nodiscard]] std::vector<EquipmentChoice> equipment_choices(const CharacterSheet &,
                                                                 std::span<const std::string>,
                                                                 unsigned) const override;
    [[nodiscard]] CharacterSheet
    spell_target_as_worn(const CharacterSheet &sheet,
                         std::span<const std::string> gear) const override;
    [[nodiscard]] CharacterSheet sheet_as_worn(const CharacterSheet &,
                                               std::span<const std::string> gear) const override;
    [[nodiscard]] EquipmentChange equipment_change(const CharacterSheet &,
                                                   std::span<const std::string> candidates,
                                                   unsigned selected,
                                                   EquipmentOperation) const override;
    [[nodiscard]] WielderRebuff wielder_rebuff(const CharacterSheet &, const VitalState &,
                                               std::span<const std::string> gear,
                                               std::string_view item) const override;
    [[nodiscard]] bool stones_wielder(std::string_view item) const override;
    [[nodiscard]] std::vector<unsigned> readied_in_the_way(const CharacterSheet &,
                                                           std::span<const std::string> readied,
                                                           std::string_view item) const override;
    [[nodiscard]] GearRating gear_rating(const CharacterSheet &, std::span<const std::string> gear,
                                         int target_armor_class) const override;
    [[nodiscard]] std::optional<WeaponAttackView>
    weapon_attack(const CharacterSheet &, std::span<const std::string> gear,
                  int target_armor_class) const override;
    [[nodiscard]] bool suits(const CharacterSheet &, std::string_view key) const override;
    [[nodiscard]] SpellAccess spell_access(const CharacterSheet &) const override;
    [[nodiscard]] SpellChoiceOptions spell_choice_options(const CharacterSheet &,
                                                          SpellChoiceContext) const override;
    void validate_rest_preparations(const CharacterSheet &, const SpellChoices &,
                                    SpellChoiceContext) const override;
    void check_preparations(const CharacterSheet &, const SpellChoices &, SpellChoiceContext) const;
    void apply_spell_choices(CharacterSheet &, const SpellChoices &, SpellChoiceContext,
                             ChoiceCompleteness) const override;
    [[nodiscard]] AbilityCheckModifier ability_check(const CharacterSheet &,
                                                     std::span<const std::string> gear,
                                                     Ability ability,
                                                     std::string_view skill) const override;
    [[nodiscard]] unsigned climbing_chance(const CharacterSheet &, const VitalState &,
                                           std::span<const std::string> gear) const override;
    [[nodiscard]] unsigned check_chance(const CharacterSheet &, const VitalState &,
                                        std::span<const std::string> gear, Ability ability,
                                        std::string_view skill, int difficulty) const override;
    [[nodiscard]] AbilityCheckRoll roll_ability_check(const CharacterSheet &, const VitalState &,
                                                      std::span<const std::string> gear,
                                                      Ability ability, std::string_view skill,
                                                      RandomState &random_state) const override;
    [[nodiscard]] AbilityCheckRoll roll_ability_check_against(const CharacterSheet &,
                                                              const VitalState &,
                                                              std::span<const std::string>, Ability,
                                                              std::string_view, int difficulty,
                                                              RandomState &) const override;
    [[nodiscard]] unsigned experience_for_level(unsigned level) const override;
    [[nodiscard]] CreatureStats creature_stats(const Participant &creature) const override;
    [[nodiscard]] std::optional<VitalState> imported_state(const CharacterSheet &,
                                                           const VitalState &,
                                                           const CharacterSheet &) const override;
    [[nodiscard]] std::vector<TrainingReplacementOptions>
    rest_training_options(const CharacterSheet &, RestKind) const override;
    [[nodiscard]] std::vector<TrainingChoiceGroup>
    training_options(const CharacterSheet &) const override;
    [[nodiscard]] TrainingChoiceGroup
    hall_training_options(const CharacterSheet &,
                          std::span<const std::string> class_ids) const override;
    void train_at_hall(CharacterSheet &, std::string_view grant) const override;
    [[nodiscard]] AdvancementOptions advancement_options(const CharacterSheet &) const override;
    [[nodiscard]] std::vector<AdvancementOption>
    advancement_classes(const CharacterSheet &) const override;
    [[nodiscard]] AdvancementOptions advancement_options(const CharacterSheet &sheet,
                                                         const AdvancementChoice &) const override;
    [[nodiscard]] AdvancementChoice default_advancement(const CharacterSheet &) const override;
    [[nodiscard]] std::optional<AdvancementChoice>
    scripted_level_drain(const CharacterSheet &, RandomState &) const override;
    [[nodiscard]] CharacterSheet spell_choice_sheet(const CharacterSheet &,
                                                    const AdvancementChoice &) const override;
    bool advance_character(CharacterSheet &sheet, VitalState &state,
                           const AdvancementChoice &) const override;
    void take_advancement(CharacterSheet &sheet, VitalState &state,
                          const AdvancementChoice &) const;
    [[nodiscard]] bool ready_to_advance(const CharacterSheet &sheet,
                                        unsigned experience) const override;

    [[nodiscard]] bool plays_original_records() const override
    {
        return true;
    }

    [[nodiscard]] bool original_scroll_item(unsigned type, unsigned slot) const override
    {
        return original_scroll_type(content_.game, type, slot);
    }

    [[nodiscard]] bool trains_at_halls() const override
    {
        return true;
    }

    [[nodiscard]] bool usable_outside_combat(std::string_view item) const override;
    CampMiscast camp_miscast(const CharacterSheet &user, std::span<const std::string> gear,
                             RandomState &random_state) const override;
    [[nodiscard]] bool cursed_item(std::string_view item) const override;

    [[nodiscard]] CursedItemRelief cursed_item_relief() const override
    {
        return original::cursed_item_relief(content_.game);
    }

    [[nodiscard]] bool shoots(std::string_view weapon, std::string_view ammunition) const override;

    [[nodiscard]] std::vector<std::string> classes_to_train(const CharacterSheet &sheet,
                                                            unsigned experience) const override;
    void roll_advancement(const CharacterSheet &sheet, unsigned experience,
                          AdvancementChoice &choice, RandomState &random_state) const override;
    [[nodiscard]] unsigned experience_after_advance(const CharacterSheet &before,
                                                    unsigned experience) const override;
    [[nodiscard]] std::vector<AdvancementChoice>
    lasting_changes(const CharacterSheet &sheet, const VitalState &after) const override;
    [[nodiscard]] std::vector<AdvancementChoice>
    revival_changes(const CharacterSheet &sheet, Revival by, VitalState &state) const override;

    // The original's coins: 20 sp, 2 ep or 1/5 pp to the gold piece
    // (gdconsts.pas, coinValues). A design's prices are platinum, which the
    // party pays at 10 gold the piece (the user's answer, 2026-11-14).
    [[nodiscard]] std::array<std::uint64_t, 5> coin_worth() const override
    {
        if (krynn_game(content_.game))
        {
            return {1, 5, 10, 25, 50};
        }
        const std::uint64_t platinum =
            content_.game == GoldBoxGame::unlimited_adventures ? 2000 : 1000;
        return {1, 10, 100, 200, platinum};
    }

    [[nodiscard]] std::size_t price_coin() const override
    {
        return krynn_game(content_.game) ? 4 : 3;
    }

    void drain_character(CharacterSheet &sheet, VitalState &state, const Drain &drain) const;
    static void change_class(CharacterSheet &sheet, ClassSlot slot);
    void restore_character(CharacterSheet &sheet, VitalState &state,
                           const Restoration &given_back) const;
    [[nodiscard]] unsigned experience_after_lasting_change(const CharacterSheet &after,
                                                           const AdvancementChoice &change,
                                                           unsigned experience) const override;
    void raise_character(CharacterSheet &sheet, VitalState &state, Revival by) const;
    void apply_native_raise(CharacterSheet &sheet) const;
    void age_character(CharacterSheet &sheet, int years) const;
    static void lose_charisma(CharacterSheet &sheet, VitalState &state, int points);
    static void gain_from_manual(CharacterSheet &sheet, VitalState &state);
    static void refuse_romance(CharacterSheet &sheet, VitalState &state);
    [[nodiscard]] bool receives_experience(const CharacterSheet &sheet,
                                           const VitalState &state) const override;
    [[nodiscard]] unsigned experience_share(const CharacterSheet &sheet,
                                            unsigned award) const override;
    void recover(VitalState &state, const CharacterSheet &sheet) const override;

    [[nodiscard]] bool rests_any_length() const override
    {
        return true;
    }

    void recover_days(VitalState &state, const CharacterSheet &sheet, unsigned days) const override;
    void end_rest(VitalState &state, const CharacterSheet &sheet) const override;
    [[nodiscard]] std::vector<std::string> memorized_spells(const CharacterSheet &sheet,
                                                            const VitalState &state) const override;
    [[nodiscard]] std::vector<MemorizedAnew>
    memorizing_anew(const CharacterSheet &sheet, const VitalState &state,
                    const SpellChoices &choices) const override;
    void pass_time(VitalState &state, const CharacterSheet &sheet, std::uint64_t from,
                   std::uint64_t to) const override;
    [[nodiscard]] bool item_lasts(const VitalState &state, const CharacterSheet &sheet,
                                  std::string_view definition) const override;
    [[nodiscard]] std::optional<AdvancementChoice> join_calendar(const CharacterSheet &,
                                                                 std::uint64_t) const override;
    [[nodiscard]] std::vector<AdvancementChoice> clock_changes(const CharacterSheet &sheet,
                                                               const VitalState &state,
                                                               std::uint64_t from,
                                                               std::uint64_t to) const override;
    [[nodiscard]] RecoveryInfo recovery_info(const CharacterSheet &,
                                             const VitalState &) const override;
    void elapse(std::span<Participant>, std::chrono::milliseconds, RandomState &) const override;
    void validate_character_state(const CharacterSheet &, const VitalState &) const override;
    [[nodiscard]] RestPolicy long_rest_policy() const override;
    [[nodiscard]] RestPolicy short_rest_policy() const override;
    void set_hit_points(VitalState &, const CharacterSheet &, int) const override;

    void play_unplayed_gazes(bool played) override
    {
        gazes_played_ = played;
    }

    void move_as_the_original(bool on) override
    {
        content_.original_movement = on;
    }

    void spare_elves_from_ghouls(bool on) override
    {
        content_.ghouls_spare_elves = on;
    }

    void harm_stone_golem_only_by_plus_two(bool on) override
    {
        content_.stone_golem_needs_plus_two = on;
    }

    void limit_party_area_spells(const AreaSpellLimits &limits) override
    {
        content_.party_spell_limits = limits;
    }

    void forget_spells_past_worn_slots(bool on) override
    {
        forgets_past_worn_slots_ = on;
    }

    void apply_gear_hit_points(CharacterSheet &, VitalState *, std::span<const std::string>,
                               std::span<const std::string>) const override;
    void forget_spells_lost_with_gear(VitalState &state, const CharacterSheet &sheet,
                                      std::span<const std::string> gear_before,
                                      std::span<const std::string> gear_after) const override;

    [[nodiscard]] bool offers_temple_service(TempleService service) const override
    {
        return service != TempleService::resurrection && service != TempleService::cure_feeblemind;
    }

    [[nodiscard]] bool offers_temple_repair() const override;
    [[nodiscard]] std::optional<AdvancementChoice>
    repair_temple_member(const CharacterSheet &sheet, VitalState &state) const override;
    [[nodiscard]] bool temple_service_helps(const CharacterSheet &sheet, const VitalState &state,
                                            TempleService service) const override;
    void temple_service(VitalState &state, const CharacterSheet &sheet, TempleService service,
                        RandomState &random_state) const override;
    [[nodiscard]] HazardAttackResult hazard_attack(VitalState &state, const CharacterSheet &sheet,
                                                   std::span<const std::string> gear,
                                                   const HazardAttack &attack,
                                                   RandomState &random_state) const override;
    void turn_to_stone(VitalState &state, const CharacterSheet &sheet) const override;
    [[nodiscard]] int hit_point_maximum(const CharacterSheet &, const VitalState &) const override;
    [[nodiscard]] std::vector<StatusEffectView> status_effects(const CharacterSheet &,
                                                               const VitalState &) const override;
    [[nodiscard]] std::vector<StatusEffectView>
    gear_effects(const CharacterSheet &sheet, std::span<const std::string> gear) const override;
    [[nodiscard]] std::vector<CampAction> camp_actions(const CharacterSheet &,
                                                       const VitalState &) const override;
    [[nodiscard]] bool camp_action_needs_confirmation(const CharacterSheet &target,
                                                      const VitalState &state,
                                                      std::string_view action) const override;
    void use_camp_action(const CharacterSheet &user, VitalState &user_state,
                         const CharacterSheet &target, VitalState &target_state,
                         std::string_view action, RandomState &random_state) const override;
    void drink_potion(const CharacterSheet &, VitalState &, std::string_view item,
                      RandomState &random_state) const override;
    void use_party_camp_action(const CharacterSheet &user, VitalState &user_state,
                               std::span<CampTarget> party, std::string_view action,
                               RandomState &random_state) const override;
    [[nodiscard]] std::vector<CampAction> scroll_actions(const CharacterSheet &, const VitalState &,
                                                         std::string_view scroll) const override;
    [[nodiscard]] bool reveals_scroll(const CharacterSheet &, const VitalState &,
                                      unsigned slot) const override;
    bool use_original_scroll(const CharacterSheet &user, VitalState &user_state,
                             const CharacterSheet &target, VitalState &target_state,
                             std::string_view scroll, std::string_view action,
                             RandomState &random_state, bool underwater) const override;
    bool use_original_party_scroll(const CharacterSheet &user, VitalState &user_state,
                                   std::span<CampTarget> party, std::string_view scroll,
                                   std::string_view action,
                                   RandomState &random_state) const override;
    [[nodiscard]] int friends_bonus(const CharacterSheet &, const VitalState &) const override;
    [[nodiscard]] CampSpellOutcome camp_spell_outcome(const CharacterSheet &caster,
                                                      std::string_view action,
                                                      const VitalState &state) const override;
    [[nodiscard]] std::optional<unsigned>
    copyable_spell_level(const CharacterSheet &, std::string_view spell) const override;
    [[nodiscard]] std::vector<ScrollCopy>
    scroll_copies(const CharacterSheet &, const VitalState &, std::string_view scroll,
                  std::optional<unsigned> bundle_flags) const override;
    [[nodiscard]] std::vector<CampAction>
    shopkeeper_scroll_actions(const CharacterSheet &, const VitalState &,
                              std::string_view scroll) const override;
    [[nodiscard]] bool use_shopkeeper_scroll(const CharacterSheet &, VitalState &,
                                             std::string_view scroll, std::string_view action,
                                             RandomState &) const override;
    [[nodiscard]] std::vector<CampAction> scroll_actions_for(const CharacterSheet &,
                                                             const VitalState &,
                                                             std::string_view scroll,
                                                             bool shopkeeper) const;
    [[nodiscard]] std::vector<ScrollCopy>
    scroll_readings(const CharacterSheet &, const VitalState &, std::string_view scroll,
                    std::optional<unsigned> bundle_flags) const override;
    [[nodiscard]] std::vector<ScrollCopy> pending_scribing(const CharacterSheet &,
                                                           std::string_view scroll) const override;
    [[nodiscard]] std::vector<std::chrono::minutes>
    preparation_finishes(std::span<const unsigned> levels) const override;
    [[nodiscard]] std::vector<ScrollWriting> writable_spells(const CharacterSheet &) const override;
    [[nodiscard]] bool can_cast_exploration_spell(const CharacterSheet &, const VitalState &,
                                                  std::string_view) const override;
    void cast_exploration_spell(const CharacterSheet &caster, VitalState &state,
                                std::string_view spell) const override;

    [[nodiscard]] const SheetDisplayRules *sheet_display() const override
    {
        return this;
    }

    [[nodiscard]] ArmorClassParts
    armor_class_parts(const CharacterSheet &sheet, std::span<const std::string> gear) const override
    {
        return sheet_armor_class_parts(sheet, readied(gear));
    }

    [[nodiscard]] AttackDisplay attack_display(const CharacterSheet &sheet,
                                               std::span<const std::string> gear) const override
    {
        return sheet_attack(sheet, readied(gear));
    }

    [[nodiscard]] int movement(const CharacterSheet &sheet, std::span<const std::string> gear,
                               const VitalState &state) const override
    {
        return sheet_movement(sheet, readied(gear), state);
    }

    [[nodiscard]] std::array<SavingThrowDisplay, 5>
    saving_throws(const CharacterSheet &sheet, std::span<const std::string> gear,
                  const VitalState &state) const override
    {
        return sheet_saving_throws(sheet, readied(gear), state);
    }

    [[nodiscard]] std::vector<AdvancementRow> advancement(const CharacterSheet &sheet,
                                                          unsigned experience) const override
    {
        return advancement_rows(sheet, experience);
    }

    [[nodiscard]] std::optional<ThiefSkillDisplay>
    thief_skills(const CharacterSheet &sheet, std::span<const std::string> gear) const override
    {
        return sheet_thief_skills(sheet, readied(gear));
    }

    [[nodiscard]] std::vector<SpellListDisplay>
    spell_lists(const CharacterSheet &sheet, std::span<const std::string> gear,
                std::span<const std::string> memorized) const override
    {
        return sheet_spell_lists(sheet, readied(gear), memorized);
    }

  private:
    // An item of this game, by its key: its record and its type.
    [[nodiscard]] CarriedItem item_for(std::string_view key) const;
    // The gear, every item readied.
    [[nodiscard]] std::vector<CarriedItem> readied(std::span<const std::string> gear) const;

    Content content_;
    // Pools of Darkness's gazes are played in later fights (the game's option).
    bool gazes_played_{};
    // A Ring of Wizardry taken off forgets the spells past the slots it
    // leaves, as the original does (the game's option, on by default).
    bool forgets_past_worn_slots_ = true;
};

} // namespace

Identity OriginalModule::identity() const
{
    return original::identity(content_.game);
}

std::unique_ptr<CombatSession> OriginalModule::create(Encounter encounter, std::uint64_t seed) const
{
    return detail::create_session(identity(), std::move(encounter), seed, content_, gazes_played_);
}

std::unique_ptr<CombatSession> OriginalModule::restore(std::string_view checkpoint) const
{
    return detail::restore_session(identity(), checkpoint, content_, gazes_played_);
}

CharacterProfile OriginalModule::character_profile(const CharacterSheet &sheet,
                                                   std::span<const std::string> gear) const
{
    // A Buck Rogers character fights as its record (buck_rogers_characters.h).
    if (sheet.original && !sheet.original->game_record.empty())
    {
        CharacterProfile profile;
        profile.data = sheet.original->game_record;
        profile.hit_points = sheet.hit_points;
        if (const auto record = buck_rogers_record_of(profile.data))
        {
            profile.movement_feet = record->creature.base_movement * 5;
        }
        return profile;
    }
    const auto carried = readied(gear);
    const auto combatant = character_combatant(sheet, carried);
    CharacterProfile profile;
    profile.data = combatant.encode();
    profile.record = encode_fight_record(character_record(sheet));
    profile.hit_points = combatant.max_hit_points;
    profile.armor_class = combatant.armor_class;
    if (game_of(sheet.identity) == GoldBoxGame::death_knights_of_krynn ||
        game_of(sheet.identity) == GoldBoxGame::dark_queen_of_krynn)
    {
        profile.melee_attack_bonus = 20 - combatant.thac0;
    }
    profile.movement_feet = combatant.movement * 5;
    profile.item_save_bonus = combatant.save_bonus;
    for (const auto &item : carried)
    {
        const auto place = item.type.worn_location;
        profile.equipment_positions.push_back({place == weapon_place   ? "Weapon"
                                               : place == shield_place ? "Shield"
                                               : place == armor_place  ? "Armor"
                                                                       : "Readied",
                                               {}});
        profile.weapon_hands += place == weapon_place ? item.type.hands : 0U;
    }
    return profile;
}

unsigned OriginalModule::experience_for_level(unsigned level) const
{
    // The fighter's table, as the party screen shows a single figure.
    const auto needed =
        original::experience_for_level(ClassSlot::fighter, static_cast<int>(level), content_.game);
    if (!needed)
    {
        throw std::runtime_error("No such level under the original rules");
    }
    return static_cast<unsigned>(*needed);
}

CreatureStats OriginalModule::creature_stats(const Participant &creature) const
{
    Combatant c;
    if (!creature.character_profile.empty())
    {
        const auto decoded = Combatant::decode(creature.character_profile, content_.game);
        if (!decoded)
        {
            throw std::runtime_error("Invalid original-rules profile");
        }
        c = *decoded;
    }
    else if (const auto found = content_.bestiary.find(creature.definition);
             found != content_.bestiary.end())
    {
        c = found->second;
    }
    else
    {
        throw std::runtime_error("No original-rules record for " + creature.definition);
    }
    CreatureStats stats;
    stats.armor_class = c.armor_class;
    stats.hit_points = c.max_hit_points;
    stats.initiative = c.initiative_bonus;
    stats.speed_feet = c.movement * 5;
    stats.attacks = std::max(c.attacks[0].rate_per_two_rounds / 2, 1);
    return stats;
}

namespace
{
void update_hit_points(VitalState &state, int hit_points)
{
    state.hit_points = hit_points;
    if (hit_points > 0 && state.description == dying_description)
    {
        state.description.clear();
    }
}
} // namespace

void OriginalModule::set_hit_points(VitalState &state, const CharacterSheet &sheet,
                                    int hit_points) const
{
    if (hit_points < 0 || hit_points > std::max(sheet.hit_points, 1))
    {
        throw std::runtime_error("Hit Points outside the character's range");
    }
    update_hit_points(state, hit_points);
}

int OriginalModule::hit_point_maximum(const CharacterSheet &sheet, const VitalState &state) const
{
    // Native training changes the current GroundRecord; the creation sheet
    // remains the character's original draft for ordinary save replay.
    if (is_buck_rogers(game_of(sheet.identity)))
    {
        if (const auto record = buck_rogers_record_of(state.resources))
        {
            return std::max<int>(record->creature.hit_point_maximum, 1);
        }
    }
    return std::max(sheet.hit_points, 1);
}

void OriginalModule::validate_character_state(const CharacterSheet &sheet,
                                              const VitalState &state) const
{
    if (state.hit_points < 0 || state.hit_points > hit_point_maximum(sheet, state))
    {
        throw std::runtime_error("Hit Points outside the character's range");
    }
}

std::vector<StatusEffectView> OriginalModule::status_effects(const CharacterSheet &sheet,
                                                             const VitalState &state) const
{
    return is_buck_rogers(game_of(sheet.identity)) ? std::vector<StatusEffectView>{}
                                                   : effect_views(conditions_of(sheet, state));
}

std::vector<StatusEffectView> OriginalModule::gear_effects(const CharacterSheet &sheet,
                                                           std::span<const std::string> gear) const
{
    const auto game = game_of(sheet.identity);
    return is_buck_rogers(game) ? std::vector<StatusEffectView>{}
                                : item_effect_views(readied(gear), game);
}

CarriedItem OriginalModule::item_for(std::string_view key) const
{
    const auto record = por::item_of_original_key(key);
    if (!record || record->type >= content_.item_types.size())
    {
        throw std::runtime_error("Not an item of the original rules");
    }
    return {*record, content_.item_types[record->type]};
}

std::vector<CarriedItem> OriginalModule::readied(std::span<const std::string> gear) const
{
    std::vector<CarriedItem> carried;
    for (const auto &key : gear)
    {
        auto item = item_for(key);
        item.item.readied_raw = 1;
        carried.push_back(std::move(item));
    }
    return carried;
}

namespace
{
int descending_ac(int ascending_ac)
{
    return static_cast<int>(
        std::min<std::int64_t>(std::numeric_limits<int>::max(), 20LL - ascending_ac));
}

double hit_chance(int thac0, int armor_class)
{
    const int needed = minimum_attack_roll(thac0, armor_class, 0);
    return (21 - needed) / 20.0;
}
} // namespace

// Ten coins' weight is a pound.
EquipmentInfo OriginalModule::equipment_info(std::string_view key) const
{
    const auto item = item_for(key);
    EquipmentInfo info;
    switch (item.type.worn_location)
    {
    case weapon_place:
        info.slot = EquipmentSlot::weapon;
        break;
    case shield_place:
        info.slot = EquipmentSlot::shield;
        break;
    case armor_place:
        info.slot = EquipmentSlot::armor;
        break;
    default:
        info.slot = EquipmentSlot::worn;
    }
    info.hands = item.type.hands;
    info.weight_hundredths = item.item.weight * 10U;
    info.ranged = item.type.range > 1;
    return info;
}

// What the character may carry before it can take no more: its allowance and
// 1,500 coins' weight more (viewchar.pas, CannotCarryItem).
unsigned OriginalModule::carrying_capacity_pounds(const CharacterSheet &sheet) const
{
    const auto &numbers = original_numbers(sheet);
    const int coins =
        weight_allowance(sheet.scores[Ability::strength], numbers.exceptional_strength) + 1500;
    return static_cast<unsigned>(std::max(coins, 0) / 10);
}

InventoryLoad OriginalModule::inventory_load(const CharacterSheet &sheet,
                                             std::span<const std::string> gear, unsigned carried,
                                             std::string_view record) const
{
    if (const auto buck = buck_rogers_record_of(record))
    {
        const auto &creature = buck->creature;
        const auto strength =
            creature.abilities[static_cast<std::size_t>(BuckRogersAbility::strength)];
        const auto stats =
            ground_numbers(creature, buck->items, content_.buck_rogers_item_types, false);
        unsigned packed = 0;
        for (const auto &item : buck->items)
        {
            packed += buck_rogers_carried_weight(item);
        }
        return {packed, static_cast<unsigned>(buck_rogers_weight_allowance(strength)), true,
                creature.base_movement * 5, stats.movement * 5};
    }
    InventoryLoad result{carried, carrying_capacity_pounds(sheet) * 100u};
    if (!is_buck_rogers(content_.game))
    {
        CombatantBreakdown parts;
        (void)character_combatant(sheet, readied(gear), &parts);
        result.free_movement_feet = parts.movement_before_load * 5;
        result.loaded_movement_feet =
            encumbered_movement(parts.movement_before_load, carried / 10u, parts.weight_allowance) *
            5;
    }
    return result;
}

bool OriginalModule::can_use_item(const CharacterSheet &sheet, std::string_view key) const
{
    return !class_refusal(item_for(key), sheet_item_user(sheet), game_of(sheet.identity));
}

// A Ring of Wizardry taken off (viewchar.pas, ToggleItemEffect): of the
// magic-user spells still memorized, those of each level past the slots the
// gear now leaves, in memorized order, are forgotten, where the gear gave
// more slots of that level before. Other gear leaves the slots as they were.
void OriginalModule::forget_spells_lost_with_gear(VitalState &state, const CharacterSheet &sheet,
                                                  std::span<const std::string> gear_before,
                                                  std::span<const std::string> gear_after) const
{
    if (!forgets_past_worn_slots_ || !sheet.original)
    {
        return;
    }
    const auto before = sheet_as_worn(sheet, gear_before);
    const auto after = sheet_as_worn(sheet, gear_after);
    const auto game = game_of(sheet.identity);
    std::map<int, int> memorized;
    std::vector<int> forgotten;
    for (const int number : spells_left(sheet, state))
    {
        const auto *known = spell(number, game);
        if (!known || known->caster_class != SpellClass::magic_user)
        {
            continue;
        }
        const int slots_left = slots_for(*after.original, *known);
        if (++memorized[known->level] > slots_left &&
            slots_left < slots_for(*before.original, *known))
        {
            forgotten.push_back(number);
        }
    }
    for (const int number : forgotten)
    {
        spend_spell(sheet, state, number);
    }
}

// Gear that is none of the original's items changes nothing.
CharacterSheet OriginalModule::sheet_as_worn(const CharacterSheet &sheet,
                                             std::span<const std::string> gear) const
{
    std::vector<CarriedItem> carried;
    for (const auto &key : gear)
    {
        const auto record = por::item_of_original_key(key);
        if (record && record->type < content_.item_types.size())
        {
            carried.push_back({*record, content_.item_types[record->type]});
            carried.back().item.readied_raw = 1;
        }
    }
    return worn_sheet(sheet, carried);
}

CharacterSheet OriginalModule::spell_target_as_worn(const CharacterSheet &sheet,
                                                    std::span<const std::string> gear) const
{
    auto target = sheet;
    if (target.original && content_.game == GoldBoxGame::dark_queen_of_krynn)
    {
        target.original->blocks_stone_to_flesh =
            std::ranges::any_of(gear,
                                [](const std::string &key)
                                {
                                    const auto item = por::item_of_original_key(key);
                                    return item && dark_queen_petrification_eyes(*item);
                                });
    }
    return target;
}

// The original readies an item or refuses; it never chooses a hand.
std::vector<EquipmentChoice> OriginalModule::equipment_choices(const CharacterSheet &,
                                                               std::span<const std::string>,
                                                               unsigned) const
{
    return {};
}

// Readying as the original allows it (viewchar.pas, ToggleReadyItem): not a
// class's wrong item, no more than two hands' worth, one item in each place
// but two rings, one stack of arrows and one of quarrels; and a cursed item
// is never put away.
EquipmentChange OriginalModule::equipment_change(const CharacterSheet &sheet,
                                                 std::span<const std::string> candidates,
                                                 unsigned selected,
                                                 EquipmentOperation operation) const
{
    if (selected >= candidates.size())
    {
        throw std::runtime_error("Unknown equipment candidate");
    }
    const auto chosen = item_for(candidates[selected]);
    EquipmentChange change;
    if (operation == EquipmentOperation::unequip)
    {
        if (chosen.item.cursed_raw != 0)
        {
            throw std::runtime_error("It's cursed");
        }
        for (unsigned n = 0; n < candidates.size(); ++n)
        {
            if (n != selected)
            {
                change.indices.push_back(n);
            }
        }
        return change;
    }
    std::vector<CarriedItem> others;
    for (unsigned n = 0; n < candidates.size(); ++n)
    {
        if (n != selected)
        {
            others.push_back(item_for(candidates[n]));
            change.indices.push_back(n);
        }
    }
    if (const auto refusal =
            readying_refusal(chosen, others, sheet_item_user(sheet), game_of(sheet.identity)))
    {
        throw std::runtime_error(std::string(refusal_message(*refusal)));
    }
    change.indices.push_back(selected);
    return change;
}

WielderRebuff OriginalModule::wielder_rebuff(const CharacterSheet &sheet, const VitalState &state,
                                             std::span<const std::string> gear,
                                             std::string_view item) const
{
    const auto game = game_of(sheet.identity);
    const auto chosen = item_for(item).item;
    if (const auto burn = aligned_weapon_burn(chosen, original_numbers(sheet).alignment, game))
    {
        return {.burn = burn};
    }
    auto wielder = character_combatant(sheet, readied(gear));
    std::ranges::copy(conditions_of(sheet, state), std::back_inserter(wielder.effects));
    recalculate_combat_strength(wielder, game);
    if (too_heavy_a_boulder(chosen, wielder.strength, game))
    {
        return {.refusal = "Must have Giant Strength"};
    }
    return {};
}

bool OriginalModule::stones_wielder(std::string_view item) const
{
    return stones_bearer(item_for(item).item, content_.game);
}

std::vector<unsigned> OriginalModule::readied_in_the_way(const CharacterSheet &sheet,
                                                         std::span<const std::string> readied,
                                                         std::string_view item) const
{
    std::vector<CarriedItem> held;
    for (const auto &key : readied)
    {
        held.push_back(item_for(key));
    }
    std::vector<unsigned> indices;
    for (const auto at : items_in_the_way(item_for(item), held, game_of(sheet.identity)))
    {
        indices.push_back(static_cast<unsigned>(at));
    }
    return indices;
}

// The gear's rating for auto-equip: its Armor Class, which falls as it gets
// better, and the damage its first attack is expected to deal in a round
// against the target's Armor Class, given as the SRD counts it (20 less ours).
GearRating OriginalModule::gear_rating(const CharacterSheet &sheet,
                                       std::span<const std::string> gear,
                                       int target_armor_class) const
{
    const auto c = character_combatant(sheet, readied(gear));
    const auto &attack = c.attacks[0];
    const double average = attack.dice * (attack.sides + 1) / 2.0 + attack.modifier;
    GearRating rating;
    rating.armor_class = c.armor_class;
    rating.descending_armor_class = true;
    rating.round_damage = attack.rate_per_two_rounds / 2.0 *
                          hit_chance(c.thac0, descending_ac(target_armor_class)) *
                          std::max(average, 0.0);
    return rating;
}

// The weapon's attack as a shop's hover shows it: what the character's
// THAC0 is better than 20 by, and the dice.
std::optional<WeaponAttackView> OriginalModule::weapon_attack(const CharacterSheet &sheet,
                                                              std::span<const std::string> gear,
                                                              int target_armor_class) const
{
    const auto carried = readied(gear);
    if (std::ranges::none_of(carried,
                             [](const CarriedItem &item)
                             {
                                 return item.type.worn_location == weapon_place;
                             }))
    {
        return std::nullopt;
    }
    const auto c = character_combatant(sheet, carried);
    WeaponAttackView view;
    view.target_armor_class = descending_ac(target_armor_class);
    view.minimum_roll = minimum_attack_roll(c.thac0, view.target_armor_class, 0);
    view.attack_bonus = 20 - c.thac0;
    view.dice = c.attacks[0].dice;
    view.sides = c.attacks[0].sides;
    view.damage_bonus = c.attacks[0].modifier;
    view.trained = true;
    return view;
}

bool OriginalModule::suits(const CharacterSheet &sheet, std::string_view key) const
{
    return can_use_item(sheet, key);
}

// Spells known and memorized come with magic (plan step 5).
SpellAccess OriginalModule::spell_access(const CharacterSheet &) const
{
    return {};
}

// Memorizing (camp.pas, CampMemorizeMenu): after a day's rest each slot takes
// a known spell of its class and level, the same spell in several slots if
// the player likes; a copy beyond the first is "#2", "#3". An hour's rest
// memorizes nothing: the original's preparation takes hours.
SpellChoiceOptions OriginalModule::spell_choice_options(const CharacterSheet &sheet,
                                                        SpellChoiceContext context) const
{
    SpellChoiceOptions options;
    if (context == SpellChoiceContext::short_rest || !sheet.original)
    {
        return options;
    }
    const auto &numbers = *sheet.original;
    const auto game = game_of(sheet.identity);
    const int moon = krynn_game(game) ? krynn_moon_allowance(numbers) : 0;
    for (const int number : numbers.known_spells)
    {
        const auto *known = spell(number, game);
        if (!known)
        {
            continue;
        }
        const int base = slots_for(numbers, *known);
        const int slots = base + ((base > 0 || game == GoldBoxGame::champions_of_krynn) &&
                                          known->caster_class == SpellClass::magic_user
                                      ? moon
                                      : 0);
        for (int copy = 1; copy <= slots; ++copy)
        {
            options.preparation.push_back(
                {spell_id(number) + (copy > 1 ? "#" + std::to_string(copy) : std::string{}),
                 std::string(known->name),
                 {}});
        }
    }
    for (const auto &slots : {numbers.cleric_slots, numbers.druid_slots, numbers.magic_user_slots})
    {
        for (const int count : slots)
        {
            options.prepared_count += static_cast<unsigned>(count);
        }
    }
    options.prepared_count += static_cast<unsigned>(numbers.deity_spell_slots[0] + moon);
    options.may_prepare = options.prepared_count > 0;
    return options;
}

// Memorizing is checked against the most slots a character's rings could
// give, a Ring of Wizardry on each hand, since its sheet does not hold the
// items it has readied: the rest offers it what its readied rings allow
// (sheet_as_worn), and a fight casts no more than those (worn_sheet).
void OriginalModule::apply_spell_choices(CharacterSheet &sheet, const SpellChoices &asked,
                                         SpellChoiceContext context,
                                         ChoiceCompleteness completeness) const
{
    if (!asked.prepared)
    {
        return;
    }
    auto choices = asked;
    if (completeness == ChoiceCompleteness::partial)
    {
        // A save may hold a spell its game no longer gives any class, such as
        // Animate Dead in Curse of the Azure Bonds: that one is forgotten.
        const auto game = game_of(sheet.identity);
        const auto castable = castable_spells(game);
        std::erase_if(*choices.prepared,
                      [&](const std::string &id)
                      {
                          const auto number = spell_number(id, game);
                          return number && std::ranges::find(castable, *number) == castable.end();
                      });
    }
    CarriedItem ring;
    ring.item.readied_raw = 1;
    ring.item.effect_codes[2] = 0x81;
    const std::array two_rings{ring, ring};
    auto ringed = sheet;
    if (ringed.original)
    {
        ringed.original->magic_user_slots = magic_user_slots_with_items(
            ringed.original->magic_user_slots, two_rings, game_of(sheet.identity));
    }
    check_preparations(ringed, choices, context);
    sheet.prepared_spells = *choices.prepared;
}

void OriginalModule::validate_rest_preparations(const CharacterSheet &worn,
                                                const SpellChoices &choices,
                                                SpellChoiceContext context) const
{
    if (choices.prepared && game_of(worn.identity) == GoldBoxGame::champions_of_krynn)
    {
        check_preparations(worn, choices, context);
    }
}

void OriginalModule::check_preparations(const CharacterSheet &sheet, const SpellChoices &choices,
                                        SpellChoiceContext context) const
{
    const auto offered = spell_choice_options(sheet, context).preparation;
    std::map<std::pair<SpellClass, int>, int> taken;
    const auto game = game_of(sheet.identity);
    const int moon = krynn_game(game) ? krynn_moon_allowance(*sheet.original) : 0;
    int extra = 0;
    for (const auto &id : *choices.prepared)
    {
        if (std::ranges::none_of(offered,
                                 [&id](const CreationChoice &option)
                                 {
                                     return option.id == id;
                                 }) ||
            std::ranges::count(*choices.prepared, id) > 1)
        {
            throw std::runtime_error("That spell cannot be memorized");
        }
        const auto *chosen = spell(*spell_number(id, game), game);
        const int base = slots_for(*sheet.original, *chosen);
        if (++taken[{chosen->caster_class, chosen->level}] > base)
        {
            if (chosen->caster_class != SpellClass::magic_user ||
                (base == 0 && game != GoldBoxGame::champions_of_krynn) || ++extra > moon)
            {
                throw std::runtime_error("Too many spells of that level");
            }
        }
    }
}

// The original has no ability checks: its scripts and doors read thief
// skills and Strength. The game's checks (a d20 and a modifier against a
// difficulty) are answered with the original's chances.
AbilityCheckModifier OriginalModule::ability_check(const CharacterSheet &,
                                                   std::span<const std::string>, Ability,
                                                   std::string_view) const
{
    return {};
}

unsigned OriginalModule::climbing_chance(const CharacterSheet &sheet, const VitalState &,
                                         std::span<const std::string> gear) const
{
    return thief_chance(sheet_as_worn(sheet, gear), ThiefSkill::climb_walls);
}

namespace
{
// The difficulty the door host asks of a wizard lock (door code 3), the
// original's barred door (phlan_session.cpp).
constexpr int wizard_lock_difficulty = 35;

// The BashDoor dice the original rolls for forcing a door, where the game
// rolls them exactly: Champions of Krynn's for every door, Pool of Radiance's
// barred column for a wizard lock (explore.pas, BashDoor). Elsewhere the
// check stands for the original's chance.
std::optional<std::pair<unsigned, unsigned>>
exact_door_die(const CharacterSheet &sheet, Ability ability, std::string_view skill, int difficulty)
{
    if (ability != Ability::strength || skill != "athletics")
    {
        return std::nullopt;
    }
    const bool wizard_lock = difficulty == wizard_lock_difficulty;
    const auto game = game_of(sheet.identity);
    if (game == GoldBoxGame::champions_of_krynn ||
        ((game == GoldBoxGame::pool_of_radiance || uses_curse_door_rules(game)) && wizard_lock))
    {
        return bash_door_die(sheet, wizard_lock);
    }
    return std::nullopt;
}
} // namespace

unsigned OriginalModule::check_chance(const CharacterSheet &sheet, const VitalState &,
                                      std::span<const std::string> gear, Ability ability,
                                      std::string_view skill, int difficulty) const
{
    const auto worn = sheet_as_worn(sheet, gear);
    if (const auto die = exact_door_die(worn, ability, skill, difficulty))
    {
        return die->first * 100 / die->second;
    }
    return original_chance(worn, ability, skill);
}

AbilityCheckRoll OriginalModule::roll_ability_check_against(
    const CharacterSheet &sheet, const VitalState &state, std::span<const std::string> gear,
    Ability ability, std::string_view skill, int difficulty, RandomState &random_state) const
{
    const auto door_die = exact_door_die(sheet_as_worn(sheet, gear), ability, skill, difficulty);
    if (!door_die)
    {
        return roll_ability_check(sheet, state, gear, ability, skill, random_state);
    }
    const auto [faces, sides] = *door_die;
    const int die = faces && sides > 1 ? roll_die(random_state, static_cast<int>(sides)) : 0;
    const bool opened = faces && die <= static_cast<int>(faces);
    return {die, opened ? difficulty : difficulty - 1, sides, faces};
}

// A d20 whose modifier gives the original's chance against the game's usual
// difficulty of 15, to the nearest 5 percent.
AbilityCheckRoll OriginalModule::roll_ability_check(const CharacterSheet &sheet, const VitalState &,
                                                    std::span<const std::string> gear,
                                                    Ability ability, std::string_view skill,
                                                    RandomState &random_state) const
{
    constexpr int usual_difficulty = 15;
    const auto worn = sheet_as_worn(sheet, gear);
    const int winning_faces = (static_cast<int>(original_chance(worn, ability, skill)) + 2) / 5;
    AbilityCheckRoll roll;
    roll.die = roll_die(random_state, 20);
    roll.total = roll.die + winning_faces - (21 - usual_difficulty);
    return roll;
}

// The original has no training a rest replaces.
std::vector<TrainingReplacementOptions>
OriginalModule::rest_training_options(const CharacterSheet &, RestKind) const
{
    return {};
}

std::vector<TrainingChoiceGroup> OriginalModule::training_options(const CharacterSheet &) const
{
    return {};
}

TrainingChoiceGroup
OriginalModule::hall_training_options(const CharacterSheet &sheet,
                                      std::span<const std::string> classes) const
{
    TrainingChoiceGroup options;
    const auto game = game_of(sheet.identity);
    const bool death_knights = game == GoldBoxGame::death_knights_of_krynn;
    // Death Knights enables Petition whenever the hall's training mask is nonzero.
    if (!krynn_game(game) || !sheet.original || classes.empty() ||
        (!death_knights && std::ranges::find(classes, "knight") == classes.end()))
    {
        return options;
    }
    const auto &numbers = *sheet.original;
    const auto order = numbers.knight_order;
    const auto level = level_in(numbers.class_levels, ClassSlot::monk);
    if ((order != 1 && order != 2) || level <= 0)
    {
        return options;
    }
    static constexpr std::array<std::array<int, 6>, 2> requirements{
        {{12, 9, 13, 9, 10, 3}, {15, 10, 13, 12, 15, 3}}};
    static constexpr std::array abilities{Ability::strength,     Ability::intelligence,
                                          Ability::wisdom,       Ability::dexterity,
                                          Ability::constitution, Ability::charisma};
    std::string advice;
    if (level < (order == 1 ? 3 : 4) || numbers.experience < (order == 1 ? 12000 : 27000))
    {
        advice = "{name} is too inexperienced.";
    }
    else
    {
        for (std::size_t at = 0; at < abilities.size(); ++at)
        {
            if (sheet.base[abilities[at]] < requirements[static_cast<std::size_t>(order - 1)][at])
            {
                advice = "{name} does not qualify.";
                break;
            }
        }
    }
    if (!advice.empty() && !death_knights)
    {
        return options;
    }
    if (death_knights && advice.empty())
    {
        advice = order == 1 ? "{name} may become a Knight of the Sword."
                            : "{name} may become a Knight of the Rose.";
    }
    options.id = "knight_order";
    options.label = "Knightly order";
    options.count = 1;
    options.options.push_back(
        {"boon:knight:" + std::to_string(order + 1) + ":" + std::to_string(numbers.experience),
         order == 1 ? "Petition for the Order of the Sword" : "Petition for the Order of the Rose",
         std::move(advice)});
    return options;
}

void OriginalModule::train_at_hall(CharacterSheet &sheet, std::string_view grant) const
{
    constexpr std::string_view promotion = "boon:knight:";
    if (grant.starts_with(promotion))
    {
        const auto rest = grant.substr(promotion.size());
        const auto colon = rest.find(':');
        int order{}, experience{};
        const auto read = [](std::string_view text, int &value)
        {
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
            return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
        };
        if (colon == std::string_view::npos || !read(rest.substr(0, colon), order) ||
            !read(rest.substr(colon + 1), experience) || !sheet.original)
        {
            throw std::invalid_argument("Invalid knight petition");
        }
        auto next = sheet;
        next.original->experience = experience;
        const auto eligible = hall_training_options(next, std::array<std::string, 1>{"knight"});
        if (std::ranges::none_of(eligible.options,
                                 [grant](const auto &option)
                                 {
                                     return option.id == grant;
                                 }))
        {
            throw std::invalid_argument("This knight does not qualify for the next order");
        }
        auto &numbers = *next.original;
        int old_level = numbers.class_levels[7];
        const auto game = game_of(next.identity);
        const KrynnOrders target_order{numbers.deity, numbers.robe_order, order};
        auto threshold =
            game == GoldBoxGame::dark_queen_of_krynn
                ? dark_queen_experience_for_level(ClassSlot::monk, old_level, target_order)
            : game == GoldBoxGame::death_knights_of_krynn
                ? death_knights_experience_for_level(ClassSlot::monk, old_level, target_order)
                : champions_experience_for_level(ClassSlot::monk, old_level, target_order);
        while (threshold && experience < *threshold)
        {
            --numbers.class_levels[7];
            const bool fixed_loss = (game == GoldBoxGame::death_knights_of_krynn ||
                                     game == GoldBoxGame::dark_queen_of_krynn) &&
                                    old_level > 9;
            const int lost = fixed_loss ? 2 : numbers.rolled_hit_points / (old_level + 1);
            numbers.rolled_hit_points -= lost;
            next.hit_points =
                std::max(1, next.hit_points - lost -
                                (fixed_loss ? 0
                                            : constitution_hit_point_bonus(
                                                  Profession::knight,
                                                  next.scores[Ability::constitution], game)));
            const auto last = std::ranges::find(next.level_classes | std::views::reverse, "knight");
            if (last != next.level_classes.rend() && next.level_classes.size() > 1)
            {
                next.level_classes.erase(std::next(last).base());
            }
            --next.level;
            if (game != GoldBoxGame::dark_queen_of_krynn)
            {
                break;
            }
            old_level = numbers.class_levels[7];
            threshold = dark_queen_experience_for_level(ClassSlot::monk, old_level, target_order);
        }
        numbers.knight_order = order;
        recount_levels(next);
        sheet = std::move(next);
        return;
    }
    // A spell scribed from a scroll into the book (camp.pas, CampScribeMenu):
    // "boon:scroll:" and the spell's id, of a class and level the character has
    // slots for. A spell already in the book stays, as a level the character
    // comes back to after a drain replays it.
    constexpr std::string_view scribed = "boon:scroll:";
    const auto number =
        grant.starts_with(scribed) ? spell_number(grant.substr(scribed.size())) : std::nullopt;
    const auto *known = number ? spell(*number, game_of(sheet.identity)) : nullptr;
    if (!known || !sheet.original || slots_for(*sheet.original, *known) == 0)
    {
        throw std::invalid_argument("That spell cannot be scribed");
    }
    auto next = sheet;
    auto &book = next.original->known_spells;
    if (std::ranges::find(book, *number) == book.end())
    {
        book.push_back(*number);
        recount_levels(next);
    }
    sheet = std::move(next);
}

namespace
{
// The ranger level whose training is the last to teach no spell.
constexpr int last_level_without_spell = 8;

// The games whose ranger above that level picks a magic-user spell in
// training: Curse (chargen.pas, TrainingMenu), Death Knights (chargen.pas) and
// Unlimited Adventures (train.c). In the other games it stops before, or knows
// every spell of the levels it casts, so their menu is empty. Curse and the kit
// asked at every training of such a character, and Death Knights only as its
// ranger level rises, as every game does here (docs/CAMPAIGN-GUIDE.md, Bugs).
[[nodiscard]] bool rangers_learn_in_training(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::death_knights_of_krynn || game == GoldBoxGame::unlimited_adventures;
}
} // namespace

// Training is the original's level-up: every class with the experience rises
// at once, so a sheet's level counts its trainings, while its class levels
// say what it is. Nothing is chosen; a magic-user's new spell comes with
// magic (plan step 5).
AdvancementOptions OriginalModule::advancement_options(const CharacterSheet &sheet) const
{
    AdvancementOptions options;
    if (ready_classes(sheet, std::numeric_limits<unsigned>::max()).empty())
    {
        return options;
    }
    options.level = static_cast<unsigned>(sheet.level) + 1;
    options.class_level = options.level;
    // A magic-user learns a spell of a level its next level casts.
    const auto &numbers = original_numbers(sheet);
    const int magic_user = level_in(numbers.class_levels, ClassSlot::magic_user);
    const auto game = game_of(sheet.identity);
    const int ranger = level_in(numbers.class_levels, ClassSlot::ranger);
    // A ranger learns one too as its ranger level rises past 8, of a level its
    // next ranger level casts.
    const bool ranger_learns =
        magic_user == 0 && rangers_learn_in_training(game) && ranger >= last_level_without_spell;
    if (magic_user == 0 && !ranger_learns)
    {
        return options;
    }
    ClassLevels next_ranger{};
    level_in(next_ranger, ClassSlot::ranger) = ranger + 1;
    auto slots =
        ranger_learns
            ? caster_slots(next_ranger, sheet.scores[Ability::wisdom], 9, game).magic_user
            : spell_slots(ClassSlot::magic_user, magic_user + 1, sheet.scores[Ability::wisdom],
                          sheet.scores[Ability::intelligence], game);
    std::vector<int> robe_spells;
    if (krynn_game(game))
    {
        slots = champions_spell_slots(ClassSlot::magic_user, magic_user + 1,
                                      sheet.scores[Ability::wisdom], krynn_orders(sheet));
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            auto next = numbers.class_levels;
            level_in(next, ClassSlot::magic_user) = magic_user + 1;
            slots =
                dark_queen_base_slots(next, sheet.scores[Ability::wisdom],
                                      sheet.scores[Ability::intelligence], krynn_orders(sheet))[3];
        }
        else if (game == GoldBoxGame::death_knights_of_krynn)
        {
            auto next = numbers.class_levels;
            ++level_in(next, ranger_learns ? ClassSlot::ranger : ClassSlot::magic_user);
            slots = death_knights_base_slots(next, sheet.scores[Ability::wisdom],
                                             krynn_orders(sheet))[3];
        }
        int highest = 0;
        for (std::size_t at = 0; at < slots.size(); ++at)
        {
            if (slots[at])
            {
                highest = static_cast<int>(at + 1);
            }
        }
        robe_spells = game == GoldBoxGame::dark_queen_of_krynn
                          ? dark_queen_learning_spells(numbers.robe_order, highest)
                      : game == GoldBoxGame::death_knights_of_krynn
                          ? death_knights_learning_spells(numbers.robe_order, highest)
                          : champions_learning_spells(numbers.robe_order, highest);
    }
    for (const int number : castable_spells(game_of(sheet.identity)))
    {
        const auto *offered = spell(number, game);
        if (krynn_game(game) && std::ranges::find(robe_spells, number) == robe_spells.end())
        {
            continue;
        }
        if (offered->caster_class == SpellClass::magic_user &&
            slots[static_cast<std::size_t>(offered->level - 1)] > 0 &&
            std::ranges::find(numbers.known_spells, number) == numbers.known_spells.end())
        {
            options.spells.push_back({spell_id(number), std::string(offered->name), {}, true});
        }
    }
    return options;
}

std::vector<AdvancementOption> OriginalModule::advancement_classes(const CharacterSheet &) const
{
    return {};
}

AdvancementOptions OriginalModule::advancement_options(const CharacterSheet &sheet,
                                                       const AdvancementChoice &) const
{
    return advancement_options(sheet);
}

AdvancementChoice OriginalModule::default_advancement(const CharacterSheet &) const
{
    return {};
}

std::optional<AdvancementChoice> OriginalModule::scripted_level_drain(const CharacterSheet &sheet,
                                                                      RandomState &random) const
{
    if (game_of(sheet.identity) != GoldBoxGame::dark_queen_of_krynn || !sheet.original)
    {
        return std::nullopt;
    }
    const auto loss = roll_native_drain(native_progression_of(sheet), sheet.original->class_levels,
                                        sheet.hit_points, sheet.scores[Ability::constitution],
                                        sheet.original->race, random);
    if (!loss)
    {
        return std::nullopt;
    }
    AdvancementChoice choice;
    choice.rules_data = encode_native_drain(*loss);
    return choice;
}

CharacterSheet OriginalModule::spell_choice_sheet(const CharacterSheet &sheet,
                                                  const AdvancementChoice &) const
{
    return sheet;
}

bool OriginalModule::ready_to_advance(const CharacterSheet &sheet, unsigned experience) const
{
    return !ready_classes(sheet, experience).empty();
}

std::vector<std::string> OriginalModule::classes_to_train(const CharacterSheet &sheet,
                                                          unsigned experience) const
{
    std::vector<std::string> classes;
    for (const auto slot : ready_classes(sheet, experience))
    {
        classes.emplace_back(class_slot_id(slot, game_of(sheet.identity)));
    }
    return classes;
}

namespace
{
constexpr std::string_view constitution_award_entry = "constitution_award";

// The Constitution bonus a training was given when it was rolled.
ConstitutionAward constitution_award(const AdvancementChoice &choice)
{
    if (choice.training.contains(std::string(constitution_award_entry)))
    {
        return ConstitutionAward::original;
    }
    return choice.training.contains("ua_hit_dice") ? ConstitutionAward::kit_fixed_levels
                                                   : ConstitutionAward::every_class_held;
}
} // namespace

// A hall trains only its classes (the choice's "hall" names them): the
// others wait for their own hall.
void OriginalModule::roll_advancement(const CharacterSheet &sheet, unsigned experience,
                                      AdvancementChoice &choice, RandomState &random_state) const
{
    if (const auto petition = choice.training.find("hall_petition");
        petition != choice.training.end())
    {
        auto eligible_sheet = sheet;
        if (!eligible_sheet.original || petition->second.size() != 1)
        {
            throw std::invalid_argument("Invalid hall petition");
        }
        eligible_sheet.original->experience = static_cast<int>(experience);
        const auto offered =
            hall_training_options(eligible_sheet, std::array<std::string, 1>{"knight"});
        if (std::ranges::none_of(offered.options,
                                 [&petition](const auto &option)
                                 {
                                     return option.id == petition->second.front();
                                 }))
        {
            throw std::invalid_argument("This petition is unavailable");
        }
        choice.rules_data = petition->second.front();
        return;
    }
    auto trained = ready_classes(sheet, experience);
    if (const auto hall = choice.training.find("hall"); hall != choice.training.end())
    {
        std::erase_if(trained,
                      [&hall, &sheet](ClassSlot slot)
                      {
                          return std::ranges::find(hall->second,
                                                   class_slot_id(slot, game_of(sheet.identity))) ==
                                 hall->second.end();
                      });
    }
    if (trained.empty())
    {
        throw std::runtime_error("This character is not ready to train");
    }
    Training training;
    auto after = original_numbers(sheet).class_levels;
    for (const auto slot : trained)
    {
        training.classes |= 1U << static_cast<unsigned>(slot);
        ++level_in(after, slot);
    }
    // A saved training without this mark replays the Constitution award it had.
    choice.training[std::string(constitution_award_entry)] = {"original"};
    training.rolled = roll_training_hit_dice(after, trained, game_of(sheet.identity), random_state);
    choice.rules_data = encode_training(training);
}

namespace
{
std::optional<VitalState> OriginalModule::imported_state(const CharacterSheet &from,
                                                         const VitalState &state,
                                                         const CharacterSheet &to) const
{
    const auto earlier = game_of(from.identity);
    const auto sequel = game_of(to.identity);
    using enum GoldBoxGame;
    const bool carries_effects =
        (earlier == secret_of_the_silver_blades && sequel == pools_of_darkness) ||
        (earlier == gateway_to_the_savage_frontier && sequel == treasures_of_the_savage_frontier);
    if ((earlier == pool_of_radiance && sequel == curse_of_the_azure_bonds) ||
        (earlier == curse_of_the_azure_bonds && sequel == secret_of_the_silver_blades) ||
        carries_effects)
    {
        const auto conditions =
            carries_effects ? sequel_effects(carried_state(state.resources, earlier).conditions,
                                             earlier, sequel)
                            : std::vector<Effect>{};
        const bool keep_status =
            state.description == stoned_description ||
            (earlier == pool_of_radiance && state.description == dying_description);
        return VitalState{std::min(state.hit_points, to.hit_points), state.dead,
                          rested_state(conditions),
                          keep_status ? state.description : std::string{}};
    }
    if (game_of(to.identity) == GoldBoxGame::dark_queen_of_krynn &&
        game_of(from.identity) == GoldBoxGame::death_knights_of_krynn)
    {
        auto numbers = character_combatant(to);
        numbers.hit_points = std::min(state.hit_points, to.hit_points);
        numbers.spells = spells_left(from, state);
        for (auto &number : numbers.spells)
        {
            number = dark_queen_import_spell(number);
        }
        std::erase(numbers.spells, 0);
        auto carried = carried_state(state.resources, earlier).conditions;
        for (auto &effect : carried)
        {
            if (effect.saved_native_id)
            {
                const int mapped = dark_queen::import_effect_number(effect.saved_native_id);
                effect.saved_native_id = static_cast<std::uint8_t>(mapped);
                effect.code = mapped ? canonical_effect(mapped, sequel) : 0;
            }
            std::erase_if(numbers.effects,
                          [&](const Effect &derived)
                          {
                              return derived.code == effect.code;
                          });
        }
        std::erase_if(carried,
                      [](const Effect &effect)
                      {
                          return !effect.code;
                      });
        numbers.effects.insert(numbers.effects.end(), carried.begin(), carried.end());
        return VitalState{numbers.hit_points, state.dead, numbers.encode(), state.description};
    }
    if (game_of(to.identity) != GoldBoxGame::death_knights_of_krynn ||
        game_of(from.identity) != GoldBoxGame::champions_of_krynn)
    {
        return std::nullopt;
    }
    // Death Knights discards the old pointers and reconstructs every Champions .SFX record.
    auto numbers = character_combatant(to);
    numbers.hit_points = std::min(state.hit_points, to.hit_points);
    numbers.spells = spells_left(from, state);
    std::erase_if(numbers.spells,
                  [](int id)
                  {
                      return spell(id, GoldBoxGame::death_knights_of_krynn) == nullptr;
                  });
    auto saved_effects =
        sequel_effects(carried_state(state.resources, earlier).conditions, earlier, sequel);
    for (const auto &derived : numbers.effects)
    {
        if (std::ranges::find(saved_effects, derived.code, &Effect::code) == saved_effects.end())
        {
            saved_effects.push_back(derived);
        }
    }
    numbers.effects = std::move(saved_effects);
    return VitalState{numbers.hit_points, state.dead, numbers.encode(),
                      state.description == stoned_description ? state.description : std::string{}};
}

// Native imports retain a live combat record even outside a fight. Keep
// progression changes in that record so a later healing spell does not
// interpret the previous class levels as a newly suffered drain.
void synchronize_native_progression(const CharacterSheet &sheet, VitalState &state)
{
    if (!uses_native_drain(game_of(sheet.identity)))
    {
        return;
    }
    auto carried = carried_state(state.resources, game_of(sheet.identity));
    if (carried.last_fight)
    {
        carried.last_fight->class_levels = sheet.original->class_levels;
        carried.last_fight->max_hit_points = sheet.hit_points;
        carried.last_fight->hit_points = state.hit_points;
        if (carried.last_fight->native_progression)
        {
            carried.last_fight->native_progression = native_progression_of(sheet);
        }
        state.resources = carried.last_fight->encode();
    }
}

// The class levels and the most Hit Points the member's last fight left follow
// its sheet's: the fight's drain was kept as it ended, and lasting_changes
// counts what those numbers lack against the sheet's as a drain, which a
// training or a level given back since is not.
void follow_class_levels(const CharacterSheet &sheet, VitalState &state)
{
    auto carried = carried_state(state.resources, game_of(sheet.identity));
    if (!carried.last_fight)
    {
        return;
    }
    carried.last_fight->class_levels = sheet.original->class_levels;
    carried.last_fight->max_hit_points = sheet.hit_points;
    state.resources = carried.last_fight->encode();
}
} // namespace

bool OriginalModule::advance_character(CharacterSheet &sheet, VitalState &state,
                                       const AdvancementChoice &choice) const
{
    take_advancement(sheet, state, choice);
    // Native advancement owns its full continuation, including combat drain
    // receipts that must retain the incoming snapshot without rewriting it.
    const auto game = game_of(sheet.identity);
    if (game != GoldBoxGame::dark_queen_of_krynn &&
        !(game == GoldBoxGame::unlimited_adventures &&
          choice.rules_data.starts_with(exact_native_drain_word)))
    {
        follow_class_levels(sheet, state);
    }
    return true;
}

void OriginalModule::take_advancement(CharacterSheet &sheet, VitalState &state,
                                      const AdvancementChoice &choice) const
{
    if (choice.rules_data.starts_with("boon:knight:"))
    {
        const auto petition = choice.training.find("hall_petition");
        if (petition == choice.training.end() ||
            petition->second != std::vector<std::string>{choice.rules_data})
        {
            throw std::invalid_argument("Invalid recorded hall petition");
        }
        auto next = sheet;
        train_at_hall(next, choice.rules_data);
        state.hit_points = std::min(state.hit_points, next.hit_points);
        sheet = std::move(next);
        synchronize_native_progression(sheet, state);
        return;
    }
    const auto &numbers = original_numbers(sheet);
    const auto spell_number_of = [game = game_of(sheet.identity)](const std::string &id)
    {
        return spell_number(id, game).value_or(0);
    };
    if (const auto days = decode_krynn_calendar(choice.rules_data))
    {
        const auto game = game_of(sheet.identity);
        if (!krynn_game(game) ||
            (*days < numbers.krynn_calendar_days && game != GoldBoxGame::champions_of_krynn))
        {
            throw std::invalid_argument("Invalid Krynn calendar change");
        }
        const int old_moon = krynn_moon_allowance(numbers);
        krynn_calendar(*sheet.original, *days);
        const int moon = krynn_moon_allowance(*sheet.original);
        if (game == GoldBoxGame::champions_of_krynn && moon >= old_moon)
        {
            return;
        }
        // ClockDisplay changes the moon bytes, never the entries already
        // memorized. Preserve them separately if the next rest's plan shrinks.
        const auto held =
            game == GoldBoxGame::champions_of_krynn && !Combatant::decode(state.resources)
                ? spells_left(sheet, state)
                : std::vector<int>{};
        const auto planned = sheet.prepared_spells.size();
        trim_to_slots(sheet.prepared_spells, spell_number_of, *sheet.original, game);
        if (!held.empty() && sheet.prepared_spells.size() < planned)
        {
            auto live = character_combatant(sheet);
            const auto effects = conditions_of(sheet, state);
            live.effects.insert(live.effects.end(), effects.begin(), effects.end());
            live.spells = held;
            live.hit_points = state.hit_points;
            state.resources = live.encode();
        }
        return;
    }
    if (const auto loss = decode_native_drain(choice.rules_data))
    {
        const auto game = game_of(sheet.identity);
        if (!uses_native_drain(game) || loss->hit_points > sheet.hit_points ||
            numbers.class_levels[loss->slot] < 1 ||
            (loss->before_level > 0 && numbers.class_levels[loss->slot] != loss->before_level))
        {
            throw std::invalid_argument("Invalid native scripted drain");
        }
        const auto incoming = state;
        const auto continued = carried_state(state.resources, game);
        const bool combat_receipt =
            loss->before_level > 0 && continued.last_fight &&
            continued.last_fight->native_progression &&
            std::ranges::find(continued.last_fight->native_progression->drains, *loss) !=
                continued.last_fight->native_progression->drains.end();
        const int missing = std::max(0, sheet.hit_points - state.hit_points);
        const int raw = numbers.rolled_hit_points;
        Drain drain;
        drain.levels[loss->slot] = 1;
        drain.hit_points = loss->hit_points;
        drain_character(sheet, state, drain);
        sheet.original->rolled_hit_points = std::max(0, raw - loss->rolled_hit_points);
        if (loss->before_level > 0)
        {
            sheet.original->experience = static_cast<int>(loss->experience);
            sheet.original->native_previous_experience = loss->previous_experience;
            sheet.original->native_previous_max_hit_points = loss->previous_max_hit_points;
        }
        state.hit_points = loss->dead ? 0 : std::max(0, sheet.hit_points - missing);
        state.dead = state.dead || loss->dead;
        trim_to_slots(sheet.prepared_spells, spell_number_of, *sheet.original, game);
        auto carried = carried_state(state.resources, game);
        if (carried.last_fight)
        {
            trim_to_slots(carried.last_fight->spells, std::identity{}, *sheet.original, game);
            carried.last_fight->class_levels = sheet.original->class_levels;
            carried.last_fight->max_hit_points = sheet.hit_points;
            carried.last_fight->hit_points = state.hit_points;
            if (loss->before_level > 0)
            {
                carried.last_fight->native_progression = native_progression_of(sheet);
            }
            state.resources = carried.last_fight->encode();
        }
        if (combat_receipt)
        {
            // Combat already changed current HP and owns this continuation.
            // Recording history must not apply its damage a second time or
            // rewrite the authoritative snapshot used by resolve_combat.
            state = incoming;
        }
        return;
    }
    if (const auto drain = decode_drain(choice.rules_data))
    {
        drain_character(sheet, state, *drain);
        return;
    }
    if (const auto maximum = decode_temple_hp(choice.rules_data))
    {
        sheet.hit_points = *maximum;
        return;
    }
    if (choice.rules_data == native_raise)
    {
        if (!cure(sheet, state, std::array{revived_from_poison}))
        {
            apply_native_raise(sheet);
        }
        return;
    }
    if (const auto raised = decode_raised(choice.rules_data))
    {
        raise_character(sheet, state, *raised);
        return;
    }
    if (const auto years = decode_age(choice.rules_data))
    {
        age_character(sheet, *years);
        return;
    }
    if (const auto points = decode_charisma_loss(choice.rules_data))
    {
        lose_charisma(sheet, state, *points);
        return;
    }
    if (choice.rules_data == manual_entry)
    {
        gain_from_manual(sheet, state);
        return;
    }
    if (choice.rules_data == romance_refused_entry)
    {
        refuse_romance(sheet, state);
        return;
    }
    if (const auto given_back = decode_restoration(choice.rules_data))
    {
        restore_character(sheet, state, *given_back);
        return;
    }
    if (const auto slot = decode_class_change(choice.rules_data))
    {
        change_class(sheet, *slot);
        auto carried = carried_state(state.resources, game_of(sheet.identity));
        // ChangeClass clears every prepared copy and removes the previous class's
        // protection from evil and ranger damage effects. The sheet supplies the
        // new class's innate effects on the next combatant.
        const auto clear_class_effects = [](auto &effects)
        {
            std::erase_if(effects,
                          [](const Effect &effect)
                          {
                              return effect.code == 8 || effect.code == 334;
                          });
        };
        if (carried.last_fight)
        {
            carried.last_fight->spells.clear();
            clear_class_effects(carried.last_fight->effects);
            state.resources = carried.last_fight->encode();
        }
        else
        {
            clear_class_effects(carried.conditions);
            state.resources = rested_state(carried.conditions);
        }
        return;
    }
    const auto training = decode_training(choice.rules_data);
    // The spell a magic-user learns, when the level is one of its own; and a
    // ranger's past level 8, when its ranger level rises.
    const auto trains = [&training](ClassSlot slot)
    {
        return (training.classes & (1U << static_cast<unsigned>(slot))) != 0;
    };
    const bool spell_learned =
        trains(ClassSlot::magic_user) ||
        (rangers_learn_in_training(game_of(sheet.identity)) && trains(ClassSlot::ranger) &&
         level_in(original_numbers(sheet).class_levels, ClassSlot::ranger) >=
             last_level_without_spell);
    if (choice.spells.size() > 1 || (!choice.spells.empty() && !spell_learned))
    {
        throw std::invalid_argument("Only a magic-user's training learns a spell");
    }
    const auto offered = advancement_options(sheet).spells;
    for (const auto &id : choice.spells)
    {
        if (std::ranges::none_of(offered,
                                 [&id](const AdvancementOption &option)
                                 {
                                     return option.id == id;
                                 }))
        {
            throw std::invalid_argument("That spell cannot be learned");
        }
    }
    auto next = sheet;
    for (const auto &id : choice.spells)
    {
        next.original->known_spells.push_back(*spell_number(id, game_of(sheet.identity)));
    }
    auto &levels = next.original->class_levels;
    std::vector<ClassSlot> trained;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        if ((training.classes & (1U << at)) == 0)
        {
            continue;
        }
        trained.push_back(static_cast<ClassSlot>(at));
        if (levels[at] == 0)
        {
            throw std::invalid_argument("The character has no levels in a class it trained in");
        }
        ++levels[at];
        next.level_classes.emplace_back(
            class_slot_id(static_cast<ClassSlot>(at), game_of(sheet.identity)));
        // Each class trained gives back a drained level, whose Hit Points are
        // forgotten (chargen.pas, TrainingMenu).
        auto &drained = *next.original;
        if (drained.drained_levels > 0)
        {
            drained.drained_hit_points -= drained.drained_hit_points / drained.drained_levels;
            --drained.drained_levels;
        }
    }
    recount_levels(next);
    // A dual-class human gains no Hit Points until its new class passes the
    // level it had at the change (chargen.pas, TrainingMenu).
    const bool gains_hit_points =
        *std::ranges::max_element(levels) > next.original->level_at_class_change;
    const int gain =
        gains_hit_points
            ? training_hit_points(static_cast<Profession>(numbers.profession), training.rolled,
                                  next.scores[Ability::constitution], game_of(next.identity),
                                  levels, trained, constitution_award(choice))
            : 0;
    next.hit_points += gain;
    next.original->rolled_hit_points +=
        gains_hit_points ? training_rolled_hit_points(static_cast<Profession>(numbers.profession),
                                                      training.rolled)
                         : 0;
    ++next.level;
    sheet = std::move(next);
    state.hit_points += gain;
    synchronize_native_progression(sheet, state);
}

// The drain is the character's: its classes' levels, its sheet's highest level
// and its Hit Points go down; the original keeps count for training and
// Restoration to give back.
void OriginalModule::drain_character(CharacterSheet &sheet, VitalState &state,
                                     const Drain &drain) const
{
    auto next = sheet;
    auto &numbers = *next.original;
    int total = 0;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const int lost = drain.levels[at];
        if (lost > numbers.class_levels[at])
        {
            throw std::invalid_argument("A drain takes more levels than the character has");
        }
        if (lost > 0)
        {
            numbers.peak_class_levels[at] =
                std::max(numbers.peak_class_levels[at], numbers.class_levels[at]);
        }
        numbers.class_levels[at] -= lost;
        total += lost;
        const auto id = class_slot_id(static_cast<ClassSlot>(at), game_of(sheet.identity));
        for (int n = 0; n < lost; ++n)
        {
            const auto last = std::ranges::find(next.level_classes | std::views::reverse, id);
            if (last != next.level_classes.rend() && next.level_classes.size() > 1)
            {
                next.level_classes.erase(std::next(last).base());
            }
        }
    }
    recount_levels(next);
    next.level = std::max(1, next.level - total);
    next.hit_points = std::max(1, next.hit_points - drain.hit_points);
    numbers.rolled_hit_points = std::max(0, numbers.rolled_hit_points - drain.hit_points);
    numbers.drained_levels += total;
    numbers.drained_hit_points += drain.hit_points;
    state.hit_points = std::min(state.hit_points, next.hit_points);
    sheet = std::move(next);
}

// A human's change of class (classcal.pas, ChangeClass): its class's level
// is kept as its earlier level and its highest level as the level at the
// change; it is a level 1 of the new class, with no spells memorized, and a
// new magic-user knows Detect Magic, Enlarge, Read Magic and Sleep. Its Hit
// Points stay; its experience goes to 0 (experience_after_lasting_change).
void OriginalModule::change_class(CharacterSheet &sheet, ClassSlot slot)
{
    const auto options = class_change_options(sheet);
    if (std::ranges::find(options, slot) == options.end())
    {
        throw std::invalid_argument("The character cannot change to that class");
    }
    auto next = sheet;
    auto &numbers = *next.original;
    const auto old_slot = classes_of(static_cast<Profession>(numbers.profession)).front();
    numbers.level_at_class_change = *std::ranges::max_element(numbers.class_levels);
    level_in(numbers.earlier_class_levels, old_slot) = level_in(numbers.class_levels, old_slot);
    numbers.class_levels = {};
    level_in(numbers.class_levels, slot) = 1;
    numbers.profession = static_cast<int>(slot);
    next.character_class = std::string(class_slot_label(slot));
    next.level_classes = {std::string(class_slot_id(slot, game_of(sheet.identity)))};
    next.level = 1;
    next.prepared_spells.clear();
    if (slot == ClassSlot::magic_user)
    {
        for (const int first_spell : {11, 12, 18, 21})
        {
            if (std::ranges::find(numbers.known_spells, first_spell) == numbers.known_spells.end())
            {
                numbers.known_spells.push_back(first_spell);
            }
        }
    }
    recount_levels(next);
    sheet = std::move(next);
}

namespace
{
// The levels of this class Restoration cast in the member's last fight gave
// back that its sheet has yet to (the fight's restore_level). A class the sheet
// has no level of is a human's earlier one, which a fight's numbers may count.
int levels_given_back(const CharacterSheet &sheet, const Combatant &last_fight, ClassSlot slot)
{
    const int level = level_in(sheet.original->class_levels, slot);
    return restoration_cast_in_fights(game_of(sheet.identity)) && level > 0
               ? std::max(0, level_in(last_fight.class_levels, slot) - level)
               : 0;
}

// Whether a fight has given the member Hit Points its sheet has yet to: those
// of a level given back in it.
bool fight_gave_hit_points(const CharacterSheet &sheet, const CarriedState &carried)
{
    return restoration_cast_in_fights(game_of(sheet.identity)) && carried.last_fight &&
           carried.last_fight->max_hit_points > sheet.hit_points;
}

// What a fight whose drains keep no receipts of their own did to the member's
// levels: those Restoration gave back in it, then those drained in it, with the
// Hit Points between the sheet's and the fight's.
std::vector<AdvancementChoice> fought_level_changes(const CharacterSheet &sheet,
                                                    const Combatant &last_fight, Drain drain)
{
    const int hit_points_lost = sheet.hit_points - last_fight.max_hit_points;
    ClassLevels given_back{};
    bool any_given_back = false;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        given_back[at] = levels_given_back(sheet, last_fight, static_cast<ClassSlot>(at));
        any_given_back = any_given_back || given_back[at] > 0;
    }
    const bool any_drained = drain.levels != ClassLevels{};
    auto restored_level = restoration_of(sheet);

    // A level given back and drained again at once leaves the class levels as
    // they were, or lower: only the Hit Points tell, for the two need not take
    // the same. The fight's last drain names the class.
    const auto last_drained = std::ranges::find(last_fight.effects, drained_level, &Effect::code);
    const bool given_back_and_drained =
        restored_level && !any_given_back && last_drained != last_fight.effects.end() &&
        (hit_points_lost < 0 || (!any_drained && hit_points_lost > 0));
    if (given_back_and_drained)
    {
        const auto slot = static_cast<std::size_t>(last_drained->strength) % class_slot_count;
        ++given_back[slot];
        ++drain.levels[slot];
    }

    std::vector<AdvancementChoice> changes;
    drain.hit_points = std::max(0, hit_points_lost);
    int gained = std::max(0, -hit_points_lost);
    if (restored_level)
    {
        const int rolled_less = restored_level->hit_points - restored_level->rolled_hit_points;
        for (std::size_t at = 0; at < class_slot_count; ++at)
        {
            for (int level = 0; level < given_back[at]; ++level)
            {
                restored_level->slot = static_cast<ClassSlot>(at);
                restored_level->hit_points = gained;
                restored_level->rolled_hit_points = std::max(0, gained - rolled_less);
                gained = 0;
                AdvancementChoice change;
                change.rules_data = encode_restoration(*restored_level);
                changes.push_back(std::move(change));
            }
        }
    }
    if (any_drained || given_back_and_drained)
    {
        AdvancementChoice change;
        change.rules_data = encode_drain(drain);
        changes.push_back(std::move(change));
    }
    return changes;
}
} // namespace

// Restoration gives a drained level back: the class rises a level, and the
// Hit Points come back on the maximum and the current ones, which a fight has
// raised itself; the level is no longer counted drained, and the member is no
// longer marked for it.
void OriginalModule::restore_character(CharacterSheet &sheet, VitalState &state,
                                       const Restoration &given_back) const
{
    const bool in_a_fight =
        fight_gave_hit_points(sheet, carried_state(state.resources, game_of(sheet.identity)));
    auto next = sheet;
    auto &numbers = *next.original;
    ++level_in(numbers.class_levels, given_back.slot);
    next.level_classes.emplace_back(class_slot_id(given_back.slot, game_of(sheet.identity)));
    ++next.level;
    recount_levels(next);
    next.hit_points += given_back.hit_points;
    numbers.rolled_hit_points += given_back.rolled_hit_points;
    numbers.drained_levels = std::max(0, numbers.drained_levels - 1);
    numbers.drained_hit_points = std::max(0, numbers.drained_hit_points - given_back.hit_points);
    (void)cure(next, state, std::array{restoring});
    if (!state.dead && !in_a_fight)
    {
        state.hit_points += given_back.hit_points;
    }
    if (given_back.native_experience)
    {
        numbers.experience = static_cast<int>(*given_back.native_experience);
    }
    sheet = std::move(next);
    synchronize_native_progression(sheet, state);
}

// The Charisma mummy rot took comes off the sheet, never below 3, and the
// member is no longer marked for it.
void OriginalModule::lose_charisma(CharacterSheet &sheet, VitalState &state, int points)
{
    constexpr int lowest = 3;
    const int score = std::max(sheet.scores[Ability::charisma] - points, lowest);
    sheet.scores[Ability::charisma] = sheet.base[Ability::charisma] = score;
    (void)cure(sheet, state, std::array{charisma_rotted});
}

namespace
{
// The Hit Points a point of Constitution from the Manual of Bodily Health
// adds (effhndlr.pas, EffTrainManual), `constitution` the new score: what
// Constitution gave before, shared by a count of the levels.
int manual_hit_points(const CharacterSheet::Original &numbers, int hit_points, int constitution)
{
    constexpr int first_bonus = 15, best_for_most = 16;
    const int fighter = level_in(numbers.class_levels, ClassSlot::fighter);
    if (constitution < first_bonus || (constitution > best_for_most && fighter == 0))
    {
        return 0;
    }
    int levels = 0;
    for (std::size_t slot = 0; slot < class_slot_count; ++slot)
    {
        const int each = slot == static_cast<std::size_t>(ClassSlot::fighter)
                             ? constitution - first_bonus
                             : (constitution > first_bonus ? 2 : 1);
        levels += each * numbers.class_levels[slot];
    }
    return std::max(hit_points - numbers.rolled_hit_points, 0) / std::max(levels, 1);
}
} // namespace

// A month's training with the Manual of Bodily Health is over: a point of
// Constitution, and its Hit Points, or from 20 on a Hit Point healed an hour
// (effhndlr.pas, EffTrainManual).
void OriginalModule::gain_from_manual(CharacterSheet &sheet, VitalState &state)
{
    constexpr int heals_from = 20, lasting_strength = 255;
    const int constitution = ++sheet.scores[Ability::constitution];
    ++sheet.base[Ability::constitution];
    change_conditions(sheet, state,
                      [&](std::vector<Effect> &conditions)
                      {
                          const auto finished =
                              std::ranges::find(conditions, manual_finished, &Effect::code);
                          if (finished != conditions.end() && --finished->strength <= 0)
                          {
                              conditions.erase(finished);
                          }
                          if (constitution >= heals_from)
                          {
                              conditions.push_back({constitution_heals, constitution_heals_minutes,
                                                    lasting_strength, true});
                          }
                      });
    if (constitution >= heals_from)
    {
        return;
    }
    const int gained = manual_hit_points(*sheet.original, sheet.hit_points, constitution);
    sheet.hit_points += gained;
    if (state.hit_points > 0)
    {
        state.hit_points += gained;
    }
}

// The member whose proposal the party refused loses 6 Charisma for good,
// to 0 at least, and its love (131) is a refused one from now on: its
// attacks 2 worse, attacks on it 2 better (its romance.pas,
// UpdateRelationship; effhndlr.pas, EffInLove).
void OriginalModule::refuse_romance(CharacterSheet &sheet, VitalState &state)
{
    static constexpr int lost = 6, in_love = 1331, refused = 1;
    sheet.scores[Ability::charisma] = std::max(sheet.scores[Ability::charisma] - lost, 0);
    sheet.base[Ability::charisma] = std::max(sheet.base[Ability::charisma] - lost, 0);
    change_conditions(sheet, state,
                      [](std::vector<Effect> &conditions)
                      {
                          const auto love = std::ranges::find(conditions, in_love, &Effect::code);
                          if (love != conditions.end())
                          {
                              love->strength = refused;
                          }
                          else
                          {
                              conditions.push_back({in_love, 0, refused, false});
                          }
                      });
}

namespace
{
// The experience Pool of Radiance leaves a drained member (effhndlr.pas,
// DrainLevels): what the level it is left at needs, in the class of its
// highest level whose table asks the most for it (the later class on a tie);
// none at the first level.
unsigned pool_drained_experience(const CharacterSheet &after)
{
    const auto &levels = original_numbers(after).class_levels;
    int highest = 0, kept = 0;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const int level = levels[at];
        const int needed = level > 1 ? experience_for_level(static_cast<ClassSlot>(at), level,
                                                            GoldBoxGame::pool_of_radiance)
                                           .value_or(0)
                                     : 0;
        if (level >= highest && needed >= kept)
        {
            highest = level;
            kept = needed;
        }
    }
    return static_cast<unsigned>(kept);
}
} // namespace

// Restoration leaves the experience the member had when it lost only the
// level given back, else what the restored level needs (magic.pas,
// SpellRestoration). A drain in Pool of Radiance leaves the least experience
// of the level the member is left at (pool_drained_experience); in the
// later games it takes none, so the member keeps its own, raised to the
// restored level's when that is more.
unsigned OriginalModule::experience_after_lasting_change(const CharacterSheet &after,
                                                         const AdvancementChoice &change,
                                                         unsigned experience) const
{
    if (const auto loss = decode_native_drain(change.rules_data))
    {
        return loss->experience;
    }
    if (decode_class_change(change.rules_data))
    {
        return 0;
    }
    if (game_of(after.identity) == GoldBoxGame::pool_of_radiance && decode_drain(change.rules_data))
    {
        return pool_drained_experience(after);
    }
    const auto given_back = decode_restoration(change.rules_data);
    if (!given_back)
    {
        return experience;
    }
    if (given_back->native_experience)
    {
        return *given_back->native_experience;
    }
    const auto needed = original::experience_for_level(
        given_back->slot, level_in(original_numbers(after).class_levels, given_back->slot),
        game_of(after.identity));
    return std::max(experience, static_cast<unsigned>(std::max(0, needed.value_or(0))));
}

// A character's age changes by `years`. Under AD&D aging its scores follow,
// each older age group's changes kept between 3 and the race's maximum, as
// at creation (ability_scores); under the original's only its starting age
// counts.
void OriginalModule::age_character(CharacterSheet &sheet, int years) const
{
    auto next = sheet;
    auto &numbers = *next.original;
    const int before = numbers.age;
    numbers.age = std::max(1, numbers.age + years);
    if (numbers.aging_changes_scores)
    {
        const auto race = static_cast<Race>(numbers.race);
        const auto gender = gender_from_label(next.gender);
        const auto limits = ability_limits(race, gender, game_of(next.identity));
        const auto then = age_changes(Aging::add, race, before, game_of(next.identity));
        const auto now = age_changes(Aging::add, race, numbers.age, game_of(next.identity));
        for (const auto ability : rules::all_abilities)
        {
            const int change = now[ability] - then[ability];
            if (change != 0)
            {
                const int score =
                    std::clamp(next.scores[ability] + change, 3, limits.maximum[ability]);
                next.scores[ability] = next.base[ability] = score;
            }
        }
        if (next.scores[Ability::strength] != 18)
        {
            numbers.exceptional_strength = 0;
        }
        recount_levels(next);
    }
    sheet = std::move(next);
}

namespace
{
int recalculated_hit_points(const CharacterSheet &sheet, int constitution, bool gear = false)
{
    const auto game = game_of(sheet.identity);
    const bool death_knights = game == GoldBoxGame::death_knights_of_krynn;
    const auto &numbers = original_numbers(sheet);
    const bool pascal = death_knights || game == GoldBoxGame::pools_of_darkness ||
                        game == GoldBoxGame::treasures_of_the_savage_frontier;
    int classes = 0, bonus = 0;
    const std::array limits{10, (gear || pascal) ? 15 : 10,         10, 10, 11, 12,
                            11, gear && !krynn_game(game) ? 19 : 10};
    for (std::size_t at = 0; at < limits.size(); ++at)
    {
        const auto slot = static_cast<ClassSlot>(at);
        const bool knight = slot == ClassSlot::monk && krynn_game(game);
        // Recalculation gives no penalty below 15 (unlike rolling initial HP).
        const int per_level = std::max(
            0, constitution_hit_point_bonus(static_cast<Profession>(slot), constitution, game));
        const bool ranger_die = slot == ClassSlot::ranger &&
                                (!gear || numbers.level_at_class_change == 0 ||
                                 numbers.earlier_class_levels[at] == numbers.level_at_class_change);
        const int extra = ranger_die || (knight && !death_knights) ? 1 : 0;
        const auto contribution = [&](int level)
        {
            return level > 0 ? (std::min(level, limits[at] - 1) + extra) * per_level : 0;
        };
        const auto current = numbers.class_levels[at];
        classes += current > 0;
        if (!death_knights)
        {
            bonus += contribution(numbers.earlier_class_levels[at]);
        }
        const bool subtract_dual =
            !death_knights && (game != GoldBoxGame::pools_of_darkness ||
                               numbers.race == static_cast<int>(Race::human));
        const int dual = subtract_dual ? numbers.level_at_class_change : 0;
        bonus += contribution(std::min(current, limits[at]) - dual);
    }
    return std::max(1, numbers.rolled_hit_points + bonus / std::max(1, classes));
}
} // namespace

// Curse RecalcAbility starts from the stored dice and retains the amount of damage.
void OriginalModule::apply_gear_hit_points(CharacterSheet &sheet, VitalState *state,
                                           std::span<const std::string> before,
                                           std::span<const std::string> after) const
{
    if (!sheet.original || (before.empty() && after.empty()))
    {
        return;
    }
    const auto constitution = sheet_as_worn(sheet, after).scores[Ability::constitution];
    if (constitution == sheet_as_worn(sheet, before).scores[Ability::constitution])
    {
        return;
    }
    const int maximum = recalculated_hit_points(sheet, constitution, true);
    if (state)
    {
        state->hit_points = std::max(0, state->hit_points + (maximum - sheet.hit_points));
    }
    sheet.hit_points = maximum;
}

// The later Krynn and kit Raise Dead handlers decrement base Constitution,
// then recalculate maximum HP from the stored dice (fx_stat_recalc, stat 4).
void OriginalModule::apply_native_raise(CharacterSheet &sheet) const
{
    const auto constitution = std::max(0, sheet.base[Ability::constitution] - 1);
    sheet.base[Ability::constitution] = sheet.scores[Ability::constitution] = constitution;
    sheet.hit_points = recalculated_hit_points(sheet, constitution);
}

// A raised character loses a point of Constitution while it has one
// (temple.pas, RaiseDead; Curse's cast_raise). A temple's raising also takes
// Hit Points off its maximum (raised_hit_point_loss); the spell's does not.
void OriginalModule::raise_character(CharacterSheet &sheet, VitalState &state, Revival by) const
{
    // One that poison killed and Neutralize Poison (or Gateway's Raise Dead)
    // stood up again loses nothing (temple.pas, NeutralizePoison and RaiseDead).
    if (cure(sheet, state, std::array{revived_from_poison}))
    {
        return;
    }
    auto next = sheet;
    auto &numbers = *next.original;
    auto &constitution = next.scores[Ability::constitution];
    if (constitution > 0)
    {
        --constitution;
        next.base[Ability::constitution] = constitution;
    }
    if (by == Revival::temple)
    {
        const int loss = raised_hit_point_loss(numbers.class_levels, constitution, next.hit_points,
                                               numbers.rolled_hit_points);
        next.hit_points = std::max(1, next.hit_points - loss);
    }
    state.hit_points = std::min(state.hit_points, next.hit_points);
    sheet = std::move(next);
}

std::vector<AdvancementChoice> OriginalModule::revival_changes(const CharacterSheet &sheet,
                                                               Revival by, VitalState &state) const
{
    if (!sheet.original ||
        (!state.resources.empty() && cure(sheet, state, std::array{revived_from_poison})))
    {
        return {};
    }
    // These temples call the same Raise Dead handler as a prepared cast.
    const auto game = game_of(sheet.identity);
    const bool native = game == GoldBoxGame::unlimited_adventures ||
                        game == GoldBoxGame::death_knights_of_krynn ||
                        game == GoldBoxGame::dark_queen_of_krynn;
    AdvancementChoice change;
    change.rules_data = native ? std::string(native_raise) : encode_raised(by);
    return {change};
}

namespace
{
// An entry for each training by the manual that is over (manual_finished).
void add_manual_gains(std::vector<AdvancementChoice> &changes,
                      const std::vector<Effect> &conditions)
{
    const auto *finished = condition(conditions, manual_finished);
    for (int left = finished ? finished->strength : 0; left > 0; --left)
    {
        AdvancementChoice change;
        change.rules_data = std::string(manual_entry);
        changes.push_back(std::move(change));
    }
}
} // namespace

// What a fight, or an item used outside one, left that the character keeps:
// a training by the manual that ended in it, the levels drained, the level Restoration gives back
// (restoring), and the years its age changed by (age_in_years).
std::vector<AdvancementChoice> OriginalModule::lasting_changes(const CharacterSheet &sheet,
                                                               const VitalState &after) const
{
    if (after.resources.empty() || !sheet.original)
    {
        return {};
    }
    std::vector<AdvancementChoice> changes;
    const auto carried = carried_state(after.resources, game_of(sheet.identity));
    // The levels the last fight's numbers lack against the sheet's are its
    // drain: every level change since follows them (follow_class_levels).
    if (const auto &last = carried.last_fight)
    {
        Drain drain;
        bool drained = false;
        for (std::size_t at = 0; at < class_slot_count; ++at)
        {
            drain.levels[at] =
                std::max(0, sheet.original->class_levels[at] - last->class_levels[at]);
            drained = drained || drain.levels[at] > 0;
        }
        if (drained && uses_native_drain(game_of(sheet.identity)) && last->native_progression &&
            !last->native_progression->drains.empty())
        {
            auto levels = sheet.original->class_levels;
            for (const auto &loss : last->native_progression->drains)
            {
                if (levels[loss.slot] == loss.before_level)
                {
                    AdvancementChoice change;
                    change.rules_data = encode_native_drain(loss);
                    changes.push_back(std::move(change));
                    --levels[loss.slot];
                }
            }
            if (levels != last->class_levels)
            {
                throw std::invalid_argument("Native combat drain receipts do not match its levels");
            }
        }
        else
        {
            // Old combatant14 continuations retain their original aggregate
            // history. Exact native receipts never reinterpret old saves.
            changes = fought_level_changes(sheet, *last, drain);
        }
    }
    const auto &effects = carried.last_fight ? carried.last_fight->effects : carried.conditions;
    add_manual_gains(changes, effects);
    if (std::ranges::find(effects, restoring, &Effect::code) != effects.end())
    {
        if (const auto given_back = restoration_of(sheet))
        {
            AdvancementChoice change;
            change.rules_data = encode_restoration(*given_back);
            changes.push_back(std::move(change));
        }
    }
    const auto age = std::ranges::find(effects, age_in_years, &Effect::code);
    if (age != effects.end() && age->strength != sheet.original->age)
    {
        AdvancementChoice change;
        change.rules_data = encode_age(age->strength - sheet.original->age);
        changes.push_back(std::move(change));
    }
    return changes;
}

unsigned OriginalModule::experience_after_advance(const CharacterSheet &before,
                                                  unsigned experience) const
{
    // Every class with the experience counts, though Curse and Gateway train
    // only one of them (chargen.pas, TrainingMenu's bestXp).
    const auto ready = classes_with_experience(before, experience);
    const auto capped = std::min<unsigned>(experience, std::numeric_limits<int>::max());
    if (krynn_game(game_of(before.identity)))
    {
        int cap = 0;
        for (const auto slot : ready)
        {
            const auto needed = class_experience(
                before, slot, level_in(original_numbers(before).class_levels, slot) + 2);
            if (needed && capped >= static_cast<unsigned>(*needed))
            {
                cap = std::max(cap, *needed - 1);
            }
        }
        return cap > 0 ? static_cast<unsigned>(cap) : capped;
    }
    return static_cast<unsigned>(experience_after_training(original_numbers(before).class_levels,
                                                           ready, static_cast<int>(capped),
                                                           game_of(before.identity)));
}

bool OriginalModule::receives_experience(const CharacterSheet &sheet, const VitalState &state) const
{
    // Native XP is awarded to enabled members before its post-combat
    // recovery stands unconscious characters up.
    return !state.dead && (game_of(sheet.identity) != GoldBoxGame::dark_queen_of_krynn ||
                           (state.hit_points > 0 && state.description != stoned_description));
}

unsigned OriginalModule::experience_share(const CharacterSheet &sheet, unsigned award) const
{
    const auto capped = std::min<unsigned>(award, std::numeric_limits<int>::max());
    return static_cast<unsigned>(original::experience_share(
        static_cast<Profession>(original_numbers(sheet).profession), sheet.scores,
        static_cast<int>(capped), game_of(sheet.identity)));
}

namespace
{
// Pool's RestoreHitPoints and UA's fx_heal test rot for ordinary healing.
// A regeneration effect has its own bypass and never calls this helper.
bool ordinary_healing_blocked(const CharacterSheet &sheet, const VitalState &state)
{
    const auto game = game_of(sheet.identity);
    return (game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::unlimited_adventures) &&
           (state.dead || state.description == stoned_description ||
            condition(conditions_of(sheet, state), 50));
}

void heal_ordinary(const CharacterSheet &sheet, VitalState &state, int amount)
{
    if (!ordinary_healing_blocked(sheet, state))
    {
        update_hit_points(state, std::min(state.hit_points + amount, sheet.hit_points));
    }
}
} // namespace

// A day's rest heals each member not dead 1 Hit Point (gametime.pas,
// CheckRestingHeal: one every 288 five-minute ticks), but one a disease
// wastes, which takes the point back within ten minutes (EffDiseaseHitPoints).
void OriginalModule::recover(VitalState &state, const CharacterSheet &sheet) const
{
    // A statue heals nothing until Stone to Flesh (CheckRestingHeal heals
    // only those okay).
    if (state.description == stoned_description)
    {
        return;
    }
    recover_days(state, sheet, 1);
    end_rest(state, sheet);
}

// Each day of rest heals 1 Hit Point (gametime.pas, CheckRestingHeal, every
// 288 five-minute steps), but not a statue, the dead or one wasting away.
void OriginalModule::recover_days(VitalState &state, const CharacterSheet &sheet,
                                  unsigned days) const
{
    const auto game = game_of(sheet.identity);
    if (game == GoldBoxGame::countdown_to_doomsday || game == GoldBoxGame::matrix_cubed)
    {
        if (days == 0 || state.description == stoned_description || state.dead)
        {
            return;
        }
        auto record = buck_rogers_record_of(state.resources);
        if (!record)
        {
            return;
        }
        std::array team{TeamMember{record->creature, record->items, false, false}};
        // Native Hit Points are a word; more days cannot heal beyond its
        // range. The native helper decides which statuses rest can heal.
        rest_and_heal(team, static_cast<int>(std::min<unsigned>(
                                days, std::numeric_limits<std::uint16_t>::max())));
        record->creature = team.front().character;
        record->items = std::move(team.front().items);
        state.hit_points = record->creature.hit_points;
        state.resources = encode_ground_record(*record);
        return;
    }
    constexpr int wasting_hit_points = 44;
    if (days == 0 || state.description == stoned_description || state.dead ||
        ordinary_healing_blocked(sheet, state) ||
        condition(conditions_of(sheet, state), wasting_hit_points) ||
        (game_of(sheet.identity) == GoldBoxGame::dark_queen_of_krynn &&
         condition(conditions_of(sheet, state), dark_queen_effect::rot_recovery)))
    {
        return;
    }
    update_hit_points(
        state, static_cast<int>(std::min<long long>(static_cast<long long>(state.hit_points) + days,
                                                    sheet.hit_points)));
}

// The rest memorized the sheet's spells: the next fight starts from them.
// The lasting conditions stay, the rest's time having passed for them
// (pass_time).
void OriginalModule::end_rest(VitalState &state, const CharacterSheet &sheet) const
{
    const auto game = game_of(sheet.identity);
    if (game == GoldBoxGame::countdown_to_doomsday || game == GoldBoxGame::matrix_cubed)
    {
        // Buck Rogers has no spell-memory state to rebuild. Keep its
        // current native record, including the rest's own recovery.
        return;
    }
    if (state.description == stoned_description)
    {
        return;
    }
    const auto conditions = conditions_of(sheet, state);
    if (game == GoldBoxGame::pool_of_radiance &&
        std::ranges::find(conditions, pool_animation, &Effect::code) != conditions.end())
    {
        return;
    }
    state.resources = rested_state(conditions);
}

// The spells left to cast: its last fight's, or after a rest its sheet's
// (spells_left), each by its id.
std::vector<std::string> OriginalModule::memorized_spells(const CharacterSheet &sheet,
                                                          const VitalState &state) const
{
    std::vector<std::string> ids;
    for (const int number : spells_left(sheet, state))
    {
        ids.push_back(spell_id(number));
    }
    return ids;
}

// The spells a choice memorizes into empty slots (camp.pas,
// CampMemorizeMenu's pending spells): each the choice holds beyond the copies
// of it still memorized and not cast, by its level (CampSpellPrepTime). The
// rest finishes them by spell number, the order its memorized spells are
// sorted in (SortMemorizedSpells; gametime.pas, CheckMemorizeDone).
std::vector<MemorizedAnew> OriginalModule::memorizing_anew(const CharacterSheet &sheet,
                                                           const VitalState &state,
                                                           const SpellChoices &choices) const
{
    if (!sheet.original || !choices.prepared || state.description == animated_description)
    {
        return {};
    }
    const auto game = game_of(sheet.identity);
    auto unspent = spells_left(sheet, state);
    std::vector<std::pair<int, MemorizedAnew>> anew;
    for (std::size_t entry = 0; entry < choices.prepared->size(); ++entry)
    {
        const auto &id = (*choices.prepared)[entry];
        const auto number = spell_number(id.substr(0, id.find('#')), game);
        if (!number)
        {
            continue;
        }
        if (const auto kept = std::ranges::find(unspent, *number); kept != unspent.end())
        {
            unspent.erase(kept);
            continue;
        }
        anew.emplace_back(*number,
                          MemorizedAnew{entry, static_cast<unsigned>(spell(*number)->level)});
    }
    std::ranges::stable_sort(anew, {}, &std::pair<int, MemorizedAnew>::first);
    std::vector<MemorizedAnew> spells;
    for (const auto &[number, spell] : anew)
    {
        spells.push_back(spell);
    }
    return spells;
}

namespace
{
// The years the campaign's clock passes from minute `from` to `to`, by the
// original's calendar: 12 months of 30 days (gdconsts.pas, unitScale).
int years_passed(std::uint64_t from, std::uint64_t to) noexcept
{
    constexpr std::uint64_t year_minutes = 12ULL * 30 * 24 * 60;
    return to <= from ? 0 : static_cast<int>(to / year_minutes - from / year_minutes);
}

bool ages_with_the_clock(const CharacterSheet &sheet) noexcept
{
    return sheet.original && sheet.original->aging_changes_scores;
}

// Mummy rot as months pass (Pool of Radiance's effhndlr.pas, EffMummyRot;
// Unlimited Adventures' and Dark Queen's effects.c, fx_rotting): each month
// that runs out takes 2 Charisma, never below 3, for the sheet to lose
// (charisma_rotted, clock_changes); the rot lasts the months its strength
// counts, and the last one leaves the member gone: it rots away.
void rot_away(const CharacterSheet &sheet, VitalState &state, std::vector<Effect> &conditions,
              int passed)
{
    constexpr int lowest_charisma = 3;
    const auto rot = mummy_rot_of(game_of(sheet.identity));
    const auto rotting = std::ranges::find(conditions, rot.code, &Effect::code);
    if (rotting == conditions.end() || rotting->minutes == 0)
    {
        return;
    }
    rotting->minutes -= passed;
    int months = 0;
    bool rotted_away = false;
    while (rotting->minutes <= 0 && !rotted_away)
    {
        ++months;
        if (rotting->strength / rot.month_strength > 1)
        {
            rotting->strength -= rot.month_strength;
            rotting->minutes += rot_month_minutes;
        }
        else
        {
            rotted_away = true;
        }
    }
    if (rotted_away)
    {
        conditions.erase(rotting);
        state.dead = true;
        state.hit_points = 0;
        state.description = gone_description;
    }
    if (months == 0)
    {
        return;
    }
    auto taken = std::ranges::find(conditions, charisma_rotted, &Effect::code);
    if (taken == conditions.end())
    {
        conditions.push_back({charisma_rotted, 0, 0, false});
        taken = std::prev(conditions.end());
    }
    const int own = sheet.scores[Ability::charisma];
    taken->strength = std::min(taken->strength + rot_charisma_a_month * months,
                               std::max(own - lowest_charisma, 0));
    if (taken->strength == 0)
    {
        conditions.erase(taken);
    }
}

// What keeps a rotting member from healing, which only a cure ends: every 10
// days it renews itself and gives back a single Hit Point (Pool of Radiance's
// effhndlr.pas, EffRotNoHeal; Unlimited Adventures' and Dark Queen's 215).
[[nodiscard]] bool stops_healing_for_good(const Effect &effect, GoldBoxGame game)
{
    constexpr int rot_no_healing = 50;
    return game == GoldBoxGame::dark_queen_of_krynn
               ? effect.code == dark_queen_effect::rot_recovery
               : effect.code == rot_no_healing && (game == GoldBoxGame::pool_of_radiance ||
                                                   game == GoldBoxGame::unlimited_adventures);
}

void renew_stopped_healing(const CharacterSheet &sheet, VitalState &state,
                           std::vector<Effect> &conditions, int passed)
{
    constexpr int renewed_every = 14400;
    const auto game = game_of(sheet.identity);
    for (auto &effect : conditions)
    {
        if (effect.minutes == 0 || !stops_healing_for_good(effect, game))
        {
            continue;
        }
        effect.minutes -= passed;
        if (effect.minutes <= 0)
        {
            const int recovered = 1 - effect.minutes / renewed_every;
            effect.minutes += recovered * renewed_every;
            if (state.description != stoned_description)
            {
                state.hit_points = std::min(state.hit_points + recovered, sheet.hit_points);
            }
        }
    }
}

[[nodiscard]] bool from_the_manual(const Effect &effect, GoldBoxGame game)
{
    return game == GoldBoxGame::pool_of_radiance &&
           (effect.code == studying_manual || effect.code == training_with_manual ||
            effect.code == constitution_heals);
}

// The Manual of Bodily Health as time passes (manual_moves_on, in a fight):
// the month's training starts the moment the day's study ends.
void follow_manual(const CharacterSheet &sheet, VitalState &state, std::vector<Effect> &conditions,
                   int passed)
{
    const auto game = game_of(sheet.identity);
    int finished = 0;
    for (auto &effect : conditions)
    {
        if (!from_the_manual(effect, game))
        {
            continue;
        }
        effect.minutes -= passed;
        if (effect.code == studying_manual && effect.minutes <= 0)
        {
            effect.code = training_with_manual;
            effect.minutes += manual_training_minutes;
        }
        if (effect.code == training_with_manual && effect.minutes <= 0)
        {
            ++finished;
        }
        if (effect.code == constitution_heals && effect.minutes <= 0)
        {
            const int hours = 1 - effect.minutes / constitution_heals_minutes;
            effect.minutes += hours * constitution_heals_minutes;
            if (state.description != stoned_description)
            {
                state.hit_points = std::max(state.hit_points,
                                            std::min(state.hit_points + hours, sheet.hit_points));
            }
        }
    }
    std::erase_if(conditions,
                  [game](const Effect &effect)
                  {
                      return from_the_manual(effect, game) && effect.minutes <= 0;
                  });
    for (; finished > 0; --finished)
    {
        finish_manual(conditions);
    }
}
} // namespace

// Time passing for a member outside a fight, as the original's clock counts
// it (gametime.pas): its lasting conditions run down, camp spells, Slow
// Poison and the paladin's day and week among them; a disease whose time
// comes takes hold, as Strength and Hit Points wasting away (effhndlr.pas,
// EffDiseased), which then waste a point of Strength each hour and a Hit
// Point each ten minutes the clock passes; Slow Poison running out lets its
// poison kill (EffSlowPoison).
void OriginalModule::pass_time(VitalState &state, const CharacterSheet &sheet, std::uint64_t from,
                               std::uint64_t to) const
{
    if (state.dead || to <= from || state.resources.empty() || !sheet.original)
    {
        return;
    }
    // A Buck Rogers member's resources are its game's whole record, which
    // time changes only through its own upkeep (buck_rogers_upkeep.h); read
    // as the AD&D games' conditions it would be lost.
    if (auto record = buck_rogers_record_of(state.resources))
    {
        if (!record->effects.empty())
        {
            age_ground_effects(record->effects,
                               static_cast<int>(std::min<std::uint64_t>(to - from, 65535)));
            state.resources = encode_ground_record(*record);
        }
        return;
    }
    constexpr int diseased = 34, wasting_strength = 43, wasting_hit_points = 44;
    const auto passed = static_cast<int>(std::min<std::uint64_t>(to - from, 1U << 30));
    const auto boundaries = [from, to](std::uint64_t every)
    {
        return static_cast<int>(std::min<std::uint64_t>(to / every - from / every, 1U << 30));
    };
    const auto game = game_of(sheet.identity);
    bool slow_poison_ended = false;
    // The age a member carries grows with the clock as its sheet does
    // (clock_changes), so a later change of age starts from it.
    const int years = ages_with_the_clock(sheet) ? years_passed(from, to) : 0;
    change_conditions(
        sheet, state,
        [&](std::vector<Effect> &effects)
        {
            if (const auto age = std::ranges::find(effects, age_in_years, &Effect::code);
                age != effects.end())
            {
                age->strength += years;
            }
            // What wasted through this time: only a disease that
            // had taken hold already.
            waste_away(sheet, state, effects, boundaries(60), boundaries(10));
            rot_away(sheet, state, effects, passed);
            if (!state.dead)
            {
                renew_stopped_healing(sheet, state, effects, passed);
            }
            follow_manual(sheet, state, effects, passed);
            bool renew_cures = false;
            std::vector<Effect> taking_hold;
            std::erase_if(
                effects,
                [&](Effect &e)
                {
                    if (e.minutes == 0 || e.code == mummy_rot_of(game).code ||
                        stops_healing_for_good(e, game) || from_the_manual(e, game) ||
                        e.code == dark_queen_effect::green_fire || !lasting_condition(e, game))
                    {
                        return false;
                    }
                    e.minutes -= passed;
                    if (e.minutes > 0)
                    {
                        return false;
                    }
                    if (e.code == cured_this_week && game == GoldBoxGame::unlimited_adventures)
                    {
                        renew_cures = true;
                        return true;
                    }
                    if (e.code == diseased)
                    {
                        taking_hold.push_back({wasting_strength, 0, e.strength, false});
                        taking_hold.push_back({wasting_hit_points, 0, e.strength, false});
                    }
                    if (e.code == dark_queen_effect::spore_infection)
                    {
                        state.dead = true;
                        state.hit_points = 0;
                    }
                    slow_poison_ended = slow_poison_ended || e.code == slow_poison_end;
                    return true;
                });
            if (renew_cures)
            {
                renew_ua_cure_allowance(
                    effects,
                    level_in(active_class_levels(original_numbers(sheet)), ClassSlot::paladin));
            }
            for (const auto &e : taking_hold)
            {
                if (!condition(effects, e.code))
                {
                    effects.push_back(e);
                }
            }
            // Slow Poison only held the poison back.
            if (slow_poison_ended && condition(effects, poisoned))
            {
                state.dead = true;
                state.hit_points = 0;
            }
        });
}

// Native green fire: one minute to its first flare, then ten minutes on
// the road. The unused native strength retains subminute timer precision in
// the existing profile codec (256 plus the remaining millisecond fraction).
// Process the group's due events by time and member ID, preserving RNG and
// results when a caller divides elapsed time into smaller steps.
void OriginalModule::elapse(std::span<Participant> participants, std::chrono::milliseconds elapsed,
                            RandomState &random) const
{
    if (content_.game != GoldBoxGame::dark_queen_of_krynn || elapsed.count() <= 0)
    {
        return;
    }
    constexpr std::int64_t minute = 60000, interval = 10 * minute;

    struct Burn
    {
        std::size_t participant;
        CarriedState carried;
        Combatant defenses;
        std::int64_t due;
        bool active{true};
    };

    std::vector<Burn> burns;
    const auto effects_of = [](Burn &burn) -> std::vector<Effect> &
    {
        return burn.carried.last_fight ? burn.carried.last_fight->effects : burn.carried.conditions;
    };
    for (std::size_t at = 0; at < participants.size(); ++at)
    {
        auto &participant = participants[at];
        if (!participant.state || participant.state->dead)
        {
            continue;
        }
        auto profile = Combatant::decode(participant.character_profile, content_.game);
        if (!profile)
        {
            continue;
        }
        auto carried = carried_state(participant.state->resources, content_.game);
        auto &effects = carried.last_fight ? carried.last_fight->effects : carried.conditions;
        const auto fire = std::ranges::find(effects, dark_queen_effect::green_fire, &Effect::code);
        if (fire == effects.end())
        {
            continue;
        }
        const int fraction = fire->strength >= 256 ? (fire->strength - 256) % minute : 0;
        const std::int64_t due =
            std::max(fire->minutes - 1, 0) * minute + (fraction ? fraction : minute);
        burns.push_back({at, std::move(carried), std::move(*profile), due});
    }
    while (true)
    {
        std::optional<std::size_t> next;
        for (std::size_t at = 0; at < burns.size(); ++at)
        {
            const auto &burn = burns[at];
            if (!burn.active || burn.due > elapsed.count())
            {
                continue;
            }
            if (!next || burn.due < burns[*next].due ||
                (burn.due == burns[*next].due &&
                 participants[burn.participant].id < participants[burns[*next].participant].id))
            {
                next = at;
            }
        }
        if (!next)
        {
            break;
        }
        auto &burn = burns[*next];
        auto &state = *participants[burn.participant].state;
        if (state.hit_points <= 0)
        {
            state.dead = true;
            burn.active = false;
        }
        else if (state.hit_points >= burn.defenses.max_hit_points)
        {
            burn.active = false;
        }
        else
        {
            auto defenses = burn.defenses.effects;
            for (const auto &effect : effects_of(burn))
            {
                if (effect.minutes == 0 ||
                    static_cast<std::int64_t>(effect.minutes) * minute > burn.due)
                {
                    defenses.push_back(effect);
                }
            }
            const int damage = dark_queen_green_fire_damage(roll_die(random, 8), defenses, random);
            state.hit_points = std::max(state.hit_points - damage, 0);
            if (state.hit_points == 0)
            {
                state.dead = true;
                burn.active = false;
            }
            // Keep the druid protection's remaining absorption, if present.
            auto &effects = effects_of(burn);
            const auto before = std::ranges::find(effects, 519, &Effect::code);
            if (before != effects.end())
            {
                const auto after = std::ranges::find(defenses, 519, &Effect::code);
                if (after == defenses.end())
                {
                    effects.erase(before);
                }
                else
                {
                    before->strength = after->strength;
                }
            }
            burn.due += interval;
        }
    }
    for (auto &burn : burns)
    {
        auto &state = *participants[burn.participant].state;
        auto &effects = effects_of(burn);
        const auto fire = std::ranges::find(effects, dark_queen_effect::green_fire, &Effect::code);
        if (!burn.active)
        {
            effects.erase(fire);
        }
        else
        {
            const auto remaining = burn.due - elapsed.count();
            fire->minutes = static_cast<int>((remaining + minute - 1) / minute);
            fire->strength = 256 + static_cast<int>(remaining % minute);
        }
        state.resources =
            burn.carried.last_fight ? burn.carried.last_fight->encode() : rested_state(effects);
    }
}

std::optional<AdvancementChoice> OriginalModule::join_calendar(const CharacterSheet &sheet,
                                                               std::uint64_t minutes) const
{
    if (game_of(sheet.identity) != GoldBoxGame::champions_of_krynn || !sheet.original ||
        sheet.original->krynn_calendar_days == krynn_calendar_day(minutes))
    {
        return std::nullopt;
    }
    AdvancementChoice choice;
    choice.rules_data =
        std::string(krynn_calendar_word) + std::to_string(krynn_calendar_day(minutes));
    return choice;
}

// Under AD&D aging a character grows a year older for each year the clock
// passes (the Aging setting, docs/CAMPAIGN-GUIDE.md); the original's clock
// ages no one until its year count overflows (gametime.pas, ValidateClock).
// The Charisma the kit's rot took as the clock passed (pass_time) comes off
// the sheet for good.
std::vector<AdvancementChoice> OriginalModule::clock_changes(const CharacterSheet &sheet,
                                                             const VitalState &state,
                                                             std::uint64_t from,
                                                             std::uint64_t to) const
{
    std::vector<AdvancementChoice> changes;
    if (const int years = years_passed(from, to); ages_with_the_clock(sheet) && years != 0)
    {
        AdvancementChoice change;
        change.rules_data = encode_age(years);
        changes.push_back(std::move(change));
    }
    if (sheet.original && krynn_game(game_of(sheet.identity)) &&
        krynn_calendar_day(to) != sheet.original->krynn_calendar_days)
    {
        AdvancementChoice change;
        change.rules_data =
            std::string(krynn_calendar_word) + std::to_string(krynn_calendar_day(to));
        changes.push_back(std::move(change));
    }
    if (!sheet.original || state.resources.empty())
    {
        return changes;
    }
    const auto conditions = conditions_of(sheet, state);
    if (const auto *rotted = condition(conditions, charisma_rotted); rotted && rotted->strength > 0)
    {
        AdvancementChoice change;
        change.rules_data = encode_charisma_loss(rotted->strength);
        changes.push_back(std::move(change));
    }
    add_manual_gains(changes, conditions);
    return changes;
}

// Spiritual Hammer's hammer stays while its spell lasts, which outlasts the
// fight by its minutes, and goes as the spell ends (EffSpiritualHammer, as
// its effect is removed); every other item stays.
bool OriginalModule::item_lasts(const VitalState &state, const CharacterSheet &sheet,
                                std::string_view definition) const
{
    constexpr int spiritual_hammer = 23;
    const auto item = por::item_of_original_key(definition);
    if (!item || !sheet.original || !is_spiritual_hammer(*item, game_of(sheet.identity)))
    {
        return true;
    }
    return condition(conditions_of(sheet, state), spiritual_hammer) != nullptr;
}

// The original has no Hit Dice or resources a rest restores; every living
// member may rest.
RecoveryInfo OriginalModule::recovery_info(const CharacterSheet &, const VitalState &state) const
{
    RecoveryInfo info;
    info.can_rest = !state.dead;
    return info;
}

// The camp's long rest is a day, the time the original heals 1 Hit Point in,
// with no wait after it.
RestPolicy OriginalModule::long_rest_policy() const
{
    constexpr unsigned day_minutes = 24 * 60;
    return {day_minutes, 0};
}

RestPolicy OriginalModule::short_rest_policy() const
{
    constexpr unsigned hour_minutes = 60;
    return {hour_minutes, 0};
}

namespace
{
bool is_full_krynn_elf(const CharacterSheet &sheet)
{
    const auto race = static_cast<Race>(original_numbers(sheet).race);
    return race == Race::silvanesti_elf || race == Race::qualinesti_elf;
}
} // namespace

bool OriginalModule::offers_temple_repair() const
{
    return party_repair_game(content_.game);
}

std::optional<AdvancementChoice> OriginalModule::repair_temple_member(const CharacterSheet &sheet,
                                                                      VitalState &state) const
{
    if (const auto restored = restoration_of(sheet))
    {
        AdvancementChoice level;
        level.rules_data = encode_restoration(*restored);
        return level;
    }
    const int maximum = recalculated_hit_points(sheet, sheet.scores[Ability::constitution]);
    if (sheet.hit_points != maximum)
    {
        AdvancementChoice change;
        change.rules_data = std::string(temple_hp_word) + std::to_string(maximum);
        return change;
    }
    const auto game = game_of(sheet.identity);
    const bool c_engine =
        game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures;
    const bool unpoisoned = has_any(sheet, state, std::array{poisoned, canonical_effect(55, game)});
    auto removed = disease_codes(game);
    for (const int raw : {33, 34, 43, 44, 68})
    {
        removed.push_back(canonical_effect(raw, game));
    }
    removed.insert(removed.end(), {blind, feebleminded});
    if (c_engine)
    {
        // heal_all visits disease_fx[1..N]. It skips the first byte (31) and
        // reads the first byte (3) of the following fx_clear table at index N.
        std::erase(removed, 31);
        for (const int raw : {3, 172, 215})
        {
            removed.push_back(canonical_effect(raw, game));
        }
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            removed.push_back(canonical_effect(185, game));
        }
    }
    if (unpoisoned)
    {
        for (const int code : poison_codes)
        {
            removed.push_back(code);
            removed.push_back(canonical_effect(code, game));
        }
    }
    // Group Repair removes these under its effect lock, including Dark Queen spores.
    change_conditions(sheet, state,
                      [&](std::vector<Effect> &effects)
                      {
                          std::erase_if(effects,
                                        [&](const Effect &effect)
                                        {
                                            return std::ranges::find(removed, effect.code) !=
                                                   removed.end();
                                        });
                      });
    if (unpoisoned || state.description == stoned_description ||
        (state.dead && state.description != gone_description &&
         sheet.base[Ability::constitution] > 0 &&
         original_numbers(sheet).race != static_cast<int>(Race::elf) && !is_full_krynn_elf(sheet)))
    {
        state.dead = false;
        state.description.clear();
    }
    // Pools checks only GONE before filling the HP byte. A dead elf in that
    // game keeps DEAD with full HP; Treasures and the C engines skip DEAD.
    if (!state.dead ||
        (game == GoldBoxGame::pools_of_darkness && state.description != gone_description))
    {
        state.hit_points = sheet.hit_points;
    }
    if (auto last = Combatant::decode(state.resources, game_of(sheet.identity)))
    {
        last->natural_strength = sheet.scores[Ability::strength];
        last->natural_exceptional_strength = original_numbers(sheet).exceptional_strength;
        recalculate_combat_strength(*last, game);
        last->constitution = sheet.scores[Ability::constitution];
        last->intelligence = sheet.scores[Ability::intelligence];
        last->max_hit_points = sheet.hit_points;
        if (last->native_progression)
        {
            last->native_progression->wisdom = sheet.scores[Ability::wisdom];
        }
        last->hit_points = state.hit_points;
        state.resources = last->encode();
    }
    return std::nullopt;
}

// The original's temple (temple.pas): Cure Light, Serious and Critical
// Wounds heal 1d8, 2d8+1 and 3d8+3, and Raise Dead brings the dead back with 1
// Hit Point, its poison gone. Cure Blindness, Cure Disease, Neutralize Poison
// and Remove Curse take their conditions away; in Secret and Gateway
// Neutralize Poison stands one poison killed up again, and Secret's and
// Treasures' Heal cure more (heal_cures). No temple raises by Resurrection or
// cures feeblemind alone; Treasures' Fix does (offers_temple_service). Stone
// to Flesh brings a statue back with 1 Hit Point.
bool OriginalModule::temple_service_helps(const CharacterSheet &sheet, const VitalState &state,
                                          TempleService service) const
{
    const auto game = game_of(sheet.identity);
    const bool reviving_poison = game == GoldBoxGame::secret_of_the_silver_blades ||
                                 game == GoldBoxGame::gateway_to_the_savage_frontier;
    // Both of the kit's raising spells require a non-elf with positive base CON
    // (spellfx.c, spell_raise_dead and spell_resurrection).
    if (game == GoldBoxGame::unlimited_adventures &&
        (service == TempleService::raise_dead || service == TempleService::resurrection))
    {
        return state.dead && state.description != stoned_description &&
               original_numbers(sheet).race != static_cast<int>(Race::elf) &&
               sheet.base[Ability::constitution] > 0;
    }
    switch (service)
    {
    case TempleService::cure_light_wounds:
    case TempleService::cure_serious_wounds:
    case TempleService::cure_critical_wounds:
        // A statue "can only be healed by a stonemason" (temple.pas).
        return !state.dead && state.description != stoned_description &&
               state.hit_points < sheet.hit_points;
    case TempleService::heal:
    {
        if (state.description == stoned_description)
        {
            return false;
        }
        const bool cures = has_any(sheet, state, heal_cures(game));
        return !state.dead && (state.hit_points < sheet.hit_points || cures);
    }
    case TempleService::cure_feeblemind:
        return !state.dead && has_any(sheet, state, std::array{feebleminded});
    case TempleService::resurrection:
    {
        // Only the Fix casts it (offers_temple_service): the dead but elves.
        constexpr int elf = static_cast<int>(Race::elf);
        return state.dead && original_numbers(sheet).race != elf &&
               state.description != stoned_description;
    }
    case TempleService::raise_dead:
        if (krynn_game(game))
        {
            // Champions applies its own temple cure. The sequels delegate to
            // the spell, which also requires positive base Constitution.
            return state.dead && !is_full_krynn_elf(sheet) &&
                   (game == GoldBoxGame::champions_of_krynn ||
                    sheet.base[Ability::constitution] > 0);
        }
        return state.dead;
    case TempleService::cure_blindness:
        return !state.dead && has_any(sheet, state, std::array{blind});
    case TempleService::cure_disease:
        return !state.dead && has_any(sheet, state, disease_codes(game));
    case TempleService::neutralize_poison:
        if (krynn_game(game) || game == GoldBoxGame::unlimited_adventures)
        {
            // These temples require the poison itself (native effect 55).
            // The two Slow Poison effects are removed with it if present.
            return has_any(sheet, state, std::array{poisoned});
        }
        return (!state.dead || reviving_poison) && has_any(sheet, state, poison_codes);
    case TempleService::remove_curse:
        return !state.dead && has_any(sheet, state, std::array{bestow_curse});
    case TempleService::stone_to_flesh:
        return !state.dead && state.description == stoned_description &&
               !(sheet.original && sheet.original->blocks_stone_to_flesh);
    case TempleService::restoration:
        return !state.dead && restoration_of(sheet).has_value();
    default:
        return false;
    }
}

void OriginalModule::temple_service(VitalState &state, const CharacterSheet &sheet,
                                    TempleService service, RandomState &random_state) const
{
    if (!temple_service_helps(sheet, state, service))
    {
        throw std::runtime_error("The temple cannot help with that");
    }
    const auto game = game_of(sheet.identity);
    const auto heal_wounds = [&](int dice, int bonus)
    {
        heal_ordinary(sheet, state, bonus + roll_dice(random_state, dice, 8));
    };
    switch (service)
    {
    case TempleService::cure_light_wounds:
        heal_wounds(1, 0);
        break;
    case TempleService::cure_serious_wounds:
        heal_wounds(2, 1);
        break;
    case TempleService::cure_critical_wounds:
        heal_wounds(3, 3);
        break;
    case TempleService::heal:
        // Curse's Heal: all but 1d4 Hit Points (ovr005, temple_heal); Secret's
        // and Treasures' cure too (heal_cures).
        (void)cure(sheet, state, heal_cures(game));
        // Dark Queen's fx_stat_recalc restores INT/WIS to base after effect
        // 68 is gone. The two earlier Krynn engines leave these scores alone.
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            if (auto last = Combatant::decode(state.resources, game_of(sheet.identity)))
            {
                last->intelligence = sheet.base[Ability::intelligence];
                if (last->native_progression)
                {
                    last->native_progression->wisdom = sheet.base[Ability::wisdom];
                }
                state.resources = last->encode();
            }
        }
        heal_ordinary(sheet, state,
                      std::max(0, sheet.hit_points - state.hit_points - roll_die(random_state, 4)));
        break;
    case TempleService::cure_feeblemind:
        (void)cure(sheet, state, std::array{feebleminded, blind});
        break;
    case TempleService::resurrection:
        // Raised with every Hit Point and its poison gone, losing nothing
        // (magic.pas, SpellResurrection).
        (void)cure(sheet, state, poison_codes);
        stand_unpoisoned(sheet, state);
        // The two later Fix routines set one hit point before distributing their pool.
        state.hit_points =
            (game == GoldBoxGame::pools_of_darkness || game == GoldBoxGame::dark_queen_of_krynn)
                ? 1
                : sheet.hit_points;
        break;
    case TempleService::raise_dead:
    {
        // Its poison and its last fight's spells are gone; Gateway raises one
        // poison killed at no cost (its RaiseDead).
        const bool poisoned_dead = has_any(sheet, state, poison_codes);
        auto conditions = conditions_of(sheet, state);
        std::erase_if(conditions,
                      [](const Effect &e)
                      {
                          return std::ranges::find(poison_codes, e.code) != poison_codes.end();
                      });
        state.resources = rested_state(conditions);
        state.dead = false;
        state.hit_points = 1;
        if (poisoned_dead && game == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            stand_unpoisoned(sheet, state);
        }
        break;
    }
    case TempleService::cure_blindness:
        (void)cure(sheet, state, std::array{blind});
        break;
    case TempleService::cure_disease:
        (void)cure(sheet, state, disease_codes(game));
        break;
    case TempleService::neutralize_poison:
        (void)cure(sheet, state, poison_codes);
        if (state.dead)
        {
            stand_unpoisoned(sheet, state);
        }
        if (krynn_game(game) || game == GoldBoxGame::unlimited_adventures)
        {
            // NeutralizePoison / cure_poison sets status OK, even for a
            // zero-HP patient who had not yet been marked dead.
            state.hit_points = std::max(state.hit_points, 1);
            state.description.clear();
        }
        break;
    case TempleService::remove_curse:
        (void)cure(sheet, state, std::array{bestow_curse});
        break;
    case TempleService::restoration:
        // Marked for the level the game gives back, as the spell does
        // (temple.pas, Restoration; lasting_changes).
        mark_restoring(sheet, state);
        return;
    case TempleService::stone_to_flesh:
        // A statue comes back into play okay at 1 Hit Point (temple.pas,
        // StoneToFlesh).
        state.description.clear();
        state.hit_points = 1;
        break;
    default:
        break;
    }
}

namespace
{
// A Prayer the member is in: +1 when it was cast for the party, -1 when
// against it (effhndlr.pas, EffPrayer).
int own_prayer(const Combatant &c)
{
    constexpr int prayer = 49, against_party = 0x10;
    const auto found = std::ranges::find(c.effects, prayer, &Effect::code);
    if (found == c.effects.end())
    {
        return 0;
    }
    return (found->strength & against_party) ? -1 : 1;
}
} // namespace

// A script's harm as the original deals it (eclvm.pas, EclDamage): an attack
// hits when its d20 is above 1 and the roll with the script's figure tops the
// target's stored Armor Class (fxengine.pas, AttackRollNoAttacker); a saving
// throw of the script's category and modifier avoids the damage
// (RollSavingThrow), counting the member's own effects as a fight's does
// (condition 12: a luckstone, Shield, Prayer, blindness, Constitution against
// poison, spells and wands), from its items and the conditions it carries;
// the damage takes a member down at 0 and kills it at -10.
HazardAttackResult OriginalModule::hazard_attack(VitalState &state, const CharacterSheet &sheet,
                                                 std::span<const std::string> gear,
                                                 const HazardAttack &attack,
                                                 RandomState &random_state) const
{
    auto c = character_combatant(sheet, readied(gear));
    std::ranges::copy(conditions_of(sheet, state), std::back_inserter(c.effects));
    HazardAttackResult result;
    result.armor_class = c.armor_class;
    result.hit = true;
    if (!attack.automatic && attack.original_attack >= 0)
    {
        result.natural = roll_die(random_state, 20);
        result.total = result.natural + attack.original_attack;
        result.hit =
            result.natural == 20 || (result.natural > 1 && result.total > 60 - c.armor_class);
    }
    if (!result.hit)
    {
        return result;
    }
    const auto roll_damage = [&]
    {
        int damage = attack.damage_bonus;
        for (unsigned die = 0; die < attack.dice; ++die)
        {
            const int rolled = roll_die(random_state, static_cast<int>(attack.sides));
            result.damage_dice.push_back(rolled);
            damage += rolled;
        }
        result.damage_rolled = damage;
        return damage;
    };
    int damage = attack.original_roll_damage_first ? roll_damage() : 0;
    if (attack.original_save >= 0 && attack.original_save < 5)
    {
        const int roll = roll_die(random_state, 20);
        result.save_natural = roll;
        const auto game = game_of(sheet.identity);
        const int modifier = attack.original_save_modifier;
        const int prayer = own_prayer(c);
        const auto category = static_cast<Save>(attack.original_save);
        result.save_target = c.saving_throws[static_cast<std::size_t>(category)];
        result.save_total = roll + c.save_bonus +
                            detail::saving_throw_modifier(c, category, modifier + prayer, 0, game);
        result.saved =
            detail::makes_saving_throw(c, game, roll, category, modifier, {.prayer = prayer});
        if (result.saved && !attack.half_on_save)
        {
            return result;
        }
    }
    if (!attack.original_roll_damage_first)
    {
        damage = roll_damage();
    }
    const bool halve = attack.original_half_on_failure ? !result.saved : result.saved;
    result.damage = std::max(halve ? damage / 2 : damage, 0);
    const int left = state.hit_points - result.damage;
    state.dead = state.dead || left <= -10;
    state.hit_points = std::max(left, 0);
    if (result.damage > 0 && state.description == stoned_description)
    {
        // A harmed statue's status becomes dying or dead (InflictDamage).
        state.description.clear();
    }
    return result;
}

// A statue as a fight leaves one (status PETRIFIED): out of play at 0 Hit
// Points until Stone to Flesh.
void OriginalModule::turn_to_stone(VitalState &state, const CharacterSheet &) const
{
    state.description = stoned_description;
    state.hit_points = 0;
}

namespace
{
// Secret's CastSpell refuses memorized spells while feebleminded. Items
// and class abilities follow their own permission checks.
std::vector<int> castable_from_memory(const CharacterSheet &sheet, const VitalState &state)
{
    if (game_of(sheet.identity) == GoldBoxGame::secret_of_the_silver_blades &&
        condition(conditions_of(sheet, state), feebleminded))
    {
        return {};
    }
    return spells_left(sheet, state);
}

// Whether a game's camp casts a spell whose effect carries into the next
// fight: Pool of Radiance's refuses only a spell of no camp target
// (magic.pas, CastSpell), so its Blink too; the later games' a spell their
// table keeps for fights.
bool casts_effect_in_camp(const Spell &known, GoldBoxGame game)
{
    return game == GoldBoxGame::pool_of_radiance ? known.camp_target != 0 : known.when != 1;
}

bool listed(std::span<const int> numbers, int number)
{
    return std::ranges::find(numbers, number) != numbers.end();
}

// A spell whose effect goes on a member for the next fight, or which works
// on a member's effects, when the title's table permits camp casting.
bool effect_spell(int number, GoldBoxGame game)
{
    const auto *known = spell(number, game);
    return known && (number != 36 || game == GoldBoxGame::pool_of_radiance) &&
           (number != 180 || game != GoldBoxGame::pool_of_radiance) &&
           listed(camp_effect_spells, number) && casts_effect_in_camp(*known, game);
}

// Whether a camp action casts the spell on one member (the party's spells
// are cast by use_party_camp_action): the cures, the spells for a fight,
// or Detect Magic.
bool cast_on_one_in_camp(int number, GoldBoxGame game)
{
    if (effect_spell(number, game))
    {
        return spell(number, game)->camp_target != party_target;
    }
    return listed(camp_spells, number) || sight_spell(number);
}

// A spell read from a scroll in camp (viewchar.pas, UseItem): in Pool of
// Radiance one its camp casts, and its Restoration.
bool read_in_camp(int number, GoldBoxGame game)
{
    const auto *known = spell(number, game);
    if (is_buck_rogers(game) || !known || known->camp_target == 0 ||
        (game != GoldBoxGame::pool_of_radiance && known->when == 1))
    {
        return false;
    }
    const bool for_party = known && known->camp_target == party_target &&
                           listed(camp_effect_spells, number) && casts_effect_in_camp(*known, game);
    return for_party || (number == 185 && game != GoldBoxGame::pool_of_radiance) ||
           (game == GoldBoxGame::pool_of_radiance && number == pool_restoration) ||
           (number == barkskin && barkskin_spell_effect(game) != 0) ||
           cast_on_one_in_camp(number, game);
}

// Whether the member a camp spell is aimed at may take it: a raising spell
// one dead who may come back, a poison spell one poison killed, any other
// cure, or a spell on a member's effects, one alive; a spell on the caster
// aims at no one.
void check_camp_target(const CharacterSheet &target, const VitalState &target_state, int number,
                       GoldBoxGame game)
{
    if (effect_spell(number, game))
    {
        if (target_state.dead)
        {
            throw std::runtime_error("That spell cannot be cast now");
        }
        return;
    }
    if (!listed(camp_spells, number) && number != pool_restoration)
    {
        return;
    }
    const bool raising = number == raise_dead || number == resurrection;
    const bool unpoisoning = number == neutralize_poison || number == druid_neutralize_poison;
    const bool later_krynn =
        game == GoldBoxGame::death_knights_of_krynn || game == GoldBoxGame::dark_queen_of_krynn;
    const bool elf = later_krynn ? is_full_krynn_elf(target)
                                 : original_numbers(target).race == static_cast<int>(Race::elf);
    const int constitution =
        later_krynn ? target.base[Ability::constitution] : target.scores[Ability::constitution];
    if (raising && (!target_state.dead || elf || constitution <= 0))
    {
        throw std::runtime_error("Raise Dead cannot bring this member back");
    }
    const bool slowing = number == slow_poison;
    if (!raising && target_state.dead &&
        !((unpoisoning || slowing) && has_any(target, target_state, poison_codes)))
    {
        throw std::runtime_error("The dead cannot be healed");
    }
}

// A cure cast in camp on its target (magic.pas, its spells): see
// OriginalModule::camp_actions.
void cure_in_camp(const CharacterSheet &caster, const CharacterSheet &target,
                  VitalState &target_state, int number, int level, RandomState &random_state)
{
    const auto game = game_of(target.identity);
    switch (number)
    {
    case raise_dead:
        // Raised with poison and the animation of the dead taken away
        // (Curse's SpellRaiseDead).
        target_state.dead = false;
        target_state.hit_points = 1;
        (void)cure(target, target_state, poison_codes);
        return;
    case resurrection:
        // Raised with every Hit Point and its poison gone, losing nothing
        // (magic.pas, SpellResurrection).
        (void)cure(target, target_state, poison_codes);
        stand_unpoisoned(target, target_state);
        target_state.hit_points = target.hit_points;
        return;
    case neutralize_poison:
    case druid_neutralize_poison:
        if (cure(target, target_state, poison_codes) && target_state.dead)
        {
            stand_unpoisoned(target, target_state);
        }
        return;
    case cure_blindness:
        (void)cure(target, target_state, std::array{blind});
        return;
    case restoration:
    case pool_restoration:
        // Marked for the level the game gives back (lasting_changes); on one
        // with no level drained it does nothing, as the original's.
        if (restoration_of(target))
        {
            mark_restoring(target, target_state);
        }
        return;
    case slow_poison:
        hold_poison_back(level, target, target_state);
        return;
    case stone_to_flesh:
        // A statue comes back okay at 1 Hit Point (magic.pas,
        // SpellStoneToFlesh); on a member of flesh the spell is spent.
        if (target_state.description == stoned_description &&
            !(target.original && target.original->blocks_stone_to_flesh))
        {
            target_state.description.clear();
            target_state.hit_points = 1;
        }
        return;
    case cure_disease:
    case druid_cure_disease:
        (void)cure(target, target_state, disease_codes(game));
        return;
    case remove_curse:
    case 504:
    case magic_user_remove_curse:
        (void)cure(target, target_state, std::array{bestow_curse});
        return;
    case heal:
    case barkskin:
    {
        auto cured = disease_codes(game);
        cured.insert(cured.end(), {blind, feebleminded});
        (void)cure(target, target_state, cured);
        const int short_of = roll_die(random_state, 4);
        if (target_state.hit_points + short_of <= target.hit_points)
        {
            update_hit_points(target_state, target.hit_points - short_of);
        }
        return;
    }
    default:
        break;
    }
    const int healed = roll_wound_cure(number, game, original_numbers(caster).deity, random_state);
    heal_ordinary(target, target_state, healed);
}

// A spell cast on one member out of a fight, by a caster of `level`, its
// memorized copy or its scroll's spell already spent: a spell on the caster
// goes on the caster, whomever it was aimed at. Detect Magic and
// Find Traps lay nothing here; the campaign keeps their effects
// (camp_spell_outcome).
void cast_on_one(const CharacterSheet &user, VitalState &user_state, const CharacterSheet &target,
                 VitalState &target_state, int number, int level, RandomState &random_state)
{
    const auto game = game_of(user.identity);
    end_casters_invisibility(user, user_state);
    if (empty_spell(number, game))
    {
        return;
    }
    if (number == cleric_dispel_magic || number == magic_user_dispel_magic)
    {
        dispel_in_camp(level, target, target_state, random_state);
        return;
    }
    if (game == GoldBoxGame::unlimited_adventures && sight_spell(number))
    {
        lay_camp_effect(user, level, user, user_state, number, random_state);
        return;
    }
    if (number == friends_spell)
    {
        const int bonus = roll_die(random_state, 4) + roll_die(random_state, 4);
        restore_friends(user, user_state, bonus, level);
        return;
    }
    if (effect_spell(number, game) || (number == barkskin && barkskin_spell_effect(game) != 0))
    {
        const bool on_caster = spell(number, game)->camp_target == 1;
        lay_camp_effect(user, level, on_caster ? user : target,
                        on_caster ? user_state : target_state, number, random_state);
        return;
    }
    if (number == enlarge || number == reduce || number == strength_spell)
    {
        strengthen_in_camp(user, level, target, target_state, number, random_state);
        return;
    }
    if (listed(camp_spells, number) || number == pool_restoration)
    {
        cure_in_camp(user, target, target_state, number, level, random_state);
    }
}

// A party's spell cast in camp on every living member, Haste on as many as
// the caster's level.
void cast_on_party(const CharacterSheet &user, VitalState &user_state, std::span<CampTarget> party,
                   int number, int level, RandomState &random_state)
{
    end_casters_invisibility(user, user_state);
    if (number == 36 && game_of(user.identity) == GoldBoxGame::pool_of_radiance)
    {
        int remaining = level;
        for (auto &member : party)
        {
            auto &state = member.state.get();
            if (remaining == 0)
            {
                break;
            }
            if (!state.dead || state.description == stoned_description ||
                state.description == gone_description)
            {
                continue;
            }
            auto carried = carried_state(state.resources, GoldBoxGame::pool_of_radiance);
            auto target = carried.last_fight.value_or(character_combatant(member.sheet.get()));
            if (target.creature_type != 0)
            {
                continue;
            }
            if (!carried.last_fight)
            {
                target.effects.insert(target.effects.end(), carried.conditions.begin(),
                                      carried.conditions.end());
            }
            apply_pool_animation(target, member.npc || target.morale >= 0x80);
            target.effects.push_back({pool_animation, 0, level, true});
            target.hit_points = target.max_hit_points;
            state = {target.hit_points, false, target.encode(), std::string(animated_description),
                     state.spells_always_ready};
            --remaining;
        }
        return;
    }
    constexpr int haste = 48;
    int left_to_hasten = level;
    for (auto &member : party)
    {
        if (member.state.get().dead || (number == haste && left_to_hasten-- <= 0))
        {
            continue;
        }
        lay_camp_effect(user, level, member.sheet.get(), member.state.get(), number, random_state);
    }
}

void add_fire_shield_choices(std::vector<CampAction> &actions, const std::string &prefix)
{
    for (const auto &[id, flames] :
         {std::pair{hot_fire_shield, "Hot flames"}, std::pair{cold_fire_shield, "Cold flames"}})
    {
        actions.push_back({prefix + std::string(id),
                           {"Cast {spell} ({choice})",
                            {{"spell", "Fire Shield", true}, {"choice", flames, true}}},
                           false,
                           false,
                           true});
    }
}

void apply_fire_shield(const CharacterSheet &user, VitalState &user_state, const Spell &known,
                       int level, bool cold)
{
    const int duration = known.minutes_fixed + known.minutes_per_level * level;
    const int flame = cold ? 254 : 250;
    change_conditions(user, user_state,
                      [&](std::vector<Effect> &effects)
                      {
                          std::erase_if(effects,
                                        [flame](const Effect &effect)
                                        {
                                            return effect.minutes != 0 &&
                                                   (effect.code == flame || effect.code == 343);
                                        });
                          effects.push_back({flame, duration, level, false});
                          effects.push_back({343, duration, level, false});
                      });
}

// The levels Treasures' potion of spell enhancing adds to the caster's.
int levels_empowered(const CharacterSheet &caster, const VitalState &state)
{
    const bool aided = game_of(caster.identity) == GoldBoxGame::treasures_of_the_savage_frontier &&
                       condition(conditions_of(caster, state), empowered);
    return aided ? empowered_levels : 0;
}

int camp_scroll_level(const CharacterSheet &reader, const VitalState &state)
{
    return scroll_caster_level + levels_empowered(reader, state);
}

// The level an item casts at: its own powers at 12, another spell as a
// scroll's (charhlp.pas, GetCasterLevel).
int camp_item_level(const CharacterSheet &user, const VitalState &state, const Spell &known)
{
    constexpr int item_power_level = 12;
    const int own_power =
        known.caster_class == SpellClass::item ? item_power_level - scroll_caster_level : 0;
    return camp_scroll_level(user, state) + own_power;
}

// A spell's number from an action's "cast:" and the spell's id, or an item
// power's from its "power:" and number.
std::optional<int> cast_number(std::string_view action, GoldBoxGame game)
{
    if (action.starts_with(power_prefix))
    {
        const auto digits = action.substr(power_prefix.size());
        int number = 0;
        const auto read = std::from_chars(digits.data(), digits.data() + digits.size(), number);
        return read.ec == std::errc{} ? std::optional(number) : std::nullopt;
    }
    if (action == hot_fire_shield || action == cold_fire_shield)
    {
        return 185;
    }
    return action.starts_with(cast_prefix) ? spell_number(action.substr(cast_prefix.size()), game)
                                           : std::nullopt;
}

// A scroll action's id: the spell's place on the scroll (its record's spell
// byte), a colon and the camp action that casts the spell ("0:cast:...").
std::string scroll_action_id(std::size_t at, int number)
{
    return std::to_string(at) + ":" + std::string(cast_prefix) + spell_id(number);
}

// The action that uses a charged item's power, as a scroll's.
CampAction item_action(int number, const Spell &known)
{
    const bool for_party = known.camp_target == party_target;
    const bool on_caster = known.camp_target == 1;

    if (known.caster_class == SpellClass::item)
    {
        return {"0:" + std::string(power_prefix) + std::to_string(number),
                {"Use {spell}", {{"spell", std::string(known.name), true}}},
                for_party,
                false,
                on_caster};
    }
    return {scroll_action_id(0, number),
            {"Cast {spell}", {{"spell", std::string(known.name), true}}},
            for_party,
            false,
            on_caster};
}
} // namespace

// Casting in camp (camp.pas, NoncombatCastMenu): Cure Light Wounds heals a
// member 1d8, and Curse's Cure Serious and Cure Critical Wounds 2d8+1 and
// 3d8+3; Curse's Raise Dead brings back a dead member who is no elf and has
// Constitution left with 1 Hit Point (its cost is revival_changes'); Secret's
// Heal (and Barkskin) heals every Hit Point but 1d4, and its druid's Cure
// Light Wounds 1d8. Cure Blindness, Cure Disease and Remove Curse take their
// conditions away, Heal blindness, disease and feeblemind besides, and
// Curse's Neutralize Poison stands a member poison killed up again. A
// paladin lays on hands and cures disease.
std::vector<CampAction> OriginalModule::camp_actions(const CharacterSheet &sheet,
                                                     const VitalState &state) const
{
    if (state.dead || state.description == stoned_description ||
        state.description == animated_description || !sheet.original)
    {
        return {};
    }
    const auto left = castable_from_memory(sheet, state);
    std::vector<CampAction> actions;
    if (may_lay_on_hands(sheet, state))
    {
        actions.push_back({std::string(lay_on_hands), {"Lay on hands", {}}, false});
    }
    if (cures_left(sheet, state) > 0)
    {
        actions.push_back({std::string(cure_disease_action), {"Cure disease", {}}, false});
    }
    for (const int number : camp_spells)
    {
        if (std::ranges::find(left, number) != left.end())
        {
            const bool healing =
                number == cure_light_wounds || number == cure_serious_wounds ||
                number == cure_critical_wounds || number == druid_cure_light_wounds ||
                number == heal ||
                (number == barkskin && barkskin_spell_effect(game_of(sheet.identity)) == 0);
            actions.push_back(
                {std::string(cast_prefix) + spell_id(number),
                 {"Cast {spell}", {{"spell", std::string(spell(number)->name), true}}},
                 false,
                 healing});
        }
    }
    // The spells whose effects carry into the next fight, those the game's
    // table lets be cast out of one, on the party for a party's spell.
    const auto game = game_of(sheet.identity);
    if (game != GoldBoxGame::pool_of_radiance && !is_buck_rogers(game) &&
        std::ranges::find(left, 185) != left.end())
    {
        add_fire_shield_choices(actions, {});
    }
    for (const int number : camp_effect_spells)
    {
        const auto *known = spell(number, game);
        if (std::ranges::find(left, number) != left.end() && effect_spell(number, game))
        {
            actions.push_back({std::string(cast_prefix) + spell_id(number),
                               {"Cast {spell}", {{"spell", std::string(known->name), true}}},
                               known->camp_target == party_target});
        }
    }
    std::vector<int> sights;
    for (const int number : left)
    {
        if (sight_spell(number) && std::ranges::find(sights, number) == sights.end())
        {
            sights.push_back(number);
            actions.push_back(
                {std::string(cast_prefix) + spell_id(number),
                 {"Cast {spell}", {{"spell", std::string(spell(number)->name), true}}},
                 false});
        }
    }
    return actions;
}

bool OriginalModule::camp_action_needs_confirmation(const CharacterSheet &target,
                                                    const VitalState &state,
                                                    std::string_view action) const
{
    return action == cure_disease_action &&
           game_of(target.identity) == GoldBoxGame::unlimited_adventures &&
           !has_any(target, state, disease_codes(GoldBoxGame::unlimited_adventures));
}

void OriginalModule::use_camp_action(const CharacterSheet &user, VitalState &user_state,
                                     const CharacterSheet &target, VitalState &target_state,
                                     std::string_view action, RandomState &random_state) const
{
    const auto game = game_of(user.identity);
    if (game != GoldBoxGame::pool_of_radiance && !is_buck_rogers(game) &&
        (action == hot_fire_shield || action == cold_fire_shield))
    {
        const auto left = castable_from_memory(user, user_state);
        if (user_state.dead || std::ranges::find(left, 185) == left.end())
        {
            throw std::runtime_error("That spell cannot be cast now");
        }
        const auto &known = *spell(185, game);
        const int level = camp_caster_level(user, known) + levels_empowered(user, user_state);
        end_casters_invisibility(user, user_state);
        spend_spell(user, user_state, 185);
        apply_fire_shield(user, user_state, known, level, action == cold_fire_shield);
        return;
    }
    if (action == lay_on_hands || action == cure_disease_action)
    {
        const bool laying = action == lay_on_hands;
        if (user_state.dead || target_state.dead ||
            (laying ? !may_lay_on_hands(user, user_state) : cures_left(user, user_state) <= 0))
        {
            throw std::runtime_error("That cannot be done now");
        }
        change_conditions(user, user_state,
                          [laying](std::vector<Effect> &effects)
                          {
                              if (laying)
                              {
                                  effects.push_back({laid_on_hands, 1440, 0, false});
                                  return;
                              }
                              const auto spent =
                                  std::ranges::find(effects, cured_this_week, &Effect::code);
                              if (spent == effects.end())
                              {
                                  effects.push_back({cured_this_week, week_minutes, 1, false});
                              }
                              else
                              {
                                  ++spent->strength;
                              }
                          });
        if (laying)
        {
            // Two Hit Points a paladin level (PaladinHeal in Curse's reconstruction).
            heal_ordinary(
                target, target_state,
                2 * level_in(active_class_levels(original_numbers(user)), ClassSlot::paladin));
        }
        else
        {
            (void)cure(target, target_state, disease_codes(game));
        }
        return;
    }
    const auto number = cast_number(action, game);
    const auto left = castable_from_memory(user, user_state);
    if (!number || !cast_on_one_in_camp(*number, game) ||
        std::ranges::find(left, *number) == left.end() || user_state.dead)
    {
        throw std::runtime_error("That spell cannot be cast now");
    }
    check_camp_target(target, target_state, *number, game);
    spend_spell(user, user_state, *number);
    cast_on_one(user, user_state, target, target_state, *number,
                camp_caster_level(user, *spell(*number, game)) + levels_empowered(user, user_state),
                random_state);
}

namespace
{
constexpr int cure_light_wounds = 3, keoghtums_ointment = 58, potion_of_healing = 62, youth = 263;
constexpr int potion_of_speed = 57, potion_of_giant_strength = 59;
constexpr int potion_of_invisibility = 197, potion_of_extra_healing = 199;
constexpr int dragon_breath_protection = 195, resist_paralysis = 196;
constexpr int manual_of_bodily_health = 67;

// Youth used outside a fight (Secret's SpellYouth): its user becomes 1d4+1
// years younger, but not below 18, which the game keeps (lasting_changes).
void make_younger(const CharacterSheet &sheet, VitalState &state, RandomState &random_state)
{
    constexpr int youngest = 18;
    const int years = roll_die(random_state, 4) + 1;
    change_conditions(sheet, state,
                      [&](std::vector<Effect> &effects)
                      {
                          auto age = std::ranges::find(effects, age_in_years, &Effect::code);
                          if (age == effects.end())
                          {
                              effects.push_back(
                                  {age_in_years, 0, original_numbers(sheet).age, false});
                              age = std::prev(effects.end());
                          }
                          age->strength = std::max(youngest, age->strength - years);
                      });
}

// The item power an item of the original's holds, by the spell table's
// numbers, or nothing: in Pool of Radiance a power above 56 is 23 less
// (viewchar.pas, UseItem); Curse names the spell (canonical_spell).
std::optional<int> item_power(std::string_view key, GoldBoxGame game)
{
    const auto record = por::item_of_original_key(key);
    return record ? used_item_power(*record, game) : std::nullopt;
}
} // namespace

// An item of the original's is cursed by its record's flag (ITEMS).
bool OriginalModule::cursed_item(std::string_view item) const
{
    const auto record = por::item_of_original_key(item);
    return record && record->cursed_raw != 0;
}

bool OriginalModule::shoots(std::string_view weapon, std::string_view ammunition) const
{
    const auto launcher = por::item_of_original_key(weapon);
    const auto shot = por::item_of_original_key(ammunition);
    if (!launcher || !shot || launcher->type >= content_.item_types.size())
    {
        return false;
    }
    return launcher_shoots(content_.item_types[launcher->type], shot->type, content_.game);
}

namespace
{
// Whether an item's own power does something in a camp: all of a camp target
// but Pool of Radiance's unused 66, Curse's staff that animates the dead (190,
// which no item holds), and the powers a title's source leaves empty.
bool power_works_in_camp(int number)
{
    switch (number)
    {
    case potion_of_speed:
    case keoghtums_ointment:
    case potion_of_giant_strength:
    case potion_of_healing:
    case dust_of_disappearance:
    case manual_of_bodily_health:
    case dragon_breath_protection:
    case resist_paralysis:
    case potion_of_invisibility:
    case potion_of_extra_healing:
    case native_elixir_youth:
    case youth:
    case treasures_empowerment:
        return true;
    default:
        return false;
    }
}

// The power a charged item has outside a fight (viewchar.pas, UseItem, and
// magic.pas, CastSpell, which refuses there only a spell of no camp target):
// one of the items' own, or an ordinary spell the camp casts. A scroll's
// spells are read instead (scroll_actions).
std::optional<int> camp_item_power(std::string_view key, const Content &content)
{
    const auto power = item_power(key, content.game);
    const auto *known = power ? spell(*power, content.game) : nullptr;
    if (!known || known->camp_target == 0 || empty_spell(*power, content.game))
    {
        return std::nullopt;
    }
    const auto type = por::item_of_original_key(key)->type;
    if (type < content.item_types.size() &&
        original_scroll_type(content.game, type, content.item_types[type].worn_location))
    {
        return std::nullopt;
    }
    const bool works = known->caster_class == SpellClass::item ? power_works_in_camp(*power)
                                                               : read_in_camp(*power, content.game);
    return works ? power : std::nullopt;
}

// Whether a charged item's power is aimed, at a member or the party, or is an
// ordinary spell: these are used through scroll_actions, the rest drunk.
bool cast_from_item(int number, const Spell &known)
{
    return known.caster_class != SpellClass::item || known.camp_target == party_target ||
           number == keoghtums_ointment;
}

// Keoghtum's Ointment takes poison away, else disease, else heals 1d4+8, and
// raises no one (magic.pas, SpellKeoghtomsOintment).
void spread_ointment(const CharacterSheet &sheet, VitalState &state, RandomState &random_state)
{
    if (cure(sheet, state, poison_codes) ||
        cure(sheet, state, disease_codes(game_of(sheet.identity))))
    {
        return;
    }
    if (state.dead)
    {
        throw std::runtime_error("The dead cannot be healed");
    }
    heal_ordinary(sheet, state, roll_die(random_state, 4) + 8);
}
} // namespace

// Out of a fight every charged item works whose power has a camp target in
// its game's table (gdconsts.pas; magic.pas, CastSpell).
bool OriginalModule::usable_outside_combat(std::string_view item) const
{
    return camp_item_power(item, content_).has_value();
}

// Curse's and Gateway's effect 74, a ring of spell failure's: half of what its
// bearer casts goes astray (magic.pas, CastSpell). Gateway's still uses up the
// item; neither forgets a memorized spell.
CampMiscast OriginalModule::camp_miscast(const CharacterSheet &user,
                                         std::span<const std::string> gear,
                                         RandomState &random_state) const
{
    constexpr int spell_failure = 274;
    const bool gateway = content_.game == GoldBoxGame::gateway_to_the_savage_frontier;
    if (!user.original || (!gateway && content_.game != GoldBoxGame::curse_of_the_azure_bonds))
    {
        return CampMiscast::none;
    }
    const auto worn = Combatant::decode(character_profile(user, gear).data, content_.game);
    if (!worn || !condition(worn->effects, spell_failure) || roll_die(random_state, 2) != 1)
    {
        return CampMiscast::none;
    }
    return gateway ? CampMiscast::spends_use : CampMiscast::keeps_use;
}

// A member's use of an item on itself: the original's Potion of Healing heals
// 2d4+2 and the one that casts Cure Light Wounds 1d8 (magic.pas).
void OriginalModule::drink_potion(const CharacterSheet &sheet, VitalState &state,
                                  std::string_view item, RandomState &random_state) const
{
    if (!usable_outside_combat(item) || state.dead)
    {
        throw std::runtime_error("That cannot be used now");
    }
    const auto power = camp_item_power(item, content_);
    const auto &known = *spell(*power, content_.game);
    if (cast_from_item(*power, known) && power != cure_light_wounds && power != keoghtums_ointment)
    {
        throw std::runtime_error("Choose what the item does first");
    }
    end_casters_invisibility(sheet, state);
    if (power == potion_of_speed || power == potion_of_giant_strength ||
        power == potion_of_invisibility)
    {
        // These potions use the same effects and durations in camp as in
        // combat. Speed cancels Slow instead of granting Haste. In Dark Queen
        // its ageing happens immediately, and the shared combat marker
        // prevents a second year being charged when combat begins; elsewhere
        // the next fight ages its drinker.
        constexpr int haste = 39, slow = 42, strengthened = 38, frost_strength = 113,
                      invisible = 25;
        const bool dark_queen = content_.game == GoldBoxGame::dark_queen_of_krynn;
        if (power == potion_of_speed && cure(sheet, state, std::array{slow}))
        {
            return;
        }
        const int code = power == potion_of_speed          ? haste
                         : power == potion_of_invisibility ? invisible
                         : dark_queen                      ? frost_strength
                                                           : strengthened;
        int minutes = spell(*power, content_.game)->minutes_fixed;
        if (power == potion_of_speed)
        {
            for (unsigned die = 0; die < 5; ++die)
            {
                minutes += roll_die(random_state, 4);
            }
        }
        else if (power == potion_of_giant_strength)
        {
            minutes = 40 + roll_die(random_state, 4) * 10;
        }
        const bool ages_now = dark_queen && power == potion_of_speed;
        const int strength = power == potion_of_giant_strength ? strength_code(21, 0)
                             : ages_now                        ? 12 | 0x40
                                                               : 12;
        change_conditions(sheet, state,
                          [&](std::vector<Effect> &effects)
                          {
                              // As in a fight (add_with_message), one that
                              // ends later stays: a Strength spell's.
                              std::erase_if(effects,
                                            [code, minutes](const Effect &effect)
                                            {
                                                return effect.code == code &&
                                                       (minutes == 0 || (effect.minutes != 0 &&
                                                                         effect.minutes < minutes));
                                            });
                              effects.push_back({code, minutes, strength, false});
                              if (ages_now)
                              {
                                  auto age =
                                      std::ranges::find(effects, age_in_years, &Effect::code);
                                  if (age == effects.end())
                                  {
                                      effects.push_back({age_in_years, 0,
                                                         original_numbers(sheet).age + 1, false});
                                  }
                                  else
                                  {
                                      ++age->strength;
                                  }
                              }
                          });
        return;
    }
    if (power == youth || power == native_elixir_youth)
    {
        make_younger(sheet, state, random_state);
        return;
    }
    if (power == manual_of_bodily_health)
    {
        // Magic none can dispel (magic.pas, its strength 255).
        change_conditions(sheet, state,
                          [](std::vector<Effect> &effects)
                          {
                              effects.push_back({studying_manual, manual_study_minutes, 255, true});
                          });
        return;
    }
    if (power == treasures_empowerment)
    {
        if (levels_empowered(sheet, state) != 0)
        {
            throw std::runtime_error("The member is already affected");
        }
        const int minutes = roll_die(random_state, 4) * 10 + 40;
        change_conditions(sheet, state,
                          [minutes](std::vector<Effect> &effects)
                          {
                              effects.push_back({empowered, minutes, 255, true});
                          });
        return;
    }
    if (power == dragon_breath_protection || power == resist_paralysis)
    {
        lay_camp_effect(sheet, camp_item_level(sheet, state, known), sheet, state, *power,
                        random_state);
        return;
    }
    if (power == keoghtums_ointment)
    {
        spread_ointment(sheet, state, random_state);
        return;
    }
    const int healing = power == cure_light_wounds
                            ? roll_die(random_state, 8)
                            : roll_die(random_state, 4) + roll_die(random_state, 4) + 2;
    heal_ordinary(sheet, state, healing);
}

// A party's spell cast in camp (camp.pas, NoncombatCastMenu): Bless,
// Invisibility 10' Radius and the like on every living member, Haste on as
// many as the caster's level.
void OriginalModule::use_party_camp_action(const CharacterSheet &user, VitalState &user_state,
                                           std::span<CampTarget> party, std::string_view action,
                                           RandomState &random_state) const
{
    const auto number =
        action.starts_with(cast_prefix)
            ? spell_number(action.substr(cast_prefix.size()), game_of(user.identity))
            : std::nullopt;
    const auto game = game_of(user.identity);
    const auto left = castable_from_memory(user, user_state);
    if (!number || !effect_spell(*number, game) || std::ranges::find(left, *number) == left.end() ||
        user_state.dead || spell(*number, game)->camp_target != party_target ||
        !casts_effect_in_camp(*spell(*number, game), game))
    {
        throw std::runtime_error("That spell cannot be cast now");
    }
    spend_spell(user, user_state, *number);
    cast_on_party(user, user_state, party, *number,
                  camp_caster_level(user, *spell(*number, game)) +
                      levels_empowered(user, user_state),
                  random_state);
}

// ClassCanCastSpell in Secret's magic.pas and spell_usable in the two C engines.
// In the camp interface the human mage's combat armor restriction does not apply.
bool camp_scroll_entry(const CharacterSheet &reader, const Spell &known)
{
    return scroll_entry_usable(character_record(reader), known);
}

namespace
{
bool reads_camp_scroll(const CharacterSheet &reader, RandomState &random)
{
    const auto chance = scroll_read_chance(character_record(reader));
    return chance == 100 || (chance && roll_die(random, 100) <= static_cast<int>(chance));
}
} // namespace

bool OriginalModule::reveals_scroll(const CharacterSheet &sheet, const VitalState &state,
                                    unsigned slot) const
{
    return sheet.original && (condition(conditions_of(sheet, state), 16) ||
                              reads_unidentified_scroll(slot, character_record(sheet)));
}

// The spells a member may read from a scroll it carries outside a fight
// (viewchar.pas, UseItemMenu and UseItem; magic.pas, AddScrollSpells): in
// Pool of Radiance, one awake and alive, a scroll readable (known, or by
// Read Magic, or a cleric's scroll for a cleric) that the campaign has
// readied, and each spell on it the camp casts (read_in_camp), on the party
// for a party's spell. A charged item offers its own spell or power the same
// way, readied or not.
std::vector<CampAction> OriginalModule::scroll_actions(const CharacterSheet &sheet,
                                                       const VitalState &state,
                                                       std::string_view scroll) const
{
    return scroll_actions_for(sheet, state, scroll, false);
}

std::vector<CampAction> OriginalModule::shopkeeper_scroll_actions(const CharacterSheet &sheet,
                                                                  const VitalState &state,
                                                                  std::string_view scroll) const
{
    return scroll_actions_for(sheet, state, scroll, true);
}

std::vector<CampAction> OriginalModule::scroll_actions_for(const CharacterSheet &sheet,
                                                           const VitalState &state,
                                                           std::string_view scroll,
                                                           bool shopkeeper) const
{
    const auto record = por::item_of_original_key(scroll);
    if (!sheet.original || !record || state.dead || state.hit_points <= 0 ||
        state.description == stoned_description || state.description == animated_description)
    {
        return {};
    }
    if (const auto power = camp_item_power(scroll, content_))
    {
        const auto &known = *spell(*power, content_.game);
        return !shopkeeper && cast_from_item(*power, known)
                   ? std::vector<CampAction>(1, item_action(*power, known))
                   : std::vector<CampAction>{};
    }
    if (record->type >= content_.item_types.size())
    {
        return {};
    }
    const int slot = content_.item_types[record->type].worn_location;
    const auto game = game_of(sheet.identity);
    const auto native = character_record(sheet);
    const bool readable = (record->hidden_name_words & scroll_identification_mask(game)) == 0 ||
                          reveals_scroll(sheet, state, slot);
    if (!original_scroll_type(game, record->type, slot) || !readable)
    {
        return {};
    }
    std::vector<CampAction> actions;
    for (std::size_t at = 0; at < record->effect_codes.size(); ++at)
    {
        const int number = canonical_spell(record->effect_codes[at] & 0x7F, game);
        const auto *known = spell(number, game);
        if (known && record->effect_codes[at] && !scroll_entry_usable(native, *known))
        {
            if (game == GoldBoxGame::secret_of_the_silver_blades)
            {
                break;
            }
            continue;
        }

        const bool allowed_target =
            shopkeeper ? spell_id(number) == "magic_user:charm_person" : read_in_camp(number, game);

        if (record->effect_codes[at] == 0 || !known || !allowed_target)
        {
            continue;
        }
        if (number == 185)
        {
            add_fire_shield_choices(actions, std::to_string(at) + ":");
            continue;
        }
        actions.push_back({scroll_action_id(at, number),
                           {"Cast {spell}", {{"spell", std::string(known->name), true}}},
                           known->camp_target == party_target,
                           false,
                           known->camp_target == 1,
                           shopkeeper});
    }
    return actions;
}

namespace
{
// The spell a scroll action reads, when the scroll offers it.
int scroll_spell(std::span<const CampAction> offered, std::string_view action, GoldBoxGame game)
{
    const auto separator = action.find(':');
    const auto number = separator == std::string_view::npos
                            ? std::nullopt
                            : cast_number(action.substr(separator + 1), game);
    if (!number || std::ranges::find(offered, action, &CampAction::id) == offered.end())
    {
        throw std::runtime_error("That spell cannot be read from the scroll now");
    }
    return *number;
}
} // namespace

bool OriginalModule::use_shopkeeper_scroll(const CharacterSheet &reader, VitalState &state,
                                           std::string_view scroll, std::string_view action,
                                           RandomState &random) const
{
    const auto game = game_of(reader.identity);
    const int number = scroll_spell(shopkeeper_scroll_actions(reader, state, scroll), action, game);

    if (!reads_camp_scroll(reader, random))
    {
        return false;
    }

    end_casters_invisibility(reader, state);
    // Shops have no combat records. Use the standard spell save for a level-one fighter.
    Combatant keeper{};
    level_in(keeper.class_levels, ClassSlot::fighter) = 1;
    keeper.saving_throws = original::saving_throws(keeper.class_levels, game);
    const auto category = static_cast<Save>(spell(number, game)->save_type);
    return !detail::makes_saving_throw(keeper, game, roll_die(random, 20), category, 0, {});
}

bool OriginalModule::use_original_scroll(const CharacterSheet &user, VitalState &user_state,
                                         const CharacterSheet &target, VitalState &target_state,
                                         std::string_view scroll, std::string_view action,
                                         RandomState &random_state, bool underwater) const
{
    const auto game = game_of(user.identity);
    const int number = scroll_spell(scroll_actions(user, user_state, scroll), action, game);
    if (spell(number, game)->camp_target == party_target)
    {
        throw std::runtime_error("That spell is read on the party");
    }
    if (number == keoghtums_ointment)
    {
        end_casters_invisibility(user, user_state);
        spread_ointment(target, target_state, random_state);
        return true;
    }
    check_camp_target(target, target_state, number, game);
    // Only a scroll's reader may fail (viewchar.pas, UseItem).
    if (!usable_outside_combat(scroll) && !reads_camp_scroll(user, random_state))
    {
        return false;
    }
    const int level = camp_item_level(user, user_state, *spell(number, game));
    if (number == 185)
    {
        const bool cold = action.ends_with(cold_fire_shield);
        if (!cold && underwater && game == GoldBoxGame::dark_queen_of_krynn)
        {
            return false;
        }
        end_casters_invisibility(user, user_state);
        apply_fire_shield(user, user_state, *spell(number, game), level, cold);
    }
    else
    {
        cast_on_one(user, user_state, target, target_state, number, level, random_state);
    }
    return true;
}

bool OriginalModule::use_original_party_scroll(const CharacterSheet &user, VitalState &user_state,
                                               std::span<CampTarget> party, std::string_view scroll,
                                               std::string_view action,
                                               RandomState &random_state) const
{
    const auto game = game_of(user.identity);
    const int number = scroll_spell(scroll_actions(user, user_state, scroll), action, game);
    if (spell(number, game)->camp_target != party_target)
    {
        throw std::runtime_error("That spell is read on one member");
    }
    if (!usable_outside_combat(scroll) && !reads_camp_scroll(user, random_state))
    {
        return false;
    }
    cast_on_party(user, user_state, party, number,
                  camp_item_level(user, user_state, *spell(number, game)), random_state);
    return true;
}

int OriginalModule::friends_bonus(const CharacterSheet &sheet, const VitalState &state) const
{
    if (!sheet.original || is_buck_rogers(game_of(sheet.identity)))
    {
        return 0;
    }
    const auto effects = conditions_of(sheet, state);
    const auto *active = condition(effects, friends_effect);
    if (!active)
    {
        return 0;
    }
    // Pool changes chaCur directly up to 25. Later titles add the effect's
    // strength when recalculating the current ability (RecalcAbility).
    return game_of(sheet.identity) == GoldBoxGame::pool_of_radiance
               ? std::min(active->strength, 25 - sheet.scores[Ability::charisma])
               : active->strength;
}

// What spells cast or read in camp leave the campaign
// (magic.pas, their spells; charhlp.pas, the item label): magic items marked
// while Detect Magic lasts, a cleric's 10 minutes or a magic-user's 2 a
// level; Friends' Charisma for a minute a level; Find Traps' 30 minutes;
// and Spiritual Hammer's hammer, unreadied. A scroll's spell is cast at the
// sixth level.
CampSpellOutcome OriginalModule::camp_spell_outcome(const CharacterSheet &caster,
                                                    std::string_view action,
                                                    const VitalState &state) const
{
    const auto game = game_of(caster.identity);
    const auto separator = action.find(':');
    const bool from_scroll = separator != std::string_view::npos && separator > 0 &&
                             std::isdigit(static_cast<unsigned char>(action.front()));
    const auto number = cast_number(from_scroll ? action.substr(separator + 1) : action, game);
    // Every game marks magic items while a member has Detect Magic's effect;
    // Unlimited Adventures' is laid on the member itself (lay_camp_effect).
    const bool detects =
        number && sight_spell(*number) && game != GoldBoxGame::unlimited_adventures;
    if (!number || !caster.original ||
        (game != GoldBoxGame::pool_of_radiance && !detects && *number != friends_spell &&
         *number != find_traps_spell && *number != spiritual_hammer_spell))
    {
        return {};
    }
    const auto &known = *spell(*number, game);
    const int level = from_scroll
                          ? camp_scroll_level(caster, state)
                          : camp_caster_level(caster, known) + levels_empowered(caster, state);
    const std::chrono::minutes lasting{known.minutes_fixed + known.minutes_per_level * level};
    CampSpellOutcome outcome;
    if (detects)
    {
        outcome.detect_magic = lasting;
    }
    if (*number == friends_spell)
    {
        outcome.friends = lasting;
    }
    if (*number == find_traps_spell)
    {
        outcome.find_traps = lasting;
    }
    if (*number == spiritual_hammer_spell)
    {
        outcome.gained = GainedItem{por::original_item_key(spiritual_hammer_record(game)),
                                    "Spiritual Hammer", game != GoldBoxGame::pool_of_radiance};
    }
    return outcome;
}

// A spell's level when it may go into the member's book: one not in it, of a
// class and level the member has slots for (CampScribeMenu).
std::optional<unsigned> OriginalModule::copyable_spell_level(const CharacterSheet &sheet,
                                                             std::string_view id) const
{
    const auto number = spell_number(id);
    const auto *known = number ? spell(*number, game_of(sheet.identity)) : nullptr;
    if (!known || !sheet.original || slots_for(*sheet.original, *known) == 0 ||
        std::ranges::find(sheet.original->known_spells, *number) !=
            sheet.original->known_spells.end())
    {
        return std::nullopt;
    }
    return static_cast<unsigned>(known->level);
}

// The flag on a scroll's spell byte that marks it to be scribed at the next
// rest (camp.pas, C_Spell.PENDING_FLAG).
constexpr std::uint8_t pending_scribe = 0x80;

// The spells a member may scribe from a scroll it carries (camp.pas,
// CampScribeMenu; magic.pas, AddScrollSpells): one awake and alive, a scroll
// it can read (known, or by Read Magic, or a cleric's scroll for a cleric),
// and each spell on it not in its book whose class and level it has slots
// for.
std::vector<ScrollCopy> OriginalModule::scroll_copies(const CharacterSheet &sheet,
                                                      const VitalState &state,
                                                      std::string_view scroll,
                                                      std::optional<unsigned> bundle_flags) const
{
    std::vector<ScrollCopy> copies;

    for (auto &reading : scroll_readings(sheet, state, scroll, bundle_flags))
    {
        const bool listed =
            std::ranges::find(copies, reading.spell, &ScrollCopy::spell) != copies.end();

        if (reading.refusal == ScrollCopyRefusal::none && !listed)
        {
            copies.push_back(std::move(reading));
        }
    }

    return copies;
}

// The spells the scribing menu walks on a scroll (scroll_copies), each with
// why it is not offered: the scroll is not one this member scribes from, or
// the spell is marked already, in the book, or of a class and level the
// member has no slots for.
std::vector<ScrollCopy> OriginalModule::scroll_readings(const CharacterSheet &sheet,
                                                        const VitalState &state,
                                                        std::string_view scroll,
                                                        std::optional<unsigned> bundle_flags) const
{
    const auto record = por::item_of_original_key(scroll);
    if (!sheet.original || !record || state.dead || state.hit_points <= 0 ||
        state.description == animated_description || record->type >= content_.item_types.size())
    {
        return {};
    }
    constexpr int cleric_scroll = 12;
    const int slot = content_.item_types[record->type].worn_location;
    const auto &numbers = *sheet.original;
    const auto game = game_of(sheet.identity);
    const bool readable = (record->hidden_name_words & scroll_identification_mask(game)) == 0 ||
                          reveals_scroll(sheet, state, slot);

    if (!original_scroll_type(game, record->type, slot) || !readable)
    {
        return {};
    }

    bool scribed_from = true;
    // spellcst.c items_add checks the Dark Queen bundle head before walking
    // its children.
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        const auto flags = bundle_flags.value_or(record->hidden_name_words);
        const unsigned order = numbers.robe_order == 1   ? 0x20U
                               : numbers.robe_order == 2 ? 0x10U
                                                         : 0U;
        scribed_from = (flags & order) != 0;
    }
    // Darkness and Treasures call AddAllScrollSpells with allItems set
    // for Scribe. Like the C games, they omit cleric scrolls here while
    // still allowing the reader to cast directly from one.
    if ((vga_engine(game) || game == GoldBoxGame::unlimited_adventures) && slot == cleric_scroll)
    {
        scribed_from = false;
    }

    std::vector<ScrollCopy> readings;

    for (std::size_t at = 0; at < record->effect_codes.size(); ++at)
    {
        const int number = canonical_spell(record->effect_codes[at] & 0x7F, game);
        const auto *known = spell(number, game);
        if (record->effect_codes[at] && known && !camp_scroll_entry(sheet, *known))
        {
            if (game == GoldBoxGame::secret_of_the_silver_blades)
            {
                break;
            }
            continue;
        }

        const auto id = spell_id(number);

        if (!known || id.empty())
        {
            continue;
        }

        const bool in_book =
            std::ranges::find(numbers.known_spells, number) != numbers.known_spells.end();
        auto refusal = ScrollCopyRefusal::none;
        if (!scribed_from)
        {
            refusal = ScrollCopyRefusal::unavailable;
        }
        else if (record->effect_codes[at] & pending_scribe)
        {
            refusal = ScrollCopyRefusal::marked;
        }
        else if (in_book)
        {
            refusal = ScrollCopyRefusal::known;
        }
        else if (slots_for(numbers, *known) == 0)
        {
            refusal = ScrollCopyRefusal::level;
        }

        readings.push_back({static_cast<unsigned>(at), id, static_cast<unsigned>(known->level),
                            std::string(known->name), refusal});
    }
    return readings;
}

// The spells marked on a scroll to be scribed at the next rest (camp.pas,
// CampScribeMenu's pending flag), as gametime.pas, CheckScribeDone, finds
// them on a readable scroll.
std::vector<ScrollCopy> OriginalModule::pending_scribing(const CharacterSheet &sheet,
                                                         std::string_view scroll) const
{
    const auto record = por::item_of_original_key(scroll);
    if (!sheet.original || !record || record->type >= content_.item_types.size())
    {
        return {};
    }
    const int slot = content_.item_types[record->type].worn_location;
    const auto game = game_of(sheet.identity);
    if (!original_scroll_type(game, record->type, slot))
    {
        return {};
    }
    std::vector<ScrollCopy> pending;
    for (std::size_t at = 0; at < record->effect_codes.size(); ++at)
    {
        const auto byte = record->effect_codes[at];
        const int number = canonical_spell(byte & 0x7F, game);
        const auto *known = spell(number, game);
        if ((byte & pending_scribe) == 0 || !known || spell_id(number).empty())
        {
            continue;
        }
        pending.push_back({static_cast<unsigned>(at), spell_id(number),
                           static_cast<unsigned>(known->level), std::string(known->name)});
    }
    return pending;
}

// A rest's preparation for its scribing and memorizing (camp.pas,
// CampSpellPrepTime; gametime.pas, AdvanceSpellPrepBase, AdvanceSpellPrep):
// four hours, six with a spell above the second level, shared by all, then
// each spell a quarter hour a level after the one before.
std::vector<std::chrono::minutes>
OriginalModule::preparation_finishes(std::span<const unsigned> levels) const
{
    const bool high = std::ranges::any_of(levels,
                                          [](unsigned level)
                                          {
                                              return level > 2;
                                          });
    std::chrono::minutes done = std::chrono::hours{high ? 6 : 4};
    std::vector<std::chrono::minutes> finishes;
    for (const auto level : levels)
    {
        done += std::chrono::minutes{15 * std::max(level, 1U)};
        finishes.push_back(done);
    }
    return finishes;
}

std::vector<ScrollWriting> OriginalModule::writable_spells(const CharacterSheet &) const
{
    return {};
}

namespace
{
// An exploration spell by its id ("cleric:dispel_magic"), or Knock by the
// name every rules module answers to.
std::optional<int> exploration_spell(std::string_view spell)
{
    constexpr int knock = 31;
    return spell == "knock" ? std::optional<int>{knock} : spell_number(spell);
}
} // namespace

std::optional<bool> OriginalModule::script_has_effect(const CharacterProfile &profile,
                                                      const VitalState &state,
                                                      unsigned native_effect) const
{
    if (content_.game != GoldBoxGame::dark_queen_of_krynn &&
        content_.game != GoldBoxGame::curse_of_the_azure_bonds &&
        content_.game != GoldBoxGame::pools_of_darkness &&
        (native_effect != 19 || is_buck_rogers(content_.game)) &&
        !(content_.game == GoldBoxGame::unlimited_adventures && native_effect == 5))
    {
        return std::nullopt;
    }
    const auto base = Combatant::decode(profile.data, content_.game);
    if (!base)
    {
        return std::nullopt;
    }
    const int code = canonical_effect(static_cast<int>(native_effect & 255), content_.game);
    const auto carried = carried_state(state.resources, content_.game);
    const auto has = [code](std::span<const Effect> effects)
    {
        return std::ranges::any_of(effects,
                                   [code](const Effect &effect)
                                   {
                                       return effect.code == code;
                                   });
    };
    return code != 0 && (has(base->effects) || has(carried.conditions));
}

// A spell cast out of a fight, as a script asks for one (SPELL): one the
// member has memorized and not cast.
bool OriginalModule::can_cast_exploration_spell(const CharacterSheet &sheet,
                                                const VitalState &state,
                                                std::string_view spell) const
{
    const auto number = exploration_spell(spell);
    const auto left = spells_left(sheet, state);
    return number && !state.dead && std::ranges::find(left, *number) != left.end();
}

void OriginalModule::cast_exploration_spell(const CharacterSheet &caster, VitalState &state,
                                            std::string_view spell) const
{
    if (!can_cast_exploration_spell(caster, state, spell))
    {
        throw std::runtime_error("That spell cannot be cast now");
    }
    spend_spell(caster, state, *exploration_spell(spell));
}

std::unique_ptr<RulesModule> rules_module(Content content)
{
    return std::make_unique<OriginalModule>(std::move(content));
}

} // namespace opengold::original
