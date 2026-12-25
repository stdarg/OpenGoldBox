#ifndef OPENGOLD_ORIGINAL_RULES_H
#define OPENGOLD_ORIGINAL_RULES_H
#include "opengold/character_rules.h"
#include "opengold/gold_box_game.h"
#include "opengold/random_state.h"
#include "opengold/rules.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

// The original Gold Box rules: AD&D 1st edition as Pool of Radiance applied
// them, and Curse of the Azure Bonds after it with its own tables where the
// two differ, each game named by the GoldBoxGame it is (docs/CAMPAIGN-GUIDE.md).
// The tables are the originals'; the code is OpenGoldBox's own.
namespace opengold::original
{
// In the original's order, which its scripts read as race codes 1 to 7.
enum class Race : unsigned
{
    dwarf,
    elf,
    gnome,
    half_elf,
    halfling,
    half_orc,
    human,
    silvanesti_elf,
    qualinesti_elf,
    krynn_half_elf,
    mountain_dwarf,
    hill_dwarf,
    kender,
    krynn_human,
    // The Buck Rogers games' races, in their record order 0 to 8: race 0 is
    // the monsters', and the last two are NPCs' and monsters' only.
    monster,
    terran,
    martian,
    venusian,
    mercurian,
    tinker,
    desert_runner,
    lunarian,
    lowlander
};

// Fantasy launchers have unlimited ammunition. Buck Rogers uses its own
// firearm and ship ordnance rules.
[[nodiscard]] constexpr bool unlimited_launcher_ammunition(GoldBoxGame game) noexcept
{
    return !is_buck_rogers(game);
}

// Each value is the gender byte OpenGoldBox writes into the original's
// records for its scripts. The originals themselves know only male and female.
enum class Gender : unsigned
{
    male,
    female,
    nonbinary
};

// The gender a creation choice's id names ("male", "female" or "nonbinary"),
// and the gender a character sheet shows ("Male", "Female" or "Nonbinary").
// Any other text is male.
[[nodiscard]] Gender gender_from_id(std::string_view id) noexcept;
[[nodiscard]] Gender gender_from_label(std::string_view label) noexcept;

// The possessive the original's texts print for a character: HIS, HER or THEIR.
[[nodiscard]] std::string_view possessive_pronoun(Gender gender) noexcept;

// The classes a character can hold levels in, in the original's order.
enum class ClassSlot : unsigned
{
    cleric,
    druid,
    fighter,
    paladin,
    ranger,
    magic_user,
    thief,
    monk
};

inline constexpr std::size_t class_slot_count = 8;

// What a character is at creation: a single class or a multi-class, the
// original's seventeen in its order.
enum class Profession : unsigned
{
    cleric,
    druid,
    fighter,
    paladin,
    ranger,
    magic_user,
    thief,
    monk,
    cleric_fighter,
    cleric_fighter_magic_user,
    cleric_ranger,
    cleric_magic_user,
    cleric_thief,
    fighter_magic_user,
    fighter_thief,
    fighter_magic_user_thief,
    magic_user_thief,
    knight,
    // The Buck Rogers games' careers, in their record order 1 to 6. No race
    // is offered the Scout.
    rocket_jock,
    medic,
    warrior,
    engineer,
    rogue,
    scout
};

enum class Alignment : unsigned
{
    lawful_good,
    lawful_neutral,
    lawful_evil,
    neutral_good,
    true_neutral,
    neutral_evil,
    chaotic_good,
    chaotic_neutral,
    chaotic_evil
};

// The saving throw categories, in AD&D order.
enum class Save : unsigned
{
    paralysis_poison_death,
    petrification_polymorph,
    rod_staff_wand,
    breath_weapon,
    spell
};

// A character's level in each class slot; 0 where it has none.
using ClassLevels = std::array<int, class_slot_count>;

[[nodiscard]] constexpr int &level_in(ClassLevels &levels, ClassSlot slot) noexcept
{
    return levels[static_cast<std::size_t>(slot)];
}

[[nodiscard]] constexpr int level_in(const ClassLevels &levels, ClassSlot slot) noexcept
{
    return levels[static_cast<std::size_t>(slot)];
}

// The levels a character's powers count by: its current classes', and a
// human's earlier class's too once its new class has passed the highest
// level it had at its change of class (classcal.pas, EarlierClassActive).
// Its earlier levels are 0 when it never changed class.
[[nodiscard]] ClassLevels active_class_levels(const ClassLevels &current,
                                              const ClassLevels &earlier, int level_at_change);
[[nodiscard]] ClassLevels active_class_levels(const rules::CharacterSheet::Original &numbers);

// The classes a profession holds levels in.
[[nodiscard]] std::span<const ClassSlot> classes_of(Profession profession);
// Whether a profession holds levels in a class.
[[nodiscard]] bool has_class(Profession profession, ClassSlot slot);
// A class's stable ID ("magic_user"), as sheets list the classes of their levels.
[[nodiscard]] std::string_view class_slot_id(ClassSlot slot) noexcept;
[[nodiscard]] std::string_view class_slot_id(ClassSlot slot, GoldBoxGame game) noexcept;
[[nodiscard]] unsigned record_race(Race race, GoldBoxGame game) noexcept;
[[nodiscard]] Race race_from_record(unsigned code, GoldBoxGame game) noexcept;

// Early Krynn's class suborders select genuinely different progressions.
struct KrynnOrders
{
    int deity{}, robe{}, knight{};
};

[[nodiscard]] std::optional<int> champions_experience_for_level(ClassSlot slot, int level,
                                                                KrynnOrders orders = {});
[[nodiscard]] std::array<int, 9> champions_spell_slots(ClassSlot slot, int level, int wisdom,
                                                       KrynnOrders orders);
void recalculate_champions_numbers(rules::CharacterSheet::Original &numbers,
                                   const rules::AbilityArray<int> &scores);
// Native spell numbers in knownSpellTable order for a zero-based level.
[[nodiscard]] std::span<const int> champions_mage_spells(int robe, std::size_t level);
[[nodiscard]] std::vector<int> champions_learning_spells(int robe, int highest_spell_level);
// A new character of the profession: level 1 in each of its classes.
[[nodiscard]] ClassLevels first_levels(Profession profession);
// The professions creation offers a race in the game, in its menu order:
// Curse adds the paladin and ranger.
[[nodiscard]] std::span<const Profession> professions_for(Race race, GoldBoxGame game);
[[nodiscard]] std::span<const Alignment> alignments_for(Profession profession);

// The lowest and highest score a race may have, with the exceptional
// Strength an 18 may carry. Gender changes none of them: every gender has the
// limits the originals gave a male. Exceptional Strength follows AD&D: 100
// (18/00) for every race but the halfling and the kender, which have none.
struct AbilityLimits
{
    rules::AbilityArray<int> minimum, maximum;
    int exceptional_strength_maximum{};
};

[[nodiscard]] AbilityLimits ability_limits(Race race, Gender gender);
[[nodiscard]] AbilityLimits ability_limits(Race race, Gender gender, GoldBoxGame game);
// What the race adds to each 3d6 roll. The original's creation never applied
// these (a bug, docs/CAMPAIGN-GUIDE.md); OpenGoldBox does.
[[nodiscard]] rules::AbilityArray<int> racial_adjustments(Race race);
// The classes a human may change to (Curse's and Gateway's classcal.pas,
// ChangeClass, from the party menu at a training hall): one that never
// changed, of 15 or more in each prime score of its class, may take another
// class its race allows whose prime scores are each 17 or more and whose
// alignments include its own. None in the other games, or for anyone else.
[[nodiscard]] std::vector<ClassSlot> class_change_options(const rules::CharacterSheet &sheet);
// Whether the character is one who may change class at all: a human that
// never changed, in a game with the change of class.
[[nodiscard]] bool changes_class(const rules::CharacterSheet &sheet);
[[nodiscard]] bool changes_class(const rules::CharacterSheet &sheet,
                                 const rules::VitalState &state);
[[nodiscard]] std::string_view class_slot_label(ClassSlot slot) noexcept;

// DOS Add Character counts positive current ranger levels in occupied positions,
// including companions and multiclass rangers. Pool has no such admission test.
[[nodiscard]] bool ranger_party_full(const rules::CharacterSheet &candidate,
                                     std::span<const rules::CharacterSheet *const> active);

// The class whose player characters lead NPC allies as a fight begins: the
// paladin in Pools of Darkness, Treasures of the Savage Frontier and
// Unlimited Adventures, the knight (ClassSlot::monk) in Death Knights and
// Dark Queen of Krynn. None in the other games, whose NPCs are never led.
[[nodiscard]] std::optional<ClassSlot> leading_class(GoldBoxGame game) noexcept;

// The chance in percent that a leader hands one NPC ally to the player as a
// fight begins (cbtacts.pas UseLeadership, cbaction.c can_lead): its class's
// part and Charisma's, 5 for each point above 13. The leader takes the ally
// when the chance is above a d100.
struct LeadershipChance
{
    int base{}, charisma_bonus{};

