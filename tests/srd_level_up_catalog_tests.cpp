// Every class the SRD rules offer, at every level up to the game's cap, raised
// one level at a time through the campaign as play raises it, and every
// ordered pair of classes as a multiclass character. The classes come from the
// engine; what each level must bring is written here from the class tables of
// the SRD 5.2.1 (pp. 28-80, and pp. 23-25 for experience, Hit Points and
// multiclassing), so a class or a level without a row fails by name.
//
// Features the game leaves out are not in the tables (docs/FEATS-GUIDE.md):
// Thieves' Cant, Druidic, Wild Companion, Ritual Adept, Evocation Savant,
// Second-Story Work, Deft Explorer, Slow Fall, Acrobatic Movement, Divine
// Sense, Faithful Steed and Contact Patron.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character.h"
#include "opengold/gold_box_game.h"
#include "opengold/srd5.h"
#include "opengold/training_hall.h"
#include "test_support.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;
using opengold::test::throws;

// The game's cap for every class (LEVELS-2 in docs/SRD-CONTENT-REFERENCE.md).
constexpr std::size_t last_level = 15;
using PerLevel = std::array<int, last_level>;
using WordsPerLevel = std::array<std::string_view, last_level>;

// SRD 5.2.1 p. 23, Character Advancement; the last entry is level 16's, which
// the game never grants.
constexpr std::array<unsigned, last_level + 1> experience_table{
    0,     300,   900,   2700,   6500,   14000,  23000,  34000,
    48000, 64000, 85000, 100000, 120000, 140000, 165000, 195000};

enum class Casting
{
    none,
    full,
    half, // Paladin and Ranger.
    pact  // Warlock.
};

// How many of a resource's uses a Short Rest gives back.
enum class ShortRest
{
    none,
    one,
    all
};

struct Resource
{
    std::string_view pool;
    PerLevel uses{};
    ShortRest rest{ShortRest::none};
    // Uses equal to this ability's modifier, at least one, from the first
    // level with uses.
    std::optional<Ability> by_modifier;
    // Bardic Inspiration returns on a Short Rest only from level 5.
    unsigned rest_from{1};
};

// A choice a level demands: the group the rules offer it in, and its picks.
struct LevelChoice
{
    unsigned level{};
    std::string_view group;
    unsigned picks{};
};

struct ClassTable
{
    std::string_view id;
    int hit_die{};
    std::array<Ability, 2> saves{};
    // The multiclass prerequisite (p. 24), 13 in each, or in any of them.
    std::vector<Ability> primary;
    bool any_primary{};
    // Training a starting character has, and what the class brings when taken
    // later ("As a Multiclass Character").
    std::string_view armor, later_armor;
    std::string_view weapons, later_weapons;
    Casting casting{Casting::none};
    PerLevel cantrips{}, prepared{};
    PerLevel weapon_masteries{};
    PerLevel attacks{}; // With one Attack action.
    WordsPerLevel features;
    WordsPerLevel always_prepared;
    std::vector<Resource> resources;
    std::vector<LevelChoice> choices;
    // The choices of a class taken as a later one, at its level one.
    std::vector<LevelChoice> entry_choices;
};

