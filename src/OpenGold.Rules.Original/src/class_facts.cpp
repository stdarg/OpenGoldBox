#include "opengold/original_class_facts.h"
#include "champions_rules.h"
#include "combat_session.h"
#include "dark_queen_rules.h"
#include "death_knights_effects.h"
#include "death_knights_rules.h"
#include "opengold/krynn_calendar.h"
#include "opengold/original_game.h"
#include <algorithm>
#include <set>

namespace opengold::original
{
namespace
{
using rules::CreationField;

ClassLevels levels_of(ClassSlot slot, int level)
{
    ClassLevels levels{};
    level_in(levels, slot) = level;
    return levels;
}

void widen(Range &range, int value, bool first)
{
    range.least = first ? value : std::min(range.least, value);
    range.most = first ? value : std::max(range.most, value);
}

// The deities the draft's class and alignment may take; one empty ID when
// its class takes none.
std::vector<std::string> deities_for(const rules::CharacterRules &rules,
                                     const rules::CharacterDraft &draft)
{
    std::vector<std::string> deities;
    for (const auto &deity : rules.choices(CreationField::background))
    {
        if (rules.allows(draft, CreationField::background, deity.id))
        {
            deities.push_back(deity.id);
        }
    }
    if (deities.empty())
    {
        deities.emplace_back();
    }
    return deities;
}
} // namespace

bool trains_one_class_a_visit(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier ||
           game == GoldBoxGame::treasures_of_the_savage_frontier;
}

bool armor_bars_human_magic(GoldBoxGame game) noexcept
{
    // Every game from Curse to Death Knights on the Gold Box engine (their
    // magic.pas, ClassCanCastSpell); Pool of Radiance, Dark Queen and
    // Unlimited Adventures have no such rule.
    switch (game)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
    case GoldBoxGame::secret_of_the_silver_blades:
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
        return true;
    default:
        return false;
    }
}

TurningUndead turning_undead(GoldBoxGame game) noexcept
{
    // As the fight's own test reads the games (combat_session.cpp, may_turn):
    // Secret has no turning, and Pool, Curse and Champions no paladin's.
    switch (game)
    {
    case GoldBoxGame::secret_of_the_silver_blades:
        return {false, 0};
    case GoldBoxGame::pool_of_radiance:
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::champions_of_krynn:
        return {true, 0};
    default:
        return {true, 3};
    }
}

int backstab_multiple(int thief_level, GoldBoxGame game) noexcept
{
    // (thief level - 1) div 4 + 2 (combat_session.cpp, make_attack); Pools of
    // Darkness, Treasures, Dark Queen and Unlimited Adventures by 5 at most.
    const int multiple = (thief_level - 1) / 4 + 2;
    const bool capped = vga_engine(game) || game == GoldBoxGame::unlimited_adventures;
    return capped ? std::min(multiple, 5) : multiple;
}

BackstabRules backstab_rules(GoldBoxGame game) noexcept
{
    // As the fight reads the games (combat_session.cpp, make_attack): Curse
    // and Gateway stab a foe of one square; Secret, Pools of Darkness,
    // Treasures, Dark Queen and Unlimited Adventures one that also stands
    // next to the thief; all of these take 4 from its Armor Class from
    // behind, and Pool of Radiance, Champions and Death Knights 2.
    switch (game)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return {4, true, false};
    case GoldBoxGame::secret_of_the_silver_blades:
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
    case GoldBoxGame::dark_queen_of_krynn:
    case GoldBoxGame::unlimited_adventures:
        return {4, true, true};
    default:
        return {2, false, false};
    }
}

bool sweeps(ClassSlot slot, GoldBoxGame game) noexcept
{
    // combat_session.cpp, Session::sweep: never in Pools of Darkness and
    // Treasures. combatant.cpp, attack_level: a fighter's levels, and in
    // Champions a knight's and a ranger's too.
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier || is_buck_rogers(game))
    {
        return false;
    }
    return slot == ClassSlot::fighter ||
           (game == GoldBoxGame::champions_of_krynn &&
            (slot == ClassSlot::monk || slot == ClassSlot::ranger));
}

int paladin_cures_a_week(int paladin_level, GoldBoxGame game) noexcept
{
    // camp_magic.cpp: cures_left, and Unlimited Adventures' own allowance
    // (renew_ua_cure_allowance).
    return game == GoldBoxGame::unlimited_adventures ? paladin_level / 5 + 1
                                                     : (paladin_level - 1) / 5 + 1;
}

bool protected_from_evil(const ClassLevels &levels) noexcept
{
    return level_in(levels, ClassSlot::paladin) > 0;
}

