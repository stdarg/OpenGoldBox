#ifndef OPENGOLD_ORIGINAL_COMBAT_H
#define OPENGOLD_ORIGINAL_COMBAT_H
#include "opengold/original_rules.h"
#include "opengold/buck_rogers_combat.h"
#include <functional>
#include "opengold/pool_radiance.h"
#include "opengold/rules.h"

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Fights under the original rules (docs/CAMPAIGN-GUIDE.md, plan step 4): the
// rules module the game's combat runs through, and the numbers a creature
// fights with.
namespace opengold::original
{

// One of a creature's attack forms: how many it makes in two rounds and its
// damage dice.
struct AttackForm
{
    int rate_per_two_rounds{}, dice{}, sides{}, modifier{};
    bool operator==(const AttackForm &) const = default;
};

// A readied missile weapon: one whose type reaches past the next square
// (charhlp.pas, HasRangedWeapon).
struct Missile
{
    // Squares it reaches: its type's range less 1 (cbtacts.pas, CombatAimMenu).
    int range{1};
    // Its attacks in two rounds, never fewer than 2 (cbtacts.pas, RecalcAttacksLeft).
    int rate_per_two_rounds{2};
    // Its own ammunition: each throw spends one (darts, daggers, spears).
    bool thrown{};
    // Thrown with Strength too (a dagger, hand axe, spear or javelin): it
    // strikes an enemy next to it as in melee, shoots with one there, and may
    // guard (C_Item.PROPS_THROWABLE).
    bool throwable{};
    // Whether it has something to shoot: itself when thrown, the readied
    // arrows or quarrels it fires, or nothing at all for a sling
    // (charhlp.pas, FindDamagingRangedWeapon).
    bool loaded{};
    bool needs_no_ammunition{};
    // The count of what it shoots, 0 for a single item: one shot a round at
    // most, and gone after it (cbtacts.pas, MakeAttack).
    int quantity{};
    // What a thrown weapon's thrower fights with once the last has left its
    // hand: its THAC0, first attack and backstab with no weapon.
    int empty_handed_thac0{20};
    AttackForm empty_handed_attack{};
    bool empty_handed_backstabs{};

    bool operator==(const Missile &) const = default;
};

// The item a creature's blows land with, as defenses weigh it: its magic,
// whether it is silver, and its weapon class (ItemTemplate::damage_type: 0
// slashing, bit 0x01 piercing, bit 0x80 bludgeoning).
struct StrikingItem
{
    int plus{};
    bool silver{};
    int weapon_class{};
    // A quarrel named with Curse's word 135, which sends a rakshasa (its
    // effect 130) away for good (effhndlr.pas, EffBanishByWeapon).
    bool banishing{};
    // Pools of Darkness's blessed bolt (item type 74), which slays a
    // rakshasa (its effect 82; effhndlr.pas, EffBlessedBoltKills), or the
    // Unlimited Adventures kit's quarrel of slaying (type 4Ah), which slays
    // one with the kit's 82 the same way (effects.c, fx_slain_by_type).
    bool blessed_bolt{};
    // Its type may be thrown (property 10h: a dagger, dart, hand axe, spear
    // or javelin), however it strikes.
    bool thrown{};

    bool operator==(const StrikingItem &) const = default;
};

// Curse's effects that Pool of Radiance has under no number are numbered
// this much higher than Curse's own (canonical_effect).
inline constexpr int curse_effect_offset = 200;
// Secret of the Silver Blades' effects that neither earlier game has are
// numbered this much higher than Secret's own.
inline constexpr int secret_effect_offset = 400;
// Pools of Darkness's effects that no earlier game has, where Secret's
// number plus secret_effect_offset is another of Secret's effects, are
// numbered this much higher than Pools of Darkness's own (its others take
// secret_effect_offset, as Secret's do).
inline constexpr int darkness_effect_offset = 470;
// Unlimited Adventures' monster effects that no earlier game's effect does
// are numbered this much higher than the kit's own, which no handler plays.
inline constexpr int kit_effect_offset = 600;
// Gateway's own effects, which no earlier game's effect does, are numbered
// this much higher than Gateway's own; Treasures' past Pools of Darkness's
// (above 127) vga_effect_offset higher.
inline constexpr int gateway_effect_offset = 1000;
inline constexpr int vga_effect_offset = 1200;
// Champions reuses numbers for different powers, including draconian deaths.
inline constexpr int champions_effect_offset = 1400;

// The number the fight knows a game's own effect by (its records', items'
// and spells'): Pool of Radiance's as they are; Curse's that work as Pool of
// Radiance's of the same number as they are, its fumbling as Pool of
// Radiance's helplessness (31), and the rest curse_effect_offset higher
// (docs/CAMPAIGN-GUIDE.md, Curse of the Azure Bonds); Secret's as the earlier
// game's effect that works as it does, and the rest secret_effect_offset
// higher (Secret of the Silver Blades); Pools of Darkness's as Secret's but
// those that work otherwise (docs/CAMPAIGN-GUIDE.md, Pools of Darkness);
// Unlimited Adventures' monsters' as
// the effect that does what the kit's does, and the rest kit_effect_offset
// higher (docs/PROJECT-REFERENCE.md, Monsters' effects); Gateway's as Curse's but for
// its own (gateway_effect_offset higher), and Treasures' as Pools of
// Darkness's to 127, its own past them vga_effect_offset higher
// (docs/CAMPAIGN-GUIDE.md).
[[nodiscard]] int canonical_effect(int code, GoldBoxGame game) noexcept;
// The condition granted by a protective Barkskin cast, or zero for other handlers.
[[nodiscard]] int barkskin_spell_effect(GoldBoxGame game) noexcept;

// The native Mirror Image strength and the value of one image in a stored
// effect. Older remake saves may contain only the image count.
[[nodiscard]] int mirror_image_strength(GoldBoxGame game, int count, int caster_level) noexcept;
[[nodiscard]] int mirror_image_unit(GoldBoxGame game, int strength) noexcept;
[[nodiscard]] int dispel_percent(GoldBoxGame game, int caster_level, int strength) noexcept;

inline constexpr int friends_effect = 14;

// Restore the remaining duration and bonus of a legacy campaign Friends spell.
void restore_friends(const rules::CharacterSheet &caster, rules::VitalState &state, int bonus,
                     int minutes);

// An effect on a creature (fxengine.pas): its code, the minutes left (0 for
// one that lasts), the strength its handler keeps data in, and whether its
// handler runs as it is removed.
struct Effect
{
    int code{};
    int minutes{};
    int strength{};
    bool on_remove{};
    // A record rebuilt from a DOS effect sidecar. Keep its native number:
    // several native IDs can share a handler, but use different transfer/cleanup tables.
    std::uint8_t saved_native_id{};

