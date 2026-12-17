#ifndef OPENGOLD_SHEET_DISPLAY_H
#define OPENGOLD_SHEET_DISPLAY_H
#include "opengold/message.h"
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

// What a character sheet shows of the numbers a rules module works out, part
// by part: how the Armor Class adds up, what the readied attack's THAC0 is
// made of, each weapon's attack, the saving throws, how far each class is
// from its next level, and the spells memorized. Read-only: each answer is
// what the module's fights and halls already use, so a sheet never works a
// number out for itself. Only rules whose sheets show these offer them
// (RulesModule::sheet_display).
namespace opengold::rules
{
struct CharacterSheet;
struct VitalState;

// An Armor Class that falls as it gets better, and what makes it up. The
// armor's is its own Armor Class (10 with none); every other part is what it
// adds to that, so a part below 0 helps. The parts sum to `armor_class`,
// which is the character profile's.
struct ArmorClassParts
{
    int armor{};
    // The body armor and the shield among the gear given, by position.
    std::optional<std::size_t> armor_item, shield_item;
    int shield{}, dexterity{}, ring{}, other_items{};
    int armor_class{};
};

// Where a part of a to-hit or damage bonus comes from.
enum class AttackBonusSource
{
    strength,
    dexterity,
    enchantment,
    ammunition,
    race_weapon_skill, // An elf's with swords and bows.
    kender_hoopak
};

// One named part: how much it adds to the attack roll or to the damage.
struct AttackBonus
{
    AttackBonusSource source{};
    int amount{};
};

struct DamageDice
{
    int count{}, sides{}, modifier{};
};

// The attack a character makes with a set of gear readied: with its weapon,
// or with none. `thac0` is the fight's; `hit_bonuses` sum to what it is
// better than `base_thac0` by, and `damage_bonuses` to `damage_bonus`, which
// both dice's modifiers hold already.
struct AttackDisplay
{
    // The weapon among the gear given, by position; none for bare hands.
    std::optional<std::size_t> weapon;
    int base_thac0{}, thac0{};
    std::vector<AttackBonus> hit_bonuses, damage_bonuses;
    int damage_bonus{};
    // 2 is one attack a round, 3 three in two rounds, 4 two a round. A
    // weapon with a missile to shoot or throw attacks at its rate of fire,
    // in melee too, as the fight has it.
    int attacks_per_two_rounds{};
    DamageDice small_medium, large;
    // A weapon that only shoots or is only thrown, such as a bow or a dart.
    bool missile_only{};
    // How far it reaches, in the fight's squares; none for a melee weapon.
    std::optional<int> range;
};

// The saving throws in the order a sheet lists them, which is not the order
// a sheet stores them in.
enum class SavingThrow
{
    paralysis_poison_death,
    rod_staff_wand,
    petrification_polymorph,
    breath_weapon,
    spell
};

// Where a part of a saving throw's bonus comes from.
enum class SaveBonusSource
{
    constitution, // A hardy race's Constitution.
    items,        // What the items readied add.
    conditions,   // Lasting conditions, such as Shield or blindness.
    moon          // The moon of a Krynn mage's robe.
};

// One named part: how much it adds to the saving throw's die.
struct SaveBonus
{
    SaveBonusSource source{};
    int amount{};
};

// One saving throw: the number its classes and levels give, what the
// character's race, readied items and lasting conditions add to the die
// whatever the harm (above 0 helps), and the lowest natural d20 that saves.
// `sources` sum to `roll_bonus`. A bonus against one kind of harm only, such
// as Barkskin's against what is not magic, is in neither.
struct SavingThrowDisplay
{
    SavingThrow kind{};
    int base{}, roll_bonus{}, target{};
    std::vector<SaveBonus> sources;
};

// Why a class gains no level now.
enum class AdvancementState
{
    needs_experience,
    ready,       // It has the next level's experience and may train.
    race_limit,  // Its race goes no higher in the class.
    order_limit, // Its knightly order goes no higher; a higher order may.
    game_cap,    // The game goes no higher in the class.
    table_end,   // The class has no further level.
    // A dual-class human's earlier class, which gains no more: dormant until
    // the new class passes its level, and counting again after that.
    earlier_class_dormant,
    earlier_class_counting
};

struct AdvancementRow
{
    std::string class_id;
    Message label;
    int level{};
    AdvancementState state{};
    // The experience the next level asks, where the class has a next level.
    std::optional<unsigned> next_level_experience;
    // What is still missing of it; 0 when ready.
    std::optional<unsigned> experience_needed;
};

// A thief's chances, in percent: pick pockets, open locks, find and remove
// traps, move silently, hide in shadows, hear noise, climb walls, read
// languages.
using ThiefSkillDisplay = std::array<int, 8>;

struct MemorizedSpell
{
    std::string id;
    Message name;
    int copies{};
};

// One spell level a caster has slots for: the spells memorized and not yet
// cast, and how many of its slots they fill. Level 0 is a Krynn cleric's
// deity's gifts, which have slots of their own.
struct SpellLevelDisplay
{
    int level{};
    int used{}, capacity{};
    std::vector<MemorizedSpell> spells;
};

// One list of spells, such as a magic-user's, with the levels it can cast.
struct SpellListDisplay
{
    std::string class_id;
    Message label;
    std::vector<SpellLevelDisplay> levels;
    // Spells the caster may memorize beyond its slots, at any of the levels:
    // what the moon of a Krynn mage's robe allows now.
    int bonus_spells{};
};

class SheetDisplayRules
{
  public:
    virtual ~SheetDisplayRules() = default;

    // `gear` is the keys of what the character has readied, as
    // character_profile takes them.
    [[nodiscard]] virtual ArmorClassParts
    armor_class_parts(const CharacterSheet &sheet, std::span<const std::string> gear) const = 0;
    [[nodiscard]] virtual AttackDisplay attack_display(const CharacterSheet &sheet,
                                                       std::span<const std::string> gear) const = 0;
    // Squares a round in a fight: as the gear's weight leaves it, with what
    // the gear and the character's lasting conditions do to it.
    [[nodiscard]] virtual int movement(const CharacterSheet &sheet,
                                       std::span<const std::string> gear,
                                       const VitalState &state) const = 0;
    [[nodiscard]] virtual std::array<SavingThrowDisplay, 5>
    saving_throws(const CharacterSheet &sheet, std::span<const std::string> gear,
                  const VitalState &state) const = 0;
    // One row for each class the character has levels in, its earlier class
    // too, in the rules' own order.
    [[nodiscard]] virtual std::vector<AdvancementRow> advancement(const CharacterSheet &sheet,
                                                                  unsigned experience) const = 0;
    // None for a character with no thief's skills.
    [[nodiscard]] virtual std::optional<ThiefSkillDisplay>
    thief_skills(const CharacterSheet &sheet, std::span<const std::string> gear) const = 0;
    // `memorized` is one spell ID for each copy still to cast. A list or a
    // level the character cannot cast is left out.
    [[nodiscard]] virtual std::vector<SpellListDisplay>
    spell_lists(const CharacterSheet &sheet, std::span<const std::string> gear,
                std::span<const std::string> memorized) const = 0;

  protected:
    SheetDisplayRules() = default;
    SheetDisplayRules(const SheetDisplayRules &) = default;
    SheetDisplayRules(SheetDisplayRules &&) = default;
    SheetDisplayRules &operator=(const SheetDisplayRules &) = default;
    SheetDisplayRules &operator=(SheetDisplayRules &&) = default;
};
} // namespace opengold::rules
#endif