    [[nodiscard]] int total() const noexcept
    {
        return base + charisma_bonus;
    }
};

// A paladin leads by its level (20, 40, then 80 from level 3), a knight by its
// order (20, 40, 80 for orders 1 to 3). None for a character of no level in
// the leading class, a knight outside the three orders (whose odds the
// originals leave unset), or a game without leadership.
[[nodiscard]] std::optional<LeadershipChance>
leadership_chance(GoldBoxGame game, int leading_class_level, int knight_order, int charisma);
// How much of its share of a won fight's coins an NPC takes, in percent, by
// the party leader's Charisma: 130 at 3, 100 from 9 to 13 and 50 from 19,
// AD&D's loyalty base for that Charisma taken from 100. The originals let
// only Pool of Radiance's and Gateway's NPCs take a share, by their records
// alone (postcbt.pas, NpcTreasureShare); here every AD&D game's NPCs take one
// and Charisma scales it (the owner, 2026-12-20).
[[nodiscard]] int npc_share_percent(int leader_charisma) noexcept;
// The change of class to `slot`, for the party to keep
// (CampaignParty::keep_class_change): its experience goes to 0, its class's
// level is kept as its earlier level, and it is a level 1 of the new class.
[[nodiscard]] rules::AdvancementChoice class_change(ClassSlot slot);
// Pools of Darkness asks a Charisma of 6 of every class besides.
[[nodiscard]] rules::AbilityArray<int>
class_minimums(Profession profession, GoldBoxGame game = GoldBoxGame::pool_of_radiance);

// How age changes a character's ability scores, chosen for each game.
enum class Aging : unsigned
{
    // Age changes nothing.
    off,
    // As the original: the starting age changes the scores once, at creation.
    original,
    // AD&D's age table, with the young adult's +1 Constitution the original
    // left out; the scores change again as the character grows older.
    add
};

inline constexpr Aging default_aging = Aging::original;

// The aging rule's name as saves keep it ("off", "original" or "add"), and the
// rule a name stands for.
[[nodiscard]] std::string_view aging_name(Aging aging) noexcept;
[[nodiscard]] std::optional<Aging> aging_named(std::string_view name) noexcept;

enum class AgeCategory : unsigned
{
    young_adult,
    mature,
    middle_aged,
    old,
    venerable
};

[[nodiscard]] AgeCategory age_category(Race race, int age, GoldBoxGame game);
// What reaching this age has done to each ability under the aging rule; each
// category's changes add to those before it.
[[nodiscard]] rules::AbilityArray<int> age_changes(Aging aging, Race race, int age,
                                                   GoldBoxGame game);

// Whose Constitution bonus a training after the first level adds. Saves keep
// the dice of each training, not its Hit Points, so one saved under an earlier
// rule is replayed by it.
enum class ConstitutionAward
{
    // The original games' (training_hit_points).
    original,
    // Unlimited Adventures between the other two: every class held, but as the
    // original when a class trained is past its Hit Dice.
    kit_fixed_levels,
    // The earliest saves of Curse, Gateway and Unlimited Adventures: every
    // class held, past its Hit Dice too.
    every_class_held
};

// A character as rolled at creation, before it is named. Its scores are
// worked out from these rolls for the game's aging rule (ability_scores).
struct RolledCharacter
{
    // Each ability's best of six 3d6 rolls with the racial adjustment, before
    // age and the race's and class's limits.
    rules::AbilityArray<int> rolls;
    // The d100 that becomes exceptional Strength on a fighter's 18.
    int strength_percentile{};
    int starting_age{};
    // Each class's first-level Hit Die, in classes_of order: in Pool of
    // Radiance at least two thirds of the die, in Curse the better of two rolls.
    std::array<int, 3> first_level_hit_dice{};
    int gold{};
    // Curse's character starts trained up to its starting experience: the
    // Hit Die of each class (classes_of order) at each level from 2 to the
    // highest that experience reaches (starting_reach), rolled at creation.
    // A zero in a UA design marks a fixed gain for which no die was rolled.
    std::vector<int> training_hit_dice;
    // Earlier Dark Queen creation rolls used a different cleric die and deity table.
    bool legacy_dark_queen_creation{};
    // The bonus the starting training adds; not the original's in an Unlimited
    // Adventures character saved before.
    ConstitutionAward training_award{ConstitutionAward::original};
};

// Rolls a new character as the game's creation does, the racial adjustments
// included: its abilities, its age, its Hit Dice and its starting gold.
[[nodiscard]] RolledCharacter roll_character(Race race, Profession profession, GoldBoxGame game,
                                             RandomState &random);
// The same with `experience` for each class, as a game that sets it does (an
// Unlimited Adventures design's game record).
[[nodiscard]] RolledCharacter roll_character(Race race, Profession profession, GoldBoxGame game,
                                             int experience, RandomState &random,
                                             KrynnOrders orders = {});

// The experience a new character starts with: none in Pool of Radiance;
// 25,000 in Curse, shared among a multi-class character's classes.
[[nodiscard]] int starting_experience(Profession profession, GoldBoxGame game);
// The highest level of a class the starting experience reaches by the table.
[[nodiscard]] int starting_reach(ClassSlot slot, Profession profession, GoldBoxGame game);
// The same with `experience` for each class.
[[nodiscard]] int starting_reach(ClassSlot slot, int experience, GoldBoxGame game);
// The platinum a new character starts with besides its gold: Curse's 300.
[[nodiscard]] int starting_platinum(GoldBoxGame game);

// One item of a new character's starting equipment: a definition of the
// game's (its ITEM0, numbered from 1), how many of it (none
// keeps the definition's count), and whether the character readies it.
struct StartingItem
{
    unsigned definition{};
    std::optional<int> count;
    bool readied{};

