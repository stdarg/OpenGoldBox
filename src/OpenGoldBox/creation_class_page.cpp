#include "character_creation_view.h"
#include "character_text.h"
#include "game_lifecycle.h"
#include "game_resources.h"
#include "godot_nodes.h"
#include "godot_text.h"
#include "opengold/original.h"
#include "opengold/original_class_facts.h"
#include "opengold/original_content.h"
#include "opengold/original_spells.h"
#include "opengold/srd5.h"
#include "opengold/training_hall.h"
#include <godot_cpp/classes/rich_text_label.hpp>
#include <algorithm>
#include <array>
#include <map>
#include <vector>

// The Class step of character creation: a list no larger than the race with
// the most classes needs, and below it everything the rules do with the
// chosen class. The numbers come from the rules' own tables and functions
// (opengold/original_class_facts.h, srd5::class_example), so the page says
// what the game being played does.

using namespace godot;
using namespace opengold;
using namespace opengold::rules;
using presentation::required_node;

namespace
{
using Row = std::vector<String>;

String number(int value)
{
    return String::num_int64(value);
}

// A number with its thousands grouped: 25,000.
String grouped(int value)
{
    auto digits = std::to_string(value);
    for (auto at = static_cast<std::ptrdiff_t>(digits.size()) - 3; at > 0; at -= 3)
    {
        digits.insert(static_cast<std::size_t>(at), ",");
    }
    return presentation::gs(digits);
}

String title(const String &words)
{
    return String("\n[theme_title]") + words + "[/theme_title]\n";
}

String line(const String &words)
{
    return words + String("\n");
}

// A table with a row of headers, or with none when `headers` is only its
// number of columns.
String table(const Row &headers, const std::vector<Row> &rows)
{
    String result = String("[table=") + number(static_cast<int>(headers.size())) + "]";
    const bool headed = std::ranges::any_of(headers,
                                            [](const String &header)
                                            {
                                                return !header.is_empty();
                                            });
    for (std::size_t at = 0; headed && at < headers.size(); ++at)
    {
        const bool last = at + 1 == headers.size();
        result += String(last ? "[theme_header_last]" : "[theme_header]") + headers[at] +
                  (last ? "[/theme_header_last]" : "[/theme_header]");
    }
    for (const auto &row : rows)
    {
        for (const auto &cell : row)
        {
            result += String("[cell]") + cell + "[/cell]";
        }
    }
    return result + "[/table]\n";
}

String joined(const Row &words)
{
    String result;
    for (const auto &word : words)
    {
        result += (result.is_empty() ? String() : String(", ")) + word;
    }
    return result;
}

String ability_name(Ability ability)
{
    return i18n::text(i18n::ability_names[ability_index(ability)]);
}

String label_of(const std::vector<CreationChoice> &choices, std::string_view id)
{
    const auto found = std::ranges::find(choices, id, &CreationChoice::id);
    return found == choices.end() ? String() : i18n::text(found->label);
}

// The mark of an empty cell.
String none()
{
    return String::utf8("—");
}

namespace original_page
{
using namespace opengold::original;

String dice(DiceRoll roll)
{
    return number(roll.count) + "d" + number(roll.sides);
}

String range(Range values)
{
    return values.least == values.most
               ? grouped(values.least)
               : i18n::format("{least} to {most}", {{"least", grouped(values.least)},
                                                     {"most", grouped(values.most)}});
}

ClassLevels levels_of(ClassSlot slot, int level)
{
    ClassLevels levels{};
    level_in(levels, slot) = level;
    return levels;
}

AbilityArray<int> every_score(int score)
{
    AbilityArray<int> scores{};
    for (const auto ability : all_abilities)
    {
        scores[ability] = score;
    }
    return scores;
}

// What a page needs to know of the character being made.
struct Subject
{
    const CharacterRules &rules;
    GoldBoxGame game;
    Race race;
    Profession profession;
    std::span<const ClassSlot> classes;
    std::vector<CreationChoice> class_choices;
    AbilityArray<int> lowest_scores, highest_scores;
    // The race's lowest Constitution and its highest exceptional Strength.
    int lowest_constitution{}, exceptional_strength_maximum{};
    // The item definitions a new character's equipment comes from, in the
    // games that give any (original_starting_definitions).
    const std::map<unsigned, por::Equipment> *item_definitions{};
    // The kinds of items the game's characters ready, when its files can be
    // read (original_item_kinds).
    const std::vector<ItemKind> *item_kinds{};
};

String class_name(const Subject &subject, ClassSlot slot)
{
    return label_of(subject.class_choices,
                    slot == ClassSlot::monk ? "knight" : class_slot_id(slot));
}

String attacks(int rate)
{
    return rate == 3   ? i18n::text("3 in 2 rounds")
           : rate == 4 ? i18n::text("2 a round")
                       : i18n::text("1 a round");
}

// The class's highest level for the race, and the ability it rises with.
String highest_level_text(const Subject &subject, ClassSlot slot)
{
    const int low = highest_level(subject.race, slot, subject.lowest_scores, subject.game);
    const int high = highest_level(subject.race, slot, subject.highest_scores, subject.game);
    if (low == high)
    {
        return number(high);
    }

    Row abilities;
    for (const auto ability : all_abilities)
    {
        auto scores = subject.lowest_scores;
        scores[ability] = subject.highest_scores[ability];
        if (highest_level(subject.race, slot, scores, subject.game) != low)
        {
            abilities.push_back(ability_name(ability));
        }
    }
    return i18n::format("{least} to {most}, rising with {abilities}",
                        {{"least", low}, {"most", high}, {"abilities", joined(abilities)}});
}

// The class's melee attacks by its level: the rate, and each level it rises.
String attacks_text(const Subject &subject, ClassSlot slot)
{
    const int top = highest_level(subject.race, slot, subject.highest_scores, subject.game);
    int rate = melee_attack_rate(levels_of(slot, 1), subject.game);
    String result = attacks(rate);
    for (int level = 2; level <= top; ++level)
    {
        const int next = melee_attack_rate(levels_of(slot, level), subject.game);
        if (next != rate)
        {
            result += String("; ") + i18n::format("{attacks} from level {level}",
                                                  {{"attacks", attacks(next)}, {"level", level}});
            rate = next;
        }
    }
    return result;
}

// The lowest score in each prime ability that earns a single class its tenth
// more experience, or nothing when the class earns none.
String experience_bonus_text(const Subject &subject)
{
    Row abilities;
    for (const auto ability : all_abilities)
    {
        if (experience_bonus_ability(subject.profession, ability, subject.game))
        {
            abilities.push_back(ability_name(ability));
        }
    }
    if (abilities.empty())
    {
        return String();
    }

    constexpr int award = 100;
    for (int score = 3; score <= 18; ++score)
    {
        auto scores = every_score(18);
        for (const auto ability : all_abilities)
        {
            if (experience_bonus_ability(subject.profession, ability, subject.game))
            {
                scores[ability] = score;
            }
        }
        if (experience_share(subject.profession, scores, award, subject.game) > award)
        {
            return i18n::format("{abilities} of {score} or more",
                                {{"abilities", joined(abilities)}, {"score", score}});
        }
    }
    return String();
}

String first_dice_text(FirstLevelHitDice first)
{
    return first.better_of_two
               ? i18n::format("{dice}, the better of two rolls", {{"dice", dice(first.dice)}})
               : i18n::format("{dice}, and at least {least}",
                              {{"dice", dice(first.dice)}, {"least", first.least}});
}

String later_dice_text(TrainingHitDice later)
{
    return later.better_of_two
               ? i18n::format("{dice}, the better of two rolls", {{"dice", dice(later.dice)}})
               : dice(later.dice);
}

// The facts that differ by class, one column for each class of the choice.
String class_table(const Subject &subject, const NewCharacterFacts &start)
{
    Row headers{String()};
    Row first{i18n::text("Hit Dice at level 1")}, later{i18n::text("Hit Die at each later level")},
        fixed{i18n::text("Hit Points without a die")}, begins{i18n::text("Starting level")},
        highest{i18n::text("Highest level")}, strikes{i18n::text("Melee attacks")};
    bool any_fixed = false;
    for (const auto slot : subject.classes)
    {
        headers.push_back(class_name(subject, slot));
        // A Krynn cleric's first dice follow its deity: both are named.
        const auto good = first_level_hit_dice(slot, subject.game, {1, 0, 0});
        const auto neutral = first_level_hit_dice(slot, subject.game, {5, 0, 0});
        first.push_back(good.dice == neutral.dice
                            ? first_dice_text(good)
                            : i18n::format("{good} with a good deity, {neutral} with a neutral one",
                                           {{"good", first_dice_text(good)},
                                            {"neutral", dice(neutral.dice)}}));
        const auto training = training_hit_dice(slot, subject.game);
        later.push_back(later_dice_text(training));
        any_fixed = any_fixed || training.fixed_from_level > 0;
        fixed.push_back(training.fixed_from_level > 0
                            ? i18n::format("{amount} a level from level {level}",
                                           {{"amount", training.fixed_amount},
                                            {"level", training.fixed_from_level}})
                            : none());
        begins.push_back(range(start.levels[static_cast<std::size_t>(slot)]));
        highest.push_back(highest_level_text(subject, slot));
        strikes.push_back(attacks_text(subject, slot));
    }
    std::vector<Row> rows{first, later};
    if (any_fixed)
    {
        rows.push_back(fixed);
    }
    rows.insert(rows.end(), {begins, highest, strikes});
    return table(headers, rows);
}

String money_text(const Subject &subject, const NewCharacterFacts &start)
{
    const auto money = starting_money(subject.profession, subject.game);
    Row parts;
    if (!money.dice.empty())
    {
        Row rolls;
        for (const auto roll : money.dice)
        {
            rolls.push_back(dice(roll));
        }
        String rolled = joined(rolls);
        if (money.multiplier != 1)
        {
            rolled = i18n::format("({dice}) x {multiplier}",
                                  {{"dice", rolled}, {"multiplier", money.multiplier}});
        }
        if (money.averaged && subject.classes.size() > 1)
        {
            rolled = i18n::format("{dice}, divided by {classes}",
                                  {{"dice", rolled},
                                   {"classes", static_cast<int>(subject.classes.size())}});
        }
        if (money.bonus_percent)
        {
            rolled = i18n::format("{dice}, and {percent}% more",
                                  {{"dice", rolled}, {"percent", money.bonus_percent}});
        }
        parts.push_back(money.dice_are_platinum
                            ? i18n::format("{dice} platinum", {{"dice", rolled}})
                            : i18n::format("{dice} gold", {{"dice", rolled}}));
    }
    if (money.dice.empty() || !money.dice_are_platinum)
    {
        if (start.platinum.most > 0)
        {
            parts.push_back(i18n::format("{amount} platinum", {{"amount", range(start.platinum)}}));
        }
    }
    return parts.empty() ? i18n::text("None") : joined(parts);
}

// The items the game gives a new character when it joins the party, with
// their counts, by the names the game gives them; none in most games.
String equipment_text(const Subject &subject, const NewCharacterFacts &start)
{
    Row items;
    for (const auto &wanted : start.starting_items)
    {
        const auto item =
            starting_equipment_item(wanted, *subject.item_definitions, subject.game);
        if (!item)
        {
            continue;
        }
        const auto name = presentation::gs(item->label());
        const int count = item->stored.stack_size;
        items.push_back(count > 1 ? i18n::format("{item} ({count})", {{"item", name}, {"count", count}})
                                  : name);
    }
    return items.empty() ? i18n::text("None") : joined(items);
}

// What creation gives a new character of the race and class.
String start_text(const Subject &subject, const NewCharacterFacts &start)
{
    Row scores;
    for (const auto ability : all_abilities)
    {
        scores.push_back(ability_name(ability) + " " + number(start.lowest_scores[ability]));
    }
    Row alignments;
    const auto alignment_choices = subject.rules.choices(CreationField::alignment);
    for (const auto &id : start.alignments)
    {
        alignments.push_back(label_of(alignment_choices, id));
    }
    std::vector<Row> rows{
        {i18n::text("Lowest scores"),
         i18n::format("{scores}. A lower roll is raised to them; no roll refuses a class.",
                      {{"scores", joined(scores)}})},
        {i18n::text("Alignments"), joined(alignments)},
        {i18n::text("Starting experience"), range(start.experience)},
        {i18n::text("Starting money"), money_text(subject, start)}};
    // An Unlimited Adventures design gives its own equipment; without the
    // game's item definitions the equipment cannot be named.
    if (subject.game != GoldBoxGame::unlimited_adventures &&
        (start.starting_items.empty() || subject.item_definitions))
    {
        rows.push_back({i18n::text("Equipment on joining the party"), equipment_text(subject, start)});
    }
    const auto bonus = experience_bonus_text(subject);
    rows.push_back({i18n::text("10% more experience"),
                    subject.classes.size() > 1
                        ? i18n::text("Never for a multi-class character.")
                    : bonus.is_empty() ? i18n::text("Never for this class.")
                                       : i18n::format("With {requirement}.", {{"requirement", bonus}})});
    return title(i18n::text("A new character")) + table({String(), String()}, rows);
}

// What each Constitution the race may have adds to a level's Hit Points for
// this class, scores that add the same together; nothing where none adds any.
String constitution_text(const Subject &subject)
{
    const auto bonus_at = [&](int score)
    {
        return constitution_hit_point_bonus(subject.profession, score, subject.game);
    };
    const int highest = subject.highest_scores[Ability::constitution];
    Row steps;
    for (int from = subject.lowest_constitution; from <= highest;)
    {
        int to = from;
        while (to < highest && bonus_at(to + 1) == bonus_at(from))
        {
            ++to;
        }
        if (const int bonus = bonus_at(from); bonus != 0)
        {
            const auto scores =
                from == to ? number(from)
                           : i18n::format("{least} to {most}", {{"least", from}, {"most", to}});
            steps.push_back(i18n::format(
                "{bonus} at {scores}",
                {{"bonus", String("[theme_color=") +
                               (bonus > 0 ? "score_positive" : "score_negative") + "]" +
                               (bonus > 0 ? "+" : "") + number(bonus) + "[/theme_color]"},
                 {"scores", scores}}));
        }
        from = to + 1;
    }
    if (steps.empty())
    {
        return String();
    }
    return line(subject.classes.size() > 1
                    ? i18n::format(
                          "For this race and these classes, Constitution adds to each level's Hit Points, before the division: {steps}.",
                          {{"steps", joined(steps)}})
                    : i18n::format(
                          "For this race and class, Constitution adds to each level's Hit Points: {steps}.",
                          {{"steps", joined(steps)}}));
}

String hit_points_text(const Subject &subject)
{
    const int count = static_cast<int>(subject.classes.size());
    String result;
    if (count > 1)
    {
        result += line(i18n::format(
            "The Hit Dice of the {count} classes are added and the sum is divided by {count}, at level 1 and whenever a class gains a level; the Constitution adjustment is divided the same way.",
            {{"count", count}}));
    }
    result += line(i18n::text(
        "Hit Points rise only when a class gains a level. Constitution adjusts each Hit Die; the Attributes step shows by how much."));
    result += constitution_text(subject);
    return result;
}

String experience_text(const Subject &subject)
{
    const int count = static_cast<int>(subject.classes.size());
    String result;
    if (count > 1)
    {
        result += line(i18n::format(
            "Each award of experience is divided by {count}. The character keeps one experience total, and each class gains a level when that total reaches its own table, so the classes rise at different speeds.",
            {{"count", count}}));
    }
    const auto fee = static_cast<int>(original_training_fee(subject.game));
    result += line(
        fee > 0 ? i18n::format(
                      "A level is gained only by training at a hall that trains the class, for {fee} gold.",
                      {{"fee", grouped(fee)}})
                : i18n::text(
                      "A level is gained only by training at a hall that trains the class. Training is free."));
    if (count > 1)
    {
        result += line(trains_one_class_a_visit(subject.game)
                           ? i18n::text("One class trains at each visit.")
                           : i18n::text("Every class that is ready trains at the same visit."));
    }
    result += line(i18n::text(
        "Training gives one level at a time: experience beyond one point short of the level after next is lost when the character trains."));
    return result;
}

String turning_text(const Subject &subject, ClassSlot slot)
{
    const auto turning = turning_undead(subject.game);
    if (slot == ClassSlot::cleric)
    {
        return turning.clerics ? i18n::text("Turns undead in a fight, by its cleric level.")
                               : i18n::text("Does not turn undead: this game has no turning.");
    }
    return turning.paladins_from_level > 0
               ? i18n::format(
                     "Turns undead in a fight from level {level}, as a cleric two levels lower.",
                     {{"level", turning.paladins_from_level}})
               : i18n::text("Does not turn undead in this game.");
}

String backstab_text(const Subject &subject)
{
    const int top =
        highest_level(subject.race, ClassSlot::thief, subject.highest_scores, subject.game);
    int multiple = backstab_multiple(1, subject.game);
    String steps = String("x") + number(multiple);
    for (int level = 2; level <= top; ++level)
    {
        const int next = backstab_multiple(level, subject.game);
        if (next != multiple)
        {
            steps += String(", ") + i18n::format("x{multiple} from level {level}",
                                                 {{"multiple", next}, {"level", level}});
            multiple = next;
        }
    }
    const auto conditions =
        subject.game == GoldBoxGame::pool_of_radiance
            ? i18n::text(
                  "Backstab: a thief in leather armor or none, with no weapon, a club, a dagger or a broad, long or short sword, multiplies the damage of a blow from behind on a foe already attacked more than once.")
            : i18n::text(
                  "Backstab: a thief with a weapon the game allows for it, in any armor, multiplies the damage of a blow from behind on a foe already attacked more than once.");
    const auto rules = backstab_rules(subject.game);
    String result = conditions + String(" ") + i18n::format("Damage: {steps}.", {{"steps", steps}});
    result += String(" ") +
              i18n::format(
                  "The blow is rolled against the foe's Armor Class from behind made {penalty} worse.",
                  {{"penalty", rules.armor_class_penalty}});
    if (rules.one_square_foe)
    {
        result += String(" ") +
                  (rules.adjacent_foe
                       ? i18n::text("Only a foe that fills one square and stands next to the thief can be backstabbed.")
                       : i18n::text("Only a foe that fills one square can be backstabbed."));
    }
    return result;
}

// The paladin's cures of disease in a week, and each level they rise at.
String cures_text(const Subject &subject)
{
    const int top =
        highest_level(subject.race, ClassSlot::paladin, subject.highest_scores, subject.game);
    int cures = paladin_cures_a_week(1, subject.game);
    String steps = i18n::plural("{count} time a week", "{count} times a week", cures);
    for (int level = 2; level <= top; ++level)
    {
        const int next = paladin_cures_a_week(level, subject.game);
        if (next != cures)
        {
            steps += String("; ") + i18n::format("{cures} from level {level}",
                                                 {{"cures", next}, {"level", level}});
            cures = next;
        }
    }
    return i18n::format("In camp, cures disease: {steps}.", {{"steps", steps}});
}

// Exceptional Strength as the race's limits leave it to the class.
String exceptional_strength_text(const Subject &subject)
{
    const int strongest = subject.highest_scores[Ability::strength];
    if (strongest < 18 || subject.exceptional_strength_maximum == 0)
    {
        return i18n::format(
            "This race's Strength stops at {score}, so it never has exceptional Strength.",
            {{"score", strongest}});
    }
    return i18n::text("Rolls exceptional Strength (18/01 to 18/00) when its Strength is 18.");
}

String sweep_text(const Subject &subject, ClassSlot slot)
{
    return i18n::format(
        "Sweep: when it attacks a level-0 foe next to it, and more level-0 foes stand next to it than it has attacks left, it strikes each of them once instead, as many as its {class} level.",
        {{"class", class_name(subject, slot)}});
}

struct Order
{
    String name;
    KrynnOrders orders;
};

// The orders whose tables differ for the class: a Krynn cleric's deities, a
// magic-user's robes and a knight's orders; one unnamed order elsewhere.
std::vector<Order> orders_of(ClassSlot slot, GoldBoxGame game)
{
    if (krynn_game(game) && slot == ClassSlot::cleric)
    {
        return {{i18n::text("good deity"), {1, 0, 0}}, {i18n::text("neutral deity"), {5, 0, 0}}};
    }
    if (krynn_game(game) && slot == ClassSlot::magic_user)
    {
        return {{i18n::text("White Robes"), {0, 1, 0}}, {i18n::text("Red Robes"), {0, 2, 0}}};
    }
    if (krynn_game(game) && slot == ClassSlot::monk)
    {
        return {{i18n::text("Order of the Crown"), {0, 0, 1}},
                {i18n::text("Order of the Sword"), {0, 0, 2}},
                {i18n::text("Order of the Rose"), {0, 0, 3}}};
    }
    return {{String(), {}}};
}

// Spells' names one after another: some names hold a comma.
String spell_list(const Row &names)
{
    String result;
    for (const auto &name : names)
    {
        result += (result.is_empty() ? String() : String("; ")) + name;
    }
    return result;
}

// A spell's name as the game names it.
String spell_name(int number, GoldBoxGame game)
{
    const auto *known = spell(number, game);
    return known ? i18n::text(known->name) : String();
}

// The Wisdom or Intelligence each spell level the class reaches needs, where
// it needs more than the class's least, under any of its Krynn orders;
// nothing where none does.
String spell_level_needs_text(const Subject &subject, ClassSlot slot)
{
    const int top = highest_level(subject.race, slot, subject.highest_scores, subject.game);
    Row parts;
    const auto add = [&](const std::vector<SpellLevelNeed> &list, const char *spells,
                         Ability ability)
    {
        for (const auto need : list)
        {
            const auto part =
                i18n::format(spells, {{"level", need.spell_level},
                                      {"ability", ability_name(ability)},
                                      {"score", need.score}});
            if (std::ranges::find(parts, part) == parts.end())
            {
                parts.push_back(part);
            }
        }
    };
    for (const auto &order : orders_of(slot, subject.game))
    {
        const auto needs =
            spell_level_needs(slot, top, subject.lowest_scores[Ability::wisdom],
                              subject.lowest_scores[Ability::intelligence], subject.game,
                              order.orders);
        add(needs.cleric, N_("cleric spells of level {level} need {ability} {score}"),
            Ability::wisdom);
        add(needs.druid, N_("druid spells of level {level} need {ability} {score}"),
            Ability::wisdom);
        add(needs.magic_user, N_("magic-user spells of level {level} need {ability} {score}"),
            Ability::intelligence);
    }
    if (parts.empty())
    {
        return String();
    }
    String steps;
    for (const auto &part : parts)
    {
        steps += (steps.is_empty() ? String() : String("; ")) + part;
    }
    return i18n::format(
        "Its higher spell levels need a higher score, or it has no spells a day of them: {steps}.",
        {{"steps", steps}});
}

// What the Strength spell does for the whole choice: its die, and whether
// Strength above 18 turns into exceptional Strength.
String strength_spell_text(const Subject &subject)
{
    ClassLevels levels{};
    for (const auto slot : subject.classes)
    {
        level_in(levels, slot) = 1;
    }
    const int die = strength_spell_die(levels, subject.game);
    const bool exceptional = strengthened(18, 0, levels, subject.game, 1).second > 0;
    return exceptional
               ? i18n::format(
                     "The Strength spell raises its Strength by 1d{die}; above 18 each point becomes 10 points of exceptional Strength, to 18/00.",
                     {{"die", die}})
               : i18n::format(
                     "The Strength spell raises its Strength by 1d{die}, to 18 at most.",
                     {{"die", die}});
}

// A change to the character, signed, in the colour of a help or a hindrance;
// 0 plain.
String modifier(int value)
{
    if (value == 0)
    {
        return number(value);
    }
    return String("[theme_color=") + (value > 0 ? "score_positive" : "score_negative") + "]" +
           (value > 0 ? "+" : "") + number(value) + "[/theme_color]";
}

// The robe's moon, phase by phase, for a Krynn magic-user: one table for
// both robes when their moons do the same.
String moon_table(const RobeMoon &moon)
{
    static constexpr std::array phases{N_("New moon"), N_("Waxing moon"), N_("Full moon"),
                                       N_("Waning moon")};
    const bool saves = std::ranges::any_of(moon.phases,
                                           [](const MoonPhaseEffects &phase)
                                           {
                                               return phase.saving_throws != 0;
                                           });
    Row headers{i18n::text("Phase"), i18n::text("Extra spells memorized"),
                i18n::text("Caster level")};
    if (saves)
    {
        headers.push_back(i18n::text("Saving throws"));
    }
    std::vector<Row> rows;
    for (std::size_t at = 0; at < phases.size(); ++at)
    {
        const auto &phase = moon.phases[at];
        const String caster =
            phase.caster_level > 0 && moon.raised_caster_level_from > 1
                ? i18n::format("{change} from magic-user level {level}",
                               {{"change", modifier(phase.caster_level)},
                                {"level", moon.raised_caster_level_from}})
                : modifier(phase.caster_level);
        Row row{i18n::text(phases[at]), modifier(phase.extra_spells), caster};
        if (saves)
        {
            row.push_back(modifier(phase.saving_throws));
        }
        rows.push_back(std::move(row));
    }
    return table(headers, rows);
}

String moon_text(const Subject &subject)
{
    const auto white = robe_moon(1, subject.game), red = robe_moon(2, subject.game);
    String result = line(i18n::format(
        "White Robes follow Solinari, whose phases last {white} days each; Red Robes follow Lunitari, whose phases last {red} days each.",
        {{"white", white.days_a_phase}, {"red", red.days_a_phase}}));
    if (white.phases == red.phases && white.raised_caster_level_from == red.raised_caster_level_from)
    {
        result += moon_table(white);
    }
    else
    {
        result += String("[theme_emphasis]") + i18n::text("White Robes") + "[/theme_emphasis]\n" +
                  moon_table(white) + String("[theme_emphasis]") + i18n::text("Red Robes") +
                  "[/theme_emphasis]\n" + moon_table(red);
    }
    result += line(white.extra_spells_need_slots
                       ? i18n::text(
                             "The moon's extra spells go only to spell levels it has spells a day for.")
                       : i18n::text("The moon's extra spells may be of any spell level."));
    return result;
}

// The deities the draft's race and class may serve, under any alignment.
std::vector<CreationChoice> deities_of(const Subject &subject, const CharacterDraft &draft)
{
    std::vector<CreationChoice> served;
    for (const auto &deity : subject.rules.choices(CreationField::background))
    {
        for (const auto &alignment : subject.rules.choices(CreationField::alignment))
        {
            auto with = draft;
            with.alignment = alignment.id;
            with.background = deity.id;
            if (subject.rules.allows(with, CreationField::background, deity.id) &&
                subject.rules.allows(with, CreationField::alignment, alignment.id))
            {
                served.push_back(deity);
                break;
            }
        }
    }
    return served;
}

// What each deity the cleric may serve gives it.
String deity_text(const Subject &subject, const CharacterDraft &draft)
{
    const auto served = deities_of(subject, draft);
    const auto all = subject.rules.choices(CreationField::background);
    std::vector<Row> rows;
    for (const auto &deity : served)
    {
        const auto at = std::ranges::find(all, deity.id, &CreationChoice::id) - all.begin();
        const auto gifts = deity_gifts(static_cast<int>(at) + 1, subject.race);
        Row spells;
        for (const int number : gifts.spells)
        {
            spells.push_back(spell_name(number, subject.game));
        }
        rows.push_back({i18n::text(deity.label), spells.empty() ? none() : spell_list(spells),
                        gifts.spells.empty() ? none() : number(gifts.a_day),
                        gifts.thac0_better > 0
                            ? String("[theme_color=score_positive]") +
                                  i18n::format("{amount} better", {{"amount", gifts.thac0_better}}) +
                                  "[/theme_color]"
                            : none()});
    }
    return line(i18n::text(
               "Its deity grants spells of its own, memorized in places of their own from cleric level 1 and cast at its cleric level:")) +
           table({i18n::text("Deity"), i18n::text("Granted spells"),
                  i18n::text("Granted spells a day"), i18n::text("THAC0")},
                 rows);
}

// What a group of starting spells is for, when the alignments (or deities)
// differ in the spells they start with: the robe or the kind of deity, and
// the alignments.
String spell_group_name(const Subject &subject, const StartingSpells &group)
{
    Row alignments;
    const auto choices = subject.rules.choices(CreationField::alignment);
    for (const auto &id : group.alignments)
    {
        alignments.push_back(label_of(choices, id));
    }
    const auto alignment_list = joined(alignments);
    if (group.orders.robe == 1 || group.orders.robe == 2)
    {
        return i18n::format("{robe} ({alignments})",
                            {{"robe", i18n::text(group.orders.robe == 1 ? "White Robes"
                                                                        : "Red Robes")},
                             {"alignments", alignment_list}});
    }
    if (group.orders.deity >= 1)
    {
        return group.orders.deity <= 4 ? i18n::text("With a good deity")
                                       : i18n::text("With a neutral deity");
    }
    return alignment_list;
}

// The spells of each list and spell level a group starts with, a spell that
// needs a higher score than the class's least marked with it.
String spell_group_text(const Subject &subject, const StartingSpells &group)
{
    struct Key
    {
        SpellClass list;
        int level;
        auto operator<=>(const Key &) const = default;
    };
    // Each list's spell levels, with their spells and the least score each
    // needs; Treasures' magic-user chooses some of its spells when it is made.
    std::map<Key, std::vector<StartingSpell>> by_level;
    for (std::size_t at = 0; at < group.chosen.size(); ++at)
    {
        by_level[{SpellClass::magic_user, static_cast<int>(at) + 1}];
    }
    for (const auto &known : group.spells)
    {
        const auto *details = spell(known.number, subject.game);
        by_level[{details->caster_class, details->level}].push_back(known);
    }
    std::vector<Row> rows;
    for (const auto &[key, spells] : by_level)
    {
        const auto ability =
            key.list == SpellClass::magic_user ? Ability::intelligence : Ability::wisdom;
        const auto needed = [&](const StartingSpell &known)
        {
            return known.least_score > subject.lowest_scores[ability] ? known.least_score : 0;
        };
        // A score every spell of the level needs goes with the level.
        const bool shared =
            !spells.empty() && std::ranges::all_of(spells,
                                                   [&](const StartingSpell &known)
                                                   {
                                                       return needed(known) ==
                                                              needed(spells.front());
                                                   });
        Row names;
        for (const auto &known : spells)
        {
            const auto name = spell_name(known.number, subject.game);
            names.push_back(shared || needed(known) == 0
                                ? name
                                : i18n::format("{spell} (with {ability} {score})",
                                               {{"spell", name},
                                                {"ability", ability_name(ability)},
                                                {"score", needed(known)}}));
        }
        const auto at = static_cast<std::size_t>(key.level - 1);
        if (key.list == SpellClass::magic_user && at < group.chosen.size())
        {
            names.push_back(i18n::format(names.empty() ? "{count} of its choice, when it is made"
                                                       : "{count} more of its choice, when it is made",
                                         {{"count", group.chosen[at]}}));
        }
        const char *list = key.list == SpellClass::cleric  ? N_("Cleric spells of level {level}")
                           : key.list == SpellClass::druid ? N_("Druid spells of level {level}")
                                                           : N_("Magic-user spells of level {level}");
        auto heading = i18n::format(list, {{"level", key.level}});
        if (shared && needed(spells.front()) > 0)
        {
            heading = i18n::format("{spells}, with {ability} {score}",
                                   {{"spells", heading},
                                    {"ability", ability_name(ability)},
                                    {"score", needed(spells.front())}});
        }
        rows.push_back({heading, spell_list(names)});
    }
    return rows.empty() ? String() : table({String(), String()}, rows);
}

// The spells a new character of the race and class knows.
String starting_spells_text(const Subject &subject, const CharacterDraft &draft)
{
    const auto groups = starting_spells(subject.rules, draft);
    const bool any = std::ranges::any_of(groups,
                                         [](const StartingSpells &group)
                                         {
                                             return !group.spells.empty() || !group.chosen.empty();
                                         });
    if (!any)
    {
        return String();
    }
    String result = title(i18n::text("Spells known at the start"));
    for (const auto &group : groups)
    {
        if (groups.size() > 1)
        {
            result += String("[theme_emphasis]") + spell_group_name(subject, group) +
                      "[/theme_emphasis]\n";
        }
        result += spell_group_text(subject, group);
    }
    return result;
}

// The choice's classes, all at `level`.
ClassLevels levels_at(const Subject &subject, int level)
{
    ClassLevels levels{};
    for (const auto slot : subject.classes)
    {
        levels[static_cast<std::size_t>(slot)] = level;
    }
    return levels;
}

// The classes the game lets a new character take, each alone.
std::vector<ClassSlot> offered_classes(const Subject &subject)
{
    std::vector<ClassSlot> offered;
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const auto slot = static_cast<ClassSlot>(at);
        if (std::ranges::find(subject.class_choices, class_slot_id(slot, subject.game),
                              &CreationChoice::id) != subject.class_choices.end())
        {
            offered.push_back(slot);
        }
    }
    return offered;
}

// A kind of the place by the name the page gives it.
struct NamedKind
{
    std::string name;
    const ItemKind *kind{};
};

// The kinds of the place, each by the name the game shows its items by
// before they are identified; a kind that shares that name with a kind more
// of the game's classes may ready goes by the name its items take once
// identified ("Ring of Wizardry" beside the other rings).
std::vector<NamedKind> named_kinds(const Subject &subject, ItemPlace place)
{
    const auto offered = offered_classes(subject);
    const auto readers = [&](const ItemKind &kind)
    {
        std::vector<bool> readies_it;
        for (const auto slot : offered)
        {
            readies_it.push_back(readies(kind, levels_of(slot, 1), subject.race, subject.game));
        }
        return readies_it;
    };
    // Whether every class that readies `fewer` readies `more`, and more do.
    const auto more_readers = [](const std::vector<bool> &more, const std::vector<bool> &fewer)
    {
        bool another = false;
        for (std::size_t at = 0; at < more.size(); ++at)
        {
            if (fewer[at] && !more[at])
            {
                return false;
            }
            another = another || (more[at] && !fewer[at]);
        }
        return another;
    };
    std::vector<NamedKind> named;
    for (const auto &kind : *subject.item_kinds)
    {
        if (kind.place != place)
        {
            continue;
        }
        const auto own = readers(kind);
        const bool fewer_readers =
            std::ranges::any_of(*subject.item_kinds,
                                [&](const ItemKind &other)
                                {
                                    return other.place == place && other.name == kind.name &&
                                           more_readers(readers(other), own);
                                });
        named.push_back({fewer_readers ? kind.known_name : kind.name, &kind});
    }
    return named;
}

// Whether some class the game offers may ready none of the kinds of the
// place that go by one of its names.
bool restricted_by_class(const Subject &subject, ItemPlace place)
{
    const auto named = named_kinds(subject, place);
    return std::ranges::any_of(
        offered_classes(subject),
        [&](ClassSlot slot)
        {
            return std::ranges::any_of(
                named,
                [&](const NamedKind &shown)
                {
                    return std::ranges::none_of(
                        named,
                        [&](const NamedKind &other)
                        {
                            return other.name == shown.name &&
                                   readies(*other.kind, levels_of(slot, 1), subject.race,
                                           subject.game);
                        });
                });
        });
}

// The kinds of the place the choice's classes may ready, by the game's ready
// check, each name once: "Every kind" when they may ready them all.
String readied_kinds_text(const Subject &subject, ItemPlace place)
{
    const auto levels = levels_at(subject, 1);
    std::vector<std::string> names, readied;
    for (const auto &[name, kind] : named_kinds(subject, place))
    {
        if (std::ranges::find(names, name) == names.end())
        {
            names.push_back(name);
        }
        if (readies(*kind, levels, subject.race, subject.game) &&
            std::ranges::find(readied, name) == readied.end())
        {
            readied.push_back(name);
        }
    }
    if (readied.empty())
    {
        return i18n::text("None");
    }
    if (readied.size() == names.size())
    {
        return i18n::text("Every kind the game has");
    }
    Row shown;
    for (const auto &name : readied)
    {
        shown.push_back(presentation::gs(name));
    }
    return joined(shown);
}

// How the choice casts the spells of the game's scrolls of one kind
// (scroll_spells), by the ready check, scroll_read_chance and
// scroll_entry_usable; nothing when it never readies such a scroll.
std::optional<String> scroll_text(const Subject &subject, SpellClass spells)
{
    constexpr int highest_level = 40;
    // A Krynn magic-user readies the scrolls of its robe's order: White Robes
    // stand for either order here, and a scroll is one of either order to
    // anyone else.
    const bool robed = krynn_game(subject.game) &&
                       std::ranges::find(subject.classes, ClassSlot::magic_user) !=
                           subject.classes.end();
    const int own_order = robed ? 1 : 0;
    std::optional<int> ready_from;
    bool own_order_only = false, unidentified = false;
    for (int level = 1; level <= highest_level && !ready_from; ++level)
    {
        for (const auto &kind : *subject.item_kinds)
        {
            const auto levels = levels_at(subject, level);
            if (kind.place != ItemPlace::scroll || scroll_spells(kind, subject.game) != spells ||
                !readies(kind, levels, subject.race, subject.game, own_order, own_order))
            {
                continue;
            }
            ready_from = level;
            own_order_only = robed && !readies(kind, levels, subject.race, subject.game,
                                               own_order, own_order + 1);
            unidentified = unidentified || reads_unidentified_scroll(kind, subject.classes,
                                                                     subject.race, subject.game);
        }
    }
    if (!ready_from)
    {
        return std::nullopt;
    }
    const auto reading = scroll_reading(spells, subject.classes, subject.race, subject.game);
    if (!reading)
    {
        return i18n::text("It may ready them, but every spell it casts from one fails.");
    }
    const int level = std::max(*ready_from, reading->from_level);
    const String how_often =
        reading->chance >= 100
            ? i18n::text("every time")
            : i18n::format("{chance}% of the time",
                           {{"chance", static_cast<int>(reading->chance)}});
    const String ability = ability_name(spells == SpellClass::magic_user ? Ability::intelligence
                                                                          : Ability::wisdom);
    const auto sentence = [&](std::string_view source)
    {
        return i18n::format(source, {{"level", level},
                                     {"how_often", how_often},
                                     {"ability", ability},
                                     {"score", reading->least_score}});
    };
    const bool needs_score = reading->least_score > 0;
    String result;
    if (level == 1)
    {
        result = needs_score
                     ? sentence(N_(
                           "Casts their spells {how_often}, with {ability} {score} or more."))
                     : sentence(N_("Casts their spells {how_often}."));
    }
    else
    {
        result = needs_score
                     ? sentence(N_(
                           "Casts their spells from level {level}, {how_often}, with {ability} {score} or more."))
                     : sentence(N_("Casts their spells from level {level}, {how_often}."));
    }
    if (own_order_only)
    {
        result += String(" ") + i18n::text("It readies only the scrolls of its own robe's order.");
    }
    if (unidentified)
    {
        result += String(" ") + i18n::text("It reads them before they are identified.");
    }
    return result;
}

// The kinds of weapon, armor and scroll the choice may ready, as the game's
// item data names them.
String item_kinds_text(const Subject &subject)
{
    if (!subject.item_kinds || subject.item_kinds->empty())
    {
        return {};
    }
    std::vector<Row> rows{
        {i18n::text("Weapons"), readied_kinds_text(subject, ItemPlace::weapon)},
        {i18n::text("Body armor"), readied_kinds_text(subject, ItemPlace::body_armor)},
        {i18n::text("Shields"), readied_kinds_text(subject, ItemPlace::shield)}};
    // The other places a character wears items, where the game keeps some
    // kind from some of its classes.
    const std::array<std::pair<ItemPlace, const char *>, 7> worn{
        {{ItemPlace::gauntlets, N_("Gauntlets")},
         {ItemPlace::helm, N_("Helms")},
         {ItemPlace::girdle, N_("Belts")},
         {ItemPlace::robe, N_("Robes")},
         {ItemPlace::cloak, N_("Cloaks")},
         {ItemPlace::boots, N_("Boots")},
         {ItemPlace::ring, N_("Rings")}}};
    for (const auto &[place, label] : worn)
    {
        if (restricted_by_class(subject, place))
        {
            rows.push_back({i18n::text(label), readied_kinds_text(subject, place)});
        }
    }
    const auto magic_user = scroll_text(subject, SpellClass::magic_user);
    const auto cleric = scroll_text(subject, SpellClass::cleric);
    if (magic_user)
    {
        rows.push_back({i18n::text("Magic-user scrolls"), *magic_user});
    }
    if (cleric)
    {
        rows.push_back({i18n::text("Cleric scrolls"), *cleric});
    }
    if (!magic_user && !cleric)
    {
        rows.push_back({i18n::text("Scrolls"), i18n::text("None")});
    }
    return line(i18n::text("The kinds of items it may ready, as the game's items name them:")) +
           table({String(), String()}, rows);
}

// What each class of the choice does in play, as the game's rules have it.
String abilities_text(const Subject &subject, const CharacterDraft &draft)
{
    const bool human = subject.race == Race::human || subject.race == Race::krynn_human;
    String result;
    for (const auto slot : subject.classes)
    {
        Row facts;
        // A table that follows the class's facts.
        String below;
        switch (slot)
        {
        case ClassSlot::cleric:
            facts.push_back(turning_text(subject, slot));
            facts.push_back(i18n::text(
                "Casts cleric spells from level 1; Wisdom above 12 adds spells a day."));
            if (krynn_game(subject.game))
            {
                facts.push_back(i18n::text(
                    "Chooses a deity with its alignment; a good and a neutral deity have their own experience and spell tables, below."));
                below = deity_text(subject, draft);
            }
            break;
        case ClassSlot::fighter:
        case ClassSlot::paladin:
        case ClassSlot::ranger:
        case ClassSlot::monk:
            facts.push_back(exceptional_strength_text(subject));
            if (sweeps(slot, subject.game))
            {
                facts.push_back(sweep_text(subject, slot));
            }
            break;
        case ClassSlot::magic_user:
            facts.push_back(i18n::text(
                "Casts magic-user spells from level 1, learns one new spell at each training and may copy spells from scrolls."));
            facts.push_back(
                !armor_bars_human_magic(subject.game)
                    ? i18n::text("Armor does not stop its spells in this game.")
                : human ? i18n::text(
                              "A human in body armor cannot cast magic-user spells in a fight; in camp armor does not matter.")
                        : i18n::text(
                              "Armor stops only a human's magic-user spells: this race casts in any armor it can ready."));
            if (krynn_game(subject.game))
            {
                facts.push_back(i18n::text(
                    "Its robe follows its alignment: White Robes for a good alignment, Red Robes for a neutral one. Each has its own experience and spell tables, below."));
                facts.push_back(i18n::text(
                    "The phases of its robe's moon make its magic stronger or weaker."));
                below = moon_text(subject);
            }
            break;
        case ClassSlot::thief:
            facts.push_back(backstab_text(subject));
            facts.push_back(i18n::text(
                "The rules roll Open locks and Climb walls themselves; the other thief skills count only where an adventure asks for them."));
            break;
        default:
            break;
        }
        if (slot == ClassSlot::paladin)
        {
            facts.push_back(turning_text(subject, slot));
            facts.push_back(i18n::text(
                "In camp, lays on hands once a day, healing 2 Hit Points for each paladin level."));
            facts.push_back(cures_text(subject));
            if (protected_from_evil(levels_of(slot, 1)))
            {
                facts.push_back(i18n::text(
                    "Protected from evil in every fight: evil attackers have 2 less to hit it, and it saves 2 better against the spells and attacks of evil creatures."));
            }
            const int top = highest_level(subject.race, slot, subject.highest_scores, subject.game);
            if (const auto better = saves_better_than_fighter(slot, top, subject.game);
                better && *better > 0)
            {
                facts.push_back(i18n::format(
                    "Each of its saving throws is {amount} better than a fighter's of the same level.",
                    {{"amount", *better}}));
            }
        }
        if (slot == ClassSlot::ranger)
        {
            facts.push_back(i18n::text(
                "Adds its ranger level to the damage of each blow against the giant-class foes the game names."));
            facts.push_back(i18n::text("A party holds 3 rangers at most."));
        }
        if (slot == ClassSlot::monk)
        {
            facts.push_back(i18n::text(
                "Starts in the Order of the Crown and may later petition the Sword and the Rose at a training hall; each order has its own experience table, below."));
        }
        if (const auto needs = spell_level_needs_text(subject, slot); !needs.is_empty())
        {
            facts.push_back(needs);
        }
        result += String("[theme_emphasis]") + class_name(subject, slot) + "[/theme_emphasis]\n";
        for (const auto &fact : facts)
        {
            result += line(String::utf8("• ") + fact);
        }
        result += below;
    }
    result += line(strength_spell_text(subject));
    result += line(i18n::text(
        "Items: each item names the classes that may ready it. A multi-class character readies whatever any one of its classes may. Shops sell an item even to a character that cannot ready it."));
    result += item_kinds_text(subject);
    return result;
}

String slots_text(const SpellSlots &slots)
{
    auto last = slots.size();
    while (last > 0 && slots[last - 1] == 0)
    {
        --last;
    }
    Row counts;
    for (std::size_t at = 0; at < last; ++at)
    {
        counts.push_back(number(slots[at]));
    }
    return counts.empty() ? none() : joined(counts);
}

// One class level by level: the experience it needs, its THAC0, attacks and
// saving throws alone, and the spells a day of each list it casts from.
String level_table(const Subject &subject, ClassSlot slot, const Order &order)
{
    constexpr int shown_wisdom = 18, shown_intelligence = 18;
    const int top = highest_level(subject.race, slot, subject.highest_scores, subject.game);
    const auto slots_at = [&](int level)
    {
        return caster_slots(levels_of(slot, level), shown_wisdom, shown_intelligence,
                            subject.game, order.orders);
    };
    const auto casts = [&](SpellSlots CasterSlots::*list)
    {
        for (int level = 1; level <= top; ++level)
        {
            if (std::ranges::any_of(slots_at(level).*list,
                                    [](int count)
                                    {
                                        return count > 0;
                                    }))
            {
                return true;
            }
        }
        return false;
    };
    const std::array lists{std::pair{&CasterSlots::cleric, "Cleric spells a day"},
                           std::pair{&CasterSlots::druid, "Druid spells a day"},
                           std::pair{&CasterSlots::magic_user, "Magic-user spells a day"}};
    Row headers{i18n::text("Level"), i18n::text("Experience"), i18n::text("THAC0"),
                i18n::text("Melee attacks")};
    static constexpr std::array saves{
        N_("Paralysis, poison or death magic"), N_("Petrification or polymorph"),
        N_("Rod, staff or wand"), N_("Breath weapon"), N_("Spell")};
    for (const auto *save : saves)
    {
        headers.push_back(i18n::text(save));
    }
    std::vector<SpellSlots CasterSlots::*> cast_lists;
    for (const auto &[list, name] : lists)
    {
        if (casts(list))
        {
            cast_lists.push_back(list);
            headers.push_back(i18n::text(name));
        }
    }
    std::vector<Row> rows;
    for (int level = 1; level <= top; ++level)
    {
        const auto levels = levels_of(slot, level);
        const auto needed = level == 1
                                ? std::optional<int>{0}
                                : experience_for_level(slot, level, subject.game, order.orders);
        if (!needed)
        {
            break;
        }

        Row row{number(level), grouped(*needed), number(thac0(levels, subject.game)),
                attacks(melee_attack_rate(levels, subject.game))};
        for (const int save : saving_throws(levels, subject.game))
        {
            row.push_back(number(save));
        }
        const auto slots = slots_at(level);
        for (const auto list : cast_lists)
        {
            row.push_back(slots_text(slots.*list));
        }
        rows.push_back(std::move(row));
    }
    const auto name = class_name(subject, slot);
    String result = title(order.name.is_empty() ? name : name + String::utf8(" · ") + order.name);
    result += table(headers, rows);
    if (!cast_lists.empty())
    {
        result += line(i18n::format(
            "Spells a day are listed from the first spell level up, for a Wisdom of {wisdom} and an Intelligence of {intelligence}; lower scores give fewer.",
            {{"wisdom", shown_wisdom}, {"intelligence", shown_intelligence}}));
    }
    return result;
}

String thief_table(const Subject &subject)
{
    constexpr int shown_dexterity = 12;
    static constexpr std::array skills{
        N_("Pick pockets"),  N_("Open locks"),      N_("Find and remove traps"),
        N_("Move silently"), N_("Hide in shadows"), N_("Hear noise"),
        N_("Climb walls"),   N_("Read languages")};
    Row headers{i18n::text("Level")};
    for (const auto *skill : skills)
    {
        headers.push_back(i18n::text(skill));
    }
    std::vector<Row> rows;
    const int top =
        highest_level(subject.race, ClassSlot::thief, subject.highest_scores, subject.game);
    for (int level = 1; level <= top; ++level)
    {
        Row row{number(level)};
        for (const int chance : thief_skills(subject.race, level, shown_dexterity, subject.game))
        {
            row.push_back(number(chance) + "%");
        }
        rows.push_back(std::move(row));
    }
    return title(i18n::text("Thief skills")) + table(headers, rows) +
           line(i18n::format(
               "The chances are this race's, for a Dexterity of {dexterity}; Dexterity changes them.",
               {{"dexterity", shown_dexterity}}));
}

String levels_text(const Subject &subject)
{
    String result;
    if (subject.classes.size() > 1)
    {
        result += line(i18n::text(
            "Each table is one class alone. A multi-class character uses the best THAC0 and the best of each saving throw among its classes, and the most melee attacks any of its classes has at its level."));
    }
    for (const auto slot : subject.classes)
    {
        for (const auto &order : orders_of(slot, subject.game))
        {
            result += level_table(subject, slot, order);
        }
        if (slot == ClassSlot::thief)
        {
            result += thief_table(subject);
        }
    }
    return result;
}

// Every race's classes in the game, and the change of class.
String general_text(const CharacterRules &rules, const CharacterDraft &draft, GoldBoxGame game)
{
    const auto class_choices = rules.choices(CreationField::character_class);
    std::vector<Row> rows;
    for (const auto &race : rules.choices(CreationField::race))
    {
        auto of_race = draft;
        of_race.race = race.id;
        Row classes;
        for (const auto &choice : class_choices)
        {
            if (rules.allows(of_race, CreationField::character_class, choice.id))
            {
                classes.push_back(i18n::text(choice.label));
            }
        }
        rows.push_back({i18n::text(race.label), number(static_cast<int>(classes.size())),
                        joined(classes)});
    }
    String result = title(i18n::text("Classes and multi-classing"));
    result += line(i18n::text(
        "A multi-class character is two or three classes at once from its creation, written with a slash. It has the powers of every one of them, and its race decides which combinations it may take. The choice is made here and never changes."));
    result += table({i18n::text("Race"), i18n::text("Choices"), i18n::text("Classes")}, rows);
    result += line(
        humans_change_class(game)
            ? i18n::text(
                  "Change of class: a human of one class may change to another once, at a training hall, with 15 or more in each prime ability of its class, 17 or more in each prime ability of the new class and an alignment the new class allows. Its experience returns to 0 and it starts the new class at level 1; the old class's levels count again once the new class's level has passed them. No other race may change class.")
            : i18n::text("No character changes class in this game."));
    return result;
}

String page(const CharacterRules &rules, const CharacterDraft &draft,
            const std::map<unsigned, por::Equipment> *item_definitions,
            const std::vector<ItemKind> *item_kinds)
{
    const auto game = game_of(rules.identity());
    const auto race = creation_race(draft.race);
    const auto profession = creation_profession(draft.character_class);
    String result;
    if (race && profession && rules.allows(draft, CreationField::character_class,
                                           draft.character_class))
    {
        const auto limits = ability_limits(*race, gender_from_id(draft.gender), game);
        const auto start = new_character_facts(rules, draft);
        const Subject subject{rules,
                              game,
                              *race,
                              *profession,
                              classes_of(*profession),
                              rules.choices(CreationField::character_class),
                              start.lowest_scores,
                              limits.maximum,
                              limits.minimum[Ability::constitution],
                              limits.exceptional_strength_maximum,
                              item_definitions,
                              item_kinds};
        result += String("[theme_title]") +
                  label_of(subject.class_choices, draft.character_class) + "[/theme_title]\n";
        result += class_table(subject, start);
        result += start_text(subject, start);
        result += starting_spells_text(subject, draft);
        result += title(i18n::text("Hit Points"));
        result += hit_points_text(subject);
        result += title(i18n::text("Experience and training"));
        result += experience_text(subject);
        result += title(i18n::text("What the class does"));
        result += abilities_text(subject, draft);
        result += title(i18n::text("Level by level"));
        result += levels_text(subject);
    }
    return result + general_text(rules, draft, game);
}
} // namespace original_page

