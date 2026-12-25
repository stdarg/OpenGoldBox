#ifndef OPENGOLD_CHARACTER_RULES_H
#define OPENGOLD_CHARACTER_RULES_H
#include "opengold/rules.h"
#include "opengold/message.h"
#include <array>
#include <optional>
#include <cstdint>
#include <span>
#include <map>
#include <stdexcept>

namespace opengold::rules
{
enum class CreationField
{
    race,
    gender,
    character_class,
    alignment,
    background
};

struct AbilityRoll
{
    std::array<int, 4> dice{};
    unsigned discarded{};
    [[nodiscard]] int total() const;

    bool operator==(const AbilityRoll &) const = default;
};

struct ScoreAdjustment
{
    std::string label;
    AbilityArray<int> bonuses{};
};

// Derived from creation and advancement choices, with stable source identity.
// Labels are presentation only; acquisition level distinguishes repeated grants.
struct AbilityAdjustment
{
    std::string source_id, label;
    unsigned level{};
    AbilityArray<int> bonuses{};
    Message label_message;

    bool operator==(const AbilityAdjustment &) const = default;
};

// Stable rules IDs, never translated labels. A source and acquisition level
// identify an entitlement; choices retain the selections made for that grant.
struct FeatureGrant
{
    std::string id, source_id;
    unsigned level{};
    std::map<std::string, std::string> choices;

    bool operator==(const FeatureGrant &) const = default;
};

struct SkillTraining
{
    std::string id, label;
    Ability ability{};
    int bonus{};
    bool proficient{}, expertise{};
    std::vector<FeatureGrant> sources;

    bool operator==(const SkillTraining &) const = default;
};

struct TrainingEntry
{
    std::string id, label;
    std::vector<FeatureGrant> sources;

    bool operator==(const TrainingEntry &) const = default;
};

struct TrainingProfile
{
    bool complete{};
    std::vector<SkillTraining> skills;
    std::vector<TrainingEntry> masteries;

    bool operator==(const TrainingProfile &) const = default;
};

struct AbilityCheckModifier
{
    int ability_modifier{}, proficiency{}, total{};
    bool expertise{};
    std::vector<FeatureGrant> sources;
    bool advantage{};    // All sourced advantage.
    bool disadvantage{}; // Independent of advantage; both cancel on a roll.
};

struct ClassRequirements
{
    std::vector<Ability> abilities;
    bool any{};
    int minimum{13};
    std::string description;
};

struct CharacterDraft
{
    std::string race, gender, character_class, alignment, background, name;
    std::vector<std::string> target_classes; // Future intentions, not acquired class levels.
    std::array<AbilityRoll, 6> rolls{};
    // Each assigned ability owns a unique result; 6 means not yet assigned.
    AbilityArray<unsigned> assignment{0, 1, 2, 3, 4, 5};
    unsigned adjustment{};
    bool rolled{};
    TrainingChoices training;
    // Missing means the historical creation preset. An explicit empty choice
    // means no cantrips selected yet, never an instruction to refill the preset.
    std::optional<std::vector<std::string>> cantrips;
    std::optional<SpellChoices> spells;
    // What a module's creation rolled that the fields above do not hold, in
    // the module's own encoding: the original rules keep each ability's roll,
    // the starting age, the first Hit Dice and the gold here. SRD stores only
    // optional creation point changes here, preserving the assigned dice.
    std::string rules_data;
};

struct CharacterSheet
{
    Identity identity;
    std::string name, race, gender, character_class, alignment, background;
    AbilityArray<int> base{}, bonuses{}, scores{},
        modifiers{}; // bonuses is the sum of all sources.
    int level{1}, hit_die{}, hit_points{};
    std::string hp_explanation;
    AbilityArray<int> saving_throws{};
    AbilityArray<bool> save_proficiencies{};
    std::string racial_modifiers, class_modifiers, background_modifiers;
    // Derived presentation messages; not character identity or save-file keys.
    std::vector<Message> hp_messages, racial_messages, class_messages, background_messages;
    std::vector<FeatureGrant> grants;
    TrainingProfile training;
    std::vector<std::string> prepared_spells;
    // Constitution modifier after each attained level, rebuilt from choices.
    // Keeps minimum-one HP gains separate from retroactive modifier changes.
    std::vector<int> hit_point_modifiers;
    std::vector<AbilityAdjustment> ability_adjustments;