    bool operator==(const StartingItem &) const = default;
};

// The items a new character of these levels starts with, by its class
// family (Pools of Darkness's and Treasures' CreateStartingItems): fighters,
// paladins and rangers first, then thieves, then clerics, then the rest.
// None in the games that give none at creation.
[[nodiscard]] std::vector<StartingItem> starting_items(const ClassLevels &levels, GoldBoxGame game);
// Native Dark Queen equipment also depends on race and profession.
[[nodiscard]] std::vector<StartingItem> starting_items(const rules::CharacterSheet &sheet);
// A native Dark Queen spell byte that fits a white/red magic-user scroll.
[[nodiscard]] bool dark_queen_scroll_spell(int native, unsigned robe) noexcept;

// A new character trained to its starting experience at creation (Curse's
// SilentTrainPlayer): every class that can rises, training after training,
// each training's Hit Points rolled at creation, and a magic-user learns the
// game's spell of each level it reaches.
struct StartingTraining
{
    ClassLevels levels{};
    int hit_points{}, rolled_hit_points{};
    std::vector<int> learned_spells;
};

[[nodiscard]] StartingTraining starting_training(Race race, Profession profession,
                                                 const rules::AbilityArray<int> &scores,
                                                 const RolledCharacter &rolled, GoldBoxGame game);
// The same with `experience` for each class.
[[nodiscard]] StartingTraining starting_training(Race race, Profession profession,
                                                 const rules::AbilityArray<int> &scores,
                                                 const RolledCharacter &rolled, GoldBoxGame game,
                                                 int experience, KrynnOrders orders = {});

// The character's scores at its current age. At its starting age each
// ability is changed for age, kept within the race's limits and raised to the
// class's minimums, as the original's creation does. Under AD&D aging, the
// changes of each older age group follow, keeping the score between 3 and the
// race's maximum.
[[nodiscard]] rules::AbilityArray<int>
ability_scores(Race race, Gender gender, Profession profession, const RolledCharacter &rolled,
               Aging aging, int current_age, GoldBoxGame game = GoldBoxGame::pool_of_radiance);
// 1 to 100 (18/00) for a character with fighter, paladin or ranger levels (or
// a Krynn knight) and a Strength of 18, up to the race's limit; otherwise 0.
[[nodiscard]] int exceptional_strength(Race race, Gender gender, Profession profession,
                                       const RolledCharacter &rolled, int strength,
                                       GoldBoxGame game = GoldBoxGame::pool_of_radiance);
// First-level Hit Points: the class dice with the Constitution bonus, divided
// among a multi-class character's classes (Secret divides the two apart).
[[nodiscard]] int first_level_hit_points(Profession profession, const RolledCharacter &rolled,
                                         int constitution,
                                         GoldBoxGame game = GoldBoxGame::pool_of_radiance,
                                         KrynnOrders orders = {});
// What first level adds to the Hit Points rolled (the original's hpRolled):
// the class dice divided among the classes, with no Constitution bonus.
[[nodiscard]] int first_level_rolled_hit_points(Profession profession,
                                                const RolledCharacter &rolled);

// A new character's age (chargen.pas): its race's and class's dice, a
// multi-class one the most its cleric's, magic-user's or fighter's allow.
// Gateway gives a half-elf ranger 26+3d8 and Pools of Darkness 22; Curse and
// Secret have no row for one, and a half-elf fighter's stands in (docs/CAMPAIGN-GUIDE.md, Bugs).
[[nodiscard]] int starting_age(Race race, Profession profession, RandomState &random,
                               GoldBoxGame game = GoldBoxGame::pool_of_radiance);

// The dice behind that age: `base` years and `count` dice of `sides`. A
// multi-class character's dice are not rolled: it takes the most they allow.
struct StartingAgeDice
{
    int base{}, count{}, sides{};
    bool rolled{true};