namespace srd_page
{
String armor_text(const srd5::ClassExample &example)
{
    Row armor;
    if (example.light_armor)
    {
        armor.push_back(i18n::text("Light armor"));
    }
    if (example.medium_armor)
    {
        armor.push_back(i18n::text("Medium armor"));
    }
    if (example.heavy_armor)
    {
        armor.push_back(i18n::text("Heavy armor"));
    }
    if (example.shields)
    {
        armor.push_back(i18n::text("Shields"));
    }
    return armor.empty() ? i18n::text("None") : joined(armor);
}

String weapons_text(const srd5::ClassExample &example)
{
    if (example.martial_weapons)
    {
        return i18n::text("Simple and Martial weapons");
    }
    if (example.light_martial_weapons && example.finesse_martial_weapons)
    {
        return i18n::text("Simple weapons, and Martial weapons that are Light or Finesse");
    }
    if (example.light_martial_weapons)
    {
        return i18n::text("Simple weapons, and Martial weapons that are Light");
    }
    return i18n::text("Simple weapons");
}

String choice_row(const TrainingChoiceGroup &group)
{
    Row options;
    for (const auto &option : group.options)
    {
        options.push_back(i18n::text(option.label));
    }
    return i18n::format("Choose {count}: {options}",
                        {{"count", static_cast<int>(group.count)}, {"options", joined(options)}});
}

String page(const CharacterRules &rules, const RulesModule &module, const CharacterDraft &draft)
{
    String result;
    const auto classes = rules.choices(CreationField::character_class);
    const auto chosen = std::ranges::find(classes, draft.character_class, &CreationChoice::id);
    if (chosen != classes.end())
    {
        const auto example = srd5::class_example(module, draft);
        const auto &sheet = example.first_level;
        const int die = sheet.hit_die;
        Row saves;
        for (const auto ability : all_abilities)
        {
            if (sheet.save_proficiencies[ability])
            {
                saves.push_back(ability_name(ability));
            }
        }
        std::vector<Row> rows{
            {i18n::text("To start in it"),
             i18n::format("Requires {requirements}",
                          {{"requirements",
                            i18n::requirements(rules.class_requirements(chosen->id))}})},
            {i18n::text("Hit Die"), String("d") + number(die)},
            {i18n::text("Hit Points at level 1"),
             i18n::format("{die} and the Constitution modifier", {{"die", die}})},
            {i18n::text("Hit Points at each later level"),
             i18n::format("{average} and the Constitution modifier, 1 at least",
                          {{"average", die / 2 + 1}})},
            {i18n::text("Saving throw proficiencies"), joined(saves)},
            {i18n::text("Armor training"), armor_text(example)},
            {i18n::text("Weapon training"), weapons_text(example)}};
        for (const auto &detail : srd5::sheet_details(sheet, example.creation))
        {
            if (detail.heading == "Features")
            {
                Row features;
                for (const auto &name : detail.names)
                {
                    features.push_back(i18n::text(name));
                }
                rows.push_back({i18n::text("Features at level 1"), joined(features)});
            }
        }
        for (const auto &group : rules.training_options(draft))
        {
            // The class's own choices; the species' and background's have
            // their steps.
            if (group.id.starts_with("class:"))
            {
                rows.push_back({i18n::text(group.label), choice_row(group)});
            }
        }
        if (const auto cantrips = rules.cantrip_options(draft); cantrips.count > 0)
        {
            rows.push_back({i18n::text("Cantrips"), choice_row(cantrips)});
        }
        result += String("[theme_title]") + i18n::text(chosen->label) + "[/theme_title]\n";
        result += line(i18n::text(chosen->description));
        result += title(i18n::text("At level 1")) + table({String(), String()}, rows);

        std::vector<Row> levels;
        for (std::size_t at = 0; at < example.later_levels.size(); ++at)
        {
            const auto &note = example.later_levels[at];
            auto brings = i18n::text(note.description);
            const auto feat = i18n::text("A feat or ability points.");
            if (note.feat && !brings.contains(feat))
            {
                brings += String("\n") + feat;
            }
            levels.push_back({number(static_cast<int>(at) + 2), brings});
        }
        result += title(i18n::text("Later levels"));
        result += table({i18n::text("Level"), i18n::text("What it brings")}, levels);
    }
    result += title(i18n::text("Starting and multiclassing"));
    result += line(i18n::text(
        "To start in a class, your scores must reach its minimums. Classes in gray do not qualify; go Back to change your scores or bonuses."));
    result += line(i18n::text(
        "Multiclassing: you start in one class. Each time you gain a level, you may take it in a new class instead, if you have 13 or more in that class's primary ability and in those of every class you already have. Your total level sets your experience needs and Proficiency Bonus. A new class brings its level-1 features and some of its training, but not its saving throws."));
    return result;
}
} // namespace srd_page
} // namespace

