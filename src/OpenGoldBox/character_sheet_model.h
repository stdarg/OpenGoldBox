#ifndef OPENGOLDBOX_CHARACTER_SHEET_MODEL_H
#define OPENGOLDBOX_CHARACTER_SHEET_MODEL_H
#include "creation_sheet_model.h"
#include "opengold/campaign_party.h"
#include "opengold/character.h"
#include "opengold/message.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// A character's sheet under the original rules (AD&D 1st edition), section
// by section as issue 862 lists them: identity, the numbers at a glance,
// advancement, ability scores with the effects the game applies, saving
// throws, defense, the attack chart, weapons, thief skills, memorized spells
// and the campaign's own details. Every number is the rules module's
// (rules::SheetDisplayRules and the original rules' tables); this only
// chooses the words. Every label and value is an untranslated message, so it
// builds and is tested without Godot; character_sheet_data.h translates it
// and character_sheet.gd draws it. Not the SRD's or Buck Rogers's sheets.
namespace presentation::character_sheet
{
using creation_sheet::AbilityRow;
using creation_sheet::Effect;
using creation_sheet::Fact;
using opengold::rules::Message;

struct HitPoints
{
    int current{}, maximum{};
    bool dead{};
};

struct AdvancementLine
{
    Message class_name, level, next_level_experience, experience_needed;
    // A class ready to advance stands out; a class that gains no more does not.
    bool ready{};
};

struct Advancement
{
    // The experience, shown once: "11,250 XP per class" where classes share it.
    Message experience;
    std::vector<AdvancementLine> lines;
};

struct SavingThrowLine
{
    Message name, base, modifier, target;
    Effect modifier_effect{Effect::plain};
};

// How the Armor Class adds up: the armor's own, then each adjustment.
struct Defense
{
    std::vector<Fact> parts;
    Message armor_class;
    Message shield_state;
};

struct ChartEntry
{
    int armor_class{}, roll{};
};

// The readied attack: what it is made with, how its THAC0 comes about, each
// term a group that wraps whole, and the lowest natural d20 that hits each
// Armor Class from 10 to -10.
struct AttackChart
{
    Message attack_name;
    std::vector<Message> thac0_terms;
    std::vector<ChartEntry> chart;
};

struct WeaponLine
{
    Message name, status, attacks, to_hit, damage_bonus, thac0, small_medium, large, range;
    Effect to_hit_effect{Effect::plain}, damage_effect{Effect::plain};
    bool readied{};
};

struct Weapons
{
    // "Melee weapons", or "Weapons" when one of them only shoots. The range
    // shows when any of them is shot or thrown.
    Message title, note;
    bool shows_range{};
    std::vector<WeaponLine> lines;
};

struct SpellLine
{
    Message name, copies;
    bool empty{}; // A level with slots and nothing memorized.
};

// A spell level, a Krynn cleric's "Deity's gifts", or the "Moon bonus" a
// Krynn mage may memorize beyond its slots.
struct SpellLevel
{
    Message level, slots;
    std::vector<SpellLine> spells;
};

struct SpellList
{
    Message title;
    std::vector<SpellLevel> levels;
};

// A carried item. `item` is its inventory id, which the party's equip and
// unequip take.
struct InventoryLine
{
    std::uint64_t item{};
    Message name;
    unsigned quantity{};
    bool readied{};
    // Why the party refuses to ready it, in place of the readied items in its
    // way (TakenPlace::swap), or to put it away when readied, in
    // the party's own words; empty when it may change.
    Message refusal;
};

struct Inventory
{
    // A party member's items can be readied and put away from the sheet; a
    // draft's or a pool character's are only listed.
    bool changeable{};
    std::vector<InventoryLine> lines;
};

// Whose money it is, and each kind held: the coins as the purse stores them,
// the largest first, then gems and jewelry.
struct MoneyLine
{
    Message label;
    std::vector<Message> holdings;
};

struct CharacterSheet
{
    std::string name;
    // Race, sex, age and alignment, in that order.
    std::vector<Message> identity;
    // Death and the conditions the member is under.
    std::vector<Message> conditions;
    HitPoints hit_points;
    // After the Hit Points: Armor Class, THAC0 and movement, then the money.
    std::vector<Fact> glance;
    std::vector<MoneyLine> money;
    Advancement advancement;
    std::vector<AbilityRow> abilities;
    std::vector<SavingThrowLine> saving_throws;
    Message saving_throw_note;
    // What the modifiers come from, each cause a line; empty with none.
    std::vector<Message> saving_throw_causes;
    Defense defense;
    AttackChart attack;
    Weapons weapons;
    Inventory inventory;
    // A thief's eight chances; empty for a character with none.
    std::vector<Fact> thief_skills;
    std::vector<SpellList> spells;
    // Krynn's moons, orders and deity.
    std::vector<Message> campaign;
};

// A party member's sheet: its readied gear, live Hit Points and conditions,
// the party's funds, its experience and the spells it has left to cast.
// Comparing the weapons it carries readies nothing.
[[nodiscard]] CharacterSheet member_sheet(const opengold::CampaignParty &party,
                                          const opengold::PartyMember &member);

// The sheet of a character that is in no party, a creation draft or a pool
// character: from its own data only, with nothing readied, its own starting
// money and experience, and the spells its sheet has memorized.
[[nodiscard]] CharacterSheet character_sheet(const opengold::rules::RulesModule &rules,
                                             const opengold::Character &character);
} // namespace presentation::character_sheet
#endif