    [[nodiscard]] constexpr int youngest() const noexcept
    {
        return base + count * (rolled ? 1 : sides);
    }

    [[nodiscard]] constexpr int oldest() const noexcept
    {
        return base + count * sides;
    }
};

[[nodiscard]] StartingAgeDice starting_age_dice(Race race, Profession profession,
                                                GoldBoxGame game = GoldBoxGame::pool_of_radiance);
// The Hit Points every level of every class adds for this Constitution, before
// a multi-class character's total is divided among its classes (ConHpBonus).
// Curse and Secret give fighters, paladins and rangers more from 17 up;
// Curse doubles a first-level ranger's, and Secret counts each class's first
// level dice.
[[nodiscard]] int constitution_hit_point_bonus(Profession profession, int constitution,
                                               GoldBoxGame game = GoldBoxGame::pool_of_radiance,
                                               bool first_level = false);
// Each class's share of that bonus at a level past the first, in classes_of
// order: the Hit Point adjustment a character sheet lists for each class.
// They add up to constitution_hit_point_bonus without first_level.
[[nodiscard]] std::vector<int>
constitution_hit_point_adjustments(Profession profession, int constitution,
                                   GoldBoxGame game = GoldBoxGame::pool_of_radiance);

// How many points better (or, below zero, worse) Dexterity makes Armor Class.
// It is lost against an attack from behind.
[[nodiscard]] int dexterity_armor_class_bonus(int dexterity) noexcept;
// What Dexterity adds to a missile's to-hit roll and to initiative.
[[nodiscard]] int dexterity_missile_bonus(int dexterity) noexcept;

enum class ThiefSkill : unsigned
{
    pick_pockets,
    open_locks,
    find_remove_traps,
    move_silently,
    hide_in_shadows,
    hear_noise,
    climb_walls,
    read_languages
};

// The readied item that makes a thief better (classcal.pas, RecalcThiefSkills,
// in Curse, Gateway and Champions): Gloves of Thievery (special byte 8Bh) or
// Gauntlets of Dexterity (82h).
enum class ThiefSkillItem
{
    none,
    gloves_of_thievery,
    gauntlets_of_dexterity
};

// A thief's chance in percent for each skill, by its thief level, race and
// Dexterity. Dexterity below 9 counts as 9 and above 19 as 19, the ends of
// the original's table; no chance falls below 0. Gloves of Thievery pick
// pockets as at level 5 at least and open locks as at level 7 at least,
// and a thief past those levels gets 5 more at them; from level 7 the 5
// carries on to every other skill too, as the original's left-over sum did.
// Gauntlets of Dexterity make a thief below level 4 one of level 4, and give
// one of level 4 or more 10 more at every skill.
[[nodiscard]] std::array<int, 8> thief_skills(Race race, int thief_level, int dexterity,
                                              GoldBoxGame game = GoldBoxGame::pool_of_radiance,
                                              ThiefSkillItem item = ThiefSkillItem::none);

// What the race adds to each thief skill's chance, in ThiefSkill order.
[[nodiscard]] std::array<int, 8> thief_race_adjustments_of(Race race);

[[nodiscard]] constexpr int skill_chance(const std::array<int, 8> &skills,
                                         ThiefSkill skill) noexcept
{
    return skills[static_cast<std::size_t>(skill)];
}

// The best THAC0 of the character's classes at their levels in the game.
[[nodiscard]] int thac0(const ClassLevels &levels, GoldBoxGame game);
// The roll each saving throw needs: the best of the character's classes.
[[nodiscard]] std::array<int, 5> saving_throws(const ClassLevels &levels, GoldBoxGame game);

[[nodiscard]] constexpr int saving_throw(const std::array<int, 5> &throws, Save save) noexcept
{
    return throws[static_cast<std::size_t>(save)];
}

// The experience a class needs to reach a level, or nothing when the class
// cannot reach it in this game.
[[nodiscard]] std::optional<int> experience_for_level(ClassSlot slot, int level, GoldBoxGame game);
// The highest level a race may reach in a class for its Strength (and in
// Curse a magic-user's for its Intelligence), or nothing when only the
// experience table limits it.
[[nodiscard]] std::optional<int> racial_level_limit(Race race, ClassSlot slot,
                                                    const rules::AbilityArray<int> &scores,
                                                    GoldBoxGame game);
// Training (chargen.pas, TrainingMenu): the classes a character with this
// much experience trains in at once, each whose next level's experience it
// has and that its race's limit and the experience table let rise; in class
// slot order, empty when none can.
[[nodiscard]] std::vector<ClassSlot> classes_ready_to_train(Race race, const ClassLevels &levels,
                                                            const rules::AbilityArray<int> &scores,
                                                            int experience, GoldBoxGame game);
// The experience a character keeps after training from these levels: just
// short of the level after next of a class that was ready to train, when it
// had that much (the most such class allows). Pools of Darkness, Treasures
// and Unlimited Adventures leave a character of several classes more, for the
// class that needs the most. Training never takes two levels at once.
[[nodiscard]] int experience_after_training(const ClassLevels &levels,
                                            std::span<const ClassSlot> ready, int experience,
                                            GoldBoxGame game);
// The trained classes' Hit Dice, rolled, for these levels after training: in
// Pool of Radiance each class's dice; in Curse the better of two rolls of one
// die, or a fixed amount at the levels past a class's Hit Dice.
[[nodiscard]] int roll_training_hit_dice(const ClassLevels &trained_levels,
                                         std::span<const ClassSlot> trained, GoldBoxGame game,
                                         RandomState &random);
// What training adds to the Hit Points: the roll and the Constitution bonus
// of all the profession's classes, divided among them, at least 1. From
// Secret on, the bonus is only the trained classes' (at these levels after
// training), divided apart from the roll. After Pool of Radiance a class past
// its Hit Dice adds none.
[[nodiscard]] int training_hit_points(Profession profession, int rolled, int constitution,
                                      GoldBoxGame game, const ClassLevels &trained_levels,
                                      std::span<const ClassSlot> trained,
                                      ConstitutionAward award = ConstitutionAward::original);
// What training adds to the Hit Points rolled: the roll divided among the
// classes, at least 1 (chargen.pas, TrainingMenu).
[[nodiscard]] int training_rolled_hit_points(Profession profession, int rolled);
// What Restoration adds to the Hit Points rolled with a level of a class
// (magic.pas, SpellRestoration): the Hit Points it gives back, less the
// class's Constitution bonus divided among the classes ever drained while the
// level is one whose Hit Die is rolled.
[[nodiscard]] int restored_rolled_hit_points(ClassSlot slot, int restored_level, int hit_points,
                                             int constitution, int drained_classes,
                                             GoldBoxGame game);
// The maximum Hit Points a character a temple raised loses (temple.pas,
// RaiseDead), reckoned with the Constitution it is left with: what its
// maximum holds above its rolled Hit Points, divided by its Constitution's
// bonus summed over its class levels when that is not 0; nothing below a
// Constitution of 14, nor at 17 or more without fighter levels.
[[nodiscard]] int raised_hit_point_loss(const ClassLevels &levels, int constitution, int hit_points,
                                        int rolled_hit_points);
// Modify Character (each game's chargen.pas, ModifyCharacterMenu; the kit's
// modify.c): a new character's scores and Hit Points, changed a step at a
// time within its race's, class's and Hit Dice's limits
// (docs/CAMPAIGN-GUIDE.md, Modify Character).

// What Modify changes: the six scores, exceptional Strength (1 to 100, on a
// Strength of 18) and the maximum Hit Points.
struct ModifiedNumbers
{
    rules::AbilityArray<int> scores{};
    int exceptional_strength{};
    int hit_points{};