// The definitions a new character's equipment is copied from, when the game
// being made for gives equipment and its files can be read.
const std::map<unsigned, por::Equipment> *
CharacterCreationView::starting_item_definitions(const CharacterRules &rules) const
{
    const auto files = game_rules_files(application_settings(*this));
    if (files.game != original::game_of(rules.identity()))
    {
        return nullptr;
    }
    try
    {
        return original_starting_definitions(files);
    }
    catch (const std::exception &)
    {
        // Without them the page leaves the equipment out.
        return nullptr;
    }
}

const std::vector<original::ItemKind> *
CharacterCreationView::item_kinds(const CharacterRules &rules) const
{
    const auto files = game_rules_files(application_settings(*this));
    if (files.game != original::game_of(rules.identity()))
    {
        return nullptr;
    }
    try
    {
        return &original_item_kinds(files);
    }
    catch (const std::exception &)
    {
        // Without them the page leaves the kinds out.
        return nullptr;
    }
}

bool CharacterCreationView::explains_classes() const
{
    return creator_ && creator_->step() == CreationStep::character_class && !buck_rogers();
}

std::vector<CreationChoice> CharacterCreationView::listed_choices(CreationField field) const
{
    auto choices = creator_->rules().choices(field);
    if (field == CreationField::character_class && original_dnd())
    {
        // Only the classes open to the race: the list is as small as the race
        // with the most classes needs, so it has no room for the others.
        std::erase_if(choices,
                      [this](const CreationChoice &choice)
                      {
                          return !creator_->rules().allows(creator_->draft(),
                                                           CreationField::character_class,
                                                           choice.id);
                      });
    }
    return choices;
}