    bool operator==(const Effect &) const = default;
};

void change_conditions(const rules::CharacterSheet &sheet, rules::VitalState &state,
                       const std::function<void(std::vector<Effect> &)> &change);

[[nodiscard]] std::vector<Effect> saved_character_effects(std::span<const por::EffectRecord> rows,
                                                          GoldBoxGame game);
[[nodiscard]] std::vector<Effect> sequel_effects(std::span<const Effect> effects,
                                                 GoldBoxGame earlier, GoldBoxGame sequel);
void remove_finished_imported_effects(std::vector<Effect> &effects, GoldBoxGame game);

// An item a creature can use in a fight (viewchar.pas, UseItem): a scroll
// with up to three spells, or another item with a spell or power (spell
// numbers 1 to 67) and its charges.
struct UsableItem
{
    // Its place among the creature's items, for the game to keep what is spent.
    int ordinal{};
    bool readied{};
    // A scroll, and its kind by its equip slot (11 to 13; 12 is a cleric's),
    // and whether its spells are known.
    bool scroll{};
    int slot{};
    bool identified{};
    // A scroll's spells, 0 for one read; another item's spell or power first.
    std::array<int, 3> spells{};
    // Charges and the stack: 0 charges never run out.
    int charges{}, quantity{};

    bool operator==(const UsableItem &) const = default;
};

// A party member turned to stone stays a statue after the fight (the
// original's status PETRIFIED) until Stone to Flesh: its state outside fights
// says so in its description.
inline constexpr std::string_view stoned_description = "Turned to stone.";
inline constexpr std::string_view dying_description = "Dying";
inline constexpr std::string_view animated_description = "Animated";
inline constexpr std::string_view gone_description = "Gone.";

[[nodiscard]] constexpr bool party_repair_game(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::pools_of_darkness ||
           game == GoldBoxGame::treasures_of_the_savage_frontier ||
           game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures;
}

// What a game's Remove Curse does for one with no Bestow Curse to lift
// (magic.pas, SpellRemoveCurse; spellfx.c, spell_remove_curse).
[[nodiscard]] constexpr rules::CursedItemRelief cursed_item_relief(GoldBoxGame game) noexcept
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        return rules::CursedItemRelief::first_uncursed;
    case GoldBoxGame::dark_queen_of_krynn:
    case GoldBoxGame::unlimited_adventures:
        return rules::CursedItemRelief::first_worn_put_away;
    default:
        return rules::CursedItemRelief::first_put_away;
    }
}

// Native level drain keeps its exact rolls and XP transition in the fight's
// continuation. These values are progression receipts, never timed effects.
struct NativeDrainReceipt
{
    unsigned slot{};
    int hit_points{}, rolled_hit_points{};
    unsigned experience{};
    bool dead{};
    int before_level{};
    unsigned previous_experience{};
    int previous_max_hit_points{};
    bool operator==(const NativeDrainReceipt &) const = default;
};

struct NativeProgression
{
    int profession{}, race{}, knight_order{}, deity{}, robe_order{}, wisdom{};
    bool female{};
    int rolled_hit_points{}, previous_max_hit_points{};
    unsigned experience{}, previous_experience{};
    std::array<int, 8> peak_class_levels{};
    std::vector<NativeDrainReceipt> drains;
    bool operator==(const NativeProgression &) const = default;
};