    // What a sheet under the original rules (AD&D 1st edition) shows that an
    // SRD sheet has no place for; empty under the SRD.
    struct Original
    {
        // Levels by the original's class slots: cleric, druid, fighter,
        // paladin, ranger, magic-user, thief, monk.
        std::array<int, 8> class_levels{};
        int thac0{20};
        // Paralysis/poison/death, petrification/polymorph, rod/staff/wand,
        // breath weapon, spell.
        std::array<int, 5> saving_throws{};
        int exceptional_strength{}, age{}, gold{};
        // Whether its scores follow its age as the age changes after
        // creation (AD&D aging); otherwise only its starting age counts.
        bool aging_changes_scores{};
        // What a new character starts with besides its gold: Curse's 25,000
        // experience and 300 platinum; none in Pool of Radiance.
        int experience{}, platinum{};
        // Levels and Hit Points drained and not yet given back by training or
        // Restoration (the original's drainedLevels and drainedHps).
        int drained_levels{}, drained_hit_points{};
        // Native exact drain receipts rebuild these retained pre-drain values.
        // Zero preserves the behavior of histories written before those
        // receipts.
        unsigned native_previous_experience{};
        int native_previous_max_hit_points{};
        // The level each class had before a drain first lowered it, which
        // Restoration gives back up to (the original's peakClassLevels); 0
        // for a class never drained. Rebuilt with the drains it replays.
        std::array<int, 8> peak_class_levels{};
        // A human's levels before its change of class (the original's
        // oldClassLevels), by the same slots, and the highest level it had
        // then (levelAtChange); none for one that never changed class.
        std::array<int, 8> earlier_class_levels{};
        int level_at_class_change{};
        // The Hit Points its dice gave, without its Constitution's bonus (the
        // original's hpRolled), which Raise Dead's loss is reckoned from.
        int rolled_hit_points{};
        // The race, class and alignment by the original's numbers
        // (original::Race, original::Profession and original::Alignment).
        int race{}, profession{}, alignment{};
        // Rebuilt from the creation draft or preserved import/raw record.
        // Slot seven is a Solamnic knight in the Krynn games.
        int deity{}, robe_order{}, knight_order{};
        // Krynn moons and day counters, rebuilt from chronological rules history.
        std::uint64_t krynn_calendar_days{};
        std::array<int, 3> krynn_moon_phases{2, 2, 2}, krynn_moon_counters{};
        std::array<int, 9> deity_spell_slots{};
        // Percent chances, empty for a character without thief levels.
        std::array<int, 8> thief_skills{};
        // Spell slots of levels 1 to 9, by the list the spells come from.
        std::array<int, 9> cleric_slots{}, druid_slots{}, magic_user_slots{};
        // The spells it knows, by the original's numbers (original::spell).
        std::vector<int> known_spells;
        // A readied item prevents Stone to Flesh; derived when a spell selects its target.
        bool blocks_stone_to_flesh{};
        // The game's own record of the character, whole, where a game keeps
        // its characters as their records (the Buck Rogers games'); empty
        // for the others.
        std::string game_record;
        // Starting condition counters for a newly created AD&D character.
        std::string starting_resources;

        bool operator==(const Original &) const = default;
    };

    std::optional<Original> original;
    // The class taken at each level, by stable ID: the first is the starting
    // class (character_class names it), and a multiclass character's later
    // levels may name others (MULTI-1). One entry per level.
    std::vector<std::string> level_classes;