std::optional<int> saves_better_than_fighter(ClassSlot slot, int highest, GoldBoxGame game)
{
    std::optional<int> difference;
    for (int level = 1; level <= highest; ++level)
    {
        const auto own = saving_throws(levels_of(slot, level), game);
        const auto fighter = saving_throws(levels_of(ClassSlot::fighter, level), game);
        for (std::size_t save = 0; save < own.size(); ++save)
        {
            const int better = fighter[save] - own[save];
            if (difference && *difference != better)
            {
                return std::nullopt;
            }
            difference = better;
        }
    }
    return difference;
}

SpellLevelNeeds spell_level_needs(ClassSlot slot, int level, int least_wisdom,
                                  int least_intelligence, GoldBoxGame game, KrynnOrders orders)
{
    constexpr int best_score = 18;
    const auto levels = levels_of(slot, level);
    const auto needs_of = [&](SpellSlots CasterSlots::*list, bool by_wisdom)
    {
        std::vector<SpellLevelNeed> needs;
        const auto at_best = caster_slots(levels, best_score, best_score, game, orders).*list;
        const int least = by_wisdom ? least_wisdom : least_intelligence;
        for (std::size_t at = 0; at < at_best.size(); ++at)
        {
            if (at_best[at] == 0)
            {
                continue;
            }
            int score = best_score;
            while (score > least &&
                   (caster_slots(levels, by_wisdom ? score - 1 : best_score,
                                 by_wisdom ? best_score : score - 1, game, orders).*
                    list)[at] > 0)
            {
                --score;
            }
            if (score > least)
            {
                needs.push_back({static_cast<int>(at) + 1, score});
            }
        }
        return needs;
    };
    return {needs_of(&CasterSlots::cleric, true), needs_of(&CasterSlots::druid, true),
            needs_of(&CasterSlots::magic_user, false)};
}

RobeMoon robe_moon(int robe, GoldBoxGame game)
{
    const auto moon = static_cast<std::size_t>(robe - 1);
    RobeMoon result;
    const int first_phase = krynn_moons(0).phases[moon];
    for (std::uint64_t day = 1; result.days_a_phase == 0; ++day)
    {
        if (krynn_moons(day).phases[moon] != first_phase)
        {
            result.days_a_phase = static_cast<int>(day);
        }
    }
    // The caster level a magic-user of the level has under the phase, as the
    // fight and the camp take it.
    const auto caster_level = [&](int mage_level, int phase)
    {
        const auto levels = levels_of(ClassSlot::magic_user, mage_level);
        return game == GoldBoxGame::dark_queen_of_krynn
                   ? dark_queen_caster_level(levels, SpellClass::magic_user, robe, phase)
                   : ega_krynn_caster_level(levels, SpellClass::magic_user, robe, phase, game);
    };
    constexpr int highest_mage_level = 18;
    for (int phase = 0; phase < 4; ++phase)
    {
        auto &effects = result.phases[static_cast<std::size_t>(phase)];
        rules::CharacterSheet::Original numbers;
        numbers.class_levels = levels_of(ClassSlot::magic_user, 1);
        numbers.robe_order = robe;
        numbers.krynn_moon_phases[moon] = phase;
        effects.extra_spells = krynn_moon_allowance(numbers);
        effects.caster_level = caster_level(highest_mage_level, phase) - highest_mage_level;
        // A magic-user's saving throws, with nothing else changing them.
        Combatant saver;
        saver.class_levels = numbers.class_levels;
        saver.effects.push_back({death_knights_effect::casting_moon, 0, 4 * robe + phase, false});
        effects.saving_throws = detail::saving_throw_modifier(saver, 4, 0, 0, game);
        for (int mage_level = 1; mage_level <= highest_mage_level; ++mage_level)
        {
            if (effects.caster_level > 0 &&
                caster_level(mage_level, phase) - mage_level == effects.caster_level)
            {
                result.raised_caster_level_from =
                    result.raised_caster_level_from == 0
                        ? mage_level
                        : std::min(result.raised_caster_level_from, mage_level);
                break;
            }
        }
    }
    // rules_module.cpp, spell_preparation: Champions lets the moon's spells go
    // to any spell level; Death Knights and Dark Queen only to a level the
    // magic-user has spells a day for.
    result.extra_spells_need_slots = game != GoldBoxGame::champions_of_krynn;
    return result;
}

DeityGifts deity_gifts(int deity, Race race)
{
    rules::CharacterSheet::Original numbers;
    numbers.class_levels = levels_of(ClassSlot::cleric, 1);
    numbers.deity = deity;
    numbers.race = static_cast<int>(race);
    learn_deity_gifts(numbers);
    const int thac0 = numbers.thac0;
    favor_thac0_by_deity(numbers);
    return {numbers.known_spells, numbers.deity_spell_slots[0], thac0 - numbers.thac0};
}