// A creature's numbers in a fight under the original rules.
struct Combatant
{
    int thac0{20}, armor_class{10}, rear_armor_class{10};
    int hit_points{1}, max_hit_points{1};
    // Squares a round; the fight counts twice as many half-moves.
    int movement{12};
    // A character's weapon, or a monster's two attack forms (the second
    // unused at a rate of 0).
    std::array<AttackForm, 2> attacks{};
    std::array<int, 5> saving_throws{};
    // The highest level of its classes: a level-0 creature can be swept.
    int level{};
    // Its levels by the original's class slots (ClassSlot), which a level
    // drain takes from.
    std::array<int, 8> class_levels{};
    std::optional<NativeProgression> native_progression;
    // How many level-0 enemies a fighter sweeps through in a round.
    int attack_level{1};
    // Dexterity's missile adjustment, which initiative adds.
    int initiative_bonus{};
    // The record's NPC byte: from 0x80 up, (byte & 0x7F) * 2 is its morale.
    unsigned morale{};
    int intelligence{10};
    // A thief's level, and whether its armor and weapon let it backstab: no
    // armor or leather, and no weapon, a club, a dagger or a sword.
    int thief_level{};
    bool backstabs{};
    // The first attack's dice and modifier against a large creature, when a
    // readied weapon has its own for them; its rate is the first attack's.
    std::optional<AttackForm> large_attack;
    // A large creature (its combat icon's size), which weapons strike with
    // their dice for large creatures.
    bool large{};
    // Its readied missile weapon, if any.
    std::optional<Missile> missile;
    // What its readied protective items add to its saving throws.
    int save_bonus{};
    // Its Strength score, which a holding bite cannot hold from 19 up, with
    // its exceptional Strength at 18; its own, which the Strength spells and
    // potions raise for a while; and whether its blows take Strength (a
    // creature that strikes with Strength unarmed, or with a weapon that
    // takes it), so that a change of Strength changes their to-hit and damage.
    int strength{10}, exceptional_strength{};
    int natural_strength{10}, natural_exceptional_strength{};
    bool strength_counts{};
    // Its undead level for turning (1 skeleton to 10 vampire), 0 for the living.
    int undead_level{};
    // Its Constitution, for the racial saving throw bonuses; its alignment
    // (0 lawful good to 8 chaotic evil, in the original's order); and its
    // creature type (above 1, Charm Person cannot charm it).
    int constitution{10}, alignment{4}, creature_type{};
    // The kind of foe it is to the races that know it (Combatant::kin bits):
    // a dwarf's or a gnome's sworn foe, a giant, a bugbear or gnoll.
    int kin{};
    // What Secret of the Silver Blades' effects and spells take it for, by
    // its record's flags (trait bits), and Unlimited Adventures' ranger's foe
    // by its monster types; none in the earlier games.
    int traits{};
    // Its magic resistance in percent, read from its record in Secret of the
    // Silver Blades; the earlier games give it by effects.
    int magic_resistance{};
    // The spells it has memorized, by number (original_spells.h), a copy each.
    std::vector<int> spells;
    // The items it can use in a fight.
    std::vector<UsableItem> items;
    // Its race by the original's numbers: 0 a monster, then dwarf, elf,
    // gnome, half-elf, halfling, half-orc and human (1 to 7).
    int race{};
    // What its blows land with: the thrown weapon, the arrows or quarrels a
    // launcher fires, or the readied weapon; none for natural attacks
    // (charhlp.pas, FindDamagingRangedWeapon).
    std::optional<StrikingItem> striker;
    // Its readied weapon's item type, -1 for none: holy water, oil and
    // boulders count by it.
    int weapon_type{-1};
    // A readied mirror or wooden holy symbol, which a gazing monster cannot
    // look upon (effhndlr.pas, EffGazeBlock); and a readied mirror, which turns
    // a petrifying gaze back (EffPetrifyingGaze); in Secret, a readied item or
    // a record that has the effect of one (72).
    bool wards_gaze{};
    bool mirror{};
    // Its effects: a monster's from its record (MONnSPC), and those the fight
    // adds.
    std::vector<Effect> effects;

    bool kit_spell_table{}; // Selects the title-specific encoding of memorized and item powers.
    [[nodiscard]] std::string encode() const;
    [[nodiscard]] static std::optional<Combatant> decode(std::string_view data,
                                                         std::optional<GoldBoxGame> game = {});
    bool operator==(const Combatant &) const = default;
};

// A combatant's encoding, kept until what it is written from changes: a
// snapshot of a fight writes every creature's, and few change between two.
// Copies share what is kept, which is never altered.
class RememberedEncoding
{
  public:
    // The same text as wanted.encode(), valid until this is next asked.
    [[nodiscard]] const std::string &of(const Combatant &wanted);

  private:
    struct Written
    {
        std::string_view format;
        std::vector<int> numbers;
        std::string text;
    };

    std::shared_ptr<const Written> written_;
};

// The kinds of foe the races know (chargen.pas and gdconsts.pas): bits of
// Combatant::kin, from the monster's record name.
namespace kin
{
inline constexpr int dwarf_foe = 1, gnome_foe = 2, giant = 4, bugbear = 8;
} // namespace kin