    // Whole-value equality, so a result worked out from a sheet can be kept and
    // found again by the sheet itself.
    bool operator==(const CharacterSheet &) const = default;
};

// Whether a draft must already be named: a finished character must be, a draft
// still being created need not be. Named rather than a bool so a call site says
// which (Effective C++ Item 18).
enum class NameRequirement
{
    optional,
    required
};

// How a module's creation makes ability scores: the SRD's six totals the
// player assigns, or the original's roll of each ability in place, which the
// player rerolls until keeping one.
enum class AbilityGeneration
{
    assigned_totals,
    rolled_in_place
};

// A row of the original games' Modify Character screen: an ability score, in
// the order of Ability, the Buck Rogers games' seventh, Tech, or the Hit
// Points. No save holds a row.
enum class ModifyRow : unsigned
{
    strength,
    dexterity,
    constitution,
    intelligence,
    wisdom,
    charisma,
    tech,
    hit_points
};

enum class ModifyStep
{
    lower,
    raise
};

// The pages of a creation rolled in place besides the race, class, roll,
// combat icon and sheet: an alignment and a portrait in every game but the
// Buck Rogers ones, which have a skill screen and a Warrior's weapon
// specializations instead.
struct InPlacePages
{
    bool alignment{true}, portrait{true}, skills{};
    // How many weapon specializations the new character chooses, and how
    // many of them its record has.
    int specializations{}, chosen_specializations{};
};

// Creation is a separate optional capability: campaign and Godot code do not
// embed edition-specific tables, rolling policies, or HP arithmetic.
// Every operation is pure, so a module that omits one fails to compile
// instead of failing in play (Effective C++ Item 34).
class CharacterRules
{
  public:
    virtual ~CharacterRules() = default;
    [[nodiscard]] virtual Identity identity() const = 0;
    // The setting a game chose for these rules when it began, which its saves
    // keep: the original rules' aging; empty for rules without one.
    [[nodiscard]] virtual std::string game_setting() const = 0;
    // A character as an original record holds it (an NPC who joins the party),
    // its bytes in its game's layout; none for rules that do not play the
    // original's records.
    [[nodiscard]] virtual std::optional<CharacterDraft>
    record_draft(std::span<const std::uint8_t> record) const = 0;

    // A character brought from the game before this one in the series (Curse's
    // Add Character from Pool of Radiance) as these rules take it in, with the
    // experience it had; none for rules that take none.
    [[nodiscard]] virtual std::optional<CharacterDraft> imported_draft(const CharacterSheet &from,
                                                                       unsigned experience) const
    {
        (void)from;
        (void)experience;
        return std::nullopt;
    }

    // The original games' Modify Character (docs/CAMPAIGN-GUIDE.md): whether
    // a character made from this draft, with this much experience, may still
    // have its scores and Hit Points changed. Never under rules without it,
    // such as the SRD's.
    [[nodiscard]] virtual bool modifiable(const CharacterDraft &draft, unsigned experience) const
    {
        (void)draft;
        (void)experience;
        return false;
    }

    // The draft with one row of Modify Character lowered or raised a step,
    // within the limits of its race, class and Hit Dice; the draft unchanged
    // at a limit.
    [[nodiscard]] virtual CharacterDraft modified(const CharacterDraft &draft, ModifyRow row,
                                                  ModifyStep step) const
    {
        (void)draft;
        (void)row;
        (void)step;
        throw std::logic_error("These rules have no Modify Character");
    }

    // The rows Modify Character shows for the draft, in the screen's order:
    // the six abilities and the Hit Points, unless the rules have more.
    [[nodiscard]] virtual std::vector<ModifyRow> modify_rows(const CharacterDraft &draft) const
    {
        (void)draft;
        return {ModifyRow::strength,     ModifyRow::dexterity, ModifyRow::constitution,
                ModifyRow::intelligence, ModifyRow::wisdom,    ModifyRow::charisma,
                ModifyRow::hit_points};
    }

    // Whether Modify Character also changes the name, as it does from Curse on.
    [[nodiscard]] virtual bool modify_renames() const
    {
        return false;
    }

    // Whether creation offers Modify on the roll, before the character is
    // finished, as Unlimited Adventures does; every game offers it on its
    // party menu.
    [[nodiscard]] virtual bool modify_while_made() const
    {
        return false;
    }

    // What a creation rolled in place asks besides its race, class and roll
    // (the original's pages): the Buck Rogers games ask no alignment and have
    // no portraits, but a skill screen, a Warrior's weapon specializations
    // and a body icon, which change the character's record.
    [[nodiscard]] virtual InPlacePages in_place_pages(const CharacterDraft &draft) const
    {
        (void)draft;
        return {};
    }

    // The draft named `name`: the name, and where the draft holds its game's
    // record (the Buck Rogers games') the record's name too. Throws for a
    // name the record cannot hold.
    [[nodiscard]] virtual CharacterDraft renamed(const CharacterDraft &draft,
                                                 std::string name) const
    {
        auto named_draft = draft;
        named_draft.name = std::move(name);
        return named_draft;
    }

