#pragma once

#include "opengold/character_rules.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "opengold/pool_radiance.h"
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The numbers behind a class under the original rules, as the engine's own
// tables and rolls hold them: what the Class step of character creation
// tells the player. Creation, training and fights read the same functions.
namespace opengold::original
{
struct DiceRoll
{
    int count{}, sides{};

    friend bool operator==(const DiceRoll &, const DiceRoll &) = default;
};

// A class's Hit Dice at its first level. Pool of Radiance rolls them once and
// keeps at least `least`; every later game rolls them twice and keeps the
// better roll.
struct FirstLevelHitDice
{
    DiceRoll dice;
    bool better_of_two{};
    int least{};
};

[[nodiscard]] FirstLevelHitDice first_level_hit_dice(ClassSlot slot, GoldBoxGame game,
                                                     KrynnOrders orders = {});

// A class's Hit Dice at each level it trains for. From `fixed_from_level` on
// (0: never) no die is rolled and the level brings `fixed_amount` Hit Points.
struct TrainingHitDice
{
    DiceRoll dice;
    bool better_of_two{};
    int fixed_from_level{};
    int fixed_amount{};
};

[[nodiscard]] TrainingHitDice training_hit_dice(ClassSlot slot, GoldBoxGame game);

// The money a new character of the profession starts with: the dice of each
// class that rolls any, their total times `multiplier`, divided by the number
// of classes when `averaged`, with `bonus_percent` of it added; kept as
// platinum when `dice_are_platinum`, else as gold. `platinum` comes besides.
struct StartingMoney
{
    std::vector<DiceRoll> dice;
    int multiplier{1};
    bool averaged{};
    int bonus_percent{};
    bool dice_are_platinum{};
    int platinum{};
};

[[nodiscard]] StartingMoney starting_money(Profession profession, GoldBoxGame game);
// Those dice, rolled in class order.
[[nodiscard]] int roll_starting_money(const StartingMoney &money, std::size_t class_count,
                                      RandomState &random);

// A character's melee attacks in two rounds by its class levels: 2 is one a
// round, 3 three in two rounds, 4 two a round.
[[nodiscard]] int melee_attack_rate(const ClassLevels &levels, GoldBoxGame game);

// The highest level a character of the race reaches in the class with these
// scores: the least of its race's limit, the game's cap on the class and the
// end of the class's experience table.
[[nodiscard]] int highest_level(Race race, ClassSlot slot, const rules::AbilityArray<int> &scores,
                                GoldBoxGame game);

// The level a game stops a class at whatever the race (Gateway's and
// Treasures' caps); none in the other games.
[[nodiscard]] std::optional<int> class_level_cap(ClassSlot slot, GoldBoxGame game);

// A class's experience table and spell slots by its Krynn order: a cleric's
// deity (good, 1 to 4, or neutral), a magic-user's robe (1 White, 2 Red) and
// a knight's order (1 Crown, 2 Sword, 3 Rose). The other games have no
// orders, and theirs are experience_for_level's and caster_slots'.
[[nodiscard]] std::optional<int> experience_for_level(ClassSlot slot, int level, GoldBoxGame game,
                                                      KrynnOrders orders);
[[nodiscard]] CasterSlots caster_slots(const ClassLevels &levels, int wisdom, int intelligence,
                                       GoldBoxGame game, KrynnOrders orders);

// The race and the class a creation draft names by ID; nothing for an ID
// creation does not know.
[[nodiscard]] std::optional<Race> creation_race(std::string_view id);
[[nodiscard]] std::optional<Profession> creation_profession(std::string_view id);

// Whether the game lets a human change class (class_change_options).
[[nodiscard]] bool humans_change_class(GoldBoxGame game) noexcept;
// Whether a multi-class character trains one class a visit to a hall; in the
// other games it trains every class that is ready at once.
[[nodiscard]] bool trains_one_class_a_visit(GoldBoxGame game) noexcept;
// Whether a human in body armor cannot cast a magic-user's spell in a fight
// (a ranger above level 8 excepted). Armor never bars another race, or a
// spell cast in camp. Who reads scrolls is another rule, which every game
// but Pool of Radiance keeps, Dark Queen and Unlimited Adventures too
// (scroll_read_chance, scroll_entry_usable).
[[nodiscard]] bool armor_bars_human_magic(GoldBoxGame game) noexcept;

// Who turns undead in the game's fights: clerics, and paladins from a level
// (0: never), who turn as a cleric two levels lower.
struct TurningUndead
{
    bool clerics{};
    int paladins_from_level{};