// What Secret of the Silver Blades' effects and spells take a creature for
// (Combatant::traits), from its record's type and target flags
// (secret_records.h).
namespace trait
{
// Dispel Evil keeps it 7 worse off and sends it away.
inline constexpr int dispel_evil = 1;
// Charm Person or Mammal may charm it.
inline constexpr int mammal = 2;
// A ranger next to it adds its level to its blows.
inline constexpr int ranger_foe = 4;
// Snake Charm may take it.
inline constexpr int snake = 8;
// A giant-bane weapon strikes it for 6d6.
inline constexpr int giant_bane = 16;
// Charm Person may charm it though it is a monster.
inline constexpr int person = 32;
// It breathes a stinking cloud unharmed; Slay Living and Death Spell cannot slay it.
inline constexpr int unliving = 64;
// A vorpal weapon cannot behead it (the kit's immunity bit 20h, Pools of
// Darkness's too).
inline constexpr int beheading_proof = 128;
// Proof against poison: Pools of Darkness's AI steps into a cloud unafraid
// (its immunity bit 10h).
inline constexpr int poison_proof = 256;
// Native creature-type byte bits 0, 2 or 6, used by the later animal-invisibility handlers.
inline constexpr int animal_invisibility_mask = 0x10000;
// Late AD&D native type bit 40h for Hold Animal; immunity bit 08h for death magic.
inline constexpr int hold_animal = 0x20000, immune_to_death_magic = 0x40000;
// Native immunity bit 2, which creation gives every hero: a charm or hold
// may take it, and the computer rates it so (cbaction.c, rank_target).
inline constexpr int mind_spell_target = 0x2000;
// Gateway to the Savage Frontier's ghoul and stone golem, by their records'
// names, which its two options change (Content::ghouls_spare_elves and
// Content::stone_golem_needs_plus_two): the ghoul's paralyzing hit is its
// giant snake's too, and the golem's need of a magic weapon its margoyle's.
inline constexpr int gateway_ghoul = 0x4000;
inline constexpr int gateway_stone_golem = 0x8000;
} // namespace trait

// An item a creature carries, with its type (ITEMS); it fights with those it
// has readied (por::ItemRecord::readied).
struct CarriedItem
{
    por::ItemRecord item;
    por::ItemTemplate type;
};

// What combatant_from_record made a character's THAC0, damage and Armor Class
// of, part by part, for a sheet to explain them (rules::SheetDisplayRules).
// Each part is what the fight's own number took, noted as it was taken.
struct CombatantBreakdown
{
    int base_thac0{20};
    // What each lowered the THAC0 by.
    int strength_to_hit{}, dexterity_to_hit{}, enchantment_to_hit{}, ammunition_to_hit{},
        race_skill_to_hit{}, hoopak_to_hit{};
    // What each added to the damage; the weapon type's own modifier is none
    // of them.
    int strength_damage{}, enchantment_damage{}, ammunition_damage{};
    // The Armor Class parts in the original's order and scale, where more is
    // better: Dexterity, shield, other items, ring, body armor.
    std::array<int, 5> armor_adjustments{};
    int movement_before_load{}, weight_allowance{};
    // The weapon, the body armor and the shield that count, among `carried`.
    const CarriedItem *weapon{}, *armor{}, *shield{};
};

// Recalculate current Strength and the attacks it affects after an effect changes.
void recalculate_combat_strength(Combatant &numbers, GoldBoxGame game);

// A creature as its record and items make it fight. As the original does at
// the start of every fight and turn (charhlp.pas, RecalcStats): its own
// THAC0, Armor Class, Hit Points, movement and attacks, with Strength unarmed
// or with a weapon that takes it, the readied weapon's dice and magic, the
// best armor, shield, ring and protective magic, and its readied body armor
// and its load of items and coins on its movement. The original loads a
// monster's record unchanged, its current Hit Points included (eclvm.pas,
// EclLoadMonster).
[[nodiscard]] Combatant combatant_from_record(const por::CharacterRecord &record,
                                              std::span<const CarriedItem> carried = {},
                                              std::span<const por::EffectRecord> effects = {},
                                              CombatantBreakdown *breakdown = nullptr);

// A creature's ability scores as its readied items make them (fxengine.pas,
// RecalcAbility, as viewchar.pas's ToggleItemEffect calls it), by the item's
// special byte from 81h: each score an item changes worked out again from the
// record's own, the others as they are now. Girdles of giant strength (85h,
// by their effect byte) and gauntlets of ogre power (83h, not in Curse or
// Gateway) give their Strength where it is better, in every game after Pool
// of Radiance, whose gauntlets' handler 131 gives 18/00 where that beats the
// current Strength; Gauntlets of Dexterity (82h), ioun stones (88h, 1 to the score
// their effect byte names, below 18) and Gauntlets of Fumbling (8Ah) change
// Dexterity in Curse, Gateway and Treasures; and Curse's and Gateway's
// ioun stones raise any score, a Girdle of the Dwarves (86h) gives 1
// Constitution for 1 Charisma, a Hat of Stupidity (8Ch) leaves
// Intelligence 7 and a Robe of Powerlessness (8Dh) Strength and
// Intelligence 3.
[[nodiscard]] por::AbilityScores abilities_with_items(const por::CharacterRecord &record,
                                                      std::span<const CarriedItem> carried);