    [[nodiscard]] virtual std::vector<CreationChoice> choices(CreationField field) const = 0;
    [[nodiscard]] virtual std::vector<ScoreAdjustment>
    adjustments(std::string_view background) const = 0;
    [[nodiscard]] virtual std::array<AbilityRoll, 6> roll(RandomState &random_state) const = 0;
    [[nodiscard]] virtual AbilityGeneration ability_generation() const = 0;

    // Apply net creation points to the unadjusted roll. Rebuilding from that
    // roll makes a refund exact even when the last step hit a percentile cap.
    [[nodiscard]] virtual std::optional<CharacterDraft>
    allocate_points(const CharacterDraft &roll, const AbilityArray<int> &points) const = 0;

    // The creation points each ability's net steps cost, negative for points
    // given back: a point a step, unless the rules price a step higher (the
    // original's exceptional Strength above 18/70 costs two).
    [[nodiscard]] virtual AbilityArray<int> point_costs(const CharacterDraft &roll,
                                                        const AbilityArray<int> &steps) const
    {
        (void)roll;
        return steps;
    }

    // Rules decide which choices invalidate numbers rolled at creation.
    [[nodiscard]] virtual bool choices_require_reroll(const CharacterDraft &before,
                                                      const CharacterDraft &after) const
    {
        return before.race != after.race || before.character_class != after.character_class;
    }

    // Rolls a rolled_in_place draft's abilities, with what the rules roll
    // alongside them, replacing any earlier roll. The draft's race and class
    // must be chosen first, since they set the limits. Assigned-total rules
    // roll with roll() instead.
    virtual void roll_in_place(CharacterDraft &draft, RandomState &random_state) const = 0;

    // A rolled_in_place draft's six rolls, Strength first, made `rolls`: a
    // hand-made character's fixed scores (data/default_parties), after the
    // race's adjustment and before age and the race's and class's limits.
    // Rules that assign totals take a hand-made character's in the draft's
    // rolls instead.
    virtual void set_rolled_scores(CharacterDraft &draft, const AbilityArray<int> &rolls) const
    {
        (void)draft;
        (void)rolls;
        throw std::logic_error("These rules assign rolled totals; set the draft's rolls");
    }

    // Whether the draft's earlier choices allow this one: the original limits
    // classes by race and alignments by class. The SRD allows every choice.
    [[nodiscard]] virtual bool allows(const CharacterDraft &draft, CreationField field,
                                      std::string_view id) const = 0;
    [[nodiscard]] virtual std::optional<int> ability_score(const CharacterDraft &draft,
                                                           Ability ability) const = 0;

    [[nodiscard]] virtual std::array<Ability, 6> preset_ability_priority(std::string_view,
                                                                         unsigned) const = 0;
    [[nodiscard]] virtual ClassRequirements class_requirements(std::string_view id) const = 0;
    [[nodiscard]] virtual CharacterSheet evaluate(const CharacterDraft &draft,
                                                  NameRequirement name) const = 0;
    [[nodiscard]] virtual std::vector<TrainingChoiceGroup>
    training_options(const CharacterDraft &) const = 0;
    [[nodiscard]] virtual SpellChoiceOptions spell_choice_options(const CharacterDraft &) const = 0;
    [[nodiscard]] virtual TrainingChoiceGroup cantrip_options(const CharacterDraft &) const = 0;
    // An empty skill is a plain ability check. No default: an override cannot
    // redefine one (Effective C++ Item 37).
    [[nodiscard]] virtual AbilityCheckModifier
    ability_check(const CharacterSheet &, Ability ability, std::string_view skill) const = 0;

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    CharacterRules() = default;
    CharacterRules(const CharacterRules &) = default;
    CharacterRules(CharacterRules &&) = default;
    CharacterRules &operator=(const CharacterRules &) = default;
    CharacterRules &operator=(CharacterRules &&) = default;
};

// Whether the draft's scores meet a class's requirements, and which target
// scores the chosen class leaves unmet. They need only the public interface,
// so they are not members (Effective C++ Item 23).
[[nodiscard]] bool class_eligible(const CharacterRules &rules, const CharacterDraft &draft,
                                  std::string_view id);
[[nodiscard]] AbilityArray<bool> unmet_targets(const CharacterRules &rules,
                                               const CharacterDraft &draft);
} // namespace opengold::rules
#endif