    friend bool operator==(const TurningUndead &, const TurningUndead &) = default;
};

[[nodiscard]] TurningUndead turning_undead(GoldBoxGame game) noexcept;
// What a thief's backstab multiplies its damage by at a thief level.
[[nodiscard]] int backstab_multiple(int thief_level, GoldBoxGame game) noexcept;

// How a game's fights take a thief's backstab: what it adds to the foe's
// Armor Class from behind, and whether the foe must fill one square only and
// stand next to the thief.
struct BackstabRules
{
    int armor_class_penalty{};
    bool one_square_foe{};
    bool adjacent_foe{};

    friend bool operator==(const BackstabRules &, const BackstabRules &) = default;
};

[[nodiscard]] BackstabRules backstab_rules(GoldBoxGame game) noexcept;
// Whether the class's levels let a character sweep: strike once each of the
// level-0 foes next to it, as many as those levels, when they outnumber its
// attacks.
[[nodiscard]] bool sweeps(ClassSlot slot, GoldBoxGame game) noexcept;
// How many times a week a paladin of the level cures disease.
[[nodiscard]] int paladin_cures_a_week(int paladin_level, GoldBoxGame game) noexcept;
// Whether the class levels give a character Protection from Evil in every
// fight, as an effect that never ends: a paladin's, in every game.
[[nodiscard]] bool protected_from_evil(const ClassLevels &levels) noexcept;
// How much better each saving throw of the class is than a fighter's at the
// same level, when that is one number at every level from 1 to `highest`
// and for every saving throw; nothing when it varies.
[[nodiscard]] std::optional<int> saves_better_than_fighter(ClassSlot slot, int highest,
                                                           GoldBoxGame game);

// The least casting score at which a class of the level has spells a day of a
// spell level: Wisdom for cleric and druid spells, Intelligence for
// magic-user spells. Only the spell levels that need more than `least_wisdom`
// or `least_intelligence` are listed, lowest spell level first.
struct SpellLevelNeed
{
    int spell_level{}, score{};

    friend bool operator==(const SpellLevelNeed &, const SpellLevelNeed &) = default;
};

struct SpellLevelNeeds
{
    std::vector<SpellLevelNeed> cleric, druid, magic_user;
};

[[nodiscard]] SpellLevelNeeds spell_level_needs(ClassSlot slot, int level, int least_wisdom,
                                                int least_intelligence, GoldBoxGame game,
                                                KrynnOrders orders = {});

// What the phase of a Krynn magic-user's robe moon does: how many more
// magic-user spells it memorizes, what it adds to its caster level and what
// it adds to its saving throws.
struct MoonPhaseEffects
{
    int extra_spells{}, caster_level{}, saving_throws{};

    friend bool operator==(const MoonPhaseEffects &, const MoonPhaseEffects &) = default;
};

// A Krynn robe's moon (1 White, Solinari; 2 Red, Lunitari): how many days
// each phase lasts, what each phase does (new, waxing, full, waning, in that
// order), the magic-user level from which a phase's caster level counts in
// full (below it, a phase that raises the caster level raises nothing), and
// whether the extra spells go only to spell levels it has spells a day for.
struct RobeMoon
{
    int days_a_phase{};
    std::array<MoonPhaseEffects, 4> phases{};
    int raised_caster_level_from{};
    bool extra_spells_need_slots{};
};

[[nodiscard]] RobeMoon robe_moon(int robe, GoldBoxGame game);

// What a Krynn deity (1 to 7) gives its cleric of the race: the spells it
// grants, as their numbers, how many of them the cleric memorizes a day, and
// how much better its THAC0 is.
struct DeityGifts
{
    std::vector<int> spells;
    int a_day{}, thac0_better{};

    friend bool operator==(const DeityGifts &, const DeityGifts &) = default;
};

[[nodiscard]] DeityGifts deity_gifts(int deity, Race race);

struct Range
{
    int least{}, most{};