// The readied item that makes a thief better, the first one (classcal.pas,
// RecalcThiefSkills): Curse's, Gateway's and Champions'.
[[nodiscard]] ThiefSkillItem thief_skill_item(std::span<const CarriedItem> carried,
                                              GoldBoxGame game);

// Magic-user slots with each readied Ring of Wizardry (special byte 81h):
// those of spell levels 1 to 3 doubled in Curse, Gateway and Champions
// (classcal.pas, RecalcSpellSlots), of level 5 in Secret, Treasures and
// Pools of Darkness, and in Dark Queen by its first ring alone (herostat.c,
// recalc_spells); Death Knights doubles none.
[[nodiscard]] std::array<int, 9> magic_user_slots_with_items(std::array<int, 9> slots,
                                                             std::span<const CarriedItem> carried,
                                                             GoldBoxGame game);
// The levels of a human's class before a change of class that count again:
// all of them once its new class has passed the highest level it had at
// the change, in Curse and Gateway (their classcal.pas, EarlierClassActive);
// none before that, nor for anyone else.
[[nodiscard]] por::ClassLevels active_earlier_levels(const por::CharacterRecord &record);

// Native record columns corresponding to the rules' eight internal class slots.
[[nodiscard]] por::ClassLevels record_levels(const ClassLevels &levels) noexcept;
// Recover the current native class columns after an in-fight level drain.
[[nodiscard]] por::ClassLevels live_scroll_levels(const por::CharacterRecord &reader,
                                                  const ClassLevels &live) noexcept;
// The DOS UseItem scroll roll. Only a 75% result consumes a percentile roll.
[[nodiscard]] unsigned scroll_read_chance(const por::CharacterRecord &reader) noexcept;

// The item types of a game's arrows and quarrels (charhlp.pas, RecalcStats):
// 73 and 28 in Pool of Radiance and Curse, 30 and 12 in Secret, Pools of
// Darkness and Unlimited Adventures; Pools of Darkness's crossbows also
// shoot its blessed bolts (type 74) as quarrels, and the kit's its quarrels
// of slaying (4Ah), held in blessed_bolts. Arrows and quarrels take their
// places by their item type, not their type's slot.
struct AmmunitionTypes
{
    std::uint8_t arrows{}, quarrels{};
    // 0 in a game without them.
    std::uint8_t blessed_bolts{};

    [[nodiscard]] bool shot_as_quarrel(std::uint8_t type) const noexcept
    {
        return type == quarrels || (blessed_bolts != 0 && type == blessed_bolts);
    }
};

[[nodiscard]] AmmunitionTypes ammunition_types(GoldBoxGame game) noexcept;
// Whether a launcher of the type shoots items of `ammunition`'s type, as a
// fight finds its shot (missile_of): a bow arrows, a crossbow quarrels. A
// thrown weapon, a sling and any other weapon shoot nothing readied.
[[nodiscard]] bool launcher_shoots(const por::ItemTemplate &launcher, std::uint8_t ammunition,
                                   GoldBoxGame game) noexcept;
// Whether an elf strikes 1 better with an item of this type, a bow or a
// sword: 36, 37 and 41 to 44, and in Secret 18, 19 and 22 to 26
// (charhlp.pas, WeaponAdjust).
[[nodiscard]] bool elf_weapon(std::uint8_t type, GoldBoxGame game) noexcept;
// The race code a fight knows a character of the race by: the original's 1
// (dwarf) to 7 (human), which the Krynn races count as (a kender as a
// halfling, 5).
[[nodiscard]] int fight_race_code(Race race, GoldBoxGame game);

constexpr int pool_animation = 32;
constexpr unsigned pool_animated_npc = 0xB2, pool_animated_member = 0xB3;
void apply_pool_animation(Combatant &target, bool npc);
void end_pool_animation(Combatant &target);
// The conditions that outlast a fight and a day's rest until they are cured
// or run out, by the fight's numbers: blindness (33), disease (34, 43, 44,
// Pool of Radiance's rot, 50 and 57, and Unlimited Adventures', 50 and 772,
// with the Charisma it took, 851), the helplessness a disease brings
// for good (31 with no end), poison (55, and Slow Poison's 15 and 22), Bestow
// Curse (36), feeblemind (268), Enlarge (12) and Strength (38), and the
// effects of the spells cast in camp before a fight (Bless 1, the
// protections 8, 9, 45, 46 and 41, the resistances 10 and 20, Shield 17,
// Detect Invisibility 24, Invisibility 25, Mirror Image 28, Blink 37, Haste
// 39 and Prayer 49), cast in camp or left from a fight; what a paladin has
// spent, the day's laying on of
// hands (340) and the week's cures of disease (341, its strength the cures
// spent); the Strength a disease has wasted (601, OpenGoldBox's own, its
// strength the points); and Spiritual Hammer (23), whose hammer goes with it.
[[nodiscard]] bool lasting_condition(const Effect &effect, GoldBoxGame game) noexcept;