constexpr PerLevel one_attack{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
constexpr PerLevel extra_attack{1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};
constexpr PerLevel full_prepared{4, 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 16, 17, 17, 18};
constexpr PerLevel half_prepared{2, 3, 4, 5, 6, 6, 7, 7, 9, 9, 10, 10, 11, 11, 12};
constexpr PerLevel two_masteries{2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};

// Uses held from one level on.
constexpr PerLevel from_level(unsigned first, int uses)
{
    PerLevel result{};
    for (std::size_t at = first - 1; at < last_level; ++at)
    {
        result[at] = uses;
    }
    return result;
}

// Uses equal to a multiple of the class level, from one level on.
constexpr PerLevel times_level(unsigned first, int factor)
{
    PerLevel result{};
    for (std::size_t at = first - 1; at < last_level; ++at)
    {
        result[at] = factor * static_cast<int>(at + 1);
    }
    return result;
}

std::vector<ClassTable> srd_classes()
{
    using enum Ability;
    std::vector<ClassTable> classes;
    classes.push_back(
        {.id = "barbarian",
         .hit_die = 12,
         .saves = {strength, constitution},
         .primary = {strength},
         .armor = "light medium shield",
         .later_armor = "shield",
         .weapons = "martial",
         .later_weapons = "martial",
         .weapon_masteries = {2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4},
         .attacks = extra_attack,
         .features = {"feature:unarmored_defense", "feature:danger_sense feature:reckless_attack",
                      "feature:primal_knowledge subclass:berserker feature:frenzy", "",
                      "feature:extra_attack feature:fast_movement", "feature:mindless_rage",
                      "feature:feral_instinct feature:instinctive_pounce", "",
                      "feature:brutal_strike", "feature:retaliation", "feature:relentless_rage", "",
                      "feature:improved_brutal_strike", "feature:intimidating_presence",
                      "feature:persistent_rage"},
         .resources = {{"rage", {2, 2, 3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5}, ShortRest::one},
                       // The save starts at DC 10 and climbs by 5; the fifth
                       // try, DC 30, is the last that +10 can pass.
                       {"relentless_rage", from_level(11, 5), ShortRest::all},
                       {"intimidating_presence", from_level(14, 1)},
                       {"persistent_rage", from_level(15, 1)}},
         .choices = {{3, "class:barbarian:primal_knowledge", 1},
                     {4, "class:barbarian:weapon_mastery:4", 1},
                     {10, "class:barbarian:weapon_mastery:10", 1}},
         .entry_choices = {{1, "class:barbarian:weapon_mastery", 2}}});
    classes.push_back(
        {.id = "bard",
         .hit_die = 8,
         .saves = {dexterity, charisma},
         .primary = {charisma},
         .armor = "light",
         .later_armor = "light",
         .casting = Casting::full,
         .cantrips = {2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4},
         .prepared = full_prepared,
         .attacks = one_attack,
         .features = {"feature:spellcasting feature:bardic_inspiration",
                      "feature:jack_of_all_trades",
                      "subclass:lore feature:bonus_proficiencies feature:cutting_words", "",
                      "feature:font_of_inspiration", "", "feature:countercharm", "", "",
                      "feature:magical_secrets", "", "", "", "feature:peerless_skill", ""},
         .resources = {{"bardic_inspiration", from_level(1, 1), ShortRest::all, charisma, 5}},
         .choices = {{2, "class:bard:expertise:2", 2},
                     {3, "subclass:bard:lore", 3},
                     {6, "subclass:bard:discoveries", 2},
                     {9, "class:bard:expertise:9", 2}},
         .entry_choices = {{1, "multiclass:bard:skill", 1}}});
    classes.push_back(
        {.id = "cleric",
         .hit_die = 8,
         .saves = {wisdom, charisma},
         .primary = {wisdom},
         .armor = "light medium shield",
         .later_armor = "light medium shield",
         .casting = Casting::full,
         // One more than the table's 3, 4 and 5: the Thaumaturge's.
         .cantrips = {4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6},
         .prepared = full_prepared,
         .attacks = one_attack,
         .features = {"feature:spellcasting", "feature:channel_divinity",
                      "subclass:life feature:disciple_of_life feature:preserve_life", "",
                      "feature:sear_undead", "feature:blessed_healer", "", "", "",
                      "feature:divine_intervention", "", "", "", "", ""},
         .always_prepared = {"", "", "aid bless cure_wounds lesser_restoration", "",
                             "mass_healing_word revivify", "", "aura_of_life death_ward", "",
                             "greater_restoration mass_cure_wounds"},
         .resources = {{"channel_divinity",
                        {0, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3},
                        ShortRest::one},
                       {"divine_intervention", from_level(10, 1)}},
         .choices = {{7, "class:cleric:blessed_strikes", 1}},
         .entry_choices = {{1, "class:cleric:divine_order", 1}}});
    classes.push_back(
        {.id = "druid",
         .hit_die = 8,
         .saves = {intelligence, wisdom},
         .primary = {wisdom},
         .armor = "light shield",
         .later_armor = "light shield",
         .casting = Casting::full,
         // One more than the table's 2, 3 and 4: the Magician's.
         .cantrips = {3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5},
         .prepared = full_prepared,
         .attacks = one_attack,
         .features = {"feature:spellcasting", "feature:wild_shape",
                      "subclass:land feature:circle_spells feature:lands_aid", "",
                      "feature:wild_resurgence", "feature:natural_recovery", "", "", "",
                      "feature:natures_ward", "", "", "", "", ""},
         // The arid land's Circle Spells.
         .always_prepared = {"", "", "blur burning_hands fire_bolt", "", "fireball", "", "blight",
                             "", "wall_of_stone"},
         .resources = {{"wild_shape",
                        {0, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3},
                        ShortRest::one},
                       {"natural_recovery", from_level(6, 1)}},
         .choices = {{3, "subclass:druid:land", 1}, {7, "class:druid:elemental_fury", 1}},
         .entry_choices = {{1, "class:druid:primal_order", 1}}});
    classes.push_back(
        {.id = "fighter",
         .hit_die = 10,
         .saves = {strength, constitution},
         .primary = {strength, dexterity},
         .any_primary = true,
         .armor = "light medium heavy shield",
         .later_armor = "light medium shield",
         .weapons = "martial",
         .later_weapons = "martial",
         .weapon_masteries = {3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5},
         .attacks = {1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3},
         .features = {"feature:fighting_style feature:second_wind",
                      "feature:action_surge feature:tactical_mind",
                      "subclass:champion feature:improved_critical feature:remarkable_athlete", "",
                      "feature:extra_attack feature:tactical_shift", "",
                      "feature:additional_fighting_style", "",
                      "feature:indomitable feature:tactical_master", "feature:heroic_warrior",
                      "feature:two_extra_attacks", "", "feature:studied_attacks", "",
                      "feature:superior_critical"},
         .resources = {{"second_wind",
                        {2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4},
                        ShortRest::one},
                       {"action_surge", from_level(2, 1), ShortRest::all},
                       {"indomitable", {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2}}},
         .choices = {{4, "class:fighter:weapon_mastery:4", 1},
                     {7, "subclass:fighter:champion:fighting_style", 1},
                     {10, "class:fighter:weapon_mastery:10", 1}},
         .entry_choices = {{1, "class:fighter:fighting_style", 1},
                           {1, "class:fighter:weapon_mastery", 3}}});
    classes.push_back(
        {.id = "monk",
         .hit_die = 8,
         .saves = {strength, dexterity},
         .primary = {dexterity, wisdom},
         .weapons = "light_weapon",
         .attacks = extra_attack,
         .features = {"feature:unarmored_defense",
                      "feature:monks_focus feature:unarmored_movement feature:uncanny_metabolism",
                      "feature:deflect_attacks subclass:open_hand feature:open_hand_technique", "",
                      "feature:extra_attack feature:stunning_strike",
                      "feature:empowered_strikes feature:wholeness_of_body", "feature:evasion", "",
                      "", "feature:heightened_focus feature:self_restoration", "feature:fleet_step",
                      "", "feature:deflect_energy", "feature:disciplined_survivor",
                      "feature:perfect_focus"},
         .resources = {{"focus", times_level(2, 1), ShortRest::all},
                       {"uncanny_metabolism", from_level(2, 1)},
                       {"wholeness_of_body", from_level(6, 1), ShortRest::none, wisdom}}});
    classes.push_back(
        {.id = "paladin",
         .hit_die = 10,
         .saves = {wisdom, charisma},
         .primary = {strength, charisma},
         .armor = "light medium heavy shield",
         .later_armor = "light medium shield",
         .weapons = "martial",
         .later_weapons = "martial",
         .casting = Casting::half,
         .prepared = half_prepared,
         .weapon_masteries = two_masteries,
         .attacks = extra_attack,
         .features = {"feature:spellcasting", "feature:fighting_style",
                      "feature:channel_divinity subclass:devotion feature:sacred_weapon", "",
                      "feature:extra_attack", "feature:aura_of_protection",
                      "feature:aura_of_devotion", "", "feature:abjure_foes",
                      "feature:aura_of_courage", "feature:radiant_strikes", "", "",
                      "feature:restoring_touch", "feature:smite_of_protection"},
         .always_prepared = {"", "divine_smite", "protection_from_evil_and_good shield_of_faith",
                             "", "aid", "", "", "", "beacon_of_hope dispel_magic", "", "", "",
                             "freedom_of_movement guardian_of_faith"},
         .resources = {{"lay_on_hands", times_level(1, 5)},
                       {"paladins_smite", from_level(2, 1)},
                       {"channel_divinity",
                        {0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3},
                        ShortRest::one}},
         .entry_choices = {{1, "class:paladin:weapon_mastery", 2}}});
    classes.push_back(
        {.id = "ranger",
         .hit_die = 10,
         .saves = {strength, dexterity},
         .primary = {dexterity, wisdom},
         .armor = "light medium shield",
         .later_armor = "light medium shield",
         .weapons = "martial",
         .later_weapons = "martial",
         .casting = Casting::half,
         .prepared = half_prepared,
         .weapon_masteries = two_masteries,
         .attacks = extra_attack,
         .features = {"feature:spellcasting", "feature:fighting_style",
                      "subclass:hunter feature:hunters_lore", "", "feature:extra_attack",
                      "feature:roving", "", "", "", "feature:tireless",
                      "feature:superior_hunters_prey", "", "feature:relentless_hunter",
                      "feature:natures_veil", "feature:superior_hunters_defense"},
         .always_prepared = {"hunters_mark"},
         .resources = {{"favored_enemy", {2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5}},
                       {"tireless", from_level(10, 1), ShortRest::none, wisdom},
                       {"natures_veil", from_level(14, 1), ShortRest::none, wisdom}},
         .choices = {{3, "subclass:ranger:hunter", 1},
                     {7, "subclass:ranger:hunter:defensive_tactics", 1},
                     {9, "class:ranger:expertise:9", 2}},
         .entry_choices = {{1, "multiclass:ranger:skill", 1},
                           {1, "class:ranger:weapon_mastery", 2}}});
    classes.push_back(
        {.id = "rogue",
         .hit_die = 8,
         .saves = {dexterity, intelligence},
         .primary = {dexterity},
         .armor = "light",
         .later_armor = "light",
         .weapons = "light_weapon finesse_weapon",
         .weapon_masteries = two_masteries,
         .attacks = one_attack,
         .features = {"feature:sneak_attack", "feature:cunning_action",
                      "feature:steady_aim subclass:thief feature:fast_hands", "",
                      "feature:cunning_strike feature:uncanny_dodge", "",
                      "feature:evasion feature:reliable_talent", "", "feature:supreme_sneak", "",
                      "feature:improved_cunning_strike", "", "feature:use_magic_device",
                      "feature:devious_strikes", "feature:slippery_mind"},
         .choices = {{6, "class:rogue:expertise:6", 2}},
         .entry_choices = {{1, "multiclass:rogue:skill", 1},
                           {1, "class:rogue:expertise", 2},
                           {1, "class:rogue:weapon_mastery", 2}}});
    classes.push_back(
        {.id = "sorcerer",
         .hit_die = 6,
         .saves = {constitution, charisma},
         .primary = {charisma},
         .casting = Casting::full,
         .cantrips = {4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6},
         .prepared = {2, 4, 6, 7, 9, 10, 11, 12, 14, 15, 16, 16, 17, 17, 18},
         .attacks = one_attack,
         .features = {"feature:spellcasting feature:innate_sorcery",
                      "feature:font_of_magic feature:metamagic",
                      "subclass:draconic feature:draconic_resilience feature:draconic_spells", "",
                      "feature:sorcerous_restoration", "", "feature:sorcery_incarnate", "", "", "",
                      "", "", "", "feature:dragon_wings", ""},
         .always_prepared = {"", "", "chromatic_orb command dragons_breath", "", "fear", "",
                             "charm_monster", "", "summon_dragon"},
         .resources = {{"innate_sorcery", from_level(1, 2)},
                       {"sorcery_points", times_level(2, 1)},
                       {"sorcerous_restoration", from_level(5, 1)}},
         .choices = {{2, "class:sorcerer:metamagic", 2},
                     {6, "subclass:sorcerer:elemental_affinity", 1},
                     {10, "class:sorcerer:metamagic:10", 2}}});
    classes.push_back(
        {.id = "warlock",
         .hit_die = 8,
         .saves = {wisdom, charisma},
         .primary = {charisma},
         .armor = "light",
         .later_armor = "light",
         .casting = Casting::pact,
         .cantrips = {2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4},
         .prepared = {2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 11, 12, 12, 13},
         .attacks = one_attack,
         .features = {"feature:pact_magic", "feature:magical_cunning",
                      "subclass:fiend feature:dark_ones_blessing feature:fiend_spells", "", "",
                      "feature:dark_ones_own_luck", "", "", "", "", "", "", "",
                      "feature:hurl_through_hell", ""},
         .always_prepared = {"", "", "burning_hands command scorching_ray", "",
                             "fireball stinking_cloud", "", "fire_shield wall_of_fire", "",
                             "insect_plague"},
         .resources = {{"magical_cunning", from_level(2, 1)}},
         // Invocations known: 1, 3 at level 2, then 5, 6, 7, 8 and 9 at 5, 7,
         // 9, 12 and 15.
         .choices = {{2, "class:warlock:invocations:2", 2},
                     {5, "class:warlock:invocations:5", 2},
                     {7, "class:warlock:invocations:7", 1},
                     {9, "class:warlock:invocations:9", 1},
                     {10, "subclass:warlock:fiendish_resilience", 1},
                     {11, "class:warlock:arcanum:11", 1},
                     {12, "class:warlock:invocations:12", 1},
                     {13, "class:warlock:arcanum:13", 1},
                     {15, "class:warlock:arcanum:15", 1},
                     {15, "class:warlock:invocations:15", 1}},
         .entry_choices = {{1, "class:warlock:invocations", 1}}});
    classes.push_back(
        {.id = "wizard",
         .hit_die = 6,
         .saves = {intelligence, wisdom},
         .primary = {intelligence},
         .casting = Casting::full,
         .cantrips = {3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5},
         .prepared = {4, 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 16, 17, 18, 19},
         .attacks = one_attack,
         .features = {"feature:spellcasting feature:arcane_recovery", "",
                      "subclass:evoker feature:potent_cantrip", "", "feature:memorize_spell",
                      "feature:sculpt_spells", "", "", "", "feature:empowered_evocation", "", "",
                      "", "feature:overchannel", ""},
         .resources = {{"arcane_recovery", from_level(1, 1)}},
         .choices = {{2, "class:wizard:scholar", 1}}});
    return classes;
}

const ClassTable &table_of(std::string_view id)
{
    static const std::vector<ClassTable> classes = srd_classes();
    const auto found = std::find_if(classes.begin(), classes.end(),
                                    [&](const auto &klass)
                                    {
                                        return klass.id == id;
                                    });
    check(found != classes.end(), "No level table for the class " + std::string(id));
    return *found;
}

// SRD 5.2.1 p. 26, Multiclass Spellcaster, which is also every full caster's
// own table: slots of levels 1 to 8 by caster level.
constexpr std::array<std::array<int, 8>, last_level> spell_slot_table{{{2},
                                                                       {3},
                                                                       {4, 2},
                                                                       {4, 3},
                                                                       {4, 3, 2},
                                                                       {4, 3, 3},
                                                                       {4, 3, 3, 1},
                                                                       {4, 3, 3, 2},
                                                                       {4, 3, 3, 3, 1},
                                                                       {4, 3, 3, 3, 2},
                                                                       {4, 3, 3, 3, 2, 1},
                                                                       {4, 3, 3, 3, 2, 1},
                                                                       {4, 3, 3, 3, 2, 1, 1},
                                                                       {4, 3, 3, 3, 2, 1, 1},
                                                                       {4, 3, 3, 3, 2, 1, 1, 1}}};
// The Warlock table (p. 71): its slots, and the one level they are all of.
constexpr PerLevel pact_slots{1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3};
constexpr PerLevel pact_slot_level{1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 5, 5, 5, 5};

std::vector<std::string> words(std::string_view text)
{
    std::istringstream in{std::string(text)};
    return {std::istream_iterator<std::string>(in), {}};
}

// The cantrips this game has, by class (the cantrip table of
// docs/SRD-CONTENT-REFERENCE.md). A class owed more than it can learn keeps the
// choice pending, as the reference's GUIDE-1 says of a level-four Thaumaturge.
std::vector<std::string> game_cantrips(std::string_view klass)
{
    static const std::map<std::string_view, std::string_view> lists{
        {"bard", "starry_wisp true_strike vicious_mockery"},
        {"cleric", "guidance resistance sacred_flame spare_the_dying"},
        {"druid", "guidance poison_spray produce_flame resistance shillelagh spare_the_dying "
                  "starry_wisp"},
        {"sorcerer", "acid_splash chill_touch fire_bolt poison_spray ray_of_frost shocking_grasp "
                     "sorcerous_burst true_strike"},
        {"warlock", "chill_touch eldritch_blast poison_spray true_strike"},
        {"wizard", "acid_splash chill_touch fire_bolt poison_spray ray_of_frost shocking_grasp "
                   "true_strike"}};
    const auto found = lists.find(klass);
    return found == lists.end() ? std::vector<std::string>{} : words(found->second);
}

// Ability Score Improvement: levels 4, 8 and 12 for every class, 6 and 14 for
// a Fighter too, 10 for a Rogue too.
bool feat_level(std::string_view klass, unsigned level)
{
    return level == 4 || level == 8 || level == 12 ||
           (klass == "fighter" && (level == 6 || level == 14)) || (klass == "rogue" && level == 10);
}

int proficiency_at(std::size_t level)
{
    return 2 + (static_cast<int>(level) - 1) / 4;
}

bool names(std::string_view text, std::string_view word)
{
    const auto all = words(text);
    return std::find(all.begin(), all.end(), word) != all.end();
}

// The pack's rules, with a foe that stands still to be hit, always but on a 1,
// and one a level-one character often misses.
std::unique_ptr<RulesModule> module()
{
    static const std::string content = []
    {
        std::ifstream in(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                         "data/rules/srd-5.2.1/combat.rules");
        check(static_cast<bool>(in), "Read the SRD rules");
        return std::string{std::istreambuf_iterator<char>(in), {}} +
               "\ncreature dummy 5 1000 -10 30 1 1 4 0 0 0 0 0 0 0 0 0 0 1 0\n"
               "creature guarded 16 1000 -10 30 1 1 4 0 0 0 0 0 0 0 0 0 0 1 0\n";
    }();
    return srd5::parse_content(content);
}

// The first options of a group, those `preferred` names first: the picks that
// make a level's numbers the ones the tables above give.
std::vector<std::string> first_picks(const TrainingChoiceGroup &group)
{
    static constexpr std::array<std::string_view, 6> preferred{
        "thaumaturge", "magician", "arid", "divine_strike", "primal_strike", "colossus_slayer"};
    std::vector<std::string> picks;
    for (const bool wanted : {true, false})
    {
        for (const auto &option : group.options)
        {
            const bool prefers =
                std::find(preferred.begin(), preferred.end(), option.id) != preferred.end();
            if (prefers == wanted && picks.size() < group.count)
            {
                picks.push_back(option.id);
            }
        }
    }
    return picks;
}

const TrainingChoiceGroup *group_named(const std::vector<TrainingChoiceGroup> &groups,
                                       std::string_view id)
{
    const auto found = std::find_if(groups.begin(), groups.end(),
                                    [&](const auto &group)
                                    {
                                        return group.id == id;
                                    });
    return found == groups.end() ? nullptr : &*found;
}

// A roll of the total: three dice, and a fourth no higher, discarded.
AbilityRoll roll_of(int total)
{
    const int first = (total + 2) / 3;
    const int second = (total - first + 1) / 2;
    const int third = total - first - second;
    return {{first, second, third, 1}, 3};
}

// A finished level-one Human Sage of the class, its choices the first offered,
// rolled so that each score, the background's points added, is `scores`.
CharacterDraft draft_of(std::string_view klass, const AbilityArray<int> &scores)
{
    const auto creation = srd5::character_rules();
    CharacterDraft draft;
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = std::string(klass);
    draft.background = "sage";
    draft.alignment = "neutral_good";
    draft.name = "Hero";
    draft.rolled = true;
    const auto bonuses = creation->adjustments("sage").at(draft.adjustment).bonuses;
    for (std::size_t n = 0; n < all_abilities.size(); ++n)
    {
        draft.rolls[n] = roll_of(scores[all_abilities[n]] - bonuses[all_abilities[n]]);
    }
    // A group's options can follow another's picks (Expertise), so each is
    // filled once, after those before it.
    for (bool filled = true; filled;)
    {
        filled = false;
        for (const auto &group : creation->training_options(draft))
        {
            if (!draft.training.contains(group.id))
            {
                draft.training[group.id] = first_picks(group);
                filled = true;
                break;
            }
        }
    }
    draft.cantrips = first_picks(creation->cantrip_options(draft));
    draft.spells.emplace();
    const auto learning = creation->spell_choice_options(draft).learning;
    for (const auto &named : learning)
    {
        const auto groups = creation->spell_choice_options(draft).learning;
        draft.spells->learning[named.id] = first_picks(*group_named(groups, named.id));
    }
    const auto page = creation->spell_choice_options(draft);
    if (page.prepared_count)
    {
        draft.spells->prepared = page.locked_prepared;
        for (const auto &spell : page.preparation)
        {
            if (draft.spells->prepared->size() < page.prepared_count)
            {
                draft.spells->prepared->push_back(spell.id);
            }
        }
    }
    return draft;
}

Character created(std::string_view klass, const AbilityArray<int> &scores)
{
    return {*srd5::character_rules(), draft_of(klass, scores), {}};
}

constexpr AbilityArray<int> even_scores{15, 15, 17, 16, 15, 15};

// The next level in `klass`, with every choice made: the first offered, and
// the ability points given.
AdvancementChoice level_choice(const CampaignParty &party, MemberId id, std::string_view klass,
                               const AbilityArray<unsigned> &points)
{
    const auto &rules = party.rule_module();
    const auto &sheet = party.member(id).character.sheet();
    AdvancementChoice choice;
    choice.character_class = std::string(klass);
    const auto class_level = party.advancement_options(id, choice).class_level;
    if (feat_level(klass, class_level))
    {
        choice.feat = "ability_score_improvement";
        choice.abilities = points;
    }
    if (class_level == 2 && (klass == "paladin" || klass == "ranger"))
    {
        for (const auto &style : party.advancement_options(id, choice).fighting_styles)
        {
            if (style.available && !choice.fighting_style)
            {
                choice.fighting_style = style.id;
            }
        }
    }
    for (int pass = 0; pass < 2; ++pass)
    {
        for (const auto &group : party.advancement_options(id, choice).training)
        {
            choice.training[group.id] = first_picks(group);
        }
    }
    const auto next = rules.spell_choice_sheet(sheet, choice);
    const auto learning =
        rules.spell_choice_options(next, SpellChoiceContext::advancement).learning;
    if (table_of(klass).casting == Casting::none && learning.empty())
    {
        return choice;
    }
    choice.spell_learning.emplace();
    for (const auto &group : learning)
    {
        (*choice.spell_learning)[group.id] = first_picks(group);
    }
    auto learned = next;
    rules.apply_spell_choices(learned, SpellChoices{*choice.spell_learning, {}, {}, {}},
                              SpellChoiceContext::advancement, ChoiceCompleteness::partial);
    const auto page = rules.spell_choice_options(learned, SpellChoiceContext::advancement);
    choice.spells = page.locked_prepared;
    for (const auto &spell : page.preparation)
    {
        if (choice.spells.size() < page.prepared_count &&
            std::find(choice.spells.begin(), choice.spells.end(), spell.id) == choice.spells.end())
        {
            choice.spells.push_back(spell.id);
        }
    }
    check(choice.spells.size() == page.prepared_count ||
              std::all_of(page.preparation.begin(), page.preparation.end(),
                          [&](const auto &spell)
                          {
                              return std::find(choice.spells.begin(), choice.spells.end(),
                                               spell.id) != choice.spells.end();
                          }),
          std::string(klass) + ": fewer spells prepared only when none is left to prepare");
    return choice;
}

// A character as the tables say it must be: the class of each level taken and
// its ability scores.
struct Expected
{
    std::vector<std::string_view> classes;
    AbilityArray<int> scores{};
    // How many spells fewer than its table a class prepares: a multiclass
    // character prepares a spell for one class only (MULTI-1 in
    // docs/SRD-CONTENT-REFERENCE.md), and a short list can run out.
    std::map<std::string_view, std::size_t> unprepared;

    [[nodiscard]] std::size_t level() const
    {
        return classes.size();
    }

    [[nodiscard]] int in(std::string_view klass) const
    {
        return static_cast<int>(std::count(classes.begin(), classes.end(), klass));
    }

    [[nodiscard]] int modifier(Ability ability) const
    {
        return scores[ability] / 2 - 5;
    }

    [[nodiscard]] std::set<std::string_view> held() const
    {
        return {classes.begin(), classes.end()};
    }

    [[nodiscard]] std::string name() const
    {
        std::string text;
        std::set<std::string_view> named;
        for (const auto klass : classes)
        {
            if (named.insert(klass).second)
            {
                text += (text.empty() ? "" : " / ") + std::string(klass) + " " +
                        std::to_string(in(klass));
            }
        }
        return text;
    }
};

int at_level(const PerLevel &values, int level)
{
    return level ? values.at(static_cast<std::size_t>(level - 1)) : 0;
}

// The first level's whole die, then half the die and one more; the
// Constitution modifier once for every level; a Draconic Sorcerer's one more
// Hit Point for each of its levels.
int expected_hit_points(const Expected &who)
{
    int total = table_of(who.classes.front()).hit_die;
    for (std::size_t n = 1; n < who.level(); ++n)
    {
        total += table_of(who.classes[n]).hit_die / 2 + 1;
    }
    const int sorcerer = who.in("sorcerer");
    return total + static_cast<int>(who.level()) * who.modifier(Ability::constitution) +
           (sorcerer >= 3 ? sorcerer : 0);
}

struct Pool
{
    int uses{}, short_rest{};
    bool operator==(const Pool &) const = default;
};

std::map<std::string, Pool> expected_pools(const Expected &who)
{
    std::map<std::string, Pool> pools;
    int casters = 0;
    int caster_level = 0;
    for (const auto klass : who.held())
    {
        const auto &table = table_of(klass);
        const int level = who.in(klass);
        if (table.casting == Casting::full || table.casting == Casting::half)
        {
            ++casters;
            caster_level += table.casting == Casting::full ? level : (level + 1) / 2;
        }
        for (const auto &resource : table.resources)
        {
            int uses = at_level(resource.uses, level);
            if (!uses)
            {
                continue;
            }
            if (resource.by_modifier)
            {
                uses = std::max(1, who.modifier(*resource.by_modifier));
            }
            int rest = 0;
            if (level >= static_cast<int>(resource.rest_from))
            {
                rest = resource.rest == ShortRest::all   ? uses
                       : resource.rest == ShortRest::one ? 1
                                                         : 0;
            }
            // Channel Divinity from two classes: the higher of their uses.
            auto &pool = pools[std::string(resource.pool)];
            pool = {std::max(pool.uses, uses), std::max(pool.short_rest, rest)};
        }
    }
    if (casters)
    {
        for (std::size_t slot = 0; slot < 8; ++slot)
        {
            if (const int count =
                    spell_slot_table.at(static_cast<std::size_t>(caster_level - 1))[slot])
            {
                pools["spell_slot:" + std::to_string(slot + 1)].uses = count;
            }
        }
    }
    if (const int warlock = who.in("warlock"))
    {
        auto &pool = pools["spell_slot:" + std::to_string(at_level(pact_slot_level, warlock))];
        pool.uses += at_level(pact_slots, warlock);
        pool.short_rest = at_level(pact_slots, warlock);
    }
    return pools;
}

std::string shown(const std::map<std::string, Pool> &pools)
{
    std::string text;
    for (const auto &[id, pool] : pools)
    {
        text += " " + id + "=" + std::to_string(pool.uses) + "~" + std::to_string(pool.short_rest);
    }
    return text;
}

std::string shown(const std::set<std::string> &values)
{
    std::string text;
    for (const auto &value : values)
    {
        text += " " + value;
    }
    return text;
}

template <class T> void equal(const T &found, const T &expected, const std::string &what)
{
    if constexpr (std::is_arithmetic_v<T>)
    {
        check(found == expected, what + ": " + std::to_string(found) + ", but the SRD gives " +
                                     std::to_string(expected));
    }
    else
    {
        check(found == expected,
              what + ":" + shown(found) + ", but the SRD gives" + shown(expected));
    }
}

// Everything the sheet and the resources hold at this level, and nothing else.
void check_level(const CampaignParty &party, MemberId id, const Expected &who)
{
    const auto &rules = party.rule_module();
    const auto &member = party.member(id);
    const auto &sheet = member.character.sheet();
    const auto label = who.name() + ", ";
    const int proficiency = proficiency_at(who.level());
    equal(sheet.level, static_cast<int>(who.level()), label + "level");
    check(std::equal(sheet.level_classes.begin(), sheet.level_classes.end(), who.classes.begin(),
                     who.classes.end()),
          label + "the class of each level");
    equal(srd5::proficiency_bonus(sheet.level), proficiency, label + "Proficiency Bonus");
    equal(sheet.hit_points, expected_hit_points(who), label + "Hit Points");
    equal(member.vitals.hit_points, sheet.hit_points, label + "an unhurt character's Hit Points");

    // Hit Point Dice, by size; a class reaching a level adds its own.
    std::map<int, int, std::greater<>> dice;
    for (const auto klass : who.classes)
    {
        ++dice[table_of(klass).hit_die];
    }
    const auto held_dice = srd5::hit_dice(sheet);
    check(std::equal(held_dice.begin(), held_dice.end(), dice.begin(), dice.end(),
                     [](const auto &held, const auto &expected)
                     {
                         return held.die == expected.first && held.count == expected.second;
                     }),
          label + "Hit Point Dice");
    const auto recovery = rules.recovery_info(sheet, member.vitals);
    equal(recovery.hit_dice, static_cast<unsigned>(who.level()), label + "Hit Point Dice to spend");

    // Only the starting class's saving throws, but for Disciplined Survivor
    // (Monk 14, all) and Slippery Mind (Rogue 15, Wisdom and Charisma).
    const auto &saves = table_of(who.classes.front()).saves;
    for (const auto ability : all_abilities)
    {
        const bool proficient =
            ability == saves[0] || ability == saves[1] || who.in("monk") >= 14 ||
            (who.in("rogue") >= 15 && (ability == Ability::wisdom || ability == Ability::charisma));
        equal(sheet.scores[ability], who.scores[ability], label + "ability score");
        equal(sheet.saving_throws[ability], who.modifier(ability) + (proficient ? proficiency : 0),
              label + "saving throw");
    }
    const auto creation = srd5::character_rules();
    for (const auto &skill : sheet.training.skills)
    {
        const int multiple = skill.expertise ? 2 : skill.proficient ? 1 : 0;
        // The Thaumaturge's and the Magician's Wisdom.
        const bool ordered = (who.in("cleric") && (skill.id == "arcana" || skill.id == "religion"));
        const bool magical = (who.in("druid") && (skill.id == "arcana" || skill.id == "nature"));
        const int wisdom = std::max(1, who.modifier(Ability::wisdom));
        // ADAPTATION, not the SRD's rule: Jack of All Trades (Bard 2) adds
        // half the bonus to Initiative only, not to a check of a skill not
        // had (SCOPE-2 in docs/SRD-CONTENT-REFERENCE.md).
        equal(creation->ability_check(sheet, skill.ability, skill.id).total,
              who.modifier(skill.ability) + multiple * proficiency + (ordered ? wisdom : 0) +
                  (magical ? wisdom : 0),
              label + skill.id + " check");
    }

    // Features and the subclass, each at the level that brings it.
    std::set<std::string> features;
    std::set<std::string> expected_features;
    std::set<std::string> always;
    std::map<std::string_view, int> reached;
    for (std::size_t n = 0; n < who.level(); ++n)
    {
        const auto &table = table_of(who.classes[n]);
        const auto row = static_cast<std::size_t>(reached[table.id]++);
        for (const auto &feature : words(table.features.at(row)))
        {
            expected_features.insert(feature + "@" + std::to_string(n + 1) + "/" +
                                     std::string(table.id));
        }
        for (auto &spell : words(table.always_prepared.at(row)))
        {
            always.insert(std::move(spell));
        }
    }
    unsigned feats = 0;
    int masteries = 0;
    for (const auto &grant : sheet.grants)
    {
        if (grant.id.starts_with("feature:") || grant.id.starts_with("subclass:"))
        {
            // "class:rogue" and "subclass:rogue:thief" both name the class.
            const auto start = grant.source_id.find(':') + 1;
            const auto klass =
                grant.source_id.substr(start, grant.source_id.find(':', start) - start);
            features.insert(grant.id + "@" + std::to_string(grant.level) + "/" + klass);
        }
        feats += grant.source_id.ends_with(":ability_score_improvement") ? 1U : 0U;
        masteries += grant.id.starts_with("mastery:") ? 1 : 0;
    }
    equal(features, expected_features, label + "features");
    unsigned expected_feats = 0;
    int expected_masteries = 0;
    std::size_t expected_cantrips = 0;
    std::size_t expected_prepared = 0;
    std::size_t unprepared = 0;
    for (const auto klass : who.held())
    {
        const auto &table = table_of(klass);
        const int level = who.in(klass);
        for (int at = 1; at <= level; ++at)
        {
            expected_feats += feat_level(klass, static_cast<unsigned>(at)) ? 1U : 0U;
        }
        expected_masteries += at_level(table.weapon_masteries, level);
        expected_cantrips += static_cast<std::size_t>(at_level(table.cantrips, level));
        expected_prepared += static_cast<std::size_t>(at_level(table.prepared, level));
        const auto short_by = who.unprepared.find(klass);
        unprepared += short_by == who.unprepared.end() ? 0U : short_by->second;
    }
    equal(feats, expected_feats, label + "feats");
    equal(masteries, expected_masteries, label + "Weapon Masteries");

    const auto access = rules.spell_access(sheet);
    equal(static_cast<std::size_t>(access.cantrip_choices), expected_cantrips,
          label + "cantrips owed");
    for (const auto klass : who.held())
    {
        const auto owed = at_level(table_of(klass).cantrips, who.in(klass));
        const auto learned = static_cast<int>(
            std::count_if(access.cantrips.begin(), access.cantrips.end(),
                          [&](const auto &cantrip)
                          {
                              return cantrip.source_id.starts_with("class:" + std::string(klass));
                          }));
        const auto listed = game_cantrips(klass);
        const auto known = [&](const std::string &spell_id)
        {
            const auto is_it = [&](const auto &spell)
            {
                return spell.id == spell_id;
            };
            return std::any_of(access.cantrips.begin(), access.cantrips.end(), is_it) ||
                   std::any_of(access.initiate.begin(), access.initiate.end(), is_it);
        };
        check(learned == owed ||
                  (learned < owed && std::all_of(listed.begin(), listed.end(), known)),
              label + std::string(klass) + " cantrips: " + std::to_string(learned) +
                  ", but the SRD gives " + std::to_string(owed));
    }
    equal(static_cast<std::size_t>(access.prepared_choices), expected_prepared,
          label + "spells to prepare");
    equal(sheet.prepared_spells.size(), expected_prepared - unprepared, label + "prepared spells");
    const auto spellbook =
        who.in("wizard") ? static_cast<std::size_t>(6 + 2 * (who.in("wizard") - 1)) : 0U;
    equal(access.spellbook.size(), spellbook, label + "spells in the spellbook");
    // The Sage's Magic Initiate spell and Magical Discoveries are choices.
    std::set<std::string> prepared_free;
    for (const auto &spell : access.always_prepared)
    {
        const bool chosen = std::any_of(access.initiate.begin(), access.initiate.end(),
                                        [&](const auto &learned)
                                        {
                                            return learned.id == spell;
                                        }) ||
                            std::any_of(sheet.grants.begin(), sheet.grants.end(),
                                        [&](const auto &grant)
                                        {
                                            return grant.id == "discovery:" + spell;
                                        });
        if (!chosen || always.contains(spell))
        {
            prepared_free.insert(spell);
        }
    }
    equal(prepared_free, always, label + "spells always prepared");

    // Resources, all full: a level brings its new uses unspent.
    std::map<std::string, Pool> pools;
    for (const auto &pool : recovery.resources)
    {
        // The Human's Resourceful and the Sage's Magic Initiate are no class's.
        if (pool.id != "heroic_inspiration" && !pool.id.starts_with("magic_initiate"))
        {
            pools[pool.id] = {static_cast<int>(pool.capacity),
                              static_cast<int>(pool.short_rest_recovery)};
            equal(pool.remaining, pool.capacity, label + "uses of " + pool.id + " left");
        }
    }
    equal(pools, expected_pools(who), label + "resources");

    // Fast Movement, Unarmored Movement and Roving add to a Human's 30 feet;
    // Unarmored Defense (either) and Draconic Resilience to 10 + Dexterity.
    const auto profile = rules.character_profile(sheet, {});
    static constexpr PerLevel unarmored_movement{0,  10, 10, 10, 10, 15, 15, 15,
                                                 15, 20, 20, 20, 20, 25, 25};
    equal(profile.movement_feet,
          30 + (who.in("barbarian") >= 5 ? 10 : 0) + (who.in("ranger") >= 6 ? 10 : 0) +
              at_level(unarmored_movement, who.in("monk")),
          label + "Speed");
    const int defense = std::max({0, who.in("barbarian") ? who.modifier(Ability::constitution) : 0,
                                  who.in("monk") ? who.modifier(Ability::wisdom) : 0,
                                  who.in("sorcerer") >= 3 ? who.modifier(Ability::charisma) : 0});
    equal(profile.armor_class, 10 + who.modifier(Ability::dexterity) + defense,
          label + "unarmored Armor Class");
}

// The armor and weapons the character is trained with: the starting class's,
// and the part a later class brings. Untrained armor hampers Strength and
// Dexterity, an untrained Shield adds no Armor Class, and an untrained weapon
// goes without the Proficiency Bonus.
void check_training(const CampaignParty &party, MemberId id, const Expected &who)
{
    const auto &rules = party.rule_module();
    const auto &sheet = party.member(id).character.sheet();
    const auto trained = [&](std::string_view kind)
    {
        for (std::size_t n = 0; n < who.level(); ++n)
        {
            const auto &table = table_of(who.classes[n]);
            if (names(n ? table.later_armor : table.armor, kind) ||
                names(n ? table.later_weapons : table.weapons, kind))
            {
                return true;
            }
        }
        return false;
    };
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 3> armors{
        {{"light", "leather"}, {"medium", "chain_shirt"}, {"heavy", "chain_mail"}}};
    for (const auto &[kind, item] : armors)
    {
        const std::vector<std::string> worn{std::string(item)};
        check(rules.character_profile(sheet, worn).strength_dexterity_disadvantage ==
                  !trained(kind),
              who.name() + (trained(kind) ? " is trained in " : " is not trained in ") +
                  std::string(kind) + " armor");
    }
    // In armor, so that no unarmored formula answers for the Shield.
    const auto armor_class = [&](const std::vector<std::string> &worn)
    {
        return rules.character_profile(sheet, worn).armor_class;
    };
    equal(armor_class({"leather", "shield"}) - armor_class({"leather"}), trained("shield") ? 2 : 0,
          who.name() + ", a Shield's Armor Class");

    struct Weapon
    {
        std::string item;
        bool proficient{};
    };

    const bool martial = trained("martial");
    const std::vector<Weapon> weapons{
        {"mace", true},
        {"longsword", martial},
        {"rapier", martial || trained("finesse_weapon")},
        {"shortsword", martial || trained("finesse_weapon") || trained("light_weapon")}};
    for (const auto &weapon : weapons)
    {
        // Strength and Dexterity are alike in this character.
        equal(rules.character_profile(sheet, std::vector{weapon.item}).melee_attack_bonus,
              who.modifier(Ability::strength) +
                  (weapon.proficient ? proficiency_at(who.level()) : 0),
              who.name() + ", attack bonus with a " + weapon.item);
    }
}

// The campaign written and read back: the same bytes, and the party play goes
// on with.
CampaignParty reloaded(const CampaignParty &party, const std::string &label)
{
    const auto bytes = encode_campaign(party, nullptr, "level-catalog");
    CampaignParty copy(module());
    copy.restore(decode_campaign(bytes, *srd5::character_rules(), copy.rule_module(),
                                 "level-catalog", nullptr)
                     .party);
    check(encode_campaign(copy, nullptr, "level-catalog") == bytes,
          label + " saves and loads unchanged");
    return copy;
}

void refuses(CampaignParty &party, MemberId id, const AdvancementChoice &choice,
             const std::string &what)
{
    const auto before = party.member(id).character.sheet();
    check(throws(
              [&]
              {
                  party.advance(id, choice);
              }),
          what + " must be refused");
    const auto &after = party.member(id).character.sheet();
    check(after.level == before.level && after.hit_points == before.hit_points &&
              after.grants == before.grants && after.prepared_spells == before.prepared_spells,
          what + " changes nothing when refused");
}

// Two points: one in Constitution at the first chance, so that the modifier's
// rise counts for every level, then the class's own ability up to 20.
AbilityArray<unsigned> ability_points(std::string_view klass, const AbilityArray<int> &scores)
{
    AbilityArray<unsigned> points{};
    unsigned left = 2;
    if (scores[Ability::constitution] == 17)
    {
        points[Ability::constitution] = 1;
        --left;
    }
    for (const auto ability : {table_of(klass).primary.front(), Ability::constitution,
                               Ability::wisdom, Ability::dexterity, Ability::charisma})
    {
        while (left && scores[ability] + static_cast<int>(points[ability]) < 20)
        {
            ++points[ability];
            --left;
        }
    }
    return points;
}

// Every choice the level owes is demanded, whole, and none it does not owe is
// taken.
void check_demands(CampaignParty &party, MemberId id, std::string_view klass, unsigned level,
                   const AdvancementChoice &whole)
{
    const auto label = std::string(klass) + " " + std::to_string(level) + ", ";
    const auto options = party.advancement_options(id, whole);
    const auto &table = table_of(klass);
    const auto &source = level == 1 ? table.entry_choices : table.choices;
    std::set<std::string> offered;
    std::set<std::string> expected;
    for (const auto &group : options.training)
    {
        offered.insert(group.id + "x" + std::to_string(group.count));
    }
    for (const auto &owed : source)
    {
        if (owed.level != level)
        {
            continue;
        }
        const std::string group(owed.group);
        expected.insert(group + "x" + std::to_string(owed.picks));
        auto without = whole;
        without.training.erase(group);
        refuses(party, id, without, label + "no " + group);
        auto short_of = whole;
        short_of.training[group].pop_back();
        refuses(party, id, short_of, label + "one pick too few of " + group);
        auto repeated = whole;
        repeated.training[group].push_back(repeated.training[group].front());
        refuses(party, id, repeated, label + "one pick too many of " + group);
    }
    equal(offered, expected, label + "choices demanded");

    if (feat_level(klass, level))
    {
        check(!options.feats.empty(), label + "offers feats");
        auto none = whole;
        none.feat.clear();
        none.abilities = {};
        refuses(party, id, none, label + "no feat");
        for (const unsigned points : {0U, 1U, 3U})
        {
            auto wrong = whole;
            wrong.abilities = {};
            wrong.abilities[Ability::charisma] = std::min(points, 1U);
            wrong.abilities[Ability::wisdom] = points > 1 ? points - 1 : 0;
            refuses(party, id, wrong, label + std::to_string(points) + " ability points");
        }
        for (const auto ability : all_abilities)
        {
            if (party.member(id).character.sheet().scores[ability] == 20)
            {
                auto above = whole;
                above.abilities = {};
                above.abilities[ability] = 2;
                refuses(party, id, above, label + "a score above 20");
            }
        }
    }
    else
    {
        check(options.feats.empty(), label + "offers no feat");
        auto early = whole;
        early.feat = "ability_score_improvement";
        early.abilities = {};
        early.abilities[Ability::strength] = 2;
        refuses(party, id, early, label + "a feat before its level");
    }
    if (level == 2 && (klass == "paladin" || klass == "ranger"))
    {
        auto none = whole;
        none.fighting_style.reset();
        refuses(party, id, none, label + "no Fighting Style");
    }
    if (whole.spell_learning)
    {
        for (const auto &[group, picks] : *whole.spell_learning)
        {
            if (picks.empty())
            {
                continue;
            }
            auto short_of = whole;
            (*short_of.spell_learning)[group].pop_back();
            refuses(party, id, short_of, label + "one spell too few of " + group);
        }
        if (whole.spells.empty())
        {
            return;
        }
        auto fewer = whole;
        fewer.spells.pop_back();
        refuses(party, id, fewer, label + "one prepared spell too few");
    }
}

// The halls of the games the SRD rules play. Unlimited Adventures, The Dark
// Queen of Krynn and the Buck Rogers games are played by the original rules
// only (docs/CAMPAIGN-GUIDE.md). Pool of Radiance has a hall for each group of
// classes; the later games' halls train every class.
std::vector<std::pair<GoldBoxGame, TrainingHall>> srd_halls(std::string_view klass)
{
    std::vector<std::pair<GoldBoxGame, TrainingHall>> halls;
    for (const auto game : gold_box_games)
    {
        if (game == GoldBoxGame::unlimited_adventures || game == GoldBoxGame::dark_queen_of_krynn ||
            is_buck_rogers(game))
        {
            continue;
        }
        const auto own = training_hall_for_class(klass);
        check(own.has_value(), "No hall trains the class " + std::string(klass));
        halls.emplace_back(game, game == GoldBoxGame::pool_of_radiance ? *own
                                                                       : TrainingHall::every_class);
    }
    check(halls.size() == 8, "Eight games play by the SRD rules");
    return halls;
}

// Each game's hall sells a session at every level below the cap: half the
// experience to the next level, for 1,000 gold doubled at each level; none at
// the cap. No game stops a class earlier.
void check_halls(const CampaignParty &party, MemberId id, std::string_view klass)
{
    const auto level = static_cast<std::size_t>(party.member(id).character.sheet().level);
    for (const auto &[game, hall] : srd_halls(klass))
    {
        const auto label = std::string(game_title(game)) + ", " + std::string(klass) + " " +
                           std::to_string(level) + ", ";
        const auto offer = party.experience_offer(id, hall);
        if (level == last_level)
        {
            check(offer.denial == TrainingDenial::highest_level && !offer.fee,
                  label + "no training past the cap");
            continue;
        }
        check(offer.denial == TrainingDenial::gold, label + "only gold keeps the hall from it");
        equal(offer.fee, static_cast<std::uint32_t>(1000U << (level - 1)), label + "fee");
        equal(offer.experience, (experience_table[level] - experience_table[level - 1]) / 2,
              label + "experience sold");
    }
}

void check_cap(CampaignParty &party, MemberId id, const std::string &label)
{
    party.award_experience(1'000'000, "past-the-cap");
    check(!party.can_advance(id), label + ": no level past 15");
    check(party.advancement_options(id).level == 0 && party.advancement_classes(id).empty(),
          label + ": nothing is offered past 15, in any class");
    for (const auto &klass : srd5::character_rules()->choices(CreationField::character_class))
    {
        AdvancementChoice choice;
        choice.character_class = klass.id;
        refuses(party, id, choice, label + ": a sixteenth level in " + klass.id);
    }
}

// The class from level 1 to the cap; returns the character at each level.
std::vector<Character> climb(std::string_view klass)
{
    CampaignParty party(module());
    const auto id = party.add_pc(created(klass, even_scores));
    auto unchosen = party.member(id).character.creation_data();
    unchosen.cantrips = {};
    const auto asked = srd5::character_rules()->spell_choice_options(unchosen);
    check(std::none_of(asked.learning.begin(), asked.learning.end(),
                       [](const auto &group)
                       {
                           return group.id.starts_with("cantrips:");
                       }),
          std::string(klass) + ": creation asks for its cantrips once, apart from its spells");
    Expected who{{klass}, even_scores};
    std::vector<Character> levels;
    for (unsigned level = 1;; ++level)
    {
        check(level <= last_level,
              "No level table for " + std::string(klass) + " " + std::to_string(level));
        check_level(party, id, who);
        party = reloaded(party, who.name());
        check_level(party, id, who);
        check_halls(party, id, klass);
        if (level == 1)
        {
            check_training(party, id, who);
        }
        levels.push_back(party.member(id).character);
        if (!party.advancement_options(id).level)
        {
            break;
        }

        // One point of experience short is refused.
        const auto needed = experience_table[level];
        equal(party.rule_module().experience_for_level(level + 1), needed,
              who.name() + ", experience for the next level");
        party.award_experience(needed - 1 - party.member(id).experience,
                               "short:" + std::to_string(level));
        const auto points = ability_points(klass, who.scores);
        const auto choice = level_choice(party, id, klass, points);
        check(!party.can_advance(id), who.name() + ": not one point short");
        refuses(party, id, choice, who.name() + ": a level one point short");
        party.award_experience(1, "enough:" + std::to_string(level));
        check(party.can_advance(id), who.name() + ": ready at the table's experience");

        check_demands(party, id, klass, level + 1, choice);
        if (level + 1 == 4)
        {
            const auto offered = party.default_advancement(id).abilities;
            const auto &primary = table_of(klass).primary;
            check(std::any_of(primary.begin(), primary.end(),
                              [&](Ability ability)
                              {
                                  return offered[ability] > 0;
                              }),
                  who.name() + ": the default first raises an ability the class is built on");
        }
        party.advance(id, choice);
        equal(party.member(id).experience, needed, who.name() + ": levels cost no experience");
        who.classes.push_back(klass);
        for (const auto ability : all_abilities)
        {
            who.scores[ability] += static_cast<int>(choice.abilities[ability]);
        }
    }
    equal(levels.size(), last_level, std::string(klass) + ": the levels it reaches");
    check_cap(party, id, std::string(klass));
    return levels;
}

// Taken in turn, two classes to the cap: each level is a level of its class,
// with the features, choices, slots and resources of both.
void climb_together(std::string_view first, std::string_view second)
{
    CampaignParty party(module());
    const auto id = party.add_pc(created(first, even_scores));
    Expected who{{first}, even_scores};
    party.award_experience(experience_table[last_level - 1], "pair");
    while (who.level() < last_level)
    {
        const auto klass = who.level() % 2 ? second : first;
        const auto points = ability_points(klass, who.scores);
        const auto choice = level_choice(party, id, klass, points);
        if (who.level() == 1)
        {
            check_demands(party, id, klass, 1, choice);
        }
        try
        {
            party.advance(id, choice);
        }
        catch (const std::exception &error)
        {
            check(false, who.name() + ", a level in " + std::string(klass) + ": " + error.what());
        }
        who.classes.push_back(klass);
        for (const auto ability : all_abilities)
        {
            who.scores[ability] += static_cast<int>(choice.abilities[ability]);
        }
        who.unprepared[klass] =
            static_cast<std::size_t>(at_level(table_of(klass).prepared, who.in(klass))) -
            choice.spells.size();
        check_level(party, id, who);
        if (who.level() == 2)
        {
            check_training(party, id, who);
        }
        if (who.level() == 2 || who.level() == last_level)
        {
            party = reloaded(party, who.name());
            check_level(party, id, who);
        }
    }
    check_cap(party, id, who.name());
}

bool meets_prerequisite(const ClassTable &table, const AbilityArray<int> &scores)
{
    const auto met = [&](Ability ability)
    {
        return scores[ability] >= 13;
    };
    return table.any_primary ? std::any_of(table.primary.begin(), table.primary.end(), met)
                             : std::all_of(table.primary.begin(), table.primary.end(), met);
}

// SRD 5.2.1 p. 24: a new class needs 13 in its primary abilities and in the
// current class's. Tried with every mixture of 12s and 13s.
void check_prerequisites(std::string_view klass)
{
    for (unsigned mixture = 0; mixture < 64; ++mixture)
    {
        AbilityArray<int> scores{};
        for (std::size_t n = 0; n < all_abilities.size(); ++n)
        {
            scores[all_abilities[n]] = (mixture >> n) & 1U ? 13 : 12;
        }
        CampaignParty party(module());
        const auto id = party.add_pc(created(klass, scores));
        party.award_experience(300, "prerequisites");
        const auto offered = party.advancement_classes(id);
        equal(offered.size(), srd_classes().size(), std::string(klass) + ": classes listed");
        for (const auto &option : offered)
        {
            const bool open =
                option.id == klass || (meets_prerequisite(table_of(klass), scores) &&
                                       meets_prerequisite(table_of(option.id), scores));
            const auto label = std::string(klass) + " to " + option.id + ", scores mixture " +
                               std::to_string(mixture);
            check(option.available == open, label + (open ? ": is open" : ": is closed"));
            AdvancementChoice choice;
            choice.character_class = option.id;
            equal(party.advancement_options(id, choice).level, open ? 2U : 0U,
                  label + ": the level offered");
            if (!open)
            {
                refuses(party, id, choice, label);
            }
        }
    }
}

const Command *command_of(const std::vector<Command> &commands, std::string_view verb,
                          EntityId target)
{
    const auto aimed = std::find_if(commands.begin(), commands.end(),
                                    [&](const auto &command)
                                    {
                                        return command.verb == verb && command.target == target;
                                    });
    const auto any = std::find_if(commands.begin(), commands.end(),
                                  [&](const auto &command)
                                  {
                                      return command.verb == verb;
                                  });
    return aimed != commands.end() ? &*aimed : any != commands.end() ? &*any : nullptr;
}

constexpr EntityId hero_id = 1;
constexpr EntityId ally_id = 2;
constexpr EntityId foe_id = 98;

bool submit(CombatSession &combat, std::string_view verb, EntityId target = foe_id)
{
    const auto commands = combat.legal_commands();
    const auto *command = command_of(commands, verb, target);
    return command && combat.submit(*command);
}

// The hero's turn, a foe between it and an ally like it.
std::unique_ptr<CombatSession> arena(const RulesModule &rules, const CharacterSheet &sheet,
                                     std::string_view gear, std::string_view foe,
                                     std::uint64_t seed)
{
    const auto profile = rules.character_profile(sheet, words(gear)).data;
    // A wounded hero has something to heal.
    VitalState hurt{.hit_points = sheet.hit_points};
    rules.set_hit_points(hurt, sheet, 1);
    Encounter encounter{{8, 3, std::vector<Terrain>(24)}, {}};
    encounter.participants.push_back(
        {hero_id, "campaign-character", "Hero", Side::party, {1, 1}, profile, hurt});
    encounter.participants.push_back(
        {ally_id, "campaign-character", "Ally", Side::party, {3, 1}, profile});
    encounter.participants.push_back({foe_id, std::string(foe), "Foe", Side::opposition, {2, 1}});
    // Hurt already, as Colossus Slayer asks.
    encounter.participants.back().state = VitalState{.hit_points = 900};
    auto combat = rules.create(encounter, seed);
    for (unsigned turns = 0; turns < 12; ++turns)
    {
        if (combat->snapshot().actor == hero_id && !submit(*combat, "initiative_keep"))
        {
            return combat;
        }
        if (combat->snapshot().actor != hero_id)
        {
            check(submit(*combat, "initiative_keep") || submit(*combat, "end"),
                  "Reach the hero's turn");
        }
    }
    check(false, "The hero never acts");
    return combat;
}

// Combat features by the level that first offers their action, and never before.
struct ActionCase
{
    std::string_view klass, verb;
    unsigned level{};
    std::string_view gear;
};

constexpr std::array action_cases{ActionCase{"barbarian", "rage", 1},
                                  ActionCase{"barbarian", "reckless", 2},
                                  ActionCase{"barbarian", "intimidating_presence", 14},
                                  ActionCase{"bard", "bardic_inspiration", 1},
                                  ActionCase{"cleric", "divine_spark_radiant", 2},
                                  ActionCase{"cleric", "preserve_life", 3},
                                  ActionCase{"druid", "wild_shape_wolf", 2},
                                  ActionCase{"druid", "wild_shape_tiger", 8},
                                  ActionCase{"druid", "lands_aid", 3},
                                  ActionCase{"druid", "blur_natural", 6},
                                  ActionCase{"druid", "natures_sanctuary", 14},
                                  ActionCase{"fighter", "second_wind", 1},
                                  ActionCase{"fighter", "action_surge", 2},
                                  ActionCase{"monk", "martial_arts", 1},
                                  ActionCase{"monk", "flurry_of_blows", 2},
                                  ActionCase{"monk", "flurry_topple", 3},
                                  ActionCase{"monk", "melee_stun", 5},
                                  ActionCase{"monk", "wholeness_of_body", 6},
                                  ActionCase{"paladin", "lay_on_hands", 1},
                                  ActionCase{"paladin", "sacred_weapon", 3, "longsword"},
                                  ActionCase{"paladin", "abjure_foes", 9},
                                  ActionCase{"ranger", "hunters_mark_free", 1},
                                  ActionCase{"ranger", "tireless", 10},
                                  ActionCase{"ranger", "natures_veil", 14},
                                  ActionCase{"rogue", "cunning_dash", 2},
                                  ActionCase{"rogue", "steady_aim", 3},
                                  ActionCase{"rogue", "melee_trip", 5, "rapier"},
                                  ActionCase{"rogue", "melee_trip+withdraw", 11, "rapier"},
                                  ActionCase{"rogue", "melee_daze", 14, "rapier"},
                                  ActionCase{"sorcerer", "innate_sorcery", 1},
                                  ActionCase{"sorcerer", "metamagic_careful", 2},
                                  ActionCase{"sorcerer", "dragon_wings", 14},
                                  ActionCase{"wizard", "overchannel", 14}};

void check_actions(const RulesModule &rules, std::string_view klass,
                   const std::vector<Character> &levels)
{
    for (const auto &action : action_cases)
    {
        if (action.klass != klass)
        {
            continue;
        }
        for (std::size_t n = 0; n < levels.size(); ++n)
        {
            const auto combat = arena(rules, levels[n].sheet(), action.gear, "dummy", 3);
            const auto commands = combat->legal_commands();
            const bool offered = command_of(commands, action.verb, foe_id) != nullptr;
            check(offered == (n + 1 >= action.level),
                  std::string(klass) + " " + std::to_string(n + 1) +
                      (offered ? " already has " : " still lacks ") + std::string(action.verb));
        }
    }
}

std::optional<int> number_at(std::string_view line, std::size_t at)
{
    int value = 0;
    std::size_t end = at;
    while (end < line.size() && line[end] >= '0' && line[end] <= '9')
    {
        value = value * 10 + (line[end] - '0');
        ++end;
    }
    return end == at ? std::nullopt : std::optional(value);
}

// The number just after `text` in the line.
std::optional<int> number_after(std::string_view line, std::string_view text)
{
    const auto found = line.find(text);
    return found == std::string_view::npos ? std::nullopt : number_at(line, found + text.size());
}

// The Attack action's attacks, and the natural rolls that are Critical Hits: a
// 20, for a Champion a 19 from level 3 and an 18 from level 15.
void check_attacks(const RulesModule &rules, std::string_view klass,
                   const std::vector<Character> &levels)
{
    const auto &table = table_of(klass);
    for (std::size_t n = 0; n < levels.size(); ++n)
    {
        const auto label = std::string(klass) + " " + std::to_string(n + 1);
        const int critical_from = klass != "fighter" || n + 1 < 3 ? 20 : n + 1 < 15 ? 19 : 18;
        // Enough for a Champion's lowest Critical Hit to come up.
        const std::uint64_t tries = klass == "fighter" ? 30 : 8;
        std::set<int> criticals;
        std::set<int> hits;
        for (std::uint64_t seed = 1; seed <= tries; ++seed)
        {
            const auto combat = arena(rules, levels[n].sheet(), "mace", "dummy", seed);
            int attacks = 0;
            while (attacks < 6 && submit(*combat, "melee"))
            {
                ++attacks;
                // Remarkable Athlete's move after a Critical Hit, declined.
                const auto log = combat->snapshot().log();
                if (klass == "fighter" && n + 1 >= 3 && !log.empty() &&
                    log.back().find("CRITICAL") != std::string::npos)
                {
                    check(submit(*combat, "end"), label + ": moves after a Critical Hit");
                }
            }
            equal(attacks, table.attacks[n], label + ", attacks with the Attack action");
            for (const auto &line : combat->snapshot().log())
            {
                if (const auto natural = number_after(line, "Hero -> Foe: d20 "))
                {
                    (line.find("CRITICAL") != std::string::npos ? criticals : hits)
                        .insert(*natural);
                }
            }
        }
        for (const int natural : criticals)
        {
            check(natural >= critical_from,
                  label + ": a " + std::to_string(natural) + " is no Critical Hit");
        }
        for (const int natural : hits)
        {
            check(natural < critical_from,
                  label + ": a " + std::to_string(natural) + " is a Critical Hit");
        }
        check(klass != "fighter" || criticals.contains(critical_from),
              label + ": the lowest Critical Hit is seen");
    }
}

// Dice a feature rolls, read from the combat log as it is used.
struct DiceCase
{
    std::string_view klass; // Every class when empty.
    std::string_view what, gear, foe;
    std::vector<std::string_view> verbs;   // One after another, on the hero's turn.
    std::string_view start, before, after; // The line's start, and the text around the number.
    PerLevel dice{}, sides{};
    // What the feature adds to its dice.
    std::function<int(const CharacterSheet &)> bonus;
};

constexpr PerLevel always(int value)
{
    return from_level(1, value);
}

int no_bonus(const CharacterSheet &)
{
    return 0;
}

std::vector<DiceCase> dice_cases()
{
    // SRD 5.2.1: Cantrip Upgrade at 5 and 11 (17 is past the cap).
    static constexpr PerLevel cantrip{1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3};
    return {{"",
             "Chill Touch",
             "",
             "dummy",
             {"chill_touch"},
             "Hero -> Foe: ",
             " hits for ",
             " damage",
             cantrip,
             always(10),
             no_bonus},
            {"barbarian",
             "Rage Damage",
             "mace",
             "dummy",
             {"rage", "melee"},
             "Rage adds ",
             "Rage adds ",
             " damage",
             {2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3},
             always(1),
             no_bonus},
            {"barbarian",
             "Frenzy",
             "mace",
             "dummy",
             {"rage", "reckless"},
             "Frenzy adds ",
             "Frenzy adds ",
             " damage",
             {0, 0, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3},
             always(6),
             no_bonus},
            {"bard",
             "Bardic Inspiration",
             "mace",
             "guarded",
             {"bardic_inspiration", "end", "melee"},
             "Bardic Inspiration adds ",
             "Bardic Inspiration adds ",
             " to Ally's roll",
             always(1),
             {6, 6, 6, 6, 8, 8, 8, 8, 8, 10, 10, 10, 10, 10, 12},
             no_bonus},
            {"cleric",
             "Divine Spark",
             "",
             "dummy",
             {"divine_spark_radiant"},
             "Foe takes ",
             "Foe takes ",
             " Radiant damage.",
             {0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3},
             always(8),
             [](const CharacterSheet &sheet)
             {
                 return sheet.modifiers[Ability::wisdom];
             }},
            {"cleric",
             "Divine Strike",
             "mace",
             "dummy",
             {"melee", "divine_strike_radiant"},
             "Foe takes ",
             "Foe takes ",
             " Radiant damage from Divine Strike.",
             {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 2, 2},
             always(8),
             no_bonus},
            {"druid",
             "Primal Strike",
             "mace",
             "dummy",
             {"melee", "primal_strike_thunder"},
             "Foe takes ",
             "Foe takes ",
             " Thunder damage from Primal Strike.",
             {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2},
             always(8),
             no_bonus},
            {"fighter",
             "Second Wind",
             "",
             "dummy",
             {"second_wind"},
             "Hero recovers ",
             "Hero recovers ",
             " HP.",
             always(1),
             always(10),
             [](const CharacterSheet &sheet)
             {
                 return sheet.level;
             }},
            {"monk",
             "Martial Arts",
             "",
             "dummy",
             {"martial_arts"},
             "Hero -> Foe: ",
             " hits for ",
             " damage",
             always(1),
             {6, 6, 6, 6, 8, 8, 8, 8, 8, 8, 10, 10, 10, 10, 10},
             [](const CharacterSheet &sheet)
             {
                 return std::max(sheet.modifiers[Ability::strength],
                                 sheet.modifiers[Ability::dexterity]);
             }},
            {"paladin",
             "Radiant Strikes",
             "mace",
             "dummy",
             {"melee"},
             "Foe takes ",
             "Foe takes ",
             " Radiant damage from Radiant Strikes.",
             from_level(11, 1),
             always(8),
             no_bonus},
            {"ranger",
             "Colossus Slayer",
             "mace",
             "dummy",
             {"melee"},
             "Colossus Slayer adds ",
             "Colossus Slayer adds ",
             " damage",
             from_level(3, 1),
             always(8),
             no_bonus},
            {"rogue",
             "Sneak Attack",
             "rapier",
             "dummy",
             {"melee"},
             "Hero adds Sneak Attack: ",
             "d6 for ",
             " extra damage",
             {1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8},
             always(6),
             no_bonus}};
}

// The number a use of the feature logs; none for a miss, a Critical Hit's
// doubled dice or a saving throw made.
std::optional<int> use(CombatSession &combat, const DiceCase &feature)
{
    for (const auto verb : feature.verbs)
    {
        if (!submit(combat, verb))
        {
            break;
        }
    }
    std::optional<int> rolled;
    for (const auto &line : combat.snapshot().log())
    {
        if (line.find("CRITICAL") != std::string::npos ||
            line.find("(success)") != std::string::npos)
        {
            return std::nullopt;
        }
        if (!rolled && line.starts_with(feature.start) &&
            line.find(feature.after) != std::string::npos)
        {
            rolled = number_after(line, feature.before);
        }
    }
    return rolled;
}

// Whether the numbers a level's uses gave are its dice's: every one within
// their range, and together near both its ends or, for several dice, its middle.
void check_dice(const RulesModule &rules, std::string_view klass,
                const std::vector<Character> &levels)
{
    for (const auto &feature : dice_cases())
    {
        if (!feature.klass.empty() && feature.klass != klass)
        {
            continue;
        }
        for (std::size_t n = 0; n < levels.size(); ++n)
        {
            const auto &sheet = levels[n].sheet();
            const int dice = feature.dice[n];
            const int sides = feature.sides[n];
            const int bonus = feature.bonus(sheet);
            const auto label =
                std::string(klass) + " " + std::to_string(n + 1) + ", " + std::string(feature.what);
            std::vector<int> rolls;
            // One die is known once it has shown both its ends.
            const auto enough = [&]
            {
                return dice == 1 && rolls.size() >= 25 &&
                       std::find(rolls.begin(), rolls.end(), 1) != rolls.end() &&
                       std::find(rolls.begin(), rolls.end(), sides) != rolls.end();
            };
            for (std::uint64_t seed = 1;
                 seed <= (dice ? 400U : 5U) && rolls.size() < 40 && !enough(); ++seed)
            {
                const auto combat = arena(rules, sheet, feature.gear, feature.foe, seed);
                if (const auto rolled = use(*combat, feature))
                {
                    rolls.push_back(*rolled - bonus);
                }
            }
            if (!dice)
            {
                check(rolls.empty(), label + " before its level");
                continue;
            }
            check(rolls.size() >= 25,
                  label + " is used, " + std::to_string(rolls.size()) + " times in the tries");
            const auto [low, high] = std::minmax_element(rolls.begin(), rolls.end());
            double mean = 0;
            for (const int roll : rolls)
            {
                mean += static_cast<double>(roll) / static_cast<double>(rolls.size());
            }
            const auto rolled = label + " rolled " + std::to_string(*low) + " to " +
                                std::to_string(*high) + ", " + std::to_string(mean) +
                                " on average, but the SRD gives " + std::to_string(dice) + "d" +
                                std::to_string(sides);
            check(*low >= dice && *high <= dice * sides, rolled);
            check(dice > 1 || (*low == 1 && *high == sides), rolled);
            check(std::abs(mean - dice * (sides + 1) / 2.0) < sides / 4.0, rolled);
        }
    }
}
} // namespace