NewCharacterFacts new_character_facts(const rules::CharacterRules &rules,
                                      rules::CharacterDraft draft)
{
    // The lowest and the highest roll of every ability; creation raises and
    // lowers them to what the race and class allow.
    static constexpr std::array<int, 2> extreme_rolls{3, 18};
    NewCharacterFacts facts;
    bool first = true;
    for (const auto &alignment : rules.choices(CreationField::alignment))
    {
        draft.alignment = alignment.id;
        draft.background.clear();
        bool taken = false;
        for (const auto &deity : deities_for(rules, draft))
        {
            draft.background = deity;
            if (!rules.allows(draft, CreationField::alignment, alignment.id))
            {
                continue;
            }

            taken = true;
            RandomState random{1};
            rules.roll_in_place(draft, random);
            for (const int roll : extreme_rolls)
            {
                rules::AbilityArray<int> rolls{};
                for (const auto ability : rules::all_abilities)
                {
                    rolls[ability] = roll;
                }
                rules.set_rolled_scores(draft, rolls);
                const auto sheet = rules.evaluate(draft, rules::NameRequirement::optional);
                const auto &numbers = *sheet.original;
                for (std::size_t slot = 0; slot < class_slot_count; ++slot)
                {
                    widen(facts.levels[slot], numbers.class_levels[slot], first);
                }
                if (first)
                {
                    facts.starting_items = starting_items(sheet);
                }
                widen(facts.experience, numbers.experience, first);
                widen(facts.platinum, numbers.platinum, first);
                for (const auto ability : rules::all_abilities)
                {
                    facts.lowest_scores[ability] =
                        first ? sheet.scores[ability]
                              : std::min(facts.lowest_scores[ability], sheet.scores[ability]);
                }
                first = false;
            }
        }
        if (taken)
        {
            facts.alignments.push_back(alignment.id);
        }
    }
    return facts;
}

namespace
{
// The cleric, druid and magic-user spells a sheet knows, by number, in the
// order it learned them: no deity's gift and no item's power.
std::vector<int> class_spells(const rules::CharacterSheet &sheet)
{
    std::vector<int> spells;
    for (const int number : sheet.original->known_spells)
    {
        const auto *known = spell(number, game_of(sheet.identity));
        if (known && known->caster_class != SpellClass::item && known->level >= 1)
        {
            spells.push_back(number);
        }
    }
    return spells;
}

// The draft rolled with every ability at `roll` but one at `score`; creation
// raises and lowers them to what the race and class allow.
rules::CharacterDraft with_rolls(const rules::CharacterRules &rules, rules::CharacterDraft draft,
                                 int roll, rules::Ability ability, int score)
{
    rules::AbilityArray<int> rolls{};
    for (const auto each : rules::all_abilities)
    {
        rolls[each] = roll;
    }
    rolls[ability] = score;
    rules.set_rolled_scores(draft, rolls);
    return draft;
}
} // namespace

std::vector<StartingSpells> starting_spells(const rules::CharacterRules &rules,
                                            rules::CharacterDraft draft)
{
    constexpr int best = 18;
    std::vector<StartingSpells> groups;
    std::vector<rules::CharacterDraft> drafts;
    for (const auto &alignment : rules.choices(CreationField::alignment))
    {
        draft.alignment = alignment.id;
        draft.background.clear();
        for (const auto &deity : deities_for(rules, draft))
        {
            draft.background = deity;
            if (!rules.allows(draft, CreationField::alignment, alignment.id))
            {
                continue;
            }

            RandomState random{1};
            rules.roll_in_place(draft, random);
            const auto rolled = with_rolls(rules, draft, best, rules::Ability::strength, best);
            const auto sheet = rules.evaluate(rolled, rules::NameRequirement::optional);
            const auto spells = class_spells(sheet);
            const auto same = [&](const StartingSpells &group)
            {
                return std::ranges::equal(group.spells, spells, {}, &StartingSpell::number);
            };
            auto found = std::ranges::find_if(groups, same);
            if (found == groups.end())
            {
                const auto &numbers = *sheet.original;
                StartingSpells group;
                group.orders = {numbers.deity, numbers.robe_order, numbers.knight_order};
                for (const int number : spells)
                {
                    group.spells.push_back({number, 0});
                }
                for (const auto &choice : rules.training_options(rolled))
                {
                    group.chosen.push_back(static_cast<int>(choice.count));
                }
                groups.push_back(std::move(group));
                drafts.push_back(draft);
                found = std::prev(groups.end());
            }
            if (std::ranges::find(found->alignments, alignment.id) == found->alignments.end())
            {
                found->alignments.push_back(alignment.id);
            }
        }
    }
    // The least casting score each spell is known with: Wisdom for a cleric's
    // or druid's, Intelligence for a magic-user's.
    const auto game = game_of(rules.identity());
    for (std::size_t at = 0; at < groups.size(); ++at)
    {
        for (const auto ability : {rules::Ability::wisdom, rules::Ability::intelligence})
        {
            const auto casts_by = [&](int number)
            {
                return (spell(number, game)->caster_class == SpellClass::magic_user) ==
                       (ability == rules::Ability::intelligence);
            };
            // Each spell keeps the lowest score down to which it stays known;
            // a roll creation raises is the class's least, and ends the search.
            std::set<int> lost;
            for (int roll = best; roll >= 3; --roll)
            {
                const auto sheet =
                    rules.evaluate(with_rolls(rules, drafts[at], best, ability, roll),
                                   rules::NameRequirement::optional);
                const auto known = class_spells(sheet);
                for (auto &start : groups[at].spells)
                {
                    if (!casts_by(start.number) || lost.contains(start.number))
                    {
                        continue;
                    }
                    if (std::ranges::find(known, start.number) == known.end())
                    {
                        lost.insert(start.number);
                        continue;
                    }
                    start.least_score = sheet.scores[ability];
                }
                if (sheet.scores[ability] > roll)
                {
                    break;
                }
            }
        }
    }
    return groups;
}