// The games whose own boots of speed double a movement: Secret, Death Knights,
// the 256-color games and Unlimited Adventures. There a movement takes whole
// squares at each step, Haste's double, Slow's half and then the boots' double
// (charhlp.pas, RecalcMovement; hero.c, calc_move), so that a slowed 9 squares
// in the boots are 8.
[[nodiscard]] constexpr bool boots_double_movement(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::secret_of_the_silver_blades ||
           game == GoldBoxGame::death_knights_of_krynn || vga_engine(game) ||
           game == GoldBoxGame::unlimited_adventures;
}

// A creature's squares a round in those games, before its script's modifier.
struct MovementEffects
{
    bool hasted{}, slowed{}, boots{};
};

[[nodiscard]] constexpr int whole_squares(int movement, MovementEffects effects) noexcept
{
    const int hasted = effects.hasted ? movement * 2 : movement;
    const int slowed = effects.slowed ? hasted / 2 : hasted;
    return effects.boots ? slowed * 2 : slowed;
}

// Spiritual Hammer's hammer as each game makes it (effhndlr.pas,
// EffSpiritualHammer): a hammer +1 named "Spiritual Hammer", whose effect
// byte is the spell's effect (23); Pool of Radiance's special byte names the
// handler that ends the spell as it is put away (137), Curse's and Gateway's
// none that does anything (A0h), Secret's and the later games' gives the
// spell's effect (80h). Secret's and the later games' hammer is item type 6,
// the earlier games' 20.
struct HammerMaking
{
    std::uint8_t type{}, name_word{}, special{};
    // Readied as it comes: always in Curse and Gateway, in Secret and after
    // when no weapon is readied, never in Pool of Radiance.
    bool readied_always{}, readied_unarmed{};
};

[[nodiscard]] HammerMaking hammer_making(GoldBoxGame game) noexcept;

// ItemReadable/item_casts: some titles identify scrolls by item number even
// when their templates use the generic ready slot.
[[nodiscard]] bool original_scroll_type(GoldBoxGame game, unsigned type, unsigned slot) noexcept;

// AddScrollSpells in Pool, Curse and Gateway tests and clears the full
// unidMask. Later scrolls can carry robe-order bits above the name flags.
[[nodiscard]] constexpr std::uint8_t scroll_identification_mask(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds ||
                   game == GoldBoxGame::gateway_to_the_savage_frontier
               ? 0xff
               : 0x07;
}

// Removes one stored spell and updates the native spell-count name component.
void clear_scroll_entry(por::ItemRecord &item, unsigned entry, GoldBoxGame game);

// Whether an item is Spiritual Hammer's hammer, which the original knows by
// its type and name word (EffSpiritualHammer).
[[nodiscard]] bool is_spiritual_hammer(const por::ItemRecord &item, GoldBoxGame game) noexcept;
// The hammer +1 Spiritual Hammer gives its caster, unreadied, as the game
// makes it (EffSpiritualHammer).
[[nodiscard]] por::ItemRecord spiritual_hammer_record(GoldBoxGame game) noexcept;
// The marker of the Strength a disease has wasted outside fights.
inline constexpr int strength_wasted = 601;
// Unlimited Adventures' rot (the kit's 172, kit_effect_offset higher): its
// strength counts the months it has left by 32s, and each month that passes
// takes 2 Charisma, the last month the victim's life (effects.c, fx_rotting).
inline constexpr int kit_rotting = kit_effect_offset + 172;

// Mummy rot as each game that has it counts it: Pool of Radiance's effect 57,
// its months by 16s (effhndlr.pas, EffMummyRot); the kit's and Dark Queen's as
// above. Each month that ends takes this much Charisma.
struct MummyRot
{
    int code{}, month_strength{};
};

inline constexpr int rot_month_minutes = 43200, rot_charisma_a_month = 2;

[[nodiscard]] constexpr MummyRot mummy_rot_of(GoldBoxGame game) noexcept
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return MummyRot{57, 16};
    }
    return MummyRot{kit_rotting, 32};
}

// The Charisma the rot has taken that the sheet has yet to lose,
// OpenGoldBox's own marker (its strength the points): the clock's change
// takes it off the sheet's score (RulesModule::clock_changes). Past the
// kit's last effect (228), so no record of the kit's names it.
inline constexpr int charisma_rotted = kit_effect_offset + 251;
// Pool of Radiance's Manual of Bodily Health (effhndlr.pas, EffTrainStart,
// EffTrainManual and EffConRegeneration): a day of study, then 30 days of
// training, then a point of Constitution. From 20 on Constitution heals a Hit
// Point each hour instead of adding any.
inline constexpr int studying_manual = 4, training_with_manual = 7, constitution_heals = 62;
inline constexpr int manual_study_minutes = 1440, manual_training_minutes = 43200,
                     constitution_heals_minutes = 60;
// A training by the manual that is over and the sheet has yet to gain from,
// OpenGoldBox's own marker, its strength how many (RulesModule::clock_changes
// and lasting_changes). Past the kit's last effect, as charisma_rotted.
inline constexpr int manual_finished = kit_effect_offset + 252;
// UA's native weekly paladin allowance, carried separately from its cooldown.
// The number of cures already spent remains on the cooldown, as in older saves.
inline constexpr int ua_cure_allowance = kit_effect_offset + 249;
// A party member's age in years, OpenGoldBox's own marker (its strength): a
// member's numbers carry it into a fight, where Haste and Youth change it,
// and the game keeps the change in the member's level history
// (RulesModule::lasting_changes).
inline constexpr int age_in_years = 602;
// A member Restoration was cast on in camp, OpenGoldBox's own marker: the
// game gives the level back in the member's level history
// (RulesModule::lasting_changes), which takes the marker away.
inline constexpr int restoring = 603;
// A level a drain took that Restoration cast in a fight would give back,
// OpenGoldBox's own marker, which only a fight's numbers carry: its strength is
// the Hit Points that come with the level, by 8s, and the class's slot.
inline constexpr int drained_level = 605;