    friend bool operator==(const Range &, const Range &) = default;
};

// What creation gives a new character of the draft's race and class, over
// every alignment (and Krynn deity) the class may take and the lowest and the
// highest rolls: the alignments by ID, each class's level, the experience, the
// platinum and the lowest each score can be, and the equipment the game
// gives it (starting_items). Made by the rules' own creation, so it holds
// whatever the game or an adventure's design sets.
struct NewCharacterFacts
{
    std::vector<std::string> alignments;
    std::array<Range, class_slot_count> levels{};
    Range experience, platinum;
    rules::AbilityArray<int> lowest_scores{};
    std::vector<StartingItem> starting_items;
};

[[nodiscard]] NewCharacterFacts new_character_facts(const rules::CharacterRules &rules,
                                                    rules::CharacterDraft draft);

// The spells a new character of the draft's race and class knows, by the
// rules' own creation: one group for each set of alignments (and Krynn
// deities) that start it with the same spells, with the robe and deity of
// the group. Each spell is known from the least Intelligence (a magic-user
// spell) or Wisdom (a cleric or druid spell) given; the least the class may
// have when that is all it needs. `chosen` is how many spells of each spell
// level (from the first) it chooses at creation besides, at its best scores.
// A deity's gifts are not among them (deity_gifts).
struct StartingSpell
{
    int number{}, least_score{};

    friend bool operator==(const StartingSpell &, const StartingSpell &) = default;
};

struct StartingSpells
{
    std::vector<std::string> alignments;
    KrynnOrders orders;
    std::vector<StartingSpell> spells;
    std::vector<int> chosen;
};

[[nodiscard]] std::vector<StartingSpells> starting_spells(const rules::CharacterRules &rules,
                                                          rules::CharacterDraft draft);
// Where a kind of item the Class page names goes when it is readied: the
// places of the ITEMS rows from the hand (0) to the ring (9), or the game's
// scrolls.
enum class ItemPlace
{
    weapon,
    shield,
    body_armor,
    gauntlets,
    helm,
    girdle,
    robe,
    cloak,
    boots,
    ring,
    scroll
};

// A kind of item the game's items come in: its name, as the game shows its
// items of the kind before they are identified, the name they take once
// identified, and its item type with the type's ITEMS row.
struct ItemKind
{
    std::string name;
    std::string known_name;
    std::uint8_t type{};
    por::ItemTemplate base;
    ItemPlace place{};
};

// Whether a character of these classes, race and Krynn robe order (0 for
// none) may ready an item of the kind, by the game's ready check
// (class_refusal): its classes' item bits, a hoopak's kender and, for a
// Krynn magic-user's scroll marked with the order `scroll_order`, one of
// that order (or, from Death Knights on, a thief of level 10).
[[nodiscard]] bool readies(const ItemKind &kind, const ClassLevels &levels, Race race,
                           GoldBoxGame game, int robe_order = 0, int scroll_order = 1);
// The spells a scroll kind holds: a magic-user's or a cleric's, by the class
// of the two whose characters its ITEMS row lets ready it; nothing for one
// both or neither may (a bundle of scrolls).
[[nodiscard]] std::optional<SpellClass> scroll_spells(const ItemKind &kind, GoldBoxGame game);

// How a character of these classes, all of one level, casts the spells of
// a scroll it holds: from which level it casts them (scroll_read_chance
// above 0, scroll_entry_usable), how often a spell then works, and the
// least Intelligence (a magic-user's spells) or Wisdom (a cleric's) it
// needs, 0 for none. Nothing when it never casts them.
struct ScrollReading
{
    int from_level{};
    unsigned chance{};
    int least_score{};

    friend bool operator==(const ScrollReading &, const ScrollReading &) = default;
};

[[nodiscard]] std::optional<ScrollReading> scroll_reading(SpellClass spells,
                                                          std::span<const ClassSlot> classes,
                                                          Race race, GoldBoxGame game);

// Whether the reader reads a scroll worn in `place` before it is identified:
// a cleric a scroll of the cleric's place (12), in the games that keep the
// cleric's scrolls there (OriginalModule::reveals_scroll).
[[nodiscard]] bool reads_unidentified_scroll(unsigned place,
                                             const por::CharacterRecord &reader) noexcept;
// The same for a new character of these classes and race and a scroll of
// the kind.
[[nodiscard]] bool reads_unidentified_scroll(const ItemKind &kind,
                                             std::span<const ClassSlot> classes, Race race,
                                             GoldBoxGame game);
} // namespace opengold::original

#error "Intentional compile probe for issue 964"