    bool operator==(const ModifiedNumbers &) const = default;
};

// The character whose numbers Modify changes.
struct ModifiedCharacter
{
    Race race{};
    Gender gender{};
    Profession profession{};
    ClassLevels levels{};
    KrynnOrders orders{};
};

// Whether the game's Modify still takes a character with this much
// experience: one its game's creation gave it, for one, two or three classes
// (none in Pool of Radiance; from Curse to Gateway none as well). An
// Unlimited Adventures design starts its characters with `design_start`.
[[nodiscard]] bool modify_allowed(int experience, GoldBoxGame game, int design_start = 0);
// The lowest and highest Hit Points Modify gives a character of these levels
// and this Constitution (HpMinimum and HpMaximum; Pools of Darkness's,
// Treasures' and the kit's HpMaximum and HitPointCap).
[[nodiscard]] int modify_hit_point_minimum(const ModifiedCharacter &character, int constitution,
                                           GoldBoxGame game);
[[nodiscard]] int modify_hit_point_maximum(const ModifiedCharacter &character, int constitution,
                                           GoldBoxGame game);
// The numbers with one row lowered or raised a step: a score within its
// race's limits and, lowered, its class's minimum; Strength's exceptional
// percentage first, a point at a time, for a fighter (from Curse on a
// paladin or ranger too) at its race's 18; a Constitution's change keeping
// the Hit Points within their new limits.
[[nodiscard]] ModifiedNumbers modify_step(const ModifiedNumbers &numbers,
                                          const ModifiedCharacter &character, rules::ModifyRow row,
                                          rules::ModifyStep step, GoldBoxGame game);
// The Hit Points rolled (hpRolled) a modified character keeps: in Pool of
// Radiance its dice's, `rolled_before`; from Curse on its maximum less its
// Constitution's share of it, as Keep works it out.
[[nodiscard]] int modified_rolled_hit_points(const ModifiedCharacter &character, int constitution,
                                             int hit_points, int rolled_before, GoldBoxGame game);

// A character's share of an award of experience (postcbt.pas,
// AwardExperience): a single-class cleric, fighter, magic-user or thief
// with its prime ability above 15 earns a tenth more; a two-class character
// half and a three-class character a third.
[[nodiscard]] int experience_share(Profession profession, const rules::AbilityArray<int> &scores,
                                   int award, GoldBoxGame game = GoldBoxGame::pool_of_radiance);

// Whether a single-class character's experience bonus rests on `ability`,
// one of its prime abilities: with every other score at 18, dropping it to 3
// loses the bonus. A multi-class character's never does.
[[nodiscard]] bool experience_bonus_ability(Profession profession, rules::Ability ability,
                                            GoldBoxGame game);

// The spells a character knows (chargen.pas, CreateCharacterMenu): a cleric
// every cleric spell of a level it has slots for, and so a paladin from level
// 9; a ranger from level 8 every druid spell of a level it has slots for, and
// in Secret every magic-user spell too (Curse's ranger learns those only from
// scrolls); a magic-user the four it starts with (Detect Magic, Read Magic,
// Sleep, and Shield in Pool of Radiance or Enlarge in Curse) and those it
// learned since (`learned`), in the spell table's order.
[[nodiscard]] std::vector<int> known_spells(const ClassLevels &levels, int wisdom,
                                            std::span<const int> learned, GoldBoxGame game);

using SpellSlots = std::array<int, 9>;

// Spell slots of levels 1 to 9 for a cleric or magic-user level, with the
// cleric's Wisdom bonus; zeros for other classes. Only Secret reaches sixth-
// and seventh-level spells, and Pools of Darkness's magic-users eighth- and
// ninth-level ones, only with the Wisdom or Intelligence for them.
[[nodiscard]] SpellSlots spell_slots(ClassSlot slot, int level, int wisdom, int intelligence = 9,
                                     GoldBoxGame game = GoldBoxGame::pool_of_radiance);

// A character's slots by the list its spells come from (classcal.pas,
// RecalcSpellSlots): a cleric's and a magic-user's, with a paladin's cleric
// slots from level 9 and a ranger's druid slots (spell levels 1 to 3) and
// magic-user slots (1 and 2) from level 8, in Curse and Secret.
struct CasterSlots
{
    SpellSlots cleric{}, druid{}, magic_user{};
};

[[nodiscard]] CasterSlots caster_slots(const ClassLevels &levels, int wisdom, int intelligence,
                                       GoldBoxGame game);

// Combat (docs/CAMPAIGN-GUIDE.md, plan step 4).

// Strength on the original's 0 to 30 scale its tables use: up to 17 as it is,
// 18 by its exceptional percentage as 18 (none) to 23 (18/00), and 19 to 25
// as 24 to 30.
[[nodiscard]] int strength_scale(int strength, int exceptional_strength) noexcept;

// Strength as an effect keeps it (fxengine.pas, StrengthModifier): 18 with its
// exceptional Strength as 1 to 101, any other Strength as 100 more; and back.
[[nodiscard]] int strength_code(int strength, int exceptional_strength) noexcept;
// Whether one Strength is greater than another, 18/01 to 18/00 between 18 and 19.
[[nodiscard]] bool stronger_than(int strength, int exceptional_strength, int other_strength,
                                 int other_exceptional_strength) noexcept;
[[nodiscard]] std::pair<int, int> strength_of_code(int code) noexcept;
// What Enlarge gives at a caster level (magic.pas, SpellEnlarge): 18/00,
// 18/01, 18/51, 18/76, 18/91 and 18/00 at levels 1 to 6; Curse and the games
// after it go on to 19, 20, 21 and 22 at levels 7 to 10.
[[nodiscard]] std::pair<int, int> enlarged_strength(int caster_level, GoldBoxGame game) noexcept;
// The die the Strength spell adds (SpellStrength): a d8 for any fighter type
// (fighter, paladin, ranger or Krynn knight, also in a multi-class), a d6 for
// a cleric or thief, else a d4.
[[nodiscard]] int strength_spell_die(const ClassLevels &levels, GoldBoxGame game) noexcept;
// The Strength the Strength spell gives for the roll: above 18 a fighter type's
// turns into 10 points of exceptional Strength a point, to 18/00, and anyone
// else's stops at 18.
[[nodiscard]] std::pair<int, int> strengthened(int strength, int exceptional_strength,
                                               const ClassLevels &levels, GoldBoxGame game,
                                               int rolled) noexcept;
// What Strength adds to a weapon's to-hit roll and damage, for a weapon that
// takes Strength.
[[nodiscard]] int strength_to_hit_bonus(int strength, int exceptional_strength) noexcept;
[[nodiscard]] int strength_damage_bonus(int strength, int exceptional_strength) noexcept;
// Pool, charhlp.pas: the first name word identifies a Bag of Holding.
inline constexpr std::uint8_t holding_word = 186;

[[nodiscard]] constexpr std::uint64_t bag_of_holding_load(std::uint64_t total,
                                                          std::uint64_t readied) noexcept
{
    constexpr std::uint64_t allowance = 5000; // native coins of weight
    return total > readied + allowance ? total - allowance : readied;
}

// How many coins' weight Strength lets a creature carry before it slows
// (charhlp.pas, WeightAllowance); below zero for a weak one.
[[nodiscard]] int weight_allowance(int strength, int exceptional_strength) noexcept;
// A creature's movement in readied body armor of this weight, in coins: its
// own up to 150, else 9 up to 399 and 6 above; armor with any plus, even a
// cursed one's, adds 3 to a movement of 9 or less (charhlp.pas,
// ArmorMoveAdjust; hero.c, armor_move). Every AD&D Gold Box game has it (the
// owner, 2026-12-19). Unlike the originals, it never exceeds the creature's
// own movement (the owner, 2026-12-20).
[[nodiscard]] int armored_movement(int own_movement, int armor_weight, bool magic_armor) noexcept;
// A creature's movement under this load, in coins' weight: up to 512 over its
// allowance changes nothing, then 9, 6 to 1,024 over and 3 beyond. A load only
// slows, and is weighed after the armor (charhlp.pas, EncumbranceAdjust).
[[nodiscard]] int encumbered_movement(int movement, int load, int allowance) noexcept;
// The attacks a rate per two rounds gives this round: an odd round, as the
// original counts them, rounds a half attack up and an even round down.
[[nodiscard]] int attacks_this_round(int rate_per_two_rounds, int round) noexcept;
[[nodiscard]] int minimum_attack_roll(int thac0, int armor_class, int modifier) noexcept;
// Whether a d20 roll hits: 1 always misses, 20 always hits, and otherwise the
// roll with its modifier must reach THAC0 minus the target's Armor Class.
[[nodiscard]] bool attack_hits(int natural_roll, int thac0, int armor_class, int modifier) noexcept;
// A hit's damage from its dice and modifier. The original summed them in a
// byte, so a total below zero wrapped to more than 250; it is 0 here
// (docs/PROJECT-REFERENCE.md, the user, 2026-11-12).
[[nodiscard]] int hit_damage(int dice_total, int modifier) noexcept;

// The game's difficulty levels, easiest first, as its settings order them.
enum class DifficultyLevel : unsigned
{
    easy,
    normal,
    hard,
    nightmare,
    infernal
};

// Whether a game's LOAD MONSTER scales its hostile monsters' Hit Points by its
// level setting (Secret's, Gateway's, Pools of Darkness's and Treasures' eclvm.pas).
[[nodiscard]] bool scales_monster_hit_points(GoldBoxGame game) noexcept;

// The percent of their Hit Points those games give their monsters at a level:
// a quarter for each of the original's levels above Novice and two more
// (its (level + 2) / 4, the original's Squire to Champion as Easy to
// Nightmare), and Infernal twice the Hit Points, two levels past Champion.
[[nodiscard]] unsigned game_hit_points_percent(DifficultyLevel level) noexcept;

// What a shop asks for an item worth `value` at the price scale a script
// saved in cell 7F6Dh (shop.pas, ItemPrice): the value, 1 when it has none,
// times the scale over 16; the value itself at scale 0. The Buck Rogers
// games take any scale.
[[nodiscard]] std::uint32_t scaled_shop_price(std::uint32_t value, std::uint8_t scale) noexcept;
} // namespace opengold::original
#endif