// What a fight's "use" command names (rules::Command::item): one of the powers
// of an item, by its ordinal (UsableItem::ordinal). The power's low byte comes
// first, then the ordinal, and above both the rest of a power past 255.
struct ItemUse
{
    unsigned ordinal{}, power{};
};

inline constexpr unsigned item_use_byte = 256, item_use_past_a_byte = 1U << 20;

[[nodiscard]] constexpr unsigned encode_item_use(ItemUse use) noexcept
{
    return use.power / item_use_byte * item_use_past_a_byte + use.ordinal * item_use_byte +
           use.power % item_use_byte;
}

[[nodiscard]] constexpr ItemUse decode_item_use(unsigned item) noexcept
{
    return {item % item_use_past_a_byte / item_use_byte,
            item / item_use_past_a_byte * item_use_byte + item % item_use_byte};
}

// Whether Restoration can be cast in a game's fights and does something there
// (the row's whenCast, and magic.pas, SpellRestoration, empty in Champions).
[[nodiscard]] constexpr bool restoration_cast_in_fights(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier;
}

// What a party member's state carries between fights
// (rules::VitalState::resources): the numbers its last fight left it, its
// unspent spells among them, or after a day's rest only its lasting
// conditions, its spells memorized again.
struct CarriedState
{
    std::optional<Combatant> last_fight;
    std::vector<Effect> conditions;
};

[[nodiscard]] CarriedState carried_state(std::string_view resources, GoldBoxGame game);
// The DOS victory divisor and payout both exclude disabled and animated members.
[[nodiscard]] bool enabled_for_battle_experience(const rules::VitalState &state, GoldBoxGame game);
// A rested member's state: its lasting conditions, or empty for none.
[[nodiscard]] std::string rested_state(std::span<const Effect> conditions);
// The tags of the records this module writes into a campaign save as text
// (rules::VitalState::resources). Each names its record's layout, which the
// save version covers (docs/CAMPAIGN-GUIDE.md): a new tag needs a new save version.
[[nodiscard]] std::vector<std::string_view> saved_record_formats();

// Whether using the item casts the spell its power byte names. Treasures of the
// Savage Frontier's lucky papers (special byte 0Eh), jumping boots (0Fh), maps
// (10h) and effect items (11h) run routines of their own in place of a spell
// (viewchar.pas, UseItem, ReadLuckyPaper, UseJumpItem, ShowItemMap and
// UseEffectItem).
[[nodiscard]] bool casts_when_used(const por::ItemRecord &item, GoldBoxGame game) noexcept;
// The power, by the spell table's numbers, of an item that is no scroll: the
// spell it casts, or Treasures' jump or empowerment; nothing for none.
[[nodiscard]] std::optional<int> used_item_power(const por::ItemRecord &item,
                                                 GoldBoxGame game) noexcept;
// Treasures' potion of spell enhancing: its bearer casts 3 levels higher
// (its effect 159; charhlp.pas, GetCasterLevel).
inline constexpr int empowered = vga_effect_offset + 159, empowered_levels = 3;

// The items a creature can use in a fight among those it carries
// (UsableItem), each by its place among them.
[[nodiscard]] std::vector<UsableItem> usable_items(std::span<const CarriedItem> carried,
                                                   GoldBoxGame game);
// The effect a readied item lays on its bearer, or nothing.
[[nodiscard]] std::optional<Effect> granted_effect(const CarriedItem &carried, GoldBoxGame game);
// The usability bits of a creature's classes, which an item type's class
// restrictions are read against: each class's bit in its game's own table
// (Pool of Radiance's usabilityBit, Curse's classItemMasks, the kit's
// class_mask_bits and so on). A dual-class character's levels include its
// earlier class's once that class counts (rules_module, usable_class_levels).
[[nodiscard]] std::uint8_t usability_of(const std::array<int, 8> &class_levels, GoldBoxGame game);

// What the class check of readying reads of a creature: its usability bits
// (usability_of), and in the Krynn games its race, robe order and thief
// level, by its record's numbers.
struct ItemUser
{
    std::uint8_t usability{};
    unsigned race{}, robe_order{};
    int thief_level{};
};

// The user of a creature's record.
[[nodiscard]] ItemUser item_user(const por::CharacterRecord &record);

// Why a creature may not ready an item beside those it has readied (each
// game's ToggleReadyItem), the message the original shows when several apply:
// its classes may not use it; in the Krynn games it is a hoopak and the
// creature no kender, or a robe of another order (from Death Knights on a
// thief of level 10 may wear any, and one of lower level is told so); its
// place (but a ring's two) or its arrows' or quarrels' is taken; or it would
// take more than two hands.
enum class ReadyRefusal
{
    wrong_class,
    kender_only,
    wrong_magical_order,
    thief_level_too_low,
    place_taken,
    hands_full
};