int main()
{
    // Every entry runs, so that one run names every class or pair that fails.
    int failures = 0;
    const auto attempt = [&](const std::function<void()> &work)
    {
        try
        {
            work();
        }
        catch (const std::exception &error)
        {
            std::cerr << error.what() << '\n';
            ++failures;
        }
    };
    std::vector<std::string> classes;
    for (const auto &choice : srd5::character_rules()->choices(CreationField::character_class))
    {
        classes.push_back(choice.id);
    }
    for (const auto &table : srd_classes())
    {
        attempt(
            [&]
            {
                check(std::find(classes.begin(), classes.end(), table.id) != classes.end(),
                      "The rules no longer offer the class " + std::string(table.id));
            });
    }
    const auto rules = module();
    std::size_t levels_raised = 0;
    std::size_t pairs = 0;
    for (const auto &klass : classes)
    {
        attempt(
            [&]
            {
                const auto levels = climb(klass);
                levels_raised += levels.size();
                check_actions(*rules, klass, levels);
                check_attacks(*rules, klass, levels);
                check_dice(*rules, klass, levels);
            });
        attempt(
            [&]
            {
                check_prerequisites(klass);
            });
        for (const auto &second : classes)
        {
            if (second == klass)
            {
                continue;
            }
            attempt(
                [&]
                {
                    climb_together(klass, second);
                    ++pairs;
                });
        }
    }
    if (failures || classes.empty())
    {
        std::cerr << failures << " SRD level-up catalog failures\n";
        return EXIT_FAILURE;
    }
    std::cout << "SRD level-up catalog tests passed: " << classes.size() << " classes, "
              << levels_raised << " class levels, " << pairs << " multiclass pairs\n";
    return EXIT_SUCCESS;
}