bool readies(const ItemKind &kind, const ClassLevels &levels, Race race, GoldBoxGame game,
             int robe_order, int scroll_order)
{
    // A Krynn magic-user's scroll bears its order's mark (viewchar.pas,
    // ToggleReadyItem).
    constexpr std::uint8_t white_robes_mark = 0x20, red_robes_mark = 0x10;
    CarriedItem item;
    item.item.type = kind.type;
    item.item.hidden_name_words = scroll_order == 1   ? white_robes_mark
                                  : scroll_order == 2 ? red_robes_mark
                                                      : std::uint8_t{0};
    item.type = kind.base;
    const ItemUser user{usability_of(levels, game), record_race(race, game),
                        static_cast<unsigned>(robe_order),
                        levels[static_cast<std::size_t>(ClassSlot::thief)]};
    return !class_refusal(item, user, game);
}

std::optional<SpellClass> scroll_spells(const ItemKind &kind, GoldBoxGame game)
{
    const auto bits = kind.base.class_restrictions;
    const bool magic_user = (bits & usability_of(levels_of(ClassSlot::magic_user, 1), game)) != 0;
    const bool cleric = (bits & usability_of(levels_of(ClassSlot::cleric, 1), game)) != 0;
    if (magic_user == cleric)
    {
        return std::nullopt;
    }
    return magic_user ? SpellClass::magic_user : SpellClass::cleric;
}

namespace
{
// A reader of these classes, all at `level`, with `score` for its
// Intelligence and Wisdom.
por::CharacterRecord scroll_reader(std::span<const ClassSlot> classes, int level, Race race,
                                   GoldBoxGame game, int score)
{
    ClassLevels levels{};
    for (const auto slot : classes)
    {
        levels[static_cast<std::size_t>(slot)] = level;
    }
    por::CharacterRecord reader;
    reader.game = game;
    reader.levels = record_levels(levels);
    reader.race = static_cast<std::uint8_t>(record_race(race, game));
    reader.current_abilities.intelligence = static_cast<std::uint8_t>(score);
    reader.current_abilities.wisdom = static_cast<std::uint8_t>(score);
    return reader;
}
} // namespace

bool reads_unidentified_scroll(unsigned place, const por::CharacterRecord &reader) noexcept
{
    constexpr unsigned cleric_scroll_place = 12;
    return place == cleric_scroll_place && scroll_cleric(reader);
}

bool reads_unidentified_scroll(const ItemKind &kind, std::span<const ClassSlot> classes, Race race,
                               GoldBoxGame game)
{
    constexpr int best_score = 18;
    return reads_unidentified_scroll(kind.base.worn_location,
                                     scroll_reader(classes, 1, race, game, best_score));
}

std::optional<ScrollReading> scroll_reading(SpellClass spells, std::span<const ClassSlot> classes,
                                            Race race, GoldBoxGame game)
{
    // Only the spell's class matters to scroll_entry_usable.
    Spell known;
    known.caster_class = spells;
    known.level = 1;
    const auto reader_at = [&](int level, int score)
    {
        return scroll_reader(classes, level, race, game, score);
    };
    constexpr int highest_level = 40, best_score = 18, least_score = 3;
    for (int level = 1; level <= highest_level; ++level)
    {
        const auto reader = reader_at(level, best_score);
        const auto chance = scroll_read_chance(reader);
        if (chance == 0 || !scroll_entry_usable(reader, known))
        {
            continue;
        }
        int score = best_score;
        while (score > least_score && scroll_entry_usable(reader_at(level, score - 1), known))
        {
            --score;
        }
        return ScrollReading{level, chance, score == least_score ? 0 : score};
    }
    return std::nullopt;
}
} // namespace opengold::original