// The message the original shows for a refusal (each game's ToggleReadyItem),
// but for a taken place: the original names the item readied there, which
// this message, translated whole, cannot.
[[nodiscard]] std::string_view refusal_message(ReadyRefusal refusal);

// Why the creature's classes, race or order may not use `chosen`, whatever
// it has readied; nothing when they may.
[[nodiscard]] std::optional<ReadyRefusal> class_refusal(const CarriedItem &chosen,
                                                        const ItemUser &user, GoldBoxGame game);
// Why the creature may not ready `chosen`; nothing when it may.
[[nodiscard]] std::optional<ReadyRefusal> readying_refusal(const CarriedItem &chosen,
                                                           std::span<const CarriedItem> readied,
                                                           const ItemUser &user, GoldBoxGame game);
// What the game's own handler of a readied item does to one it is not for,
// once nothing above refuses it. Pool of Radiance's aligned weapons (special
// byte 132) leave the hand of a creature whose alignment is not their effect
// byte's low half and burn it for the high half (effhndlr.pas,
// EffAlignedWeapon): the damage, or nothing for one it suits.
[[nodiscard]] std::optional<int> aligned_weapon_burn(const por::ItemRecord &item, int alignment,
                                                     GoldBoxGame game) noexcept;
// Its boulder (135) leaves the hand of one whose Strength now is below 19
// (EffBoulder).
[[nodiscard]] bool too_heavy_a_boulder(const por::ItemRecord &item, int strength,
                                       GoldBoxGame game) noexcept;
// Dark Queen's item of effect 140 turns its bearer to stone as it is readied
// (charview.c, item_effect; spellfx.c, power_stone_self).
[[nodiscard]] bool stones_bearer(const por::ItemRecord &item, GoldBoxGame game) noexcept;
// The readied items, by their indices in `readied`, that stand in the way
// of readying `chosen`: the one whose place or stack of arrows or quarrels
// it would take (place_taken), and those whose hands it needs (hands_full).
// A two-handed item needs every hand, so a shield and any other weapon go
// for it; a one-handed item needs the hand of a two-handed one. Where the
// rules cannot tell which (a third ring, or two one-handed items beside a
// one-handed one), that refusal names none.
[[nodiscard]] std::vector<std::size_t>
items_in_the_way(const CarriedItem &chosen, std::span<const CarriedItem> readied, GoldBoxGame game);
// A creature's record as a fight keeps it to work its numbers out again as
// it readies an item (combatant_from_record): the fields those numbers read.
[[nodiscard]] std::string encode_fight_record(const por::CharacterRecord &record);
[[nodiscard]] std::optional<por::CharacterRecord> decode_fight_record(std::string_view data);

// A monster's record and the items it carries, which it may ready in a fight
// (combatai.pas, EquipWeaponAndArmor).
struct MonsterGear
{
    por::CharacterRecord record;
    std::vector<CarriedItem> carried;
    std::vector<std::string> item_names{};
};

// What the original rules' module knows of a game: its monsters, by the key a
// fight's participant names them with (por::CreatureId::key(), "MON2CHA.DAX:0"),
// with the record and items each fights from, and its item types (ITEMS), by
// type.
struct Content
{
    std::map<std::string, Combatant, std::less<>> bestiary;
    std::vector<por::ItemTemplate> item_types;
    // The game whose original rules these are, its monsters and items.
    GoldBoxGame game{GoldBoxGame::pool_of_radiance};
    // Each monster's record and items, by the bestiary's keys.
    std::map<std::string, MonsterGear, std::less<>> gear;
    // A Buck Rogers game's item words, which name the items its fights offer
    // to ready (buck_rogers_combat.h, item_name).
    std::vector<std::string> buck_rogers_item_words;
    std::vector<buck_rogers::ItemType> buck_rogers_item_types;
    // Whether fights move as the original does (the game's Original movement
    // option, on by default; rules::RulesModule::move_as_the_original): each
    // square's own cost, diagonals past a wall's corner, a large creature
    // paying for its top-left square, the computer keeping its last
    // half-moves, and a last half-move lost as a move ends. Off, they move as
    // OpenGoldBox did before (docs/PROJECT-REFERENCE.md).
    bool original_movement{true};
    // Gateway's two options (docs/CAMPAIGN-GUIDE.md), both off by default, as
    // the original plays: on, a ghoul's touch never paralyzes an elf, the
    // AD&D 2nd edition rule (rules::RulesModule::spare_elves_from_ghouls),
    // and the stone golem takes harm only from a weapon of +2 or better
    // (rules::RulesModule::harm_stone_golem_only_by_plus_two).
    bool ghouls_spare_elves{false};
    bool stone_golem_needs_plus_two{false};
    // The player's limits on the area spells a computer-run party member
    // casts (the Options screen's Party area spells;
    // rules::RulesModule::limit_party_area_spells).
    rules::AreaSpellLimits party_spell_limits;
};

} // namespace opengold::original
#endif
