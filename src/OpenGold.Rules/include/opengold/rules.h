#ifndef OPENGOLD_RULES_H
#define OPENGOLD_RULES_H
// One header on purpose. RulesModule is the interface class that keeps rule
// sets apart from their callers (Effective C++ Item 31), and it needs both the
// combat and the character types, so splitting them would spare only about 10
// of the 106 files that include this one (measured 2026-10-10).
#include "opengold/message.h"
#include "opengold/random_state.h"
#include <chrono>
#include <compare>
#include <functional>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace opengold::rules
{
struct CharacterSheet;
class SheetDisplayRules;
struct AbilityCheckModifier;
struct FeatureGrant;

// The six abilities, in the order of a sheet's score arrays, named so an
// ability cannot be confused with a score, a count or an array position
// (Effective C++ Item 18).
enum class Ability : unsigned
{
    strength,
    dexterity,
    constitution,
    intelligence,
    wisdom,
    charisma
};

// The position of an ability in a sheet's six-element arrays.
[[nodiscard]] constexpr std::size_t ability_index(Ability ability) noexcept
{
    return static_cast<std::size_t>(ability);
}

// Every ability, in order, for loops that need to know which one they are on.
inline constexpr std::array<Ability, 6> all_abilities{Ability::strength,     Ability::dexterity,
                                                      Ability::constitution, Ability::intelligence,
                                                      Ability::wisdom,       Ability::charisma};

// One value per ability, reachable only by naming the Ability, so code such
// as scores[2] cannot silently mean Constitution (Effective C++ Item 18).
// Iteration still visits the abilities in order, as saves write them.
template <class T> class AbilityArray
{
  public:
    constexpr AbilityArray() = default;

    constexpr AbilityArray(T strength, T dexterity, T constitution, T intelligence, T wisdom,
                           T charisma)
        : values_{std::move(strength),     std::move(dexterity), std::move(constitution),
                  std::move(intelligence), std::move(wisdom),    std::move(charisma)}
    {
    }

    [[nodiscard]] constexpr T &operator[](Ability ability)
    {
        return values_[ability_index(ability)];
    }

    [[nodiscard]] constexpr const T &operator[](Ability ability) const
    {
        return values_[ability_index(ability)];
    }

    [[nodiscard]] constexpr auto begin() noexcept
    {
        return values_.begin();
    }

    [[nodiscard]] constexpr auto end() noexcept
    {
        return values_.end();
    }

    [[nodiscard]] constexpr auto begin() const noexcept
    {
        return values_.begin();
    }

    [[nodiscard]] constexpr auto end() const noexcept
    {
        return values_.end();
    }

    [[nodiscard]] static constexpr std::size_t size() noexcept
    {
        return 6;
    }

    bool operator==(const AbilityArray &) const = default;

  private:
    std::array<T, 6> values_{};
};

struct CreationChoice
{
    std::string id, label, description;
};

using TrainingChoices = std::map<std::string, std::vector<std::string>>;
enum class TrainingChoiceControl
{
    checkboxes,
    single_selection
};

struct TrainingChoiceGroup
{
    std::string id, label;
    unsigned count{};
    std::vector<CreationChoice> options;
    TrainingChoiceControl control{TrainingChoiceControl::checkboxes};
    std::string continuity_id; // Same choice purpose across changing source entitlements.
    unsigned acquired_level{1};
};
enum class SpellChoiceContext
{
    advancement,
    long_rest,
    short_rest // Memorize Spell (Wizard 5): one prepared spell changes
};

// Whether spell choices must settle every open choice, or may leave some for
// later (a level-up's new spells, chosen before its preparation). Named
// rather than a bool so a call site says which (Effective C++ Item 18).
enum class ChoiceCompleteness
{
    partial,
    complete
};

struct TrainingReplacementOptions
{
    TrainingChoiceGroup group;
    std::vector<std::string> selected;
    unsigned replacement_limit{};
};

struct SpellChoices
{
    TrainingChoices learning;
    std::optional<std::vector<std::string>> prepared;
    std::string replace_cantrip, replacement;
    bool operator==(const SpellChoices &) const = default;
};

// A multiclass character's preparation for one of its spellcasting classes
// (MULTI-1). Its picks go into SpellChoices::prepared with `tag` after each
// spell id: empty for the starting class, "@cleric" for a later Cleric.
struct ClassPreparation
{
    std::string character_class, label, tag;
    std::vector<CreationChoice> preparation;
    std::vector<std::string> locked;
    unsigned count{};
};

struct SpellChoiceOptions
{
    std::vector<TrainingChoiceGroup> learning;
    std::vector<CreationChoice> preparation, replaceable, replacements;
    std::vector<std::string> locked_prepared;
    unsigned prepared_count{};
    bool may_prepare{}, may_replace{};
    // A multiclass character's rest prepares for each spellcasting class
    // here, and leaves `preparation` empty; may_prepare says whether any does.
    std::vector<ClassPreparation> class_preparation;
};

// One known choice replaced on gaining a level (SRD 5.2.1): the replaced id
// and its replacement, both empty to keep everything.
struct LevelSwap
{
    std::string replaced, replacement;
    bool operator==(const LevelSwap &) const = default;
};

struct AdvancementChoice
{
    // The class the level is taken in, by stable ID; empty for the starting
    // class. Another class is multiclassing (MULTI-1).
    std::string character_class;
    std::string feat;
    AbilityArray<unsigned> abilities{}; // Ability Score Improvement points per ability
    std::vector<std::string> spells;
    TrainingChoices training;
    std::optional<std::string>
        fighting_style; // Class-granted choice/replacement, separate from a level-four feat.
    std::optional<TrainingChoices> spell_learning; // Required for Wizards; absent otherwise.
    // A cantrip, a known spell, and an Eldritch Invocation or Metamagic option.
    LevelSwap cantrip_swap, spell_swap, option_swap;
    // A Lore Bard's Magical Discoveries spell.
    LevelSwap discovery_swap;
    // What the module rolled for the level (RulesModule::roll_advancement), in
    // its own encoding, so the saved level is made again the same: the
    // original rules keep the classes trained and the Hit Points rolled.
    // Empty for the SRD.
    std::string rules_data;
    bool operator==(const AdvancementChoice &) const = default;
};

struct AdvancementOption
{
    std::string id, label, description;
    bool available{true};
};

// What gaining a level lets the character replace, and with what; empty
// lists when it cannot. `label` names the kind ("Cantrip", "Metamagic").
struct SwapOffer
{
    std::string label;
    std::vector<AdvancementOption> replaceable, replacements;
    bool operator==(const SwapOffer &) const = default;
};

struct AdvancementOptions
{
    // The character's level after advancing, and the level in the class it
    // advances in, which differ for a multiclass character (MULTI-1).
    unsigned level{}, class_level{};
    std::string character_class;
    std::vector<AdvancementOption> feats, spells, fighting_styles;
    std::vector<TrainingChoiceGroup> training;
    std::string description;
    SwapOffer cantrip_swap, spell_swap, option_swap, discovery_swap;
};

struct LearnedSpell
{
    std::string id, label, source_id;
    unsigned acquired_level{};
    bool operator==(const LearnedSpell &) const = default;
};

// Derived from sourced grants and the selected preparation. Unfilled choices
// remain explicit; an incomplete catalog never erases an entitlement.
struct SpellAccess
{
    std::vector<LearnedSpell> cantrips, spellbook;
    std::vector<std::string> prepared;
    // Granted by a class or subclass feature, or Magic Initiate; never counted
    // against prepared_choices.
    std::vector<std::string> always_prepared;
    // Magic Initiate's cantrips and level-one spell, each sourced from its feat;
    // never counted against the class's choices.
    std::vector<LearnedSpell> initiate;
    unsigned cantrip_choices{}, spellbook_choices{}, prepared_choices{};
};

enum class EquipmentOperation
{
    equip,
    unequip,
    equip_main,
    equip_other
};

struct EquipmentChoice
{
    EquipmentOperation operation{EquipmentOperation::equip};
    Message label, explanation;
    bool available{};
};

// Indices reference the supplied candidates, not inventory IDs. The module
// determines the resulting loadout; Core maps indices back to owned items.
struct EquipmentChange
{
    std::vector<unsigned> indices;
    bool separate_selected_unit{};
};

// What an item does to a wielder it is not for, though the rules let it be
// equipped: it stays in the pack, and says why or burns the wielder.
struct WielderRebuff
{
    std::string_view refusal{};
    std::optional<int> burn{};
};

struct CharacterProfile
{
    std::string data;
    int hit_points{}, armor_class{};
    std::string description;
    int movement_feet{}, melee_attack_bonus{};
    std::string item_modifiers, spell_modifiers;
    std::vector<Message> equipment_positions;
    bool strength_dexterity_disadvantage{};
    std::vector<Message> item_messages, spell_messages;
    // Hands the equipped weapon is wielded with when attacking. A Versatile
    // weapon uses two exactly when no shield or second weapon is held.
    unsigned weapon_hands{};
    // What worn items add to every saving throw (a Ring of Protection, a
    // cursed necklace), beyond the sheet's own saving throws.
    int item_save_bonus{};
    // The rules' own record of the character, which a fight works its numbers
    // out from again as it readies an item (the original rules' character
    // record); empty when the rules need none.
    std::string record;
};
enum class EquipmentSlot
{
    unsupported,
    weapon,
    armor,
    shield,
    carried,
    worn // A ring, bracers, a cloak, gauntlets or a necklace: no hand needed.
};

struct EquipmentInfo
{
    EquipmentSlot slot{EquipmentSlot::unsupported};
    unsigned hands{};
    // What one of the item weighs, in hundredths of a pound; none when the
    // rules do not list it.
    std::optional<unsigned> weight_hundredths;
    bool ranged{}; // A bow, crossbow, sling or dart: a fight draws it from the pack.
};

// How well a set of gear serves its wearer, as auto-equip compares it
// (EQUIP-1): the Armor Class it gives, and the weapon damage its attacks are
// expected to deal in a round against a target's Armor Class.
struct GearRating
{
    int armor_class{};
    double round_damage{};
    // Armor Class falls as it gets better, as the original rules count it.
    bool descending_armor_class{};

    // Whether this Armor Class is better than another's.
    [[nodiscard]] bool better_armor_than(const GearRating &other) const noexcept
    {
        return descending_armor_class ? armor_class < other.armor_class
                                      : armor_class > other.armor_class;
    }
};

// The weapon attack a character makes with a set of gear, as a shop's hover
// shows it: the bonus added to the d20, enchantment included, and the damage
// a hit deals. `sides` is 0 for a fixed damage, which is `damage_bonus`.
struct WeaponAttackView
{
    int target_armor_class{}, minimum_roll{}; // In the selected ruleset's AC convention.
    int attack_bonus{};
    int dice{}, sides{}, damage_bonus{};
    // A Versatile weapon's die with both hands, `sides` being its die in
    // one; 0 for any other weapon.
    int two_handed_sides{};
    std::string damage_type; // "Slashing"
    bool trained{}, disadvantage{};
};

// What Remove Curse does about its target's cursed items.
enum class CursedItemRelief
{
    all_worn_lost,      // Every one worn comes off and is lost (MAGIC-1).
    first_uncursed,     // The first one carried is cursed no more.
    first_put_away,     // The first one carried, worn or not, is put away, still cursed.
    first_worn_put_away // The first one worn is put away, still cursed.
};

// How long a status effect lasts, as the sheet and the combat panel show it.
enum class EffectEnd
{
    timed,     // `remaining` is left
    long_rest, // a Long Rest ends it
    removed,   // it lasts until magic undoes it
    untimed    // it lasts while its cause does, such as Prone or Burning
};

// Whether an effect is good or bad for the one it is on, where the rules say.
enum class EffectNature
{
    unstated,
    helps,
    harms
};

// A status effect on a creature, worded by the rules for display; mechanics
// stay in the module.
struct StatusEffectView
{
    Message name, description;
    std::string source; // who caused it; empty when the creature did itself
    EffectEnd end{EffectEnd::timed};
    std::chrono::milliseconds remaining{};
    std::chrono::milliseconds round{std::chrono::seconds{6}}; // a combat round's length
    EffectNature nature{EffectNature::unstated};
};

// Module-owned continuation, separate from encounter turn budgets.
struct VitalState
{
    int hit_points{};
    bool dead{};
    std::string resources;
    std::string description;
    // A testing tool's lasting grant (the Admin Panel): every spell of the
    // character's classes stays ready to cast, and casting one uses none up.
    // Production builds neither set it nor act on it.
    bool spells_always_ready{};

    bool operator==(const VitalState &) const = default;
};

struct TemporaryHitPoints
{
    int amount{};
    std::string source_id;
    bool operator==(const TemporaryHitPoints &) const = default;
};
enum class TemporaryHpChoice
{
    keep_current,
    use_new
};
// The clerical spells a temple casts for a fee, by the original's names
// (TEMPLE-1). Each casts an SRD 5.2.1 spell: the three Cure services cast Cure
// Wounds from a level-1, -3 or -5 slot, the Cure Blindness, Cure Disease and
// Neutralize Poison services Lesser Restoration, Stone to Flesh Greater
// Restoration. Resurrection is OpenGoldBox's, for a member Raise Dead cannot
// help.
enum class TempleService : std::uint8_t
{
    cure_blindness,
    cure_disease,
    cure_light_wounds,
    cure_serious_wounds,
    cure_critical_wounds,
    neutralize_poison,
    raise_dead,
    remove_curse,
    stone_to_flesh,
    resurrection,
    // Curse's Heal: every Hit Point but 1d4.
    heal,
    // Pools of Darkness's and Treasures': a drained level given back.
    restoration,
    // Treasures' Fix spends a Heal on feeblemind alone, and on blindness with
    // it, healing no Hit Points (camp.pas, CampFixMenu). No temple offers it.
    cure_feeblemind
};

// What brought a dead member back: a temple's service or a spell cast in camp.
enum class Revival : std::uint8_t
{
    temple,
    spell
};

enum class RestKind
{
    short_rest,
    long_rest
};

// An attack on a party member outside combat, such as an original arrow trap:
// an attack roll against the member's AC, then the damage dice on a hit.
struct HazardAttack
{
    int attack_bonus{};
    unsigned dice{}, sides{};
    int damage_bonus{};
    std::string damage_type;
    // No attack roll: it always hits, never critically (an alignment-bound
    // sword's burn, #267).
    bool automatic{};
    // A saving throw against `save_dc` that avoids the damage altogether (an
    // original script's saving throw); none when `save_dc` is 0.
    Ability save_ability{Ability::dexterity};
    int save_dc{};
    // The script's own terms, which rules that play the original's records
    // roll by (eclvm.pas, EclDamage): its saving throw's category (0 to 4) and
    // modifier, and for an attack the figure it hits with, 60 less a THAC0;
    // -1 when the script gave none.
    int original_save{-1}, original_save_modifier{}, original_attack{-1};
    // A made saving throw halves the damage, rounded down, instead of
    // avoiding it (Pools of Darkness's scripts, its EclDamage; an
    // Unlimited Adventures trap's defence 1).
    bool half_on_save{};
    // Dark Queen's whole-party/random DAMAGE halves a failed save, while
    // bit 10h allows a successful save to take the full amount. Its dice
    // are rolled before saving and shared by the whole-party form.
    bool original_half_on_failure{}, original_roll_damage_first{};
    // An original script's random blow picks among the whole party (PARTY_SIZE),
    // so one that finds a member out of play is spent. In the games up to
    // Gateway its harm passes over only the dead (EclInflictDamage): a member
    // who is down can still be killed.
    bool original_picks_anyone{}, original_harms_fallen{};
};

struct HazardAttackResult
{
    int natural{}, total{}, armor_class{}, damage{};
    bool hit{}, critical{};
    // The saving throw's total, and whether it avoided the damage.
    int save_total{};
    int save_natural{}; // Zero when this hazard required no saving throw.
    int save_target{};
    bool saved{};
    // Each damage die as rolled and their sum with the bonus, before resistance.
    std::vector<int> damage_dice;
    int damage_rolled{};
    // With no turns outside combat, a member dropped to 0 HP rolls these at once.
    std::vector<int> death_saves;
};

// A rest either completes or is interrupted; an interrupted rest grants nothing.
struct RestPolicy
{
    unsigned duration_minutes{}, wait_after_rest_minutes{};
};

struct ResourcePool
{
    std::string id;
    Message label;
    unsigned remaining{}, capacity{}, short_rest_recovery{};
};

struct RestRecoveryChoice
{
    std::string id;
    Message label;
};

// A spell or feature a character can use outside combat, from the Camp dialog.
// `id` is the rules module's key, such as a spell's upcast form.
struct CampAction
{
    std::string id;
    Message label;
    bool whole_party{};   // affects several members at once; no target is chosen
    bool healing_spell{}; // restores Hit Points to living members
    // One of scroll_actions() under the original rules that goes on its reader
    // whoever is named: no target need be chosen.
    bool on_caster{};
    bool on_shopkeeper{};
};

// A spell a member can write on a scroll (MAGIC-6), and whether the scroll is
// arcane or divine.
struct ScrollWriting
{
    std::string spell;
    unsigned level{};
    bool arcane{};
};

// Why a member cannot copy a spell it reads on a scroll into its spellbook.
enum class ScrollCopyRefusal : std::uint8_t
{
    none,
    known,       // already in its book
    level,       // of a level it cannot learn yet
    marked,      // marked already, to be scribed at its next rest
    unavailable, // not a spell this member writes into a spellbook
};

// A spell on a scroll a member can copy into its spellbook: its place on the
// scroll, its id and its level, and its name when the rules name it (the
// original rules'); the game names an SRD spell by its id. One of
// scroll_readings() may be refused, and says why.
struct ScrollCopy
{
    unsigned entry{};
    std::string spell;
    unsigned level{};
    std::string name;
    ScrollCopyRefusal refusal{};
};

// A spell a rest's choice memorizes anew: its place in the choice's prepared
// spells and its level.
struct MemorizedAnew
{
    std::size_t entry{};
    unsigned level{};
};

// A party member a whole-party camp action may affect: its sheet is read and
// its state changed. References, so neither can be null, and the action takes
// a non-const span, so the call shows that party state changes (Effective C++
// Item 18).
struct CampTarget
{
    std::reference_wrapper<const CharacterSheet> sheet;
    std::reference_wrapper<VitalState> state;
    bool npc{};
};

struct RecoveryInfo
{
    unsigned hit_die{}, hit_dice{}, hit_dice_max{};
    bool can_rest{};
    std::vector<ResourcePool> resources;
    TemporaryHitPoints temporary_hp;
    std::vector<RestRecoveryChoice> choices;
};

struct HitDieResult
{
    unsigned die{};
    int roll{}, modifier{}, healing{};
    unsigned remaining{};
};

// One rolled d20 ability check: the kept die and the check total.
struct AbilityCheckRoll
{
    int die{}, total{};
    // When the original rules check a variable-sided die, total carries the
    // outcome for the shared rules interface. These fields describe the roll.
    unsigned native_sides{}, native_success_faces{};
};

using EntityId = std::uint32_t;

struct Cell
{
    int x{}, y{};
    auto operator<=>(const Cell &) const = default;
};

struct MovePreview
{
    Cell destination;
    bool can_attack{};
};

// The squares a creature fills, as its combat art fills them in the original
// (FOOT-1): tall art 1 by 2, wide art 2 by 1, the largest 2 by 2. A creature's
// cell is the top-left square of its footprint.
struct Footprint
{
    int width{1}, height{1};
    auto operator<=>(const Footprint &) const = default;
};

// Whether a creature at `anchor` with `footprint` fills `cell`.
[[nodiscard]] constexpr bool covers(Cell anchor, Footprint footprint, Cell cell) noexcept
{
    return cell.x >= anchor.x && cell.x < anchor.x + footprint.width && cell.y >= anchor.y &&
           cell.y < anchor.y + footprint.height;
}

// The squares a creature at `anchor` with `footprint` fills, row by row.
[[nodiscard]] std::vector<Cell> squares_of(Cell anchor, Footprint footprint);

// A square's geometry, named so a comparison cannot mistake one kind for
// another (Effective C++ Item 18). The values are the combat checkpoint's
// encoding and must not change.
enum class Terrain : std::uint8_t
{
    open = 0,
    obstacle = 1, // Opaque: blocks movement and sight.
    difficult = 2,
    // Plant Growth's Overgrowth: 4 feet of movement for each foot moved.
    overgrown = 3,
    // Ground no one enters that sight and shots still cross: Buck Rogers'
    // impassable combat terrain of line class 0.
    impassable = 4,
    // The same, but cover to a shot across it (line class 2).
    impassable_cover = 5,
    // Ground walked as open ground that is cover to a shot across it: Buck
    // Rogers' walkable combat terrain of line class 2.
    cover = 6
};

// Whether no creature may enter or stand on ground of this kind.
[[nodiscard]] constexpr bool blocks_movement(Terrain ground) noexcept
{
    return ground == Terrain::obstacle || ground == Terrain::impassable ||
           ground == Terrain::impassable_cover;
}

struct Battlefield
{
    int width{}, height{};
    std::vector<Terrain> terrain;
    // Squares open to the sky in the original's map: they have ordinary plants,
    // for Plant Growth, and sunlight by day (Encounter::daylight). Empty means
    // none.
    std::vector<bool> plants;
    // The original's heights for sight, one each a square (its terrain
    // table's clearance and blocking bytes): under the original rules a
    // square blocks the sight of a creature whose own square's clearance is
    // below the square's blocking. Empty means an obstacle blocks sight and
    // nothing else does.
    std::vector<std::uint8_t> clearance, blocking;
    // The original's movement cost of each square (its terrain table's cost
    // byte, 255 where no one may enter): under the original rules a step onto
    // a square costs that many times a plain step. Empty means the terrain
    // sets the cost.
    std::vector<std::uint8_t> move_cost;
    // The Buck Rogers games' terrain IDs and artwork set's first tile slot.
    // Blasts can change a cell's native ID, movement cost, cover and picture.
    std::vector<std::uint8_t> buck_terrain;
    std::uint8_t buck_first_tile{};

    // Both are inline because the movement searches call them for every step
    // they weigh.
    [[nodiscard]] bool contains(Cell p) const noexcept
    {
        return p.x >= 0 && p.y >= 0 && p.x < width && p.y < height;
    }

    // Outside the board, or past a short terrain list, is an obstacle.
    [[nodiscard]] Terrain at(Cell p) const noexcept
    {
        if (!contains(p))
        {
            return Terrain::obstacle;
        }
        const auto index = static_cast<std::size_t>(p.y) * static_cast<std::size_t>(width) +
                           static_cast<std::size_t>(p.x);
        return index < terrain.size() ? terrain[index] : Terrain::obstacle;
    }

    [[nodiscard]] bool operator==(const Battlefield &) const = default;
};

// Positions are in battlefield squares, with a half-unit offset to the center.
struct GridPoint
{
    double x{}, y{};
};

[[nodiscard]] GridPoint square_midpoint(Cell cell);

struct WallImpact
{
    GridPoint point;
    Cell last_open;
};

enum class WallGeometry
{
    opaque_terrain,
    original_heights,
};

[[nodiscard]] std::optional<WallImpact>
first_wall(const Battlefield &board, GridPoint from, GridPoint to,
           WallGeometry geometry = WallGeometry::opaque_terrain);

struct AreaProjectile
{
    Cell origin;
    std::optional<WallImpact> wall;
};

// Endpoints are cell centers. Touching either wall at a diagonal corner blocks
// sight. Callers supply a validated battlefield; creatures do not obstruct sight.
[[nodiscard]] bool has_line_of_sight(const Battlefield &board, Cell from, Cell to);

// Stable encounter item identity references the original participant and equipment
// ordinal. Items never leave their holder: downed characters keep their gear and
// a thrown weapon stays in inventory, like ammunition.
struct HeldItemView
{
    unsigned id{};
    EntityId origin{}, holder{};
    unsigned equipment_index{};
    std::string definition;
    Message label;
    std::uint64_t inventory_id{}; // Original source identity; zero for legacy/profile equipment.
    unsigned quantity{1};         // A held stack means one held unit and the remainder carried.
    bool stowed{};
};

// An item a fight made, by its definition and name, readied or not.
struct GainedItem
{
    std::string definition, name;
    bool readied{};

    [[nodiscard]] bool operator==(const GainedItem &) const = default;
};

// What a spell cast outside a fight leaves the campaign to keep, for rules
// whose camp actions do not keep it themselves (the original rules'): how
// long the party's item lists mark magic items (Detect Magic), the caster's
// Charisma is raised (Friends) and the party is warned of traps (Find
// Traps), and the item the caster gains (Spiritual Hammer's hammer).
struct CampSpellOutcome
{
    std::chrono::minutes detect_magic{}, friends{}, find_traps{};
    std::optional<GainedItem> gained;
};

struct LinkedScroll
{
    std::string definition, name;
    unsigned readied{}, quantity{};
};

struct CarriedEquipment
{
    std::uint64_t inventory_id{};
    std::string definition;
    unsigned quantity{};
    int equipment_index{-1};
    // Its name as the inventory shows it, for a fight's commands.
    std::string name;
    std::vector<LinkedScroll> linked_scrolls;
};

// Which side of an encounter a participant fights on, named so a comparison
// cannot mistake one for the other (Effective C++ Item 18). The values are the
// combat checkpoint's encoding and must not change.
// The weather a fight is fought in (Encounter::weather).
enum class Weather : std::uint8_t
{
    clear,
    snow,
    rain
};

enum class Side : std::uint8_t
{
    party = 0,
    opposition = 1
};

// What the difficulty does to a creature under the original rules
// (docs/CAMPAIGN-GUIDE.md, Difficulty), which leave DIFF-2's
// Participant::hit_points_percent and attack_bonus to the SRD: its Hit Points
// in percent (at least 1), what it adds to its attack rolls (its THAC0 that
// much lower), and how much better (lower) its Armor Class is.
struct OriginalStrength
{
    unsigned hit_points_percent{100};
    int to_hit{};
    int armor_class_bonus{};
};

struct Participant
{
    EntityId id{};
    std::string definition, name;
    Side side{Side::party};
    Cell cell;
    std::string character_profile;
    std::optional<VitalState> state;
    bool surprised{}; // The rules module determines the mechanical effect.
    bool facing_left{};
    // The way it faces as the fight begins, as Encounter::party_facing numbers
    // directions: a monster dealt to a side of the party faces it from there
    // (the original's SETUP MONSTER sides). None: turned along the party's
    // facing, the party's enemies back toward it.
    std::optional<int> facing;
    // The encounter interrupted this participant's rest; the rules module
    // decides how it starts (SRD: awake and Prone).
    bool resting{};
    std::vector<CarriedEquipment> inventory;
    // Morale (the original's rule, for creatures the rules control): its own,
    // 0-100, where 0 leaves it to the encounter's; and the Intelligence that
    // decides whether a broken creature that cannot run surrenders.
    unsigned morale{};
    unsigned intelligence{10};
    // The NPC byte a script wrote into the monster's record (Pool of
    // Radiance's scripts do, through LOAD CHARACTER), which the original
    // rules play in place of the record's own: from 0x80 up the computer
    // runs the creature, and its low seven bits are half its morale. None:
    // the record's. The campaign marks each NPC party member so, with its
    // own morale, as the originals' ADD NPC does.
    std::optional<std::uint8_t> npc_byte;
    // It joins the fight as this round ends, where it would have stood (0:
    // there from the start): Treasures of the Savage Frontier's scripts hold
    // some of a fight's creatures back (its LOAD MONSTER, cell 44h).
    unsigned arrival_round{};
    // What the difficulty does to a monster (DIFF-2): its Hit Points in percent,
    // and what it adds to its weapon attack rolls.
    unsigned hit_points_percent{100};
    int attack_bonus{};
    OriginalStrength original_strength;
    // Item keys of the weapons a human-shaped creature holds (#274): their
    // dice, damage type and range replace its stat block's, which keeps its
    // own bonuses. An empty key keeps the stat block's. A ranged key that is
    // no ranged weapon, such as no_ranged_weapon, takes away the stat block's
    // shot unless that attack is not a carried weapon (innate_ranged).
    std::string melee_weapon, ranged_weapon;
    // A human-shaped creature holding a shield takes it off, with its Action,
    // before it shoots a weapon that needs both hands.
    bool holds_shield{};
    // The squares it fills, its cell the top-left one (FOOT-1).
    Footprint footprint;
    // The rules' own record of a character, which a fight works its numbers
    // out from again as it readies an item (CharacterProfile::record).
    std::string character_record;
    bool summoning_reserve{}; // Native status 9, waiting outside normal placement.
    // Displayed creature type before the encounter assigns an individual number.
    // Authored enemies with no separate type use their own name.
    std::string opposition_type;
};

// Treasures of the Savage Frontier's romance (its romance.pas): the party
// member and the NPC a script has paired, by name (its cells E5h and F5h,
// while cell 105h names the NPC), and how much each loves the other (cells
// 106h and 107h, 0 to 255).
struct Romance
{
    std::string member, npc;
    int member_love{}, npc_love{};
    bool operator==(const Romance &) const = default;
};

struct Encounter
{
    Battlefield battlefield;
    std::vector<Participant> participants;
    std::uint64_t scope{1};
    // The encounter's morale, 0-100, set by the original script; 100 never breaks.
    unsigned morale{100};
    // What the party purse's coins are worth in gold, for offerings such as
    // Revivify's.
    unsigned party_gold{};
    // The fight is by day: a creature on a square open to the sky (`plants`)
    // is in sunlight, where Sunlight Sensitivity gives Disadvantage on attack
    // rolls and ability checks.
    bool daylight{};
    // Easy (DIFF-2): a party member's flight always succeeds, and winning the
    // fight brings those it killed or downed back to 1 Hit Point.
    bool spares_the_party{};
    // The fight is out of doors (the original's wilderness: its 3D-area cell
    // clear), where a fireball spreads less and Entangle's plants grow.
    bool outdoors{};
    // Gateway's last fights through Ascore's maze (its combat mode 1): the
    // first party member to get away ends the fight, the party leaving by
    // the side it ran off (Snapshot::escape_side).
    bool escape_ends_fight{};
    // No one casts a spell in this fight (an Unlimited Adventures design's
    // "no magic" fight).
    bool no_magic{};
    // The way the party faced as the fight began, as the original rules
    // number directions (0 north, 2 east, 4 south, 6 west): their creatures
    // start turned by it and flee along it.
    int party_facing{};
    // What the script adds to the party's movement in this fight (the
    // original's PARTY_MOVE_MODIFIER, a byte that wraps).
    int party_move_modifier{};
    // Treasures of the Savage Frontier's crystal battles (its script cell
    // 3Dh set): the first creature carrying a crystal to fall gives it up,
    // and the others smash theirs (Snapshot::crystal).
    bool crystals{};
    // Treasures' script set its cell 54h for this fight, where its yetis
    // surprise the party: their fear grips it as the fight begins.
    bool frightening_surprise{};
    // Treasures' snow or rain, which slows every creature it does not spare.
    Weather weather{Weather::clear};
    // Treasures' romance, while a script has paired a member and an NPC: the
    // two love each other in the fight (Snapshot::romance).
    std::optional<Romance> romance;
    // Pools of Darkness and the Krynn games grant each member one attempt per
    // undead LOAD MONSTER. Death Knights, Dark Queen and Pools also carry a
    // penalty to the turning column from the area's script.
    int turning_tries{1};
    int turning_penalty{};
    // Campaign clock at the encounter's start. Rules decide how combat time
    // affects calendar-dependent mechanics; Core supplies only the context.
    std::uint64_t time_minutes{};
    // The Buck Rogers games' zero gravity (the area kind's bit 10h): each
    // creature must keep its feet with Maneuver in Zero-G, and clouds clear
    // in a round.
    bool zero_gravity{};
    // Native environmental context; the selected rules decide its effects.
    bool underwater{};
    // The native spell requires a specific floor tile on an otherwise free square.
    std::vector<bool> summoning_ground;
};

// A weapon attack as the rules resolve it: the attack roll's bonus and the
// damage, a magic weapon's plus included in both.
struct AttackStats
{
    int to_hit{};
    int dice{}, sides{}, damage_bonus{};
    std::string damage_type;
    int range_feet{}, long_range_feet{}; // 0 for a melee attack
};

// A monster as a fight fields it: its stat line with the weapons it holds and
// what the difficulty does to it (hit_points_percent, attack_bonus), before any
// effect of the fight. The Creature Stats Editor shows these.
struct CreatureStats
{
    int armor_class{}, hit_points{}, initiative{}, speed_feet{};
    int attacks{1}; // the melee attacks its Attack action makes (Multiattack)
    AttackStats melee;
    std::optional<AttackStats> ranged;
    std::array<int, 6> saves{}; // Strength, Dexterity, Constitution, Intelligence, Wisdom, Charisma
    int spell_slots{}, casting_bonus{}, spell_level{};
    std::vector<std::string> spells;
};

struct Identity
{
    std::string module, version, content;
    auto operator<=>(const Identity &) const = default;
};

// Pre-1.0 saves are not migrated: every save kind accepts only its current
// format and the current rules identity. Hosts localize this message.
inline constexpr std::string_view older_save_message =
    "This save was made by an older pre-release version of OpenGoldBox and can't be loaded.";
enum class Outcome
{
    ongoing,
    victory,
    defeat,
    fled // No party member is left on the field and at least one got away.
};

// The ranged_weapon of a human-shaped creature that carries none.
inline constexpr std::string_view no_ranged_weapon = "none";

// What flies from a shooter to its target, drawn by the presentation.
enum class Missile : std::uint8_t
{
    none,
    arrow,
    axe,
    flask,
    stone,
    boulder,
    dart
};

struct ThrownWeaponOption
{
    unsigned item{};
    Message label;
    bool available{};
};

struct ItemAttackOption
{
    unsigned item{};
    std::string verb;
    Message label;
    bool available{};
};

// A Bonus Action a combatant is entitled to: its command verb and the label the
// combat view shows for it.
struct BonusActionView
{
    std::string verb;
    Message label;
};

// Which of its weapon sets a monster shows: as it was staged until it attacks.
enum class WeaponSetShown : std::uint8_t
{
    staged,
    melee,
    ranged
};

// Ordered native spell uses and the absolute count left make repeated campaign
// synchronization safe, including after the final child becomes an ordinary scroll.
struct BundleSpellUses
{
    std::uint64_t inventory_id{};
    unsigned remaining{};
    std::vector<unsigned> read;
    bool reveals_all{}, reveals_cleric{};

    [[nodiscard]] bool operator==(const BundleSpellUses &) const = default;
};

struct CombatantView
{
    EntityId id{};
    std::string name, definition;
    Side side{Side::party};
    Cell cell;
    Footprint footprint; // Its Wild Shape or Polymorph form's while it has one.
    int hit_points{}, max_hit_points{}, armor_class{}, initiative{}, movement_feet{};
    bool action{}, bonus_action{}, reaction{}, conscious{}, dead{}, facing_left{};
    std::string status;
    VitalState persistent;
    std::vector<Message> status_messages;
    std::vector<Message> conditions; // Derived display state; mechanics stay in the module.
    std::vector<StatusEffectView> status_effects;       // Every effect a player would notice.
    std::string type_name, melee_weapon, ranged_weapon; // Rules-owned combat display data.
    bool ranged_attack_available{};
    Missile ranged_missile{}; // What its ranged attack or drawn bow sends flying.
    TemporaryHitPoints temporary_hp;
    std::vector<ResourcePool> resources;
    std::vector<Message> hp_messages;
    std::vector<BonusActionView>
        bonus_actions; // Entitlements remain visible after spending the Bonus Action.
    std::vector<std::string> known_cantrips; // Knowledge persists while casting is unavailable.
    std::string form; // Wild Shape's Beast form, such as "wolf"; empty otherwise.
    bool prone{};
    std::vector<ThrownWeaponOption> thrown_weapons;
    std::vector<ThrownWeaponOption> weapons;
    unsigned selected_weapon{};
    std::vector<ItemAttackOption> light_attacks;
    bool nick_mastery{};
    std::vector<ItemAttackOption> nick_attacks;
    // Thrown gear the combatant still carries, by item definition; the campaign
    // trims its inventory to these counts.
    std::vector<std::pair<std::string, unsigned>> thrown_gear_left;
    // Charged items (MAGIC-3) by inventory ID: the charges, missiles or potions
    // left; the campaign trims its inventory to these counts.
    std::vector<std::pair<std::uint64_t, unsigned>> item_uses_left;

    [[nodiscard]] std::optional<unsigned> remaining_item_uses(std::uint64_t item) const
    {
        for (const auto &[item_id, remaining] : item_uses_left)
        {
            if (item_id == item)
            {
                return remaining;
            }
        }
        return std::nullopt;
    }

    // Disintegrate removed this unit's carried equipment, including its unready gear.
    bool equipment_destroyed{};
    std::vector<BundleSpellUses> bundle_uses;
    // The inventory IDs of the items it has readied, when the fight changed
    // which (the original rules' readying mid-fight); the campaign equips them.
    std::optional<std::vector<std::uint64_t>> readied_items;
    // Items whose magic the fight changed, by inventory ID: their plus now
    // (a black pudding eats into armor); the campaign keeps it.
    std::vector<std::pair<std::uint64_t, int>> item_pluses;
    // Items under no curse once the fight has lifted one's (Pool of Radiance's
    // Remove Curse), by inventory ID; the campaign clears theirs.
    std::vector<std::uint64_t> uncursed_items;
    // Items the fight made that outlast it (the original's Spiritual Hammer):
    // the campaign adds them to the inventory, readied as the fight left them.
    std::vector<GainedItem> items_gained;
    // Regenerates Hit Points each turn unless Acid or Fire stops it (stopped: it
    // already took Acid or Fire since its last turn); burning; covered in oil
    // (its next Fire damage deals 5 more); carries or wields a Torch.
    bool regenerates{}, regeneration_stopped{}, burning{}, oiled{}, has_torch{};
    // Remove Curse freed it from its cursed weapon; the campaign lifts the
    // item's curse when the fight ends.
    bool curse_lifted{};
    bool fled{};     // Ran off the field; it rejoins the party when the fight ends.
    bool hidden{};   // Hidden by the Hide action until an enemy finds it.
    bool banished{}; // Banishment: off the field until the spell ends.
    // A party member fast enough to run off the field (no conscious enemy is
    // faster) that has not failed a flight this fight.
    bool can_flee{};
    // Its morale broke and it runs for the edge (it may rally); or it gave up
    // and left the fight, counted as defeated.
    bool panicked{}, surrendered{};
    // It could not get away: it runs at its enemies and lashes out (MORALE-2).
    bool charging_in_panic{};
    // Every spell it knows, cantrips included: a command whose verb is one of
    // these, or one of these and a suffix (an upcast form), casts a spell.
    std::vector<std::string> spells;
    // The enemy its last command on its own turn aimed at, which the computer
    // keeps attacking while it can (#266); 0 for none.
    EntityId last_target{};
    // A Wizard or Sorcerer wearing no armor, or a monster magic-user: the
    // computer keeps it out of melee, as the original kept its magic-users.
    bool unarmored_arcane_caster{};
    // The original's weapon power rating (#266), dice count times sides plus 8
    // for each magic plus, times its attacks a turn, of its melee weapon and of
    // the ranged weapon it holds or could draw; 0 with none.
    int melee_rating{}, ranged_rating{};
    // The same for the best weapon it can throw (#269); 0 with none.
    int thrown_rating{};
    // Its hit that the smites now offered follow was a Critical Hit (#269).
    bool critical_hit{};
    // It took the Disengage action this turn (#269).
    bool disengaged{};
    bool shield_off{}; // Took its shield off this fight, to shoot.
    // A character's weapon in hand, by item key; empty with none. Its sprite shows
    // this and its shield, so what it holds and what it shows cannot differ.
    std::string weapon_in_hand;
    std::string weapon_in_hand_name; // Display name of the item actually held.
    // Ground-combat armor read from the live Buck Rogers record, empty if unarmored.
    std::optional<std::string> armor_in_use_name;
    // The art a monster shows, which has weapon sets rather than items (#274).
    WeaponSetShown weapon_set_shown{WeaponSetShown::staged};
    // The computer plays it whatever the player chose: a Treasures lover in a
    // frenzy (Encounter::romance).
    bool computer_plays{};
    // The rules have given the player control of this allied creature.
    // Otherwise the host retains its normal automatic policy for allies.
    bool player_controls_ally{};
};

struct TemporaryHpOffer
{
    EntityId recipient{};
    TemporaryHitPoints current, offered;
};

struct AbilityCheckChoice
{
    EntityId actor{}, target{};
    int natural{}, modifier{}, total{}, difficulty{}, resource_uses{};
};

struct EffectOption
{
    unsigned id{};
    Message title, description;
    bool available{true};
};

struct OptionalEffectChoice
{
    EntityId actor{}, target{};
    Message title, description;
    std::vector<EffectOption> options;
};

struct EffectTargeting
{
    EntityId actor{};
    std::string verb;
    Message prompt;
    bool destination{};
};

// Choosing the creatures of a spell that affects several, such as Bless.
// Choosing `verb` on a creature adds or removes it; spell_cast casts on the
// chosen creatures and spell_cancel spends nothing.
struct SpellTargeting
{
    EntityId actor{};
    std::string verb;
    std::vector<EntityId> chosen;
    unsigned maximum{};
    // Magic Missile's darts and Scorching Ray's rays: a creature can be chosen
    // again, and the spell is cast only once all `maximum` are aimed.
    bool repeats{};
};

// What the computer weighs in a spell it may cast or is aiming (#266).
struct SpellFacts
{
    bool concentration{};
    int range_feet{};
    // An aimed area's reach in feet: from its center (a sphere's radius, half
    // a square's side), or from the caster when `from_caster` (a cone, a cube
    // beside it, a line).
    int area_feet{};
    bool from_caster{};
};

// An area spell being aimed (CLASS-5): `center` is the previewed point and
// `cells` the squares the spell would affect there.
struct AreaTargeting
{
    EntityId actor{};
    std::string verb;
    Cell center;
    std::vector<Cell> cells;
    int step{1}; // squares an arrow key moves the aim: 2 for Fire Storm's 10-foot cubes
    SpellFacts spell;
    std::optional<AreaProjectile> projectile;
};

struct FreeMovement
{
    EntityId actor{};
    int remaining_feet{};
};

// One line of the combat log: the English text and the message the game
// translates, kept together so a module cannot let them drift apart
// (Effective C++ Item 18).
struct LogEntry
{
    std::string english;
    Message message;
};

// A snapshot's log lines, oldest first: a view of lines it shares with the
// session that logged them and with that session's other snapshots, so that
// copying a snapshot copies no line. A long fight logs thousands, and every
// command takes several snapshots. The lines one holds never change: a
// session that adds a line while a snapshot shares them copies them first.
class SharedLog : public std::span<const LogEntry>
{
  public:
    using Lines = std::vector<LogEntry>;

    SharedLog() = default;

    explicit SharedLog(std::shared_ptr<const Lines> lines)
        : std::span<const LogEntry>(*lines), lines_(std::move(lines))
    {
    }

    explicit SharedLog(Lines lines) : SharedLog(std::make_shared<const Lines>(std::move(lines)))
    {
    }

    // No move: one moved from would still view lines it had given up.
    SharedLog(const SharedLog &) = default;
    SharedLog &operator=(const SharedLog &) = default;

  private:
    std::shared_ptr<const Lines> lines_;
};

[[nodiscard]] std::vector<Message> opening_opposition(std::span<const std::string> enemy_types);

struct Snapshot
{
    Identity identity;
    std::uint64_t revision{};
    unsigned round{};
    EntityId actor{};
    Outcome outcome{};
    Battlefield battlefield;
    std::vector<CombatantView> combatants; // Initiative order.
    SharedLog log_entries;                 // Oldest first.
    std::size_t log_entries_discarded{};   // Older entries omitted from this snapshot.
    bool reaction_pending{};
    // Spells whose aiming was cancelled this turn. The computer does not choose them
    // again this turn, which it would without end when it can never aim them.
    std::vector<std::string> given_up_spells;

    // The attack roll a reaction such as Shield answers: its total and the AC
    // it hit, which the player is shown too.
    struct AttackRoll
    {
        int total{}, armor_class{};
    };

    std::optional<AttackRoll> reaction_attack;
    std::uint64_t elapsed_milliseconds{};
    std::optional<TemporaryHpOffer> temporary_hp_offer;
    std::optional<AbilityCheckChoice> ability_check_choice;
    std::optional<FreeMovement> free_movement;
    std::optional<OptionalEffectChoice> optional_effect_choice;
    std::optional<EffectTargeting> effect_targeting;
    std::optional<SpellTargeting> spell_targeting;
    std::optional<AreaTargeting> area_targeting;
    // The side of the field (0 north, 1 east, 2 south, 3 west) a party member
    // ran off to end a fight that one escape ends (Encounter::escape_ends_fight).
    std::optional<unsigned> escape_side;
    // The crystal the party took in a crystal battle (Encounter::crystals):
    // 0 red, 1 green, 2 blue.
    std::optional<unsigned> crystal;
    // Treasures' romance (Encounter::romance), its loves as the fight left them.
    std::optional<Romance> romance;
    // The fight ended won because no one attacked for 15 rounds (the
    // original's round limit): the monsters still standing leave, worth
    // neither experience nor treasure.
    bool round_limit_reached{};
    // The fight is won with no enemy left standing, and the party may fight
    // on (the original's "Continue Battle" question): the command
    // continue_battle starts another round; otherwise the win stands.
    bool battle_may_continue{};
    // Squares a spell makes Heavily Obscured, such as Fog Cloud's.
    std::vector<Cell> obscured;
    // Squares inside an active Stinking Cloud.
    std::vector<Cell> stinking_clouds;
    // Squares inside Silence.
    std::vector<Cell> silenced;
    // Where each Spiritual Weapon floats.
    std::vector<Cell> spiritual_weapons;
    // Where each Flaming Sphere burns.
    std::vector<Cell> flaming_spheres;
    // Squares inside a Moonbeam.
    std::vector<Cell> moonbeams;
    // Squares a Guardian of Faith holds.
    std::vector<Cell> guardians;
    // Squares inside a Magic Circle, being cast or standing.
    std::vector<Cell> circles;
    // Squares a pack of spirits fills (Conjure Animals).
    std::vector<Cell> spirits;
    // Squares of a wall spell, such as Wind Wall.
    std::vector<Cell> walls;
    // Gold the fight's offerings (Revivify) took from the party purse so far.
    unsigned offerings_gold{};
    // A member under the player's command attacked its own side (the
    // original's "Attack Ally"), which scripts hear of after the fight.
    bool allies_attacked{};
    // Pre-turn decisions; legal commands carry eligible actors and allies.
    std::vector<EntityId> initiative_choices;
    std::vector<HeldItemView> held_items;
    bool physical_inventory{};

    // The log's English lines, oldest first.
    [[nodiscard]] std::vector<std::string> log() const
    {
        std::vector<std::string> lines;
        lines.reserve(log_entries.size());
        for (const auto &entry : log_entries)
        {
            lines.push_back(entry.english);
        }
        return lines;
    }

    // The log's messages, oldest first.
    [[nodiscard]] std::vector<Message> log_messages() const
    {
        std::vector<Message> messages;
        messages.reserve(log_entries.size());
        for (const auto &entry : log_entries)
        {
            messages.push_back(entry.message);
        }
        return messages;
    }
};

// Whether a command harms or helps the creature it targets. Any creature may
// be attacked or healed (CLOSE-1); a computer player reads this to keep its
// attacks off its own side and its healing off its foes.
enum class Intent
{
    neutral,
    hostile,
    friendly
};

// Verbs are owned by a module, not an enumeration of edition-specific rules.
// Presentation submits only currently offered commands. The module revalidates.
struct Command
{
    std::uint64_t revision{};
    EntityId actor{}, target{};
    std::string verb, label;
    Cell destination;
    unsigned item{};
    bool aims_area{}; // Starts aiming an area spell (CLASS-5).
    SpellFacts spell; // Zero unless it casts a spell.
    Intent intent{};
    // A weapon attack's expected damage over its Action, in hundredths: its chance
    // to hit this target, Advantage and Disadvantage included, times its average
    // damage and its attacks a turn. Zero for anything else.
    int expected_damage{};
    // The same for its melee weapon against this target, on a ranged or thrown
    // attack: what it gives up by not closing in.
    int close_damage{};
    // Default direct attack with the current loadout. Never auto-draw a
    // different weapon or spend a special ability for a movement-mode click.
    bool equipped_attack{};
    // Optional first square for an area action, validated like area_move.
    std::optional<Cell> initial_aim{};
    // Stable inventory identity for an item action. The module's item token
    // still identifies the exact gear slot, spell, or use being submitted.
    std::uint64_t inventory_id{};
    // The item this takes up in place of inventory_id's, which it puts away:
    // a bow drawn as the shield in its way comes off. Zero for one that only
    // changes its own item.
    std::uint64_t takes_up_inventory_id{};
};

// An item the acting creature carries that it may neither equip nor put away
// now, and why, for the player to read.
struct GearRefusal
{
    std::uint64_t inventory_id{};
    Message reason;
};

// The player's limits on what an area spell cast by a computer-run member of
// the party may risk (the Options screen's Party area spells;
// docs/CAMPAIGN-GUIDE.md, [party_spell_ai]). Chances and shares are fractions
// from 0 to 1.
struct AreaSpellLimits
{
    // No member may go down with this chance or more.
    double death_limit{0.05};
    // A member is badly hurt by a chance of at least hurt_chance of losing at
    // least hurt_share of its most Hit Points, or of being disabled ...
    double hurt_share{0.5};
    double hurt_chance{0.5};
    // ... which only every able enemy going down with this chance is worth.
    double fight_end_chance{0.75};
    // Any lighter harm: a member's share of Hit Points weighs this many times
    // an enemy's.
    double party_weight{2.0};
};

// What an area spell aimed at one square would likely do to one creature it
// reaches, as its caster can know it: an enemy's Hit Points are estimated
// from its Hit Dice and the damage it has visibly taken.
struct CreatureOutlook
{
    EntityId id{};
    // Of the caster's side: harm to it is a cost, not a gain.
    bool ally{};
    // Now and at most; 0 or below is down already.
    int hit_points{}, max_hit_points{};
    // An enemy's worth against the fight's other enemies (by its level or
    // Hit Dice, 1 on average); 1 for an ally.
    double weight{1.0};
    // An able enemy stands next to it.
    bool enemy_beside{};
    // The chance of each loss of Hit Points, by the points lost (index 0, no
    // harm). One slain counts as losing all it has.
    std::vector<double> loss{1.0};
    // The chance it is left unable to act: asleep, held, sickened, charmed,
    // confused, afraid, slowed.
    double disabled{};
    // The spell effects the spell would likely take from it or give it: the
    // expected number of those that help it it loses, of those that hinder it
    // it loses and it gains, and the chance it is freed of what disables it.
    double helps_lost{}, hindrances_lost{}, hindrances_gained{}, freed{};
};

// What an area spell aimed at one square would likely do.
struct AreaOutlook
{
    // Everyone it reaches, the caster too when in its own area.
    std::vector<CreatureOutlook> creatures;
    // The chance that every able enemy in the fight goes down or is disabled.
    double every_enemy_down{};
};

// The verdict on one aim of an area spell (judge_area_spell).
struct AreaSpellJudgement
{
    bool cast{};
    // It passes only because it likely ends the fight with a member badly
    // hurt; such an aim ranks below any that hurts no member badly.
    bool hurts_party_badly{};
    // What it likely does to the enemies and to the party, weighed.
    double gain{}, cost{};
    // Its rank among aims alike in hurts_party_badly, higher better: the
    // chance it ends the fight, or gain less cost.
    double score{};
};

// One aim of an area spell and the verdict on it.
struct JudgedAim
{
    Cell aim;
    AreaSpellJudgement judgement;
};

// What one creature adds to the verdict on an aim (judge_area_spell), which
// does not depend on the others the aim reaches: an ally the spell would
// likely slay rules the aim out, one badly hurt lets it pass only if every
// enemy likely goes down, and the rest is weighed as gain and cost.
struct AreaCreatureTerms
{
    bool slain{}, badly_hurt{};
    double gain{}, cost{};
};

[[nodiscard]] AreaCreatureTerms judge_area_creature(const CreatureOutlook &creature,
                                                    const AreaSpellLimits &limits);

// The verdict on an aim that rules out no member and hurts none badly, from
// the gain and cost its creatures add up to.
[[nodiscard]] AreaSpellJudgement unhurt_area_judgement(double gain, double cost) noexcept;

// Whether a computer-run party member casts an area spell aimed so, and how
// well that aim ranks (docs/CAMPAIGN-GUIDE.md, Party area spells): no member
// may go down with death_limit's chance or more; a member badly hurt allows
// it only if every enemy likely goes down; lighter harm only if the enemies'
// loss outweighs the party's, weighed by party_weight; with no member caught,
// any gain does.
[[nodiscard]] AreaSpellJudgement judge_area_spell(const AreaOutlook &outlook,
                                                  const AreaSpellLimits &limits);
// Whether the aim judged `first` is better than the one judged `second`.
[[nodiscard]] bool better_area_aim(const AreaSpellJudgement &first,
                                   const AreaSpellJudgement &second) noexcept;

// One square traversed by the mover, with its facing on arrival.
struct MovementCue
{
    EntityId actor{};
    Cell from, to;
    bool facing_left{};
};

// The visible facts of an individual attack in a volley or sweep.
struct AttackCue
{
    EntityId shooter{}, target{};
    Missile missile{};
    Cell from, aim;
    Footprint shooter_size, target_size;
    bool hit{};
    // Enough to display this contact while later shots of the same action
    // are still in the air. The authoritative fight is already resolved.
    int target_hit_points{};
    bool target_conscious{}, target_dead{};
    std::size_t log_end{};
};

using ProjectileCue = AttackCue;

// A spell as it went off, whoever's command brought it about: one with a
// casting time goes off as its caster's turn comes up again.
struct SpellCue
{
    struct Target
    {
        Cell cell;
        Footprint footprint;
    };

    EntityId caster{};
    std::string spell; // Its name, untranslated.
    Cell from, aim;
    Footprint caster_size;
    std::vector<Target> targets;
    // The squares it covers, of a spell aimed at a square.
    std::vector<Cell> area;
    std::optional<GridPoint> projectile_impact;

    struct BeamStop
    {
        Cell cell;
        bool struck{};
    };

    // Ordered stops, including walls and repeated squares on the return path.
    std::vector<BeamStop> beam_path;
};

class CombatSession
{
  public:
    virtual ~CombatSession() = default;

    // The fight as it stands, copied from shared_snapshot().
    [[nodiscard]] Snapshot snapshot() const
    {
        return *shared_snapshot();
    }

    // The fight as it stands, built once for each state of the fight and
    // handed out without a copy: the board, the roster and what each creature
    // keeps are costly to work out, and a command asks for them several
    // times. One handed out stays as it was while the fight goes on. A
    // session is used from one thread at a time (Effective Modern C++ Item 16).
    [[nodiscard]] std::shared_ptr<const Snapshot> shared_snapshot() const
    {
        if (!snapshot_)
        {
            snapshot_ = std::make_shared<const Snapshot>(build_snapshot());
        }
        return snapshot_;
    }

    [[nodiscard]] virtual std::vector<Command> legal_commands() const = 0;

    // Why legal_commands() offers the acting creature no change of some of
    // its gear; empty for the items it does offer one of.
    [[nodiscard]] virtual std::vector<GearRefusal> gear_refusals() const
    {
        return {};
    }

    [[nodiscard]] virtual bool can_change_pack(EntityId) const
    {
        return false;
    }

    // Install a validated edit of the acting character's pack without spending
    // an attack. Rules that expose no pack edits leave the battle untouched.
    virtual bool replace_party_inventory(EntityId, std::span<const CarriedEquipment>)
    {
        return false;
    }

    // A testing tool changed a party member during the fight (its levels, its
    // pack, its spells): take the member as the campaign fields it now, at its
    // place in the fight and with what the fight has done to it. Rules that
    // cannot, or a fighter they cannot take again, leave the battle untouched.
    virtual bool take_changed_member(const Participant &)
    {
        return false;
    }

    // Preview the remaining movement range of a combatant, including one
    // selected outside its turn. Only legal_commands() can authorize a move.
    [[nodiscard]] virtual std::vector<Cell> movement_reach(EntityId actor) const = 0;

    // Legal moves and enemy weapon attacks available on arrival. This preview
    // does not roll dice or predict interruptions such as opportunity attacks.
    [[nodiscard]] virtual std::vector<MovePreview> move_previews() const = 0;

    // The squares traversed for a legal move, before reactions or other interruptions.
    [[nodiscard]] virtual std::vector<Cell> movement_path(EntityId actor,
                                                          Cell destination) const = 0;

    // Why the acting creature cannot use Aim Shot on the indicated enemy.
    [[nodiscard]] virtual std::optional<Message> ranged_target_refusal(EntityId) const
    {
        return std::nullopt;
    }

    // Project an offered area action without starting a cast or moving its cursor.
    // No value means this square is not a legal aim.
    [[nodiscard]] virtual std::optional<std::vector<Cell>> preview_area(const Command &, Cell) const
    {
        return std::nullopt;
    }

    // Transient, in the order the last successful command traversed the
    // squares. Reactions may have stopped the mover before its destination.
    [[nodiscard]] virtual std::span<const MovementCue> movement_cues() const noexcept
    {
        return {};
    }

    // A successful command replaces the last command's cues. They are
    // transient and never part of a saved encounter.
    [[nodiscard]] virtual std::span<const ProjectileCue> projectile_cues() const noexcept
    {
        return {};
    }

    [[nodiscard]] virtual std::span<const AttackCue> sweep_cues() const noexcept
    {
        return {};
    }

    // The last command's spells, in the order they went off, transient too.
    [[nodiscard]] virtual std::span<const SpellCue> spell_cues() const noexcept
    {
        return {};
    }

    // An optional weapon policy for player characters on Quick. Native
    // computer turns and modules without a separate policy keep their own AI.
    [[nodiscard]] virtual std::optional<Command>
    quick_weapon_choice(const std::vector<Command> &) const
    {
        return std::nullopt;
    }

    virtual bool submit(const Command &command) = 0;
    // A member under the player's command attacks its own side, as the
    // original allowed once asked: `turning` (the party's companions and the
    // creatures fighting beside it, as the game names them) go over to the
    // opposition for the rest of the fight.
    virtual void turn_against_party(const std::vector<EntityId> &turning) = 0;

    // Pool of Radiance's STING victory, Alt+X on a member's turn when the
    // player launched the game with --sting (cbtacts.pas, VictoryCheat):
    // every enemy drops dead and every turn ends, so the round ends in the
    // party's win. False, changing nothing, where the fight has no such
    // victory: only the original rules' Pool of Radiance fights have it.
    [[nodiscard]] virtual bool sting_victory()
    {
        return false;
    }

    [[nodiscard]] virtual std::string save() const = 0;

    // A battlefield preference applied by the application to new and restored fights.
    void block_downed_monsters(bool block) noexcept
    {
        forget_snapshot();
        block_downed_monsters_ = block;
    }

    [[nodiscard]] bool downed_monsters_block() const noexcept
    {
        return block_downed_monsters_;
    }

    // Interactive combat can pause for the player's Continue Battle choice
    // on the final downing, before the usual end-of-round resolution.
    void offer_continue_immediately(bool offer) noexcept
    {
        forget_snapshot();
        offer_continue_immediately_ = offer;
    }

    [[nodiscard]] bool offers_continue_immediately() const noexcept
    {
        return offer_continue_immediately_;
    }

    // What an area spell or item power (by the module's number for it, as a
    // cast, use or aim command's item names it) the caster would cast at
    // `aim` would likely do, as the caster can know it; nothing for a spell
    // that reaches no area, or a module that has no outlook (the SRD's).
    [[nodiscard]] virtual std::optional<AreaOutlook> area_outlook(EntityId caster, unsigned spell,
                                                                  Cell aim) const
    {
        (void)caster;
        (void)spell;
        (void)aim;
        return std::nullopt;
    }

    // The verdict on every aim of the spell that reaches anyone, under the
    // party's limits, as a computer-run caster judges them; none where
    // area_outlook has none.
    [[nodiscard]] virtual std::vector<JudgedAim> area_judgements(EntityId caster,
                                                                 unsigned spell) const
    {
        (void)caster;
        (void)spell;
        return {};
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    CombatSession() = default;
    CombatSession(const CombatSession &) = default;
    CombatSession(CombatSession &&) = default;
    CombatSession &operator=(const CombatSession &) = default;
    CombatSession &operator=(CombatSession &&) = default;

    // An implementation calls this before it changes anything a snapshot
    // shows, in each of its operations that change the fight. A module sets a
    // new session up before anyone can have asked for a snapshot of it.
    void forget_snapshot() noexcept
    {
        snapshot_.reset();
    }

  private:
    // What snapshot() and shared_snapshot() hand out, worked out anew.
    [[nodiscard]] virtual Snapshot build_snapshot() const = 0;

    mutable std::shared_ptr<const Snapshot> snapshot_;
    bool block_downed_monsters_{};
    bool offer_continue_immediately_{};
};

// The concerns of a rules module, one abstract interface each; RulesModule
// gathers them. Every operation is pure unless a module without the
// concern's feature has nothing to do: a module states each rule it applies,
// so a module that omits one fails to compile instead of failing in play
// (Effective C++ Item 34). A Core function takes the concern it uses.

// A module's identity, its fights and the options they run under.
class CombatRules
{
  public:
    virtual ~CombatRules() = default;
    [[nodiscard]] virtual Identity identity() const = 0;
    [[nodiscard]] virtual std::unique_ptr<CombatSession> create(Encounter encounter,
                                                                std::uint64_t seed) const = 0;
    [[nodiscard]] virtual std::unique_ptr<CombatSession>
    restore(std::string_view checkpoint) const = 0;
    // A monster participant's statistics, computed as a fight that fields it
    // computes them. Throws for a character or an unknown definition.
    [[nodiscard]] virtual CreatureStats creature_stats(const Participant &creature) const = 0;

    // Leaves monster abilities out of later fights: "ability" for every
    // creature, "ability creature" for one (the game's options and its
    // difficulty). The identity saves carry stays the same. A module without
    // monster abilities has nothing to leave out.
    virtual void switch_off_abilities(std::vector<std::string> abilities)
    {
        (void)abilities;
    }

    // Plays in later fights the gazes a game registers but its original
    // never runs (Pools of Darkness's paralyzing and charming gazes, its
    // effects 114 and 124: the game's option, off by default). A module
    // without them has nothing to play.
    virtual void play_unplayed_gazes(bool played)
    {
        (void)played;
    }

    // Whether later fights move as the original game does (the game's
    // Original movement option, on by default; docs/CAMPAIGN-GUIDE.md). A
    // module without the original's movement has nothing to change.
    virtual void move_as_the_original(bool on)
    {
        (void)on;
    }

    // Whether later fights spare elves from a ghoul's paralyzing touch, the
    // AD&D 2nd edition rule (Gateway to the Savage Frontier's option, off by
    // default: its original's ghouls paralyze elves too). A module without
    // such ghouls has nothing to change.
    virtual void spare_elves_from_ghouls(bool on)
    {
        (void)on;
    }

    // Whether in later fights only a weapon of +2 or better harms the stone
    // golem (Gateway to the Savage Frontier's option, off by default: its
    // original's golem takes harm from any magic weapon). A module without
    // that golem has nothing to change.
    virtual void harm_stone_golem_only_by_plus_two(bool on)
    {
        (void)on;
    }

    // The player's limits on the area spells a computer-run party member
    // casts in later fights (the Options screen's Party area spells). A
    // module whose computer does not weigh area spells has nothing to change.
    virtual void limit_party_area_spells(const AreaSpellLimits &limits)
    {
        (void)limits;
    }

    // Whether a member forgets the memorized spells its readied gear no
    // longer gives slots for as the gear comes off (the original's Ring of
    // Wizardry: the game's option, on by default), or keeps them memorized
    // but uncast until the gear is readied again. A module whose items give
    // no slots has nothing to change.
    virtual void forget_spells_past_worn_slots(bool on)
    {
        (void)on;
    }

    // Rebuild equipment-dependent maximum HP. On load the saved current HP
    // already includes the change, so there is no live state to adjust.
    virtual void apply_gear_hit_points(CharacterSheet &, VitalState * /*state*/,
                                       std::span<const std::string> /*gear_before*/,
                                       std::span<const std::string> /*gear_after*/) const
    {
    }

    // As a member's readied gear goes from `gear_before` to `gear_after`:
    // the memorized spells it no longer has slots for, forgotten from
    // `state` when the option above is on. A module whose items give no
    // slots forgets none.
    virtual void forget_spells_lost_with_gear(VitalState &state, const CharacterSheet &sheet,
                                              std::span<const std::string> gear_before,
                                              std::span<const std::string> gear_after) const
    {
        (void)state;
        (void)sheet;
        (void)gear_before;
        (void)gear_after;
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    CombatRules() = default;
    CombatRules(const CombatRules &) = default;
    CombatRules(CombatRules &&) = default;
    CombatRules &operator=(const CombatRules &) = default;
    CombatRules &operator=(CombatRules &&) = default;
};

struct InventoryLoad
{
    unsigned carried{}, capacity{}; // Hundredths of a pound, or the native game's weight units.
    bool native_units{};
    int free_movement_feet{}, loaded_movement_feet{};
};

// Items: what they are, who can use them, and what coins buy them.
class EquipmentRules
{
  public:
    virtual ~EquipmentRules() = default;
    [[nodiscard]] virtual EquipmentInfo equipment_info(std::string_view) const = 0;
    // The most weight, in pounds, the character can carry.
    [[nodiscard]] virtual unsigned carrying_capacity_pounds(const CharacterSheet &) const = 0;

    [[nodiscard]] virtual InventoryLoad inventory_load(const CharacterSheet &sheet,
                                                       std::span<const std::string>,
                                                       unsigned carried, std::string_view) const
    {
        return {carried, carrying_capacity_pounds(sheet) * 100u};
    }

    // Whether the character can use the item fully: trained with it when it
    // is a weapon, armor or a shield, and able to use it at all otherwise.
    // An item may still be carried, and gear equipped, when it cannot.
    [[nodiscard]] virtual bool can_use_item(const CharacterSheet &, std::string_view) const = 0;
    [[nodiscard]] virtual std::vector<EquipmentChoice>
    equipment_choices(const CharacterSheet &, std::span<const std::string>, unsigned) const = 0;
    [[nodiscard]] virtual EquipmentChange equipment_change(const CharacterSheet &,
                                                           std::span<const std::string> candidates,
                                                           unsigned selected,
                                                           EquipmentOperation) const = 0;

    // What keeps an item the rules above allow out of this wielder's hand; by
    // default nothing does.
    [[nodiscard]] virtual WielderRebuff wielder_rebuff(const CharacterSheet &, const VitalState &,
                                                       std::span<const std::string> /*gear*/,
                                                       std::string_view /*item*/) const
    {
        return {};
    }

    // Whether the item turns whoever readies it to stone; by default none does.
    [[nodiscard]] virtual bool stones_wielder(std::string_view /*item*/) const
    {
        return false;
    }

    // The readied items, by their indices in `readied`, that stand in the
    // way of readying `item`, so that equipment_change refuses it beside
    // them: the ones a swap puts away. None where the rules cannot tell
    // which, and by default.
    [[nodiscard]] virtual std::vector<unsigned>
    readied_in_the_way(const CharacterSheet &sheet, std::span<const std::string> readied,
                       std::string_view item) const
    {
        (void)sheet;
        (void)readied;
        (void)item;
        return {};
    }

    // Auto-equip's comparison of gear (EQUIP-1): the gear as it would be
    // equipped, rated against a target's Armor Class.
    [[nodiscard]] virtual GearRating gear_rating(const CharacterSheet &,
                                                 std::span<const std::string> gear,
                                                 int target_armor_class) const = 0;
    // The attack the gear's weapon makes, ranged for a bow, crossbow or
    // sling; none when the gear holds no weapon. The target uses the same
    // ascending AC benchmark as gear_rating.
    [[nodiscard]] virtual std::optional<WeaponAttackView>
    weapon_attack(const CharacterSheet &, std::span<const std::string> gear,
                  int target_armor_class) const = 0;

    // Whether the weapon shoots the item once both are readied: a bow its
    // arrows, a crossbow its quarrels. False for any other pair, and by
    // default.
    [[nodiscard]] virtual bool shoots(std::string_view weapon, std::string_view ammunition) const
    {
        (void)weapon;
        (void)ammunition;
        return false;
    }

    // Whether the character is trained with an armor or shield key and has
    // the Strength it asks; any other item suits everyone.
    [[nodiscard]] virtual bool suits(const CharacterSheet &, std::string_view key) const = 0;

    // The member's sheet as the gear it has readied makes it: the original
    // rules' girdles, gauntlets and rings change its scores, thief skills
    // and spell slots while worn. The sheet itself by default.
    [[nodiscard]] virtual CharacterSheet sheet_as_worn(const CharacterSheet &sheet,
                                                       std::span<const std::string> gear) const;

    // Equipment-derived immunities applied when this character receives a spell or temple service.
    [[nodiscard]] virtual CharacterSheet spell_target_as_worn(const CharacterSheet &sheet,
                                                              std::span<const std::string>) const;

    // A note on what an item does for the member, as the inventory shows it;
    // empty when the rules have none.
    [[nodiscard]] virtual std::string equipment_note(const CharacterSheet &sheet,
                                                     std::string_view item) const
    {
        (void)sheet;
        (void)item;
        return {};
    }

    // Whether a member can use the item outside combat: a potion it drinks,
    // the Manual it reads (MAGIC-3).
    [[nodiscard]] virtual bool usable_outside_combat(std::string_view item) const
    {
        (void)item;
        return false;
    }

    // Whether the item is cursed, so that once worn it stays on until Remove
    // Curse lets its wearer put it down (MAGIC-1): by its key's power, or the
    // original's record's flag.
    [[nodiscard]] virtual bool cursed_item(std::string_view item) const;

    [[nodiscard]] virtual CursedItemRelief cursed_item_relief() const
    {
        return CursedItemRelief::all_worn_lost;
    }

    // Whether the rules play the original's records as they are, as the
    // original rules do: items keyed by their records (por::original_item_key)
    // and monsters by theirs (CreatureId::key()), rather than converted to the
    // rules' own catalog.
    [[nodiscard]] virtual bool plays_original_records() const
    {
        return false;
    }

    // Whether a native inventory record stores spell entries in its charge bytes.
    [[nodiscard]] virtual bool original_scroll_item(unsigned /*type*/, unsigned /*slot*/) const
    {
        return false;
    }

    // What each coin, copper to platinum, is worth in 200ths of a gold piece:
    // the SRD's rates by default (10 sp, 2 ep or 1/10 pp to the gold piece).
    [[nodiscard]] virtual std::size_t price_coin() const
    {
        return 3;
    }

    [[nodiscard]] virtual std::array<std::uint64_t, 5> coin_worth() const
    {
        return {2, 20, 100, 200, 2000};
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    EquipmentRules() = default;
    EquipmentRules(const EquipmentRules &) = default;
    EquipmentRules(EquipmentRules &&) = default;
    EquipmentRules &operator=(const EquipmentRules &) = default;
    EquipmentRules &operator=(EquipmentRules &&) = default;
};

// Ability checks outside a fight.
class CheckRules
{
  public:
    virtual ~CheckRules() = default;
    // An empty skill is a plain ability check. No default: an override cannot
    // redefine one (Effective C++ Item 37).
    [[nodiscard]] virtual AbilityCheckModifier ability_check(const CharacterSheet &,
                                                             std::span<const std::string> gear,
                                                             Ability ability,
                                                             std::string_view skill) const = 0;
    // The chance in percent that the member climbs a sheer wall without rope,
    // such as the Cadorna Textile House's dry well: a Rogue wearing no armor or
    // Light armor makes a Strength (Athletics) check against DC 15; anyone
    // else cannot (CADORNA-1).
    [[nodiscard]] virtual unsigned climbing_chance(const CharacterSheet &, const VitalState &,
                                                   std::span<const std::string> gear) const = 0;
    // The chance in percent that an ability check reaches `difficulty`, as
    // roll_ability_check rolls it.
    [[nodiscard]] virtual unsigned check_chance(const CharacterSheet &, const VitalState &,
                                                std::span<const std::string> gear, Ability ability,
                                                std::string_view skill, int difficulty) const = 0;
    // Rolls that check outside combat, advancing the campaign service random
    // state. The state's conditions, such as Poisoned, can hinder it.
    [[nodiscard]] virtual AbilityCheckRoll
    roll_ability_check(const CharacterSheet &, const VitalState &,
                       std::span<const std::string> gear, Ability ability, std::string_view skill,
                       RandomState &random_state) const = 0;

    // A check whose rules also depend on the requested difficulty, such as
    // Original Rules' distinct ordinary and magically locked door tables.
    // A module using the same roll at every difficulty keeps its usual check.
    [[nodiscard]] virtual AbilityCheckRoll roll_ability_check_against(
        const CharacterSheet &sheet, const VitalState &state, std::span<const std::string> gear,
        Ability ability, std::string_view skill, int difficulty, RandomState &random_state) const
    {
        (void)difficulty;
        return roll_ability_check(sheet, state, gear, ability, skill, random_state);
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    CheckRules() = default;
    CheckRules(const CheckRules &) = default;
    CheckRules(CheckRules &&) = default;
    CheckRules &operator=(const CheckRules &) = default;
    CheckRules &operator=(CheckRules &&) = default;
};

// A character's profile, spells, experience, levels and training, and what
// changes it for good.
class AdvancementRules
{
  public:
    virtual ~AdvancementRules() = default;
    [[nodiscard]] virtual CharacterProfile
    character_profile(const CharacterSheet &, std::span<const std::string>) const = 0;

    // An original script's effect lookup against the module's current
    // profile and lasting state. Empty when this rules module has no such
    // effect bank; interpreting its IDs remains the module's responsibility.
    [[nodiscard]] virtual std::optional<bool> script_has_effect(const CharacterProfile &,
                                                                const VitalState &, unsigned) const
    {
        return std::nullopt;
    }

    [[nodiscard]] virtual SpellAccess spell_access(const CharacterSheet &) const = 0;
    [[nodiscard]] virtual SpellChoiceOptions spell_choice_options(const CharacterSheet &,
                                                                  SpellChoiceContext) const = 0;

    // Check choices against current equipment before resting. Historical
    // replay only knows the character's own sheet and uses apply_spell_choices.
    virtual void validate_rest_preparations(const CharacterSheet &, const SpellChoices &,
                                            SpellChoiceContext) const
    {
    }

    // No default for the completeness: an override cannot redefine one
    // (Effective C++ Item 37), and every caller says which it means.
    virtual void apply_spell_choices(CharacterSheet &, const SpellChoices &, SpellChoiceContext,
                                     ChoiceCompleteness) const = 0;

    // Whether characters gain levels only by training at a hall that teaches
    // their classes, for a fee, as the original's do; otherwise anywhere.
    [[nodiscard]] virtual bool trains_at_halls() const
    {
        return false;
    }

    // The classes (stable IDs) a level gained with this much experience
    // raises; none when the character is not ready.
    [[nodiscard]] virtual std::vector<std::string> classes_to_train(const CharacterSheet &sheet,
                                                                    unsigned experience) const
    {
        (void)sheet;
        (void)experience;
        return {};
    }

    // Whether a character with this much experience may gain a level now: by
    // default when it has the next level's experience (experience_for_level).
    [[nodiscard]] virtual bool ready_to_advance(const CharacterSheet &sheet,
                                                unsigned experience) const
    {
        const auto level = advancement_options(sheet).level;
        return level && experience >= experience_for_level(level);
    }

    // Rolls what gaining a level leaves to chance into the choice's
    // rules_data before advance_character() makes it. Nothing by default.
    virtual void roll_advancement(const CharacterSheet &sheet, unsigned experience,
                                  AdvancementChoice &choice, RandomState &random_state) const
    {
        (void)sheet;
        (void)experience;
        (void)choice;
        (void)random_state;
    }

    // The experience a member keeps after gaining a level from `before`; all
    // of it by default.
    [[nodiscard]] virtual unsigned experience_after_advance(const CharacterSheet &before,
                                                            unsigned experience) const
    {
        (void)before;
        return experience;
    }

    // A sequel's conversion of a character's wounds and unspent resources.
    // No override keeps the destination's ordinary new-character state.
    [[nodiscard]] virtual std::optional<VitalState> imported_state(const CharacterSheet &from,
                                                                   const VitalState &state,
                                                                   const CharacterSheet &to) const
    {
        (void)from;
        (void)state;
        (void)to;
        return std::nullopt;
    }

    // A scripted permanent loss, recorded as a replayable history entry.
    // Modules without a scripted drain keep the default unsupported result.
    [[nodiscard]] virtual std::optional<AdvancementChoice>
    scripted_level_drain(const CharacterSheet &sheet, RandomState &random) const
    {
        (void)sheet;
        (void)random;
        return std::nullopt;
    }

    // What a fight, or an item used outside one, left on a character for
    // good beyond its vital state (the original rules' level drain and the
    // years its age changed by), as level history entries the character takes
    // in order (advance_character); none by default.
    [[nodiscard]] virtual std::vector<AdvancementChoice>
    lasting_changes(const CharacterSheet &sheet, const VitalState &after_fight) const
    {
        (void)sheet;
        (void)after_fight;
        return {};
    }

    // The experience a member has after taking a lasting change: the original
    // rules' Restoration raises it to what the level given back needs
    // (`after` is the sheet with the change taken); unchanged by default.
    [[nodiscard]] virtual unsigned experience_after_lasting_change(const CharacterSheet &after,
                                                                   const AdvancementChoice &change,
                                                                   unsigned experience) const
    {
        (void)after;
        (void)change;
        return experience;
    }

    // Synchronize a newly joined or loaded member with the campaign calendar.
    [[nodiscard]] virtual std::optional<AdvancementChoice> join_calendar(const CharacterSheet &,
                                                                         std::uint64_t) const
    {
        return std::nullopt;
    }

    // What the campaign's clock going from minute `from` to `to` changes on a
    // character for good (under the original rules' AD&D aging, a year of age
    // for each year of the clock; Unlimited Adventures' rot, the Charisma it
    // took), its state as the time left it (pass_time), as level history
    // entries it takes in order; none by default.
    [[nodiscard]] virtual std::vector<AdvancementChoice> clock_changes(const CharacterSheet &sheet,
                                                                       const VitalState &state,
                                                                       std::uint64_t from,
                                                                       std::uint64_t to) const
    {
        (void)sheet;
        (void)state;
        (void)from;
        (void)to;
        return {};
    }

    // What being brought back from death left on a character for good (the
    // original rules' Constitution and Hit Points lost to Raise Dead), as
    // level history entries the character takes in order; none by default.
    // `sheet` is the character's as it lay dead.
    [[nodiscard]] std::vector<AdvancementChoice> revival_changes(const CharacterSheet &sheet,
                                                                 Revival by) const
    {
        VitalState state;
        return revival_changes(sheet, by, state);
    }

    // The live transaction also consumes any one-time waiver before recording
    // changes, so replaying a permanent change requires no transient effects.
    [[nodiscard]] virtual std::vector<AdvancementChoice>
    revival_changes(const CharacterSheet &sheet, Revival by, VitalState &state) const
    {
        (void)sheet;
        (void)by;
        (void)state;
        return {};
    }

    // Whether this character can receive a campaign or script XP award.
    // The default retains the campaign's ordinary living-member policy.
    [[nodiscard]] virtual bool receives_experience(const CharacterSheet &sheet,
                                                   const VitalState &state) const
    {
        (void)sheet;
        return !state.dead;
    }

    // A member's share of an award of experience; all of it by default.
    [[nodiscard]] virtual unsigned experience_share(const CharacterSheet &sheet,
                                                    unsigned award) const
    {
        (void)sheet;
        return award;
    }

    [[nodiscard]] virtual unsigned experience_for_level(unsigned level) const = 0;
    // The choices a finished rest lets the character change, each with its
    // current picks; empty when there are none.
    [[nodiscard]] virtual std::vector<TrainingReplacementOptions>
    rest_training_options(const CharacterSheet &, RestKind) const = 0;
    [[nodiscard]] virtual std::vector<TrainingChoiceGroup>
    training_options(const CharacterSheet &) const = 0;
    // A training hall's skills for a member of the hall's classes (stable class
    // IDs): each option ID is the whole grant, "skill:<id>" or "expertise:<id>".
    [[nodiscard]] virtual TrainingChoiceGroup
    hall_training_options(const CharacterSheet &, std::span<const std::string> class_ids) const = 0;
    // Adds one hall-trained skill or Expertise at the sheet's level. Atomic.
    virtual void train_at_hall(CharacterSheet &, std::string_view grant) const = 0;
    [[nodiscard]] virtual AdvancementOptions advancement_options(const CharacterSheet &) const = 0;
    // The classes the character's next level may be taken in (MULTI-1): the
    // starting class, its other classes, then every other class. One whose
    // prerequisites the character does not meet is unavailable, and its
    // description names them. Empty at the level cap.
    [[nodiscard]] virtual std::vector<AdvancementOption>
    advancement_classes(const CharacterSheet &) const = 0;
    [[nodiscard]] virtual AdvancementOptions
    advancement_options(const CharacterSheet &sheet, const AdvancementChoice &) const = 0;
    [[nodiscard]] virtual AdvancementChoice default_advancement(const CharacterSheet &) const = 0;
    // The sheet a level-up's spell choices are offered for: one level higher,
    // with the choice's features that change them (such as a Fighting Style).
    [[nodiscard]] virtual CharacterSheet spell_choice_sheet(const CharacterSheet &,
                                                            const AdvancementChoice &) const = 0;
    // The only form a module overrides; default_advancement() supplies the
    // choice when the player makes none. False means this module's supported
    // advancement ceiling was reached.
    virtual bool advance_character(CharacterSheet &sheet, VitalState &state,
                                   const AdvancementChoice &) const = 0;

    // Takes a level a saved character already gained. A module whose rules have
    // since come to ask for more at that level leaves the new choice open
    // instead of refusing the save.
    virtual bool replay_advancement(CharacterSheet &sheet, VitalState &state,
                                    const AdvancementChoice &choice) const
    {
        return advance_character(sheet, state, choice);
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    AdvancementRules() = default;
    AdvancementRules(const AdvancementRules &) = default;
    AdvancementRules(AdvancementRules &&) = default;
    AdvancementRules &operator=(const AdvancementRules &) = default;
    AdvancementRules &operator=(AdvancementRules &&) = default;
};

// A member's vital state outside a fight: rests and the time that passes,
// its Hit Points, status effects and hazards.
class RestRules
{
  public:
    virtual ~RestRules() = default;
    virtual void recover(VitalState &state, const CharacterSheet &sheet) const = 0;

    // Whether a long rest lasts as long as the player chooses, heals by its
    // whole days and gives a caster its spells only as it memorizes them,
    // each taking the rules' preparation time (the original rules' camp).
    // The campaign then calls recover_days() and end_rest() instead of
    // recover().
    [[nodiscard]] virtual bool rests_any_length() const
    {
        return false;
    }

    // A rest's whole days, each healing as the rules' day of rest does.
    virtual void recover_days(VitalState &state, const CharacterSheet &sheet, unsigned days) const
    {
        (void)state;
        (void)sheet;
        (void)days;
    }

    // The rest is over for the member: its spells are those it memorized.
    virtual void end_rest(VitalState &state, const CharacterSheet &sheet) const
    {
        (void)state;
        (void)sheet;
    }

    // The spells the member has memorized and not cast, by id, a copy each
    // (Secret's camp Fix rolls the cures among them); none by default.
    [[nodiscard]] virtual std::vector<std::string> memorized_spells(const CharacterSheet &sheet,
                                                                    const VitalState &state) const
    {
        (void)sheet;
        (void)state;
        return {};
    }

    // The spells `choices` memorizes anew: those beyond the member's spells
    // memorized and not cast, whose memorizing takes the preparation time
    // (preparation_finishes), in the order the rest finishes them.
    [[nodiscard]] virtual std::vector<MemorizedAnew>
    memorizing_anew(const CharacterSheet &sheet, const VitalState &state,
                    const SpellChoices &choices) const
    {
        (void)sheet;
        (void)state;
        (void)choices;
        return {};
    }

    // The levels of the spells memorizing_anew finds, in its order.
    [[nodiscard]] std::vector<unsigned> memorizing_levels(const CharacterSheet &sheet,
                                                          const VitalState &state,
                                                          const SpellChoices &choices) const
    {
        std::vector<unsigned> levels;
        for (const auto &spell : memorizing_anew(sheet, state, choices))
        {
            levels.push_back(spell.level);
        }
        return levels;
    }

    [[nodiscard]] virtual RecoveryInfo recovery_info(const CharacterSheet &,
                                                     const VitalState &) const = 0;
    // Advances module-owned lasting effects for a group in deterministic order.
    // A duration, not a bare count, so minutes or the dice state cannot be
    // passed where milliseconds belong (Effective C++ Item 18). A zero
    // duration changes no vitals and draws nothing, so a caller may skip the call.
    virtual void elapse(std::span<Participant>, std::chrono::milliseconds, RandomState &) const = 0;

    // Time passes for a member outside a fight, the campaign's clock going
    // from minute `from` to `to` (the original rules' conditions running down
    // and diseases wasting as the original counts time); nothing by default.
    virtual void pass_time(VitalState &state, const CharacterSheet &sheet, std::uint64_t from,
                           std::uint64_t to) const
    {
        (void)state;
        (void)sheet;
        (void)from;
        (void)to;
    }

    // Whether a carried item stays with its member as it is now: an item a
    // spell made (the original's Spiritual Hammer) goes when its spell ends.
    // Every item stays by default.
    [[nodiscard]] virtual bool item_lasts(const VitalState &state, const CharacterSheet &sheet,
                                          std::string_view definition) const
    {
        (void)state;
        (void)sheet;
        (void)definition;
        return true;
    }

    virtual void validate_character_state(const CharacterSheet &, const VitalState &) const = 0;
    [[nodiscard]] virtual RestPolicy long_rest_policy() const = 0;
    [[nodiscard]] virtual RestPolicy short_rest_policy() const = 0;
    virtual void set_hit_points(VitalState &, const CharacterSheet &, int) const = 0;
    // `gear` is what the member wears, so the attack meets its armor and shield.
    [[nodiscard]] virtual HazardAttackResult
    hazard_attack(VitalState &state, const CharacterSheet &sheet, std::span<const std::string> gear,
                  const HazardAttack &attack, RandomState &random_state) const = 0;

    // A script turns the member to stone (Pool of Radiance's status 87h,
    // which Valjevo Castle's trap door writes): a statue until Stone to
    // Flesh, or under the SRD rules Petrified until Greater Restoration. By
    // default nothing changes.
    virtual void turn_to_stone(VitalState &state, const CharacterSheet &sheet) const
    {
        (void)state;
        (void)sheet;
    }

    // What the member, with its readied `gear`, adds to a saving throw of
    // this ability out of a fight, which a script's own d20 is read against
    // (the SRD rules); none for rules whose saves are numbers of their own.
    [[nodiscard]] virtual std::optional<int> saving_throw_bonus(const CharacterSheet &sheet,
                                                                std::span<const std::string> gear,
                                                                Ability ability) const
    {
        (void)sheet;
        (void)gear;
        (void)ability;
        return std::nullopt;
    }

    // The current Hit Point maximum, which a lasting effect such as Aid raises
    // above the sheet's.
    [[nodiscard]] virtual int hit_point_maximum(const CharacterSheet &,
                                                const VitalState &) const = 0;
    // The member's status effects outside combat, such as Aid or a used
    // Relentless Endurance.
    [[nodiscard]] virtual std::vector<StatusEffectView>
    status_effects(const CharacterSheet &, const VitalState &) const = 0;

    // Those the member's readied `gear` gives it, where the rules keep them
    // apart from the member's own.
    [[nodiscard]] virtual std::vector<StatusEffectView>
    gear_effects(const CharacterSheet &sheet, std::span<const std::string> gear) const
    {
        (void)sheet;
        (void)gear;
        return {};
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    RestRules() = default;
    RestRules(const RestRules &) = default;
    RestRules(RestRules &&) = default;
    RestRules &operator=(const RestRules &) = default;
    RestRules &operator=(RestRules &&) = default;
};

// What a spell cast, or an item used, outside a fight comes to when the gear
// worn makes it go astray: a memorized spell always stays, an item's use may not.
enum class CampMiscast
{
    none,
    keeps_use,
    spends_use
};

// Magic outside a fight: camp actions, potions, scrolls and spellbooks,
// exploration spells and the temple's services.
class CampMagicRules
{
  public:
    virtual ~CampMagicRules() = default;

    [[nodiscard]] virtual int friends_bonus(const CharacterSheet &, const VitalState &) const
    {
        return 0;
    }

    [[nodiscard]] virtual std::vector<CampAction> camp_actions(const CharacterSheet &,
                                                               const VitalState &) const = 0;

    [[nodiscard]] virtual bool camp_action_needs_confirmation(const CharacterSheet &,
                                                              const VitalState &,
                                                              std::string_view) const
    {
        return false;
    }

    // Whether the spell or item a member uses now goes astray, for the gear it
    // wears; rolled anew for each.
    [[nodiscard]] virtual CampMiscast camp_miscast(const CharacterSheet &user,
                                                   std::span<const std::string> gear,
                                                   RandomState &random_state) const
    {
        (void)user;
        (void)gear;
        (void)random_state;
        return CampMiscast::none;
    }

    // Uses one of camp_actions() on the target. A character acting on itself
    // passes the same VitalState as both user and target.
    virtual void use_camp_action(const CharacterSheet &user, VitalState &user_state,
                                 const CharacterSheet &target, VitalState &target_state,
                                 std::string_view action, RandomState &random_state) const = 0;

    // Drinks a potion the member carries, outside combat (MAGIC-3): a healing
    // potion restores its Hit Points and a Potion of Giant Strength starts its
    // hour. Throws for a potion that works only in combat, or that would do
    // nothing.
    virtual void drink_potion(const CharacterSheet &, VitalState &, std::string_view item,
                              RandomState &random_state) const = 0;
    // Uses a whole_party camp action on the members it chooses among `party`,
    // which may include the user's own state.
    virtual void use_party_camp_action(const CharacterSheet &user, VitalState &user_state,
                                       std::span<CampTarget> party, std::string_view action,
                                       RandomState &random_state) const = 0;
    // The spells the member can read outside combat from the scroll whose key
    // is `scroll` (MAGIC-6): an action for each spell on it that works outside
    // combat, none when the member cannot read the scroll.
    [[nodiscard]] virtual std::vector<CampAction>
    scroll_actions(const CharacterSheet &, const VitalState &, std::string_view scroll) const = 0;

    // The scroll actions that require a shopkeeper as their target.
    [[nodiscard]] virtual std::vector<CampAction>
    shopkeeper_scroll_actions(const CharacterSheet &, const VitalState &, std::string_view) const
    {
        return {};
    }

    [[nodiscard]] virtual bool use_shopkeeper_scroll(const CharacterSheet &, VitalState &,
                                                     std::string_view, std::string_view,
                                                     RandomState &) const
    {
        throw std::runtime_error("These rules read no scrolls on shopkeepers");
    }

    // Whether reading reveals the hidden names on a native scroll of this equipment slot.
    [[nodiscard]] virtual bool reveals_scroll(const CharacterSheet &, const VitalState &,
                                              unsigned /*slot*/) const
    {
        return false;
    }

    // Reads one of scroll_actions() from an original scroll (`scroll`, a
    // record's key), for rules that play the original records, as
    // use_camp_action() and use_party_camp_action() use a camp action; the
    // campaign erases the spell from the scroll. Rules that read the
    // campaign's scroll keys read them through rest_resources(). This form
    // reads out of the water. The other has no default: an override cannot
    // redefine one (Effective C++ Item 37).
    [[nodiscard]] bool use_original_scroll(const CharacterSheet &user, VitalState &user_state,
                                           const CharacterSheet &target, VitalState &target_state,
                                           std::string_view scroll, std::string_view action,
                                           RandomState &random_state) const
    {
        return use_original_scroll(user, user_state, target, target_state, scroll, action,
                                   random_state, false);
    }

    [[nodiscard]] virtual bool use_original_scroll(const CharacterSheet &user,
                                                   VitalState &user_state,
                                                   const CharacterSheet &target,
                                                   VitalState &target_state,
                                                   std::string_view scroll, std::string_view action,
                                                   RandomState &random_state, bool underwater) const
    {
        (void)underwater;
        (void)user;
        (void)user_state;
        (void)target;
        (void)target_state;
        (void)scroll;
        (void)action;
        (void)random_state;
        throw std::runtime_error("These rules read no original scrolls");
    }

    [[nodiscard]] virtual bool
    use_original_party_scroll(const CharacterSheet &user, VitalState &user_state,
                              std::span<CampTarget> party, std::string_view scroll,
                              std::string_view action, RandomState &random_state) const
    {
        (void)user;
        (void)user_state;
        (void)party;
        (void)scroll;
        (void)action;
        (void)random_state;
        throw std::runtime_error("These rules read no original scrolls");
    }

    // What the camp action `action`, or the scroll action read so, leaves the
    // campaign to keep once used by `caster` (CampSpellOutcome); nothing by
    // default. This form passes a state with nothing on it; the other has no
    // default (Effective C++ Item 37).
    [[nodiscard]] CampSpellOutcome camp_spell_outcome(const CharacterSheet &caster,
                                                      std::string_view action) const
    {
        return camp_spell_outcome(caster, action, VitalState{});
    }

    [[nodiscard]] virtual CampSpellOutcome camp_spell_outcome(const CharacterSheet &caster,
                                                              std::string_view action,
                                                              const VitalState &) const
    {
        (void)caster;
        (void)action;
        return {};
    }

    // The spell's level when the member can copy it into a spellbook (MAGIC-6):
    // a Wizard spell of a level the Wizard can prepare, not yet in its book.
    [[nodiscard]] virtual std::optional<unsigned>
    copyable_spell_level(const CharacterSheet &, std::string_view spell) const = 0;

    // The spells the member can copy into its spellbook from an original
    // scroll (`scroll`, a record's key), for rules that play the original
    // records: each by the record's spell byte it is on. Empty for rules that
    // read the campaign's scroll keys (copyable_spell_level). This form
    // passes no bundle name flags; the other has no default (Effective C++
    // Item 37).
    [[nodiscard]] std::vector<ScrollCopy> scroll_copies(const CharacterSheet &sheet,
                                                        const VitalState &state,
                                                        std::string_view scroll) const
    {
        return scroll_copies(sheet, state, scroll, std::nullopt);
    }

    [[nodiscard]] virtual std::vector<ScrollCopy>
    scroll_copies(const CharacterSheet &, const VitalState &, std::string_view /*scroll*/,
                  std::optional<unsigned> /*bundle name flags*/) const
    {
        return {};
    }

    // Every spell the member reads on the scroll whose key is `scroll`, in the
    // scroll's order, each with why the member cannot copy it into its
    // spellbook when it cannot; none when the member cannot read the scroll.
    // The inventory explains a refused spell with it. What may be copied is
    // still scroll_copies()' and copyable_spell_level()'s to say.
    [[nodiscard]] virtual std::vector<ScrollCopy>
    scroll_readings(const CharacterSheet &, const VitalState &, std::string_view scroll,
                    std::optional<unsigned> bundle_name_flags) const = 0;

    // How long copying a spell of `level` into a spellbook takes: two hours a
    // spell level (MAGIC-6).
    [[nodiscard]] virtual std::chrono::minutes copying_time(unsigned level) const
    {
        return std::chrono::hours{2 * level};
    }

    // The spells marked on an original scroll to be scribed at its carrier's
    // next rest (the original rules' scribing), each by the record's spell
    // byte; none for rules that copy at once.
    [[nodiscard]] virtual std::vector<ScrollCopy>
    pending_scribing(const CharacterSheet &, std::string_view /*scroll*/) const
    {
        return {};
    }

    // When a rest that scribes or memorizes spells of these levels, in this
    // order, has done each, from the rest's start (the original rules'
    // preparation time); none for no spells.
    [[nodiscard]] virtual std::vector<std::chrono::minutes>
    preparation_finishes(std::span<const unsigned> /*levels*/) const
    {
        return {};
    }

    // The least time such a rest takes: when its last spell is done.
    [[nodiscard]] std::chrono::minutes preparation_time(std::span<const unsigned> levels) const
    {
        const auto finishes = preparation_finishes(levels);
        return finishes.empty() ? std::chrono::minutes{} : finishes.back();
    }

    // The spells the member can write on a scroll (MAGIC-6): those on its
    // class's list it can cast, with a slot of the spell's level or a Mystic
    // Arcanum. No cantrip; writing spends no slot.
    [[nodiscard]] virtual std::vector<ScrollWriting>
    writable_spells(const CharacterSheet &) const = 0;

    // Gold coins a camp action on `target` takes from the party purse, such as
    // Revivify's offering.
    [[nodiscard]] virtual unsigned camp_action_gold(const CharacterSheet &target,
                                                    std::string_view action) const
    {
        (void)target;
        (void)action;
        return 0;
    }

    // The same, for an action whose price depends on the target's state, such
    // as a simulacrum's repair.
    [[nodiscard]] virtual unsigned camp_action_gold(const CharacterSheet &target,
                                                    const VitalState &target_state,
                                                    std::string_view action) const
    {
        (void)target_state;
        return camp_action_gold(target, action);
    }

    // The state of a new simulacrum of `original` (SRD 5.2.1 p. 162), made
    // after use_camp_action() has cast the spell; the campaign adds it to the
    // party.
    [[nodiscard]] virtual VitalState simulacrum_state(const CharacterSheet &original) const
    {
        (void)original;
        throw std::runtime_error("This rules module has no Simulacrum");
    }

    // The species of a body Reincarnate forms (SRD 5.2.1 p. 158), rolled
    // with `random_state`; use_camp_action() has revived the member.
    [[nodiscard]] virtual std::string reincarnation_species(RandomState &random_state) const
    {
        (void)random_state;
        throw std::runtime_error("This rules module has no Reincarnate");
    }

    // A member's `state` fitted to its sheet `after` a change of body, from
    // `before`: what it had, within what the new body allows.
    [[nodiscard]] virtual VitalState fitted_state(const CharacterSheet &before,
                                                  const VitalState &state,
                                                  const CharacterSheet &after) const
    {
        (void)before;
        (void)after;
        return state;
    }

    // Whether the party's camp wards (Magic Circle) keep away every creature of
    // these definitions, so they cannot interrupt the rest.
    [[nodiscard]] virtual bool keeps_away(std::span<const CampTarget> party,
                                          std::span<const std::string> definitions) const
    {
        (void)party;
        (void)definitions;
        return false;
    }

    // A spell cast while exploring, such as Knock on a locked door.
    [[nodiscard]] virtual bool can_cast_exploration_spell(const CharacterSheet &,
                                                          const VitalState &,
                                                          std::string_view) const = 0;
    virtual void cast_exploration_spell(const CharacterSheet &caster, VitalState &state,
                                        std::string_view spell) const = 0;
    // Whether the temple's service would help the member: a Cure a wounded
    // living one, Raise Dead one dead up to ten days and not turned to dust,
    // Remove Curse one under a curse (the campaign adds its cursed items).
    [[nodiscard]] virtual bool temple_service_helps(const CharacterSheet &sheet,
                                                    const VitalState &state,
                                                    TempleService service) const = 0;

    // Whether a temple under these rules offers the service at all; every one
    // by default.
    [[nodiscard]] virtual bool offers_temple_service(TempleService service) const
    {
        (void)service;
        return true;
    }

    // Repair treats the active party for free. Each returned Restoration is
    // recorded by the campaign before asking the rules to finish the patient.
    [[nodiscard]] virtual bool offers_temple_repair() const
    {
        return false;
    }

    [[nodiscard]] virtual std::optional<AdvancementChoice>
    repair_temple_member(const CharacterSheet &, VitalState &) const
    {
        return std::nullopt;
    }

    // Casts the service on the member, as a temple's cleric with Wisdom +3;
    // throws when it would not help.
    virtual void temple_service(VitalState &state, const CharacterSheet &sheet,
                                TempleService service, RandomState &random_state) const = 0;

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    CampMagicRules() = default;
    CampMagicRules(const CampMagicRules &) = default;
    CampMagicRules(CampMagicRules &&) = default;
    CampMagicRules &operator=(const CampMagicRules &) = default;
    CampMagicRules &operator=(CampMagicRules &&) = default;
};

// The rest resources only some rules have (the SRD's): Hit Dice, temporary
// Hit Points, a Short Rest's choices, the training a rest replaces and the
// scrolls read outside a fight. A module offers them through
// RulesModule::rest_resources(), or none.
class RestResourceRules
{
  public:
    virtual ~RestResourceRules() = default;
    // A granting feature must establish entitlement and spend its costs before
    // calling this operation. The choice is explicit; pools never stack.
    virtual void grant_temporary_hit_points(VitalState &, const CharacterSheet &,
                                            const TemporaryHitPoints &,
                                            TemporaryHpChoice) const = 0;
    // The campaign must establish completed-rest eligibility before invoking
    // these resource operations. Each spend commits one die and its RNG draw.
    virtual void recover_short_rest(VitalState &, const CharacterSheet &) const = 0;
    [[nodiscard]] virtual Message recover_rest_choice(VitalState &, const CharacterSheet &,
                                                      std::string_view) const = 0;
    virtual HitDieResult spend_hit_die(VitalState &, const CharacterSheet &,
                                       RandomState &) const = 0;
    // Applies a legal edit: the selections name every pick of each choice they
    // change, and a choice they leave out keeps its picks. Returns the changed
    // choices' selections by group.
    virtual TrainingChoices replace_rest_training(CharacterSheet &,
                                                  std::span<const std::string>) const = 0;
    // Reads one of scroll_actions() as use_camp_action() or
    // use_party_camp_action() uses a camp action; the campaign erases the spell
    // from the scroll. False when the reading failed and did nothing, as Use
    // Magic Device's Arcana check can.
    [[nodiscard]] virtual bool use_scroll(const CharacterSheet &user, VitalState &user_state,
                                          const CharacterSheet &target, VitalState &target_state,
                                          std::string_view scroll, std::string_view action,
                                          RandomState &random_state) const = 0;
    [[nodiscard]] virtual bool use_party_scroll(const CharacterSheet &user, VitalState &user_state,
                                                std::span<CampTarget> party,
                                                std::string_view scroll, std::string_view action,
                                                RandomState &random_state) const = 0;

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    RestResourceRules() = default;
    RestResourceRules(const RestResourceRules &) = default;
    RestResourceRules(RestResourceRules &&) = default;
    RestResourceRules &operator=(const RestResourceRules &) = default;
    RestResourceRules &operator=(RestResourceRules &&) = default;
};

// The whole of a rules module: every concern, for the campaign that owns one.
class RulesModule : public CombatRules,
                    public EquipmentRules,
                    public CheckRules,
                    public AdvancementRules,
                    public RestRules,
                    public CampMagicRules
{
  public:
    ~RulesModule() override = default;

    // Rules that combine native loot stacks can copy themselves for a search
    // over independent copies of the party's packs.
    [[nodiscard]] virtual std::unique_ptr<RulesModule> clone() const
    {
        return {};
    }

    // The rest resources the module offers, or null for rules without them
    // (the original rules); the campaign tests the pointer instead of catching
    // an exception.
    [[nodiscard]] virtual const RestResourceRules *rest_resources() const
    {
        return nullptr;
    }

    // What a character sheet shows of the module's numbers part by part
    // (sheet_display.h), or null for rules whose sheets show none.
    [[nodiscard]] virtual const SheetDisplayRules *sheet_display() const
    {
        return nullptr;
    }

  protected:
    // Implementations may copy themselves (a session's rollback does), but an
    // interface reference must not copy or assign only its empty base part
    // (Effective C++ Items 5 and 6).
    RulesModule() = default;
    RulesModule(const RulesModule &) = default;
    RulesModule(RulesModule &&) = default;
    RulesModule &operator=(const RulesModule &) = default;
    RulesModule &operator=(RulesModule &&) = default;
};
} // namespace opengold::rules
#endif