void CharacterCreationView::show_class_step()
{
    const auto &rules = creator_->rules();
    const auto &draft = creator_->draft();
    const auto classes = rules.choices(CreationField::character_class);
    // The most classes any race is offered, and every class name the list may
    // show: they size the list the same for every race.
    std::size_t most_choices = original_dnd() ? 0 : classes.size();
    PackedStringArray labels;
    for (const auto &choice : classes)
    {
        labels.push_back(i18n::text(choice.label));
    }
    if (original_dnd())
    {
        for (const auto &race : rules.choices(CreationField::race))
        {
            auto of_race = draft;
            of_race.race = race.id;
            const auto open = std::ranges::count_if(
                classes,
                [&](const CreationChoice &choice)
                {
                    return rules.allows(of_race, CreationField::character_class, choice.id);
                });
            most_choices = std::max(most_choices, static_cast<std::size_t>(open));
        }
    }
    required_node<Node>(*this, "ClassLayout")
        .call("show_classes", static_cast<std::int64_t>(most_choices), labels);
    required_node<RichTextLabel>(*this, "Description")
        .call("render", original_dnd()
                            ? original_page::page(rules, draft, starting_item_definitions(rules),
                                                  item_kinds(rules))
                            : srd_page::page(rules, campaign_->rule_module(), draft));
}
