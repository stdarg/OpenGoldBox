// Every item a character can hold under the SRD 5 rules, and what it does once
// readied, worn, thrown, drunk, read or used. The catalog comes from the rules
// and from the installed games' own files, so an item without a case here fails
// by name; what each item should do comes from SRD 5.2.1 (tests/fixtures) and
// from the decisions in docs/SRD-CONTENT-REFERENCE.md (MAGIC-1 to MAGIC-8,
// GEAR-1, SECRET-1).
#include "area_loading.h"
#include "armor.h"
#include "combat_fixture.h"
#include "installed_games.h"
#include "magic_items.h"
#include "opengold/authored_items.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/combat_body_catalog.h"
#include "opengold/creature_art.h"
#include "opengold/creature_catalog.h"
#include "opengold/darkness_import.h"
#include "opengold/death_knights_import.h"
#include "opengold/ecl_party_host.h"
#include "opengold/item_conversion.h"
#include "opengold/item_key.h"
#include "opengold/original_content.h"
#include "opengold/random_treasure.h"
#include "opengold/scroll_key.h"
#include "opengold/shop_data.h"
#include "opengold/shop_sale.h"
#include "opengold/srd5.h"
#include "opengold/treasures_import.h"
#include "status_effects.h"
#include "support/member_conditions.h"
#include "test_support.h"
#include "thrown_gear.h"
#include "weapons.h"
#include "worn_items.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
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
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

using namespace opengold;
using namespace opengold::rules;
namespace catalog = opengold::srd5::detail;

namespace
{
using opengold::test::check;
using opengold::test::logged;

const auto source_folder = std::filesystem::path(OPENGOLD_SOURCE_DIR);

constexpr EntityId hero_id = 1, foe_id = 2, other_id = 3;
constexpr std::uint64_t carried_id = 7; // The first carried item's inventory ID.
constexpr int board_width = 64, board_height = 6;
constexpr int proficiency = 2; // At levels 1 to 4.

std::string read(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    check(bool(in), "A test's source file is missing");
    return {std::istreambuf_iterator<char>(in), {}};
}

// The shipped rules with creatures whose attacks and saves have one outcome.
std::unique_ptr<RulesModule> rules()
{
    std::string text = read(source_folder / "data/rules/srd-5.2.1/combat.rules") + "\n";
    const auto creature = [&text](const std::string &name, int armor_class, int hit_points = 1000)
    {
        text += "creature " + name + " " + std::to_string(armor_class) + " " +
                std::to_string(hit_points) + " 0 30 5 1 4 0 0 0 0 0 0 0 0 0 0 1 0\n";
    };
    // Every attack but a natural 1 hits the dummy, and only a natural 20 hits
    // the armored one. The frail one fails every save and the stout one makes
    // every save.
    for (const auto *name : {"dummy", "frail", "stout", "corpse", "wyrm"})
    {
        creature(name, 1);
    }
    creature("armored", 40);
    creature("mortal", 1, 1);
    creature("giant-snake", 1, 5);
    creature("keen", 1);
    creature("unaware", 1);
    text += "saves frail -10 -10 -10 -10 -10 -10\n"
            "saves stout 30 30 30 30 30 30\n"
            "type corpse undead\n"
            "type wyrm dragon\n"
            "perception keen 10\n"
            "perception unaware 0\n";
    for (const std::string type : {"bludgeoning", "piercing", "slashing", "fire"})
    {
        creature("proof-" + type, 1);
        text += "affinity proof-" + type + " ward immunity " + type + "\n";
    }
    for (const std::string type : {"cold", "lightning", "poison"})
    {
        creature("strike-" + type, 1);
        text += "damage_types strike-" + type + " " + type + " " + type + "\n";
    }
    // Its hit poisons without a save.
    creature("venomous", 1);
    text += "poisoning venomous melee\n";
    creature("gazer", 1);
    text += "petrifying_gaze gazer 30 2\n";
    creature("person", 1);
    text += "saves person -10 -10 -10 -10 -10 -10\n"
            "type person humanoid\n";
    return srd5::parse_content(text);
}

const RulesModule &shared_rules()
{
    static const auto module = rules();
    return *module;
}

// --- Characters ---------------------------------------------------------------

AbilityRoll roll_of(int score)
{
    return score == 15 ? AbilityRoll{{6, 5, 4, 1}, 3} : AbilityRoll{{4, 4, 2, 1}, 3};
}

CharacterDraft drafted(const std::string &character_class, int strength = 15, int dexterity = 15)
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = character_class;
    d.background = character_class == "cleric"   ? "acolyte"
                   : character_class == "wizard" ? "sage"
                   : strength < dexterity        ? "criminal"
                                                 : "soldier";
    d.alignment = "neutral_good";
    d.name = "Hero";
    d.rolled = true;
    d.rolls.fill(roll_of(15));
    d.rolls[0] = roll_of(strength);
    d.rolls[1] = roll_of(dexterity);
    return d;
}

Character raised(const CharacterDraft &draft, int level = 1)
{
    Character character(*srd5::character_rules(), draft, {});
    VitalState life;
    while (character.sheet().level < level)
    {
        check(character.advance(shared_rules(), life), "An ordinary level-up");
    }
    return character;
}

// Fighters, who are trained with every weapon and armor: one stronger than she
// is quick, one the reverse, whose lesser score is below 13.
const Character &strong()
{
    static const auto character = raised(drafted("fighter", 15, 10));
    return character;
}

const Character &nimble()
{
    static const auto character = raised(drafted("fighter", 10, 15));
    return character;
}

const Character &veteran()
{
    static const auto character = raised(drafted("fighter"), 5);
    return character;
}

const Character &wizard()
{
    static const auto character = raised(drafted("wizard"));
    return character;
}

const Character &cleric()
{
    static const auto character = raised(drafted("cleric"));
    return character;
}

int modifier(const Character &character, Ability ability)
{
    return character.sheet().modifiers[ability];
}

// --- Fights -------------------------------------------------------------------

struct Carried
{
    std::string definition;
    unsigned quantity{1};
};

Participant member(EntityId id, const Character &character, Cell cell,
                   const std::vector<std::string> &readied,
                   const std::vector<Carried> &carried = {}, Side side = Side::party)
{
    Participant p{id,
                  "campaign-character",
                  "Hero" + std::to_string(id),
                  side,
                  cell,
                  shared_rules().character_profile(character.sheet(), readied).data};
    std::uint64_t item = carried_id;
    for (const auto &[definition, quantity] : carried)
    {
        p.inventory.push_back({item++, definition, quantity});
    }
    return p;
}

Participant foe(const std::string &definition, Cell cell, EntityId id = foe_id)
{
    return {id, definition, id == foe_id ? "Foe" : "Other", Side::opposition, cell};
}

bool submit(CombatSession &c, std::string_view verb, EntityId target = 0)
{
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == verb && (!target || command.target == target))
        {
            return c.submit(command);
        }
    }
    return false;
}

bool offered(const CombatSession &c, std::string_view verb, EntityId target = 0)
{
    const auto commands = c.legal_commands();
    return std::any_of(commands.begin(), commands.end(),
                       [&](const auto &command)
                       {
                           return command.verb == verb && (!target || command.target == target);
                       });
}

void turn_of(CombatSession &c, EntityId id)
{
    for (unsigned turns = 0; c.snapshot().actor != id; ++turns)
    {
        check(turns < 12 && submit(c, "end"), "Reach the wanted turn");
    }
}

void next_turn_of(CombatSession &c, EntityId id)
{
    turn_of(c, id);
    check(submit(c, "end"), "End its turn");
    turn_of(c, id);
}

// A fight at the start of the hero's first turn.
std::unique_ptr<CombatSession> begin(std::vector<Participant> participants, std::uint64_t seed = 5)
{
    std::vector<Terrain> terrain(static_cast<std::size_t>(board_width) * board_height);
    auto c = shared_rules().create(
        {{board_width, board_height, std::move(terrain)}, std::move(participants)}, seed);
    test::keep_initiative(*c);
    turn_of(*c, hero_id);
    return c;
}

CombatantView unit(const CombatSession &c, EntityId id)
{
    for (const auto &combatant : c.snapshot().combatants)
    {
        if (combatant.id == id)
        {
            return combatant;
        }
    }
    throw std::runtime_error("No such combatant");
}

int lost(const CombatSession &c, EntityId id)
{
    const auto u = unit(c, id);
    return u.max_hit_points - u.hit_points;
}

bool shows(const CombatSession &c, EntityId id, std::string_view status)
{
    return unit(c, id).status.find(status) != std::string::npos;
}

// What is left of a carried item: charges, doses or a scroll's spells.
unsigned uses_left(const CombatSession &c, EntityId id, std::uint64_t item = carried_id)
{
    for (const auto &[found, left] : unit(c, id).items.item_uses_left)
    {
        if (found == item)
        {
            return left;
        }
    }
    throw test::CheckFailure("The fight does not report the item");
}

void aim_and_cast(CombatSession &c, std::string_view verb, Cell cell)
{
    check(submit(c, verb), "Begin " + std::string(verb));
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == "area_move" && command.destination == cell)
        {
            check(c.submit(command), "Aim " + std::string(verb));
            break;
        }
    }
    check(submit(c, "area_cast"), "Finish " + std::string(verb));
}

struct Roll
{
    int natural{}, bonus{}, against{};
};

// The last d20 the log shows on a line that begins with `start`.
Roll last_roll(const CombatSession &c, const std::string &start)
{
    const auto log = c.snapshot().log();
    for (auto line = log.rbegin(); line != log.rend(); ++line)
    {
        const auto at = line->find("d20 ");
        if (line->starts_with(start) && at != std::string::npos)
        {
            std::istringstream in(line->substr(at + 4));
            Roll roll;
            std::string plus, versus, kind;
            in >> roll.natural >> plus;
            check(bool(in >> roll.bonus >> versus), "Read " + *line);
            if (versus == "=")
            {
                int total{};
                check(bool(in >> total >> versus) && total == roll.natural + roll.bonus,
                      "The log shows the correct total: " + *line);
            }
            check(versus == "vs" && bool(in >> kind >> roll.against), "Read " + *line);
            return roll;
        }
    }
    throw test::CheckFailure("No roll logged for " + start);
}

struct Strike
{
    Roll attack;
    int damage{};
};

Strike strike(CombatSession &c, std::string_view verb, EntityId target = foe_id)
{
    const auto attacker = unit(c, c.snapshot().actor).name;
    const int before = unit(c, target).hit_points;
    check(submit(c, verb, target), "Attack with " + std::string(verb));
    return {last_roll(c, attacker + " -> "), before - unit(c, target).hit_points};
}

// The least and the most of what a die roll gave.
struct Spread
{
    int least{1000}, most{-1}, total{}, count{};

    void add(int value)
    {
        total += value;
        ++count;
        least = std::min(least, value);
        most = std::max(most, value);
    }

    // Within the dice's bounds, and wide enough to be those dice.
    [[nodiscard]] bool fits(int dice, int sides, int bonus) const
    {
        const int low = dice + bonus, high = dice * sides + bonus;
        return least >= low && most <= high && 2 * (most - least) >= high - low;
    }

    // Within the dice's bounds, with a total within four standard deviations of
    // theirs: many dice seldom come near their bounds.
    [[nodiscard]] bool averages(int dice, int sides, int bonus) const
    {
        const double expected = count * (dice * (sides + 1) / 2.0 + bonus);
        const double variance = count * dice * (sides * sides - 1) / 12.0;
        return least >= dice + bonus && most <= dice * sides + bonus &&
               (total - expected) * (total - expected) <= 16 * variance;
    }
};

// --- The catalog ----------------------------------------------------------------

// The definition keys whose behavior a case below has checked. The conversion
// checks accept only these from the original games' items.
std::set<std::string> &proven()
{
    static std::set<std::string> keys;
    return keys;
}

using Case = std::function<void()>;

std::string joined(const std::vector<std::string> &names)
{
    std::string text;
    for (const auto &name : names)
    {
        text += (text.empty() ? "" : ", ") + name;
    }
    return text;
}

// Runs every entry's case; an entry without a case, or a case without an entry,
// fails by name.
void run_cases(const std::string &what, const std::vector<std::string> &entries,
               const std::map<std::string, Case> &cases)
{
    std::vector<std::string> missing, stale;
    for (const auto &entry : entries)
    {
        if (!cases.contains(entry))
        {
            missing.push_back(entry);
        }
    }
    for (const auto &[name, item_case] : cases)
    {
        if (std::find(entries.begin(), entries.end(), name) == entries.end())
        {
            stale.push_back(name);
        }
    }
    check(missing.empty(), what + " without a case: " + joined(missing));
    check(stale.empty(), what + " no longer in the rules: " + joined(stale));
    for (const auto &entry : entries)
    {
        try
        {
            cases.at(entry)();
        }
        catch (const std::exception &e)
        {
            throw test::CheckFailure(what + ", " + entry + ": " + e.what());
        }
        proven().insert(entry);
    }
}

template <class Items> std::vector<std::string> keys_of(const Items &items)
{
    std::vector<std::string> keys;
    for (const auto &item : items)
    {
        keys.emplace_back(item.key);
    }
    return keys;
}

// The rows of an independent SRD table under tests/fixtures.
std::vector<std::istringstream> table_rows(const std::string &file)
{
    std::istringstream in(read(source_folder / "tests/fixtures" / file));
    std::vector<std::istringstream> rows;
    std::string row;
    while (std::getline(in, row))
    {
        if (!row.empty() && row.front() != '#')
        {
            rows.emplace_back(row);
        }
    }
    return rows;
}

// --- Weapons --------------------------------------------------------------------

// A row of SRD 5.2.1's weapon table (p. 91).
struct ExpectedWeapon
{
    std::string key, damage, type, properties, ammunition, mastery;
    bool martial{}, ranged{};
    int normal{}, longest{}, versatile{};
    unsigned quarter_pounds{};

    [[nodiscard]] bool has(std::string_view property) const
    {
        return ("," + properties + ",").find("," + std::string(property) + ",") !=
               std::string::npos;
    }

    // "2d6"; the Blowgun's fixed 1 is one die of one side.
    [[nodiscard]] int dice() const
    {
        return damage.front() - '0';
    }

    [[nodiscard]] int sides() const
    {
        return damage == "1" ? 1 : std::stoi(damage.substr(2));
    }

    [[nodiscard]] Ability ability(const Character &wielder) const
    {
        if (has("finesse"))
        {
            return modifier(wielder, Ability::dexterity) > modifier(wielder, Ability::strength)
                       ? Ability::dexterity
                       : Ability::strength;
        }
        return ranged ? Ability::dexterity : Ability::strength;
    }

    // What the ability adds to damage; nothing to the Blowgun's fixed 1.
    [[nodiscard]] int damage_modifier(const Character &wielder) const
    {
        return damage == "1" ? 0 : modifier(wielder, ability(wielder));
    }

    // A fight's verb for attacking with it in hand, and a square to attack.
    [[nodiscard]] std::string_view verb() const
    {
        return ranged ? "ranged" : "melee";
    }

    [[nodiscard]] Cell target() const
    {
        return ranged ? Cell{4, 1} : Cell{2, 1};
    }

    // The fighter who wields it better, and without a Heavy weapon's penalty.
    [[nodiscard]] const Character &wielder() const
    {
        return ranged || has("finesse") ? nimble() : strong();
    }
};

const std::vector<ExpectedWeapon> &expected_weapons()
{
    static const auto weapons = []
    {
        std::vector<ExpectedWeapon> rows;
        for (auto &fields : table_rows("weapons-srd-5.2.1.tsv"))
        {
            ExpectedWeapon e;
            check(bool(fields >> e.key >> e.martial >> e.ranged >> e.damage >> e.type >>
                       e.properties >> e.normal >> e.longest >> e.versatile >> e.ammunition >>
                       e.mastery >> e.quarter_pounds),
                  "A whole row of the weapon table");
            rows.push_back(std::move(e));
        }
        return rows;
    }();
    return weapons;
}

std::string capitalized(std::string word)
{
    word.front() = static_cast<char>(word.front() - 'a' + 'A');
    return word;
}

std::unique_ptr<CombatSession> armed_fight(const Character &wielder,
                                           const std::vector<std::string> &readied,
                                           const std::string &enemy, Cell cell,
                                           std::uint64_t seed = 5)
{
    return begin({member(hero_id, wielder, {1, 1}, readied), foe(enemy, cell)}, seed);
}

// Its hands, weight, training, attack bonus, damage dice and type, and a Heavy
// weapon's Disadvantage, as the rules state them.
void weapon_numbers(const ExpectedWeapon &e)
{
    const auto &module = shared_rules();
    const auto info = module.equipment_info(e.key);
    const unsigned hands = e.has("two-handed") ? 2 : 1;
    check(info.slot == EquipmentSlot::weapon && info.hands == hands && info.ranged == e.ranged,
          e.key + " is a weapon for " + std::to_string(hands) + " hands");
    check(info.weight_hundredths == e.quarter_pounds * 25, e.key + "'s weight");
    check(module.can_use_item(strong().sheet(), e.key) &&
              module.can_use_item(wizard().sheet(), e.key) == !e.martial,
          e.key + ": a Fighter is trained with it, a Wizard only if it is Simple");
    const std::array<std::string, 1> gear{e.key};
    for (const auto *character : {&strong(), &nimble(), &wizard()})
    {
        const bool trained = character != &wizard() || !e.martial;
        const auto ability = e.ability(*character);
        const auto view = module.weapon_attack(character->sheet(), gear, 15);
        check(view.has_value(), e.key + " can attack");
        check(view->trained == trained &&
                  view->attack_bonus == modifier(*character, ability) + (trained ? proficiency : 0),
              e.key + "'s attack bonus");
        check(view->damage_type == capitalized(e.type) &&
                  view->damage_bonus == (e.damage == "1" ? 1 : e.damage_modifier(*character)) &&
                  (e.damage == "1" || (view->dice == e.dice() && view->sides == e.sides())) &&
                  view->two_handed_sides == e.versatile,
              e.key + "'s damage");
        const auto score =
            character->sheet().scores[e.ranged ? Ability::dexterity : Ability::strength];
        check(view->disadvantage == (e.has("heavy") && score < 13),
              e.key + " gives Disadvantage only if Heavy, with a score below 13");
    }
    check(test::throws(
              [&]
              {
                  (void)module.character_profile(strong().sheet(),
                                                 std::array<std::string, 2>{e.key, "shield"});
              }) == e.has("two-handed"),
          e.key + " leaves a hand for a shield only if it is not Two-Handed");
}

// Its hits deal its own dice and type of damage; both hands use a Versatile
// weapon's larger die.
void weapon_hits(const ExpectedWeapon &e)
{
    const auto &wielder = e.wielder();
    const int bonus = e.damage_modifier(wielder);
    const auto fought = [&](const std::vector<std::string> &readied, int sides)
    {
        Spread damage;
        for (std::uint64_t seed = 1; seed <= 24; ++seed)
        {
            const auto blow =
                strike(*armed_fight(wielder, readied, "dummy", e.target(), seed), e.verb());
            check(blow.attack.bonus == modifier(wielder, e.ability(wielder)) + proficiency,
                  e.key + "'s bonus on an attack roll");
            if (blow.attack.natural == 1)
            {
                check(blow.damage == 0, e.key + " misses on a natural 1");
            }
            else if (blow.attack.natural < 20)
            {
                damage.add(blow.damage);
            }
        }
        check(damage.fits(e.dice(), sides, bonus), e.key + " deals " +
                                                       std::to_string(damage.least) + " to " +
                                                       std::to_string(damage.most));
    };
    fought({e.key}, e.versatile ? e.versatile : e.sides());
    if (!e.has("two-handed"))
    {
        fought({e.key, "shield"}, e.sides());
    }
    for (const std::string type : {"bludgeoning", "piercing", "slashing"})
    {
        bool hit = false;
        for (std::uint64_t seed = 1; seed <= 4; ++seed)
        {
            const auto blow =
                strike(*armed_fight(wielder, {e.key}, "proof-" + type, e.target(), seed), e.verb());
            hit = hit || blow.attack.natural > 1;
            check((blow.damage > 0) == (blow.attack.natural > 1 && type != e.type),
                  e.key + " deals no " + type + " damage unless that is its type");
        }
        check(hit, e.key + " hits a creature proof against " + type);
    }
}

// How far it reaches: a melee weapon to the next square (MELEE-1), a thrown or
// ranged one to its long range, with Disadvantage beyond its normal range.
void weapon_reach(const ExpectedWeapon &e)
{
    const auto &wielder = e.wielder();
    constexpr int farthest = 5 * (board_width - 2);
    const auto at = [](int feet)
    {
        return Cell{1 + feet / 5, 1};
    };
    check(offered(*armed_fight(wielder, {e.key}, "dummy", at(5)), "melee"),
          e.key + "'s wielder attacks the next square");
    check(!offered(*armed_fight(wielder, {e.key}, "dummy", at(10)), "melee"),
          e.key + "'s wielder strikes nobody ten feet away");
    check(offered(*armed_fight(wielder, {e.key}, "dummy", at(10)), "ranged") == (e.longest > 0),
          e.key + " attacks from afar only if thrown or ranged");
    if (!e.longest)
    {
        return;
    }
    for (const int feet : {e.normal, e.normal + 5, e.longest})
    {
        if (feet <= farthest)
        {
            auto c = armed_fight(wielder, {e.key}, "dummy", at(feet));
            check(submit(*c, "ranged", foe_id) && logged(*c, "(disadvantage)") == (feet > e.normal),
                  e.key + " has Disadvantage beyond its normal range alone");
        }
    }
    if (e.longest + 5 <= farthest)
    {
        check(!offered(*armed_fight(wielder, {e.key}, "dummy", at(e.longest + 5)), "ranged"),
              e.key + " reaches no farther than its long range");
    }
}

// Light: a second one in the other hand makes one more attack, as a Bonus Action
// whose damage leaves out the ability modifier. Loading: one shot, however many
// attacks the wielder has.
void weapon_handling(const ExpectedWeapon &e)
{
    if (!e.has("two-handed") && !e.ranged)
    {
        auto c = armed_fight(e.wielder(), {e.key, "club"}, "dummy", {2, 1});
        check(!offered(*c, "light_melee") && submit(*c, "melee", foe_id), "Attack first");
        check(offered(*c, "light_melee") == e.has("light"),
              e.key + " allows an extra attack with the other hand only if Light");
        if (e.has("light"))
        {
            Spread damage;
            for (std::uint64_t seed = 1; seed <= 24; ++seed)
            {
                auto pair = armed_fight(e.wielder(), {e.key, e.key}, "dummy", {2, 1}, seed);
                (void)strike(*pair, "melee");
                const auto second = strike(*pair, "light_melee");
                check(!unit(*pair, hero_id).bonus_action, "The extra attack is a Bonus Action");
                if (second.attack.natural > 1 && second.attack.natural < 20)
                {
                    damage.add(second.damage);
                }
            }
            check(damage.fits(e.dice(), e.sides(), 0),
                  e.key + "'s extra attack deals its die alone");
        }
    }
    if (e.ranged)
    {
        auto c = armed_fight(veteran(), {e.key}, "dummy", {4, 1});
        check(submit(*c, "ranged", foe_id), "The first of two attacks");
        check(offered(*c, "ranged") == !e.has("loading"),
              e.key + " makes a second attack in a turn unless it has Loading");
    }
}

// A Fighter who has, or has not, mastered the weapon.
Character master_of(const ExpectedWeapon &e, bool mastered = true)
{
    auto draft = e.wielder().creation_data();
    std::vector<std::string> kinds;
    if (mastered)
    {
        kinds.push_back(e.key);
    }
    for (const std::string other : {"club", "dagger", "mace", "spear"})
    {
        if (kinds.size() < 3 && other != e.key)
        {
            kinds.push_back(other);
        }
    }
    draft.training["class:fighter:weapon_mastery"] = kinds;
    return raised(draft);
}

// A hit's effect to choose: the fight right after a hit, or a miss, that offers
// the weapon's mastery.
std::unique_ptr<CombatSession> mastery_offered(const ExpectedWeapon &e, const Character &wielder,
                                               const std::string &enemy)
{
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c = begin({member(hero_id, wielder, {1, 1}, {e.key}), foe(enemy, e.target()),
                        foe("dummy", {e.target().x, 2}, other_id)},
                       seed);
        const auto blow = strike(*c, e.verb());
        const bool applies = e.mastery == "graze"
                                 ? blow.attack.natural > 1 && blow.attack.natural < 20
                                 : blow.attack.natural > 1;
        if (applies)
        {
            return c;
        }
    }
    throw test::CheckFailure("No attack with " + e.key + " gave its mastery a chance");
}

// What each mastery property does (SRD 5.2.1 p. 90), for a wielder who has
// mastered the kind of weapon, and for no other.
void weapon_mastery(const ExpectedWeapon &e)
{
    if (e.ammunition == "firearm_bullet")
    {
        check(test::throws(
                  [&]
                  {
                      (void)master_of(e);
                  }),
              "Nobody masters a " + e.key);
        return;
    }
    const auto master = master_of(e), novice = master_of(e, false);
    const std::string enemy = e.mastery == "graze" ? "armored" : "frail";
    const int ability = modifier(master, e.ability(master));
    auto plain = mastery_offered(e, novice, enemy);
    check(!offered(*plain, "effect_use"), e.key + " gives its mastery only to its master");
    auto c = mastery_offered(e, master, enemy);
    if (e.mastery == "sap")
    {
        for (auto *fight : {plain.get(), c.get()})
        {
            turn_of(*fight, foe_id);
            check(submit(*fight, "melee", hero_id) &&
                      logged(*fight, "(disadvantage)") == (fight == c.get()),
                  e.key + " gives the target's next attack Disadvantage");
        }
    }
    else if (e.mastery == "vex")
    {
        for (auto *fight : {plain.get(), c.get()})
        {
            next_turn_of(*fight, hero_id);
            check(submit(*fight, e.verb(), foe_id) &&
                      logged(*fight, "(advantage)") == (fight == c.get()),
                  e.key + " gives the wielder's next attack on the target Advantage");
        }
    }
    else if (e.mastery == "nick")
    {
        for (const auto *wielder : {&novice, &master})
        {
            auto pair = armed_fight(*wielder, {e.key, e.key}, "dummy", {2, 1});
            check(submit(*pair, "melee", foe_id) &&
                      offered(*pair, "nick_melee") == (wielder == &master),
                  e.key + " offers the extra attack within the Attack action");
            if (wielder == &master)
            {
                check(submit(*pair, "nick_melee", foe_id) && unit(*pair, hero_id).bonus_action,
                      e.key + "'s extra attack leaves the Bonus Action");
            }
        }
    }
    else
    {
        const auto before = unit(*c, foe_id);
        check(submit(*c, "effect_use"), e.key + " offers " + e.mastery);
        if (e.mastery == "slow")
        {
            check(unit(*c, foe_id).movement_feet == before.movement_feet - 10 ||
                      (turn_of(*c, foe_id),
                       unit(*c, foe_id).movement_feet == before.movement_feet - 10),
                  e.key + " takes 10 feet from the target's Speed");
        }
        else if (e.mastery == "topple")
        {
            check(unit(*c, foe_id).prone &&
                      last_roll(*c, "Foe Constitution save").against == 8 + ability + proficiency,
                  e.key + " knocks down a target that fails its Constitution save");
            auto stands = mastery_offered(e, master, "stout");
            check(submit(*stands, "effect_use") && !unit(*stands, foe_id).prone,
                  "A target that makes the save stands");
        }
        else if (e.mastery == "push")
        {
            const auto distance = [&before](Cell cell)
            {
                return std::max(std::abs(cell.x - before.cell.x), std::abs(cell.y - before.cell.y));
            };
            std::optional<Command> farthest;
            for (const auto &command : c->legal_commands())
            {
                if (command.verb == "effect_push" &&
                    (!farthest || distance(command.destination) > distance(farthest->destination)))
                {
                    farthest = command;
                }
            }
            check(farthest && c->submit(*farthest) && distance(unit(*c, foe_id).cell) == 2,
                  e.key + " pushes the target as far as 10 feet");
        }
        else if (e.mastery == "cleave")
        {
            check(submit(*c, "effect_attack", other_id) &&
                      lost(*c, other_id) <= 2 * e.dice() * e.sides() &&
                      last_roll(*c, "Hero1 -> Other").bonus == ability + proficiency &&
                      (lost(*c, other_id) > 0) == (last_roll(*c, "Hero1 -> Other").natural != 1),
                  e.key + " strikes a second creature with its die alone");
        }
        else if (e.mastery == "graze")
        {
            check(before.hit_points == before.max_hit_points && lost(*c, foe_id) == ability,
                  e.key + " deals the ability modifier on a miss");
        }
        else
        {
            check(false, "No case for the mastery " + e.mastery);
        }
    }
}

void weapon_case(const ExpectedWeapon &e)
{
    weapon_numbers(e);
    weapon_hits(e);
    weapon_reach(e);
    weapon_handling(e);
    weapon_mastery(e);
}

// GEAR-1: a Torch is a Simple Melee weapon whose hit deals 1 Fire damage.
void torch_case()
{
    const auto &module = shared_rules();
    const auto info = module.equipment_info("torch");
    check(info.slot == EquipmentSlot::weapon && info.hands == 1 && info.weight_hundredths == 100U &&
              module.can_use_item(wizard().sheet(), "torch"),
          "A Torch is a Simple weapon of one pound for one hand");
    for (const std::string enemy : {"dummy", "proof-fire"})
    {
        for (std::uint64_t seed = 1; seed <= 12; ++seed)
        {
            const auto blow =
                strike(*armed_fight(strong(), {"torch"}, enemy, {2, 1}, seed), "melee");
            check(blow.attack.bonus == modifier(strong(), Ability::strength) + proficiency &&
                      blow.damage == (blow.attack.natural > 1 && enemy == "dummy" ? 1 : 0),
                  "A Torch's hit deals 1 Fire damage");
        }
    }
}

// The plain wand is the original's empty wand type: held, it does nothing, and
// its holder strikes unarmed.
void plain_wand_case()
{
    check(shared_rules().equipment_info("wand").hands == 1, "A wand is held in one hand");
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
    {
        const auto held = strike(*armed_fight(strong(), {"wand"}, "dummy", {2, 1}, seed), "melee");
        const auto bare = strike(*armed_fight(strong(), {}, "dummy", {2, 1}, seed), "melee");
        check(held.attack.natural == bare.attack.natural && held.damage == bare.damage &&
                  held.attack.bonus == bare.attack.bonus,
              "A plain wand's holder strikes as with bare hands");
    }
    const auto c = armed_fight(strong(), {"wand"}, "dummy", {4, 1});
    for (const auto &command : c->legal_commands())
    {
        check(!command.verb.ends_with("_item"), "A plain wand casts nothing");
    }
}

void weapons()
{
    std::map<std::string, Case> cases{{"torch", torch_case}, {"wand", plain_wand_case}};
    for (const auto &e : expected_weapons())
    {
        cases[e.key] = [&e]
        {
            weapon_case(e);
        };
    }
    run_cases("Weapons", keys_of(catalog::weapons), cases);
}

// --- Armor ----------------------------------------------------------------------

// A row of SRD 5.2.1's armor table (p. 92).
struct ExpectedArmor
{
    std::string key, category;
    int base{}, strength{};
    bool stealth_disadvantage{};
    unsigned pounds{};

    [[nodiscard]] int armor_class(const Character &wearer) const
    {
        const int dexterity = modifier(wearer, Ability::dexterity);
        return category == "shield"   ? 10 + dexterity + base
               : category == "light"  ? base + dexterity
               : category == "medium" ? base + std::min(dexterity, 2)
                                      : base;
    }
};

const std::vector<ExpectedArmor> &expected_armor()
{
    static const auto armor = []
    {
        std::vector<ExpectedArmor> rows;
        for (auto &fields : table_rows("armor-srd-5.2.1.tsv"))
        {
            ExpectedArmor e;
            check(bool(fields >> e.key >> e.category >> e.base >> e.strength >>
                       e.stealth_disadvantage >> e.pounds),
                  "A whole row of the armor table");
            rows.push_back(std::move(e));
        }
        return rows;
    }();
    return armor;
}

int armor_class_with(const Character &wearer, const std::vector<std::string> &gear)
{
    const auto profile = shared_rules().character_profile(wearer.sheet(), gear);
    const auto fight = begin({member(hero_id, wearer, {1, 1}, gear), foe("dummy", {8, 1})});
    check(unit(*fight, hero_id).armor_class == profile.armor_class,
          "A fight has the sheet's Armor Class");
    return profile.armor_class;
}

void armor_case(const ExpectedArmor &e)
{
    const auto &module = shared_rules();
    const bool shield = e.category == "shield";
    const auto info = module.equipment_info(e.key);
    check(info.slot == (shield ? EquipmentSlot::shield : EquipmentSlot::armor) &&
              info.hands == (shield ? 1U : 0U) && info.weight_hundredths == e.pounds * 100,
          e.key + "'s place and weight");
    const std::vector<std::string> worn{e.key};
    static const auto clumsy = []
    {
        auto draft = drafted("fighter", 15, 10);
        draft.rolls[1] = {{1, 1, 1, 1}, 3};
        return raised(draft);
    }();
    check(modifier(clumsy, Ability::dexterity) < 0 && modifier(nimble(), Ability::dexterity) > 2,
          "Dexterity modifiers below 0 and above a Medium armor's 2");
    for (const auto *wearer : {&strong(), &nimble(), &clumsy})
    {
        check(armor_class_with(*wearer, worn) == e.armor_class(*wearer), e.key + "'s Armor Class");
        if (!shield)
        {
            check(armor_class_with(*wearer, {e.key, "shield"}) == e.armor_class(*wearer) + 2,
                  "A shield adds 2 to " + e.key);
        }
        const bool heavy_for_it = wearer->sheet().scores[Ability::strength] < e.strength;
        check(module.suits(wearer->sheet(), e.key) == !heavy_for_it &&
                  module.character_profile(wearer->sheet(), worn).movement_feet ==
                      (heavy_for_it ? 20 : 30),
              e.key + " slows a wearer weaker than it asks by 10 feet");
        const auto stealth =
            module.ability_check(wearer->sheet(), worn, Ability::dexterity, "stealth");
        check(stealth.disadvantage == e.stealth_disadvantage, e.key + "'s effect on Stealth");
    }
    // Fighters train with all, Clerics with Light and Medium armor and Shields,
    // Wizards with none. Untrained armor hampers attacks and stops spells.
    check(module.can_use_item(cleric().sheet(), e.key) == (e.category != "heavy") &&
              !module.can_use_item(wizard().sheet(), e.key),
          "Who is trained with " + e.key);
    const auto untrained = module.character_profile(wizard().sheet(), worn);
    check(untrained.strength_dexterity_disadvantage == !shield, "Untrained " + e.key);
    auto c = armed_fight(wizard(), worn, "dummy", {4, 1});
    check(offered(*c, "magic_missile") == shield, "Untrained armor stops spells: " + e.key);
}

void armor()
{
    std::map<std::string, Case> cases;
    for (const auto &e : expected_armor())
    {
        cases[e.key] = [&e]
        {
            armor_case(e);
        };
    }
    run_cases("Armor", keys_of(catalog::armors), cases);
}

// --- Enchanted items (MAGIC-1) ----------------------------------------------------

// A bonus or penalty counts on the attack rolls and the damage of every kind of
// weapon, and on the Armor Class of every kind of armor.
void enchantments()
{
    const auto &module = shared_rules();
    for (const int bonus : {-3, -2, -1, 1, 2, 3, 4, 5})
    {
        for (const auto &e : expected_weapons())
        {
            const auto key = item_key(e.key, bonus);
            const auto &sheet = e.wielder().sheet();
            const auto plain =
                module.weapon_attack(sheet, std::array<std::string, 1>{e.key}, 15).value();
            const auto magic = module.weapon_attack(sheet, std::array{key}, 15).value();
            check(magic.attack_bonus == plain.attack_bonus + bonus &&
                      magic.damage_bonus == plain.damage_bonus + bonus &&
                      magic.dice == plain.dice && magic.sides == plain.sides &&
                      magic.two_handed_sides == plain.two_handed_sides &&
                      magic.damage_type == plain.damage_type && magic.trained,
                  key + " adds its bonus to attack and damage");
            check(module.equipment_info(key).slot == EquipmentSlot::weapon,
                  key + " is held as a plain one is");
        }
        for (const auto &e : expected_armor())
        {
            const auto key = item_key(e.key, bonus);
            check(armor_class_with(nimble(), {key}) == e.armor_class(nimble()) + bonus,
                  key + " adds its bonus to Armor Class");
        }
    }
    for (const auto &e : expected_weapons())
    {
        for (const int bonus : {-2, 3})
        {
            for (std::uint64_t seed = 1; seed <= 3; ++seed)
            {
                const auto fought = [&](const std::string &key)
                {
                    return strike(*armed_fight(e.wielder(), {key}, "dummy", e.target(), seed),
                                  e.verb());
                };
                const auto plain = fought(e.key), magic = fought(item_key(e.key, bonus));
                check(magic.attack.natural == plain.attack.natural &&
                          magic.attack.bonus == plain.attack.bonus + bonus &&
                          magic.damage == (plain.damage ? std::max(0, plain.damage + bonus) : 0),
                      item_key(e.key, bonus) + " counts its bonus in a fight");
            }
        }
    }
}

por::Equipment original_item(unsigned type, std::array<std::uint8_t, 3> effects = {}, int bonus = 0,
                             bool cursed = false)
{
    por::Equipment item;
    item.stored.type = static_cast<std::uint8_t>(type);
    item.stored.magic_bonus = static_cast<std::int8_t>(bonus);
    item.stored.effect_codes = effects;
    item.stored.cursed_raw = cursed ? 1 : 0;
    item.stored.stack_size = 1;
    return item;
}

// A campaign of one member or more, whose first carries the item under test.
class Camp
{
  public:
    explicit Camp(const Character &first, GoldBoxGame game = GoldBoxGame::pool_of_radiance)
        : party(rules(), game), id(party.add_pc(first))
    {
    }

    std::uint64_t collect(const por::Equipment &item)
    {
        check(party.award_loot({}, {item}, "test:item:" + std::to_string(++rewards_)),
              "Collect the item");
        return party.member(id).character.inventory().items().back().id;
    }

    [[nodiscard]] bool holds(std::uint64_t item) const
    {
        return party.member(id).character.inventory().find(item).has_value();
    }

    [[nodiscard]] bool readied(std::uint64_t item) const
    {
        const auto &worn = party.member(id).equipped;
        return std::find(worn.begin(), worn.end(), item) != worn.end();
    }

    [[nodiscard]] std::string definition(std::uint64_t item) const
    {
        return party.member(id).character.inventory().find(item)->get().definition_id;
    }

    // Puts the party's members in a column beside a foe, at the first one's turn.
    std::unique_ptr<CombatSession> fight(const std::string &enemy = "dummy", std::uint64_t seed = 5)
    {
        auto participants = party.participants();
        for (std::size_t n = 0; n < participants.size(); ++n)
        {
            participants[n].cell = {1, 1 + static_cast<int>(n)};
        }
        participants.push_back(foe(enemy, {2, 1}, 98));
        party.begin_combat();
        auto c = party.rule_module().create(
            {{board_width, board_height,
              std::vector<Terrain>(static_cast<std::size_t>(board_width) * board_height)},
             std::move(participants),
             party.state().next_combat_scope},
            seed);
        test::keep_initiative(*c);
        turn_of(*c, id);
        return c;
    }

    void finish(const CombatSession &c)
    {
        party.apply_combat(c.snapshot());
        party.end_combat();
    }

    CampaignParty party;
    MemberId id;

  private:
    unsigned rewards_{};
};

// A cursed item stays on until Remove Curse, and is then lost.
void cursed_item(const por::Equipment &item, const std::string &definition,
                 GoldBoxGame game = GoldBoxGame::pool_of_radiance)
{
    Camp camp(strong(), game);
    const auto cursed = camp.collect(item);
    check(camp.definition(cursed) == definition, "The item converts to " + definition);
    camp.party.equip(camp.id, cursed);
    check(camp.readied(cursed) && test::throws(
                                      [&]
                                      {
                                          camp.party.unequip(camp.id, cursed);
                                      }),
          definition + " cannot be put away");
    check(camp.party.temple_service_helps(camp.id, TempleService::remove_curse),
          "Remove Curse helps against " + definition);
    camp.party.temple_service(camp.id, TempleService::remove_curse, 0);
    check(!camp.readied(cursed) && !camp.holds(cursed),
          "Remove Curse takes " + definition + " away");
}

// --- Powers -------------------------------------------------------------------------

// The Flame Tongue: a Bonus Action lights it, and a hit then deals 2d6 more Fire.
void flame_tongue_power()
{
    Spread fire;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        const auto second_turn = [seed](bool lit)
        {
            auto c = armed_fight(strong(), {"longsword+2:flame_tongue"}, "dummy", {2, 1}, seed);
            check(!lit || (submit(*c, "ignite_flame_tongue") && !unit(*c, hero_id).bonus_action),
                  "A Bonus Action lights the blade");
            next_turn_of(*c, hero_id);
            return strike(*c, "melee");
        };
        const auto cold = second_turn(false), lit = second_turn(true);
        check(cold.attack.bonus == modifier(strong(), Ability::strength) + proficiency + 2,
              "A Flame Tongue keeps its enchantment");
        if (cold.attack.natural > 1 && cold.attack.natural < 20)
        {
            fire.add(lit.damage - cold.damage);
        }
    }
    check(fire.fits(2, 6, 0), "A lit Flame Tongue deals 2d6 more damage");
}

// The original's "+1, +3 vs Undead": two more against the Undead alone.
void bane_undead_power()
{
    for (const auto &[enemy, bonus] : {std::pair{"dummy", 1}, {"corpse", 3}})
    {
        for (std::uint64_t seed = 1; seed <= 6; ++seed)
        {
            const auto plain =
                strike(*armed_fight(strong(), {"greatsword"}, enemy, {2, 1}, seed), "melee");
            const auto bane = strike(
                *armed_fight(strong(), {"greatsword+1:undead"}, enemy, {2, 1}, seed), "melee");
            check(bane.attack.bonus == plain.attack.bonus + bonus &&
                      bane.damage == (plain.damage ? plain.damage + bonus : 0),
                  "A bane of the Undead against a " + std::string(enemy));
        }
    }
}

// A cursed weapon, suit of armor and shield bind alike.
void cursed_power()
{
    cursed_item(original_item(36, {}, -2, true), "longsword-2:cursed");
    cursed_item(original_item(58, {}, -1, true), "plate-1:cursed");
    cursed_item(original_item(59, {}, -1, true), "shield-1:cursed");
}

// The Javelin of Lightning (MAGIC-3): 4d6 to each creature in the line, half on
// a DC 13 Dexterity save, and 4d6 on its hit; then a javelin until a Long Rest.
void lightning_power()
{
    Spread line;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto thrown = [seed](const std::string &between)
        {
            auto c = begin({member(hero_id, strong(), {1, 1}, {}, {{"javelin:lightning"}}),
                            foe("dummy", {6, 1}), foe(between, {3, 1}, other_id)},
                           seed);
            check(submit(*c, "javelin_lightning", foe_id), "Throw the bolt");
            return c;
        };
        const auto full = thrown("frail"), half = thrown("stout");
        line.add(lost(*full, other_id));
        check(last_roll(*full, "Other Dexterity save").against == 13 &&
                  lost(*half, other_id) == lost(*full, other_id) / 2,
              "The bolt's save is DC 13 for half damage");
        const auto hit = last_roll(*full, "Hero1 -> Foe");
        const int strength = modifier(strong(), Ability::strength);
        check(hit.bonus == strength + proficiency, "The bolt's throw has a javelin's bonus");
        if (hit.natural > 1 && hit.natural < 20)
        {
            check(lost(*full, foe_id) >= 5 + strength && lost(*full, foe_id) <= 30 + strength,
                  "Its hit deals 1d6 and 4d6");
        }
    }
    check(line.fits(4, 6, 0), "The bolt deals 4d6");

    Camp camp(strong());
    (void)camp.collect(original_item(21, {1, 83, 0}));
    for (const bool ready : {true, false})
    {
        auto c = camp.fight();
        check(offered(*c, "javelin_lightning") == ready, "One bolt until a Long Rest");
        check(!ready || submit(*c, "javelin_lightning", 98), "Throw the bolt");
        camp.finish(*c);
    }
    check(camp.party.rest(RestKind::long_rest) && offered(*camp.fight(), "javelin_lightning"),
          "A Long Rest gives the bolt back");
}

// The hero holding a wand of three charges against a foe and another beside it.
std::unique_ptr<CombatSession> wand_fight(const std::string &wand, const std::string &enemy,
                                          std::uint64_t seed, unsigned charges = 3)
{
    auto c = begin({member(hero_id, strong(), {1, 1}, {wand}, {{wand, charges}}),
                    foe(enemy, {6, 1}), foe("stout", {7, 1}, other_id)},
                   seed);
    return c;
}

// Magic Missile's three darts, 1d4 + 1 Force each, never miss.
void magic_missiles_case()
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c = wand_fight("wand:magic_missiles", "dummy", seed);
        for (int dart = 0; dart < 3; ++dart)
        {
            check(submit(*c, "magic_missile_item", foe_id), "Aim a dart");
        }
        damage.add(lost(*c, foe_id));
        check(uses_left(*c, hero_id) == 2 && !unit(*c, hero_id).action &&
                  !offered(*c, "magic_missile_item"),
              "The wand spends a charge and the action");
    }
    check(damage.least >= 6 && damage.most <= 15 && damage.most - damage.least >= 5,
          "Three darts deal 1d4 + 1 each");
}

// A wand's spell in an area around its target: dice of damage, half on a DC 15
// save, and nothing past the area.
void wand_area(const std::string &wand, const std::string &verb, const std::string &save, int least,
               int most, Cell outside)
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c =
            begin({member(hero_id, strong(), {1, 1}, {wand}, {{wand, 3}}), foe("frail", {6, 1}),
                   foe("stout", {7, 1}, other_id), foe("frail", outside, 4)},
                  seed);
        aim_and_cast(*c, verb, {6, 1});
        damage.add(lost(*c, foe_id));
        check(lost(*c, other_id) > 0 && lost(*c, other_id) < lost(*c, foe_id) && lost(*c, 4) == 0 &&
                  last_roll(*c, "Foe " + save + " save").against == 15,
              wand + ": a DC 15 " + save + " save halves it, and only in its area");
        check(uses_left(*c, hero_id) == 2 && !unit(*c, hero_id).action,
              wand + " spends a charge and the action");
    }
    check(damage.least >= least && damage.most <= most &&
              3 * (damage.most - damage.least) >= most - least,
          wand + " deals " + std::to_string(damage.least) + " to " + std::to_string(damage.most));
}

// SRD Blight: 8d8 Necrotic to one creature, half on a Constitution save.
void defoliation_case()
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c = wand_fight("wand:defoliation", "frail", seed);
        auto resisted = wand_fight("wand:defoliation", "stout", seed);
        check(submit(*c, "blight_item", foe_id) && submit(*resisted, "blight_item", foe_id),
              "Wither a creature");
        damage.add(lost(*c, foe_id));
        check(last_roll(*c, "Foe Constitution save").against == 15 &&
                  lost(*resisted, foe_id) == lost(*c, foe_id) / 2 && uses_left(*c, hero_id) == 2,
              "The wand withers at DC 15, half on a save, for a charge");
    }
    check(damage.averages(8, 8, 0), "The wand deals 8d8");
}

// Gives a camp's first member an effect.
void afflict(Camp &camp, const std::function<void(catalog::EffectState &)> &change)
{
    auto state = camp.party.checkpoint();
    auto &member = state.roster.front();
    test::set_condition(shared_rules(), member, member.character.sheet().hit_points, false, change);
    camp.party.restore(std::move(state));
}

// The Rod of Stone to Flesh frees a Petrified creature, and does nothing else
// Greater Restoration does.
void stone_to_flesh_case()
{
    const std::string rod = "wand:stone_to_flesh";
    Camp camp(strong());
    auto state = camp.party.checkpoint();
    auto &member_state = state.roster.front();
    shared_rules().turn_to_stone(member_state.vitals, member_state.character.sheet());
    camp.party.restore(std::move(state));
    auto statue = camp.party.participants().front();
    statue.id = 4;
    statue.cell = {2, 1};
    auto c = begin({member(hero_id, strong(), {1, 1}, {rod}, {{rod, 3}}), std::move(statue),
                    foe("dummy", {8, 1})});
    check(shows(*c, 4, "Petrified") && submit(*c, "greater_restoration_petrified_item", 4) &&
              !shows(*c, 4, "Petrified") && uses_left(*c, hero_id) == 2 &&
              !unit(*c, hero_id).action,
          "The rod turns stone to flesh for a charge");
    auto idle = begin({member(hero_id, strong(), {1, 1}, {rod}, {{rod, 3}}),
                       member(4, strong(), {2, 1}, {}), foe("dummy", {8, 1})});
    check(!offered(*idle, "greater_restoration_petrified_item") &&
              !offered(*idle, "greater_restoration_item"),
          "There is no stone to turn");
}

// The Wizard's own spells, that the fight offers without an item.
bool casts_magic_missile(const Character &caster, const std::vector<std::string> &gear)
{
    auto c = begin({member(hero_id, caster, {1, 1}, gear), foe("dummy", {3, 1})});
    return offered(*c, "magic_missile", foe_id);
}

// SRD Elven Chain: +1 Armor Class, and nobody is untrained with it.
void elven_power()
{
    const auto &module = shared_rules();
    check(armor_class_with(wizard(), {"chain_mail+1:elven"}) == 17 &&
              module.equipment_note(wizard().sheet(), "chain_mail+1:elven") !=
                  module.equipment_note(wizard().sheet(), "chain_mail+1"),
          "Elven Chain is chain mail +1");
    check(casts_magic_missile(wizard(), {"chain_mail+1:elven"}) &&
              !casts_magic_missile(wizard(), {"chain_mail+1"}),
          "A Wizard casts in Elven Chain, and not in other chain mail");
}

// SRD Dragon Slayer: 3d6 more of the weapon's damage to a Dragon alone.
void bane_dragons_power()
{
    Spread more;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        const auto fought = [seed](const std::string &key, const std::string &enemy)
        {
            return strike(*armed_fight(strong(), {key}, enemy, {2, 1}, seed), "melee");
        };
        const auto plain = fought("pike+5", "wyrm"), lance = fought("pike+5:dragons", "wyrm");
        check(fought("pike+5", "dummy").damage == fought("pike+5:dragons", "dummy").damage,
              "A dragonlance is a pike to all but Dragons");
        if (plain.attack.natural > 1 && plain.attack.natural < 20)
        {
            more.add(lance.damage - plain.damage);
        }
    }
    check(more.averages(3, 6, 0) && more.least >= 3, "A dragonlance deals a Dragon 3d6 more");
}

// Eight dice of d6, half on a Dexterity save against DC 15.
void eight_dice(const std::string &item, bool held, std::string_view verb, Cell outside)
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c =
            begin({member(hero_id, strong(), {1, 1},
                          held ? std::vector<std::string>{item} : std::vector<std::string>{},
                          {{item, 3}}),
                   foe("frail", {6, 1}), foe("stout", {7, 1}, other_id), foe("frail", outside, 4)},
                  seed);
        aim_and_cast(*c, verb, {6, 1});
        const int full = lost(*c, foe_id);
        damage.add(full);
        check(lost(*c, other_id) == full / 2 && lost(*c, 4) == 0 &&
                  last_roll(*c, "Foe Dexterity save").against == 15,
              item + ": a DC 15 Dexterity save halves it, and only in its area");
        check(uses_left(*c, hero_id) == 2 && !unit(*c, hero_id).action,
              item + " spends one use and the action");
    }
    check(damage.least >= 8 && damage.most <= 48 && damage.most - damage.least >= 15,
          item + " deals 8d6");
}

void fireballs_case()
{
    eight_dice("wand:fireballs", true, "fireball_item", {13, 1});
}

// Ice Storm: 2d10 Bludgeoning and 4d6 Cold.
void ice_storm_case()
{
    wand_area("wand:ice_storm", "ice_storm_item", "Dexterity", 6, 44, {13, 1});
}

// Cone of Cold: 8d8 Cold.
void cold_case()
{
    wand_area("wand:cold", "cone_of_cold_item", "Constitution", 8, 64, {1, 5});
}

void lightning_bolts_case()
{
    eight_dice("wand:lightning_bolts", true, "lightning_bolt_item", {6, 3});
}

void paralysis_case()
{
    for (const std::string enemy : {"frail", "stout"})
    {
        auto c = wand_fight("wand:paralysis", enemy, 5);
        check(submit(*c, "wand_of_paralysis_item", foe_id) &&
                  last_roll(*c, "Foe Constitution save").against == 15 &&
                  shows(*c, foe_id, "Paralyzed") == (enemy == "frail"),
              "The wand paralyzes a creature that fails a DC 15 Constitution save");
        check(uses_left(*c, hero_id) == 2, "The wand spends a charge");
    }
}

// MAGIC-7: the knight's sword serves the Good and burns others for 15, the
// castle's swords serve the Evil and burn others for 5; a burned hand is empty.
void bound_sword(std::uint8_t argument, int bonus, const std::string &definition,
                 const std::string &served, const std::string &refused, int burn)
{
    const std::array<std::string, 3> alignments{served, refused, "neutral"};
    for (const auto &alignment : alignments)
    {
        auto draft = strong().creation_data();
        draft.alignment = alignment;
        Camp camp(raised(draft));
        const auto sword = camp.collect(original_item(36, {0, argument, 0x84}, bonus));
        check(camp.definition(sword) == definition, "The sword is a " + definition);
        const int health = camp.party.member(camp.id).vitals.hit_points;
        const auto burned = camp.party.equip(camp.id, sword);
        const bool serves = alignment == served;
        check(camp.readied(sword) == serves && burned.has_value() == !serves && camp.holds(sword),
              definition + " for a wielder who is " + alignment);
        const int taken = health - camp.party.member(camp.id).vitals.hit_points;
        check(serves ? taken == 0 : burned->damage == burn && taken == std::min(health, burn),
              definition + " burns a wielder it does not serve");
    }
}

void powers()
{
    std::vector<std::string> names;
    for (const auto name : rules::detail::item_power_names)
    {
        if (!name.empty())
        {
            names.emplace_back(name);
        }
    }
    run_cases("Item powers", names,
              {{"flame_tongue", flame_tongue_power},
               {"undead", bane_undead_power},
               {"cursed", cursed_power},
               {"lightning", lightning_power},
               {"magic_missiles", magic_missiles_case},
               {"lightning_bolts", lightning_bolts_case},
               {"paralysis", paralysis_case},
               {"elven", elven_power},
               {"dragons", bane_dragons_power},
               {"fireballs", fireballs_case},
               {"ice_storm", ice_storm_case},
               {"cold", cold_case},
               {"stone_to_flesh", stone_to_flesh_case},
               {"defoliation", defoliation_case},
               {"good",
                []
                {
                    bound_sword(240, 2, "longsword+2:good", "lawful_good", "neutral_evil", 15);
                }},
               {"evil", []
                {
                    bound_sword(82, 3, "longsword+3:evil", "chaotic_evil", "neutral_good", 5);
                }}});
}

// --- Charged and used items (MAGIC-3) -------------------------------------------------

// The state a wounded character begins a fight in.
Participant wounded(Participant who, int hit_points)
{
    const auto fight = begin({who, foe("dummy", {40, 5}, 99)});
    auto state = unit(*fight, who.id).persistent;
    state.hit_points = hit_points;
    who.state = std::move(state);
    return who;
}

// A healing potion: a Bonus Action, for its dice and bonus, from the pack.
void healing_potion(const std::string &potion, int dice)
{
    Spread healed;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = begin({wounded(member(hero_id, veteran(), {1, 1}, {}, {{potion, 2}}), 1),
                        foe("dummy", {8, 1})},
                       seed);
        check(submit(*c, potion + "_item", hero_id), "Drink " + potion);
        healed.add(unit(*c, hero_id).hit_points - 1);
        check(uses_left(*c, hero_id) == 1 && !unit(*c, hero_id).bonus_action &&
                  unit(*c, hero_id).action,
              potion + " takes a Bonus Action and one dose");
    }
    check(healed.fits(dice, 4, dice),
          potion + " heals " + std::to_string(dice) + "d4 + " + std::to_string(dice));
}

// A minute of Haste's +2 Armor Class, doubled Speed and one more action.
void potion_of_speed_case()
{
    auto c = begin({member(hero_id, strong(), {1, 1}, {"longsword"}, {{"potion_of_speed"}}),
                    foe("dummy", {2, 1})});
    const auto before = unit(*c, hero_id);
    check(submit(*c, "potion_of_speed_item", hero_id) && uses_left(*c, hero_id) == 0,
          "Drink the potion");
    for (int round = 1; round <= 10; ++round)
    {
        next_turn_of(*c, hero_id);
        const auto now = unit(*c, hero_id);
        const bool fast = round < 10;
        check(now.armor_class == before.armor_class + (fast ? 2 : 0) &&
                  now.movement_feet == before.movement_feet * (fast ? 2 : 1),
              "The potion works for ten rounds");
        check(submit(*c, "melee", foe_id) && offered(*c, "dash") == fast,
              "A hasted drinker has an action left, a slowed one none");
    }
}

// Strength 21 for an hour, drunk in camp or in a fight.
void potion_of_giant_strength_case()
{
    const int gain = 5 - modifier(strong(), Ability::strength);
    Camp camp(strong());
    const auto potion = camp.collect(original_item(84, {1, 82, 0}, 1));
    const auto bonus = [&camp]
    {
        auto c = camp.fight();
        const auto blow = strike(*c, "melee", 98);
        camp.finish(*c);
        return blow.attack.bonus;
    };
    const int usual = bonus();
    camp.party.drink_potion(camp.id, potion);
    check(!camp.holds(potion) && bonus() == usual + gain, "The drinker's Strength is 21");
    camp.party.advance_time(std::chrono::minutes{57});
    check(bonus() == usual + gain, "The Strength lasts nearly an hour");
    camp.party.advance_time(std::chrono::minutes{4});
    check(bonus() == usual, "An hour later it is gone");

    auto c =
        begin({member(hero_id, strong(), {1, 1}, {"longsword"}, {{"potion_of_giant_strength"}}),
               foe("dummy", {2, 1})});
    check(submit(*c, "potion_of_giant_strength_item", hero_id) &&
              strike(*c, "melee").attack.bonus ==
                  modifier(strong(), Ability::strength) + proficiency + gain,
          "Drunk in a fight it counts at once");
}

// The user and allies within 10 feet are Invisible for 2d4 minutes.
void dust_case()
{
    Spread minutes;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        Camp camp(strong());
        (void)camp.collect(original_item(70, {1, 86, 0}, 1));
        auto fight = camp.fight("dummy", seed);
        check(submit(*fight, "dust_of_disappearance_item"), "Throw the dust");
        camp.finish(*fight);
        const auto hidden = [&camp]
        {
            const auto effects = camp.party.status_effects(camp.id);
            return std::any_of(effects.begin(), effects.end(),
                               [](const auto &effect)
                               {
                                   return effect.name.source == "Invisible";
                               });
        };
        int lasted = 0;
        for (; hidden() && lasted < 20; ++lasted)
        {
            camp.party.advance_time(std::chrono::minutes{1});
        }
        minutes.add(lasted);
    }
    // Up to a minute of it can pass in the fight.
    check(minutes.least >= 1 && minutes.most <= 8 && minutes.most - minutes.least >= 3,
          "The dust lasts 2d4 minutes");
    auto c = begin({member(hero_id, strong(), {3, 3}, {}, {{"dust_of_disappearance"}}),
                    member(4, strong(), {5, 3}, {}), member(5, strong(), {6, 3}, {}),
                    foe("dummy", {3, 2})});
    check(submit(*c, "dust_of_disappearance_item") && !unit(*c, hero_id).action &&
              uses_left(*c, hero_id) == 0,
          "The dust takes the action and is used up");
    check(shows(*c, hero_id, "Invisible") && shows(*c, 4, "Invisible") &&
              !shows(*c, 5, "Invisible") && !shows(*c, foe_id, "Invisible"),
          "The dust hides its user and allies within 10 feet");
    turn_of(*c, foe_id);
    check(submit(*c, "melee", hero_id) && logged(*c, "(disadvantage)"),
          "Attacks on the Invisible have Disadvantage");
}

// Read in camp: Constitution and its Hit Points rise by 2 and the book is spent.
void manual_case()
{
    Camp camp(strong());
    const auto book = camp.collect(original_item(70, {1, 90, 0}, 1));
    const auto before = camp.party.member(camp.id).character.sheet();
    camp.party.read_manual(camp.id, book);
    const auto &after = camp.party.member(camp.id).character.sheet();
    check(after.scores[Ability::constitution] == before.scores[Ability::constitution] + 2 &&
              after.modifiers[Ability::constitution] ==
                  before.modifiers[Ability::constitution] + 1 &&
              after.hit_points == before.hit_points + before.level && !camp.holds(book),
          "The Manual raises Constitution by 2, once");
}

// SECRET-1: three charges, spent from the pack; a spent wand stays, and a Long
// Rest gives back 1d3. What it points out needs an original map
// (rogue_shop_tests.cpp).
void wand_of_secrets_case()
{
    Camp camp(strong());
    auto record = original_item(authored_item::wand_of_secrets);
    record.stored.stack_size = 3;
    const auto wand = camp.collect(record);
    const auto charges = [&]
    {
        return wand_charges(camp.party.member(camp.id), wand);
    };
    for (const unsigned left : {2U, 1U, 0U})
    {
        camp.party.use_wand_of_secrets(camp.id, wand);
        check(charges() == left, "Each use spends a charge");
    }
    check(camp.holds(wand) && test::throws(
                                  [&]
                                  {
                                      camp.party.use_wand_of_secrets(camp.id, wand);
                                  }),
          "A spent wand stays and does nothing");
    std::set<unsigned> regained;
    for (unsigned rest = 0; rest < 30; ++rest)
    {
        camp.party.advance_time(std::chrono::hours{16}); // One Long Rest a day.
        check(camp.party.rest(RestKind::long_rest).has_value(), "Take a Long Rest");
        regained.insert(charges());
        while (charges())
        {
            camp.party.use_wand_of_secrets(camp.id, wand);
        }
    }
    check(regained == std::set<unsigned>{1, 2, 3}, "A Long Rest gives back 1d3 charges");
}

// Whether the camp's first member shows an effect.
bool camp_shows(const Camp &camp, std::string_view name)
{
    const auto effects = camp.party.status_effects(camp.id);
    return std::ranges::any_of(effects,
                               [&](const auto &effect)
                               {
                                   return effect.name.source == name;
                               });
}

// An item's hour in camp: used once, it lasts nearly the hour and no longer.
void camp_hour(const por::Equipment &record, const std::string &definition, GoldBoxGame game,
               std::string_view effect)
{
    Camp camp(strong(), game);
    const auto item = camp.collect(record);
    check(camp.definition(item) == definition, "The item is a " + definition);
    check(shared_rules().usable_outside_combat(definition), definition + " can be used in camp");
    camp.party.drink_potion(camp.id, item);
    check(!camp.holds(item) && camp_shows(camp, effect), definition + " works in camp");
    camp.party.advance_time(std::chrono::minutes{57});
    check(camp_shows(camp, effect), definition + " lasts nearly an hour");
    camp.party.advance_time(std::chrono::minutes{4});
    check(!camp_shows(camp, effect), definition + " lasts no longer than an hour");
}

// Invisible for an hour without Concentration, until the drinker attacks.
void potion_of_invisibility_case()
{
    camp_hour(original_item(71, {1, 97, 0}), "potion_of_invisibility",
              GoldBoxGame::curse_of_the_azure_bonds, "Invisible");
    auto c = begin({member(hero_id, strong(), {1, 1}, {}, {{"potion_of_invisibility"}}),
                    foe("dummy", {2, 1})});
    check(submit(*c, "potion_of_invisibility_item", hero_id) && shows(*c, hero_id, "Invisible") &&
              !shows(*c, hero_id, "Concentrat") && !unit(*c, hero_id).bonus_action &&
              unit(*c, hero_id).action && uses_left(*c, hero_id) == 0,
          "The potion hides its drinker as a Bonus Action, without Concentration");
    check(submit(*c, "melee", foe_id) && !shows(*c, hero_id, "Invisible"),
          "An attack ends the invisibility");
}

// 2d8 + 2 Hit Points as an action, and the Poisoned condition ends.
void ointment_case()
{
    const std::string ointment = "restorative_ointment";
    Spread healed;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = begin({wounded(member(hero_id, veteran(), {1, 1}, {}, {{ointment, 5}}), 1),
                        foe("dummy", {8, 1})},
                       seed);
        check(submit(*c, ointment + "_item", hero_id), "Apply the ointment");
        healed.add(unit(*c, hero_id).hit_points - 1);
        check(uses_left(*c, hero_id) == 4 && !unit(*c, hero_id).action &&
                  unit(*c, hero_id).bonus_action,
              "The ointment takes an action and a dose");
    }
    check(healed.averages(2, 8, 2), "The ointment heals 2d8 + 2");

    Camp camp(strong());
    const auto jar = camp.collect(original_item(71, {5, 81, 0}));
    afflict(camp,
            [](catalog::EffectState &effects)
            {
                catalog::apply_spell_benefit(effects, {.scope = 9, .actor = 99}, "Foe",
                                             catalog::EffectKind::contagion, 0);
            });
    check(camp_shows(camp, "Poisoned (Contagion)"), "Begin Poisoned");
    camp.party.drink_potion(camp.id, jar);
    check(!camp_shows(camp, "Poisoned (Contagion)") && camp.holds(jar) &&
              camp.party.member(camp.id).character.inventory().find(jar)->get().quantity == 4,
          "A dose cures poison in camp");
    check(test::throws(
              [&]
              {
                  camp.party.drink_potion(camp.id, jar);
              }) &&
              camp.party.member(camp.id).character.inventory().find(jar)->get().quantity == 4,
          "A healthy member wastes no dose");
}

// Anyone reads a scroll of protection, on a creature in reach: Resistance to
// what dragons breathe.
void dragon_breath_scroll_case()
{
    const std::string scroll = "scroll_of_protection_from_dragon_breath";
    camp_hour(original_item(60, {1, 95, 0}), scroll, GoldBoxGame::curse_of_the_azure_bonds,
              "Protection from Dragon Breath");
    for (const bool warded : {false, true})
    {
        auto c = begin({member(hero_id, veteran(), {7, 1}, {}, {{scroll}}),
                        member(foe_id, strong(), {1, 1}, {}, {{"necklace_of_missiles", 1}},
                               Side::opposition)});
        static int unwarded = 0;
        if (warded)
        {
            check(submit(*c, scroll + "_item", hero_id) && !unit(*c, hero_id).action &&
                      unit(*c, hero_id).bonus_action && uses_left(*c, hero_id) == 0 &&
                      shows(*c, hero_id, "Protection from Dragon Breath"),
                  "A Fighter reads the scroll as an action");
        }
        turn_of(*c, foe_id);
        aim_and_cast(*c, "fireball_item", {7, 1});
        const int burned = lost(*c, hero_id);
        check(warded ? burned == unwarded / 2 : burned > 1, "Fire deals half its damage");
        unwarded = burned;
    }
}

// Freedom of Movement: no magic paralyzes its reader.
void paralyzation_scroll_case()
{
    const std::string scroll = "scroll_of_protection_from_paralyzation", wand = "wand:paralysis";
    camp_hour(original_item(60, {1, 96, 0}), scroll, GoldBoxGame::curse_of_the_azure_bonds,
              "Freedom of Movement");
    for (const bool warded : {false, true})
    {
        bool paralyzed = false;
        for (std::uint64_t seed = 1; seed <= 12; ++seed)
        {
            auto c =
                begin({member(hero_id, strong(), {4, 1}, {}, {{scroll}}),
                       member(foe_id, strong(), {1, 1}, {wand}, {{wand, 3}}, Side::opposition)},
                      seed);
            check(!warded || submit(*c, "freedom_of_movement_item", hero_id), "Read the scroll");
            turn_of(*c, foe_id);
            check(submit(*c, "wand_of_paralysis_item", hero_id), "Point the wand");
            // The effect lands, and cannot Paralyze: the reader still acts.
            const bool struck = shows(*c, hero_id, "Paralyzed");
            turn_of(*c, hero_id);
            paralyzed = paralyzed || (struck && !offered(*c, "dash"));
        }
        check(paralyzed == !warded, "The scroll keeps paralysis off");
    }
}

void magic_items()
{
    run_cases("Magic items", keys_of(catalog::magic_items),
              {{"wand:magic_missiles", magic_missiles_case},
               {"wand:lightning_bolts", lightning_bolts_case},
               {"wand:paralysis", paralysis_case},
               {"wand:fireballs", fireballs_case},
               {"wand:ice_storm", ice_storm_case},
               {"wand:cold", cold_case},
               {"wand:defoliation", defoliation_case},
               {"wand:stone_to_flesh", stone_to_flesh_case},
               {"potion_of_invisibility", potion_of_invisibility_case},
               {"restorative_ointment", ointment_case},
               {"scroll_of_protection_from_dragon_breath", dragon_breath_scroll_case},
               {"scroll_of_protection_from_paralyzation", paralyzation_scroll_case},
               {"potion_of_healing",
                []
                {
                    healing_potion("potion_of_healing", 2);
                }},
               {"potion_of_greater_healing",
                []
                {
                    healing_potion("potion_of_greater_healing", 4);
                }},
               {"potion_of_speed", potion_of_speed_case},
               {"potion_of_giant_strength", potion_of_giant_strength_case},
               {"dust_of_disappearance", dust_case},
               {"necklace_of_missiles",
                []
                {
                    eight_dice("necklace_of_missiles", false, "fireball_item", {13, 1});
                }},
               {"manual_of_bodily_health", manual_case},
               {"wand_of_secrets", wand_of_secrets_case}});
}

// --- Worn items (MAGIC-5, SECRET-1) ---------------------------------------------------

struct WornNumbers
{
    int armor_class{}, saves{}, attack{}, speed{};

    bool operator==(const WornNumbers &) const = default;
};

WornNumbers worn_numbers(const std::vector<std::string> &gear, const Character &wearer = strong())
{
    const auto profile = shared_rules().character_profile(wearer.sheet(), gear);
    for (unsigned index = 0; index < 6; ++index)
    {
        const auto ability = static_cast<Ability>(index);
        // Strength 19 is better at Strength saves too.
        const bool ogre = ability == Ability::strength &&
                          std::ranges::find(gear, "gauntlets_of_ogre_power") != gear.end();
        check(*shared_rules().saving_throw_bonus(wearer.sheet(), gear, ability) ==
                  *shared_rules().saving_throw_bonus(wearer.sheet(), {}, ability) +
                      profile.item_save_bonus + (ogre ? 4 - modifier(wearer, ability) : 0),
              "What " + joined(gear) + " adds to saves counts on every ability's");
    }
    return {armor_class_with(wearer, gear), profile.item_save_bonus, profile.melee_attack_bonus,
            profile.movement_feet};
}

WornNumbers changed(WornNumbers numbers, int armor_class, int saves, int attack = 0)
{
    numbers.armor_class += armor_class;
    numbers.saves += saves;
    numbers.attack += attack;
    return numbers;
}

bool refused(const std::vector<std::string> &gear)
{
    return test::throws(
        [&]
        {
            (void)shared_rules().character_profile(strong().sheet(), gear);
        });
}

void ring_of_protection_case()
{
    const auto bare = worn_numbers({});
    for (int bonus = 1; bonus <= 3; ++bonus)
    {
        check(worn_numbers({item_key("ring_of_protection", bonus)}) == changed(bare, bonus, bonus),
              "A Ring of Protection adds its bonus to Armor Class and saves");
    }
    check(worn_numbers({"ring_of_protection+1", "ring_of_protection+3"}) == changed(bare, 3, 3),
          "Only the better Ring of Protection counts");
    check(refused({"ring_of_protection+1", "ring_of_protection+2", "ring_of_protection+3"}),
          "Nobody wears a third ring");
}

// A Fireball (DC 15) from a foe's Necklace of Missiles at the hero.
std::pair<Roll, int> fireball_on(const std::vector<std::string> &worn, std::uint64_t seed)
{
    auto c = begin(
        {member(hero_id, veteran(), {7, 1}, worn),
         member(foe_id, strong(), {1, 1}, {}, {{"necklace_of_missiles", 1}}, Side::opposition)},
        seed);
    turn_of(*c, foe_id);
    aim_and_cast(*c, "fireball_item", {7, 1});
    return {last_roll(*c, "Hero1 Dexterity save"), lost(*c, hero_id)};
}

// Ordinary fire does nothing to the wearer; magical fire deals 2 less a die, at
// least 1 a die, and saves against it gain 4.
void ring_of_fire_resistance_case()
{
    const std::vector<std::string> ring{"ring_of_fire_resistance"};
    check(worn_numbers(ring) == worn_numbers({}), "The ring changes no number of the sheet");
    int compared = 0;
    for (std::uint64_t seed = 1; seed <= 30; ++seed)
    {
        const auto [bare_save, bare_damage] = fireball_on({}, seed);
        const auto [ring_save, ring_damage] = fireball_on(ring, seed);
        check(ring_save.natural == bare_save.natural && ring_save.bonus == bare_save.bonus + 4,
              "The ring adds 4 to a save against fire");
        const bool both_fail = ring_save.natural + ring_save.bonus < 15;
        if (both_fail && bare_damage < unit(*begin({member(hero_id, veteran(), {1, 1}, {}),
                                                    foe("dummy", {8, 1})}),
                                            hero_id)
                                           .max_hit_points)
        {
            ++compared;
            check(ring_damage == std::max(8, bare_damage - 16),
                  "Eight dice of magical fire deal 16 less, at least 8");
        }
    }
    check(compared > 0, "Some Fireballs fail both saves");
    for (const bool worn : {false, true})
    {
        bool hit = false;
        for (std::uint64_t seed = 1; seed <= 12; ++seed)
        {
            auto c = begin({member(hero_id, strong(), {1, 1}, {"torch"}),
                            member(foe_id, strong(), {2, 1},
                                   worn ? ring : std::vector<std::string>{}, {}, Side::opposition)},
                           seed);
            const auto blow = strike(*c, "melee");
            const bool struck = blow.attack.natural == 20 ||
                                (blow.attack.natural > 1 &&
                                 blow.attack.natural + blow.attack.bonus >= blow.attack.against);
            hit = hit || struck;
            check(blow.damage == (struck && !worn ? 1 : 0),
                  "A Torch cannot burn the ring's wearer");
        }
        check(hit, "Some Torch hits");
    }
}

// MAGIC-5: worn for show; no fall in the game needs it.
void ring_of_feather_falling_case()
{
    check(worn_numbers({"ring_of_feather_falling"}) == worn_numbers({}) &&
              shared_rules().equipment_info("ring_of_feather_falling").slot == EquipmentSlot::worn,
          "A Ring of Feather Falling can be worn and changes nothing");
}

// The original's Bracers AC 6 improve Armor Class by 4, AC 4 by 6, AC 3 by 7.
void bracers_case()
{
    const auto bare = worn_numbers({}, nimble());
    for (const int bonus : {4, 6, 7, 8})
    {
        const auto bracers = item_key("bracers", bonus);
        check(worn_numbers({bracers}, nimble()) == changed(bare, bonus, 0) &&
                  worn_numbers({bracers, "shield"}, nimble()) == changed(bare, bonus + 2, 0) &&
                  worn_numbers({bracers, "plate"}, strong()).armor_class ==
                      std::max(18, 10 + bonus + modifier(strong(), Ability::dexterity)),
              bracers + " set Armor Class unless armor is better");
    }
    check(refused({"bracers+4", "bracers+6"}), "Nobody wears two pairs of bracers");
}

// +2 Armor Class, and each fight's first attack roll against the wearer misses.
void cloak_of_displacement_case()
{
    check(worn_numbers({"cloak_of_displacement"}) == changed(worn_numbers({}), 2, 0),
          "The cloak adds 2 to Armor Class");
    unsigned first_would_hit = 0, second_hits = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c = armed_fight(veteran(), {"cloak_of_displacement"}, "dummy", {2, 1}, seed);
        turn_of(*c, foe_id);
        const auto first = strike(*c, "melee", hero_id);
        const bool would_hit = first.attack.natural > 1 &&
                               first.attack.natural + first.attack.bonus >= first.attack.against;
        check(first.damage == 0, "The first attack on the wearer misses");
        first_would_hit += would_hit ? 1 : 0;
        next_turn_of(*c, foe_id);
        second_hits += strike(*c, "melee", hero_id).damage > 0 ? 1 : 0;
    }
    check(first_would_hit > 0 && second_hits > 0, "The cloak spoils the first attack alone");
    check(refused({"cloak_of_displacement", "cloak_of_elvenkind"}), "Nobody wears two cloaks");
}

// Strength 19, unless the wearer's is higher.
void gauntlets_case()
{
    for (const auto *wearer : {&strong(), &nimble()})
    {
        const int gain = 4 - modifier(*wearer, Ability::strength);
        check(gain > 0 && worn_numbers({"longsword", "gauntlets_of_ogre_power"}, *wearer) ==
                              changed(worn_numbers({"longsword"}, *wearer), 0, 0, gain),
              "The gauntlets make Strength 19");
        const auto plain = strike(*armed_fight(*wearer, {"longsword"}, "dummy", {2, 1}), "melee");
        const auto ogre =
            strike(*armed_fight(*wearer, {"longsword", "gauntlets_of_ogre_power"}, "dummy", {2, 1}),
                   "melee");
        check(plain.damage > 0 && ogre.damage == plain.damage + gain,
              "The gauntlets' Strength adds to damage");
    }
}

void necklace_case()
{
    check(worn_numbers({"necklace-5:cursed"}) == changed(worn_numbers({}), -5, -5),
          "The Cursed Necklace takes 5 from Armor Class and saves");
    cursed_item(original_item(76, {}, -5, true), "necklace-5:cursed");
    cursed_item(original_item(77, {}, -1, true), "bracers-1:cursed");
}

// Advantage on Dexterity (Stealth) checks, and on no other.
void elven_stealth(const std::string &item)
{
    const auto &module = shared_rules();
    const std::vector<std::string> gear{item};
    const auto sheet = strong().sheet();
    check(!module.ability_check(sheet, {}, Ability::dexterity, "stealth").advantage &&
              module.ability_check(sheet, gear, Ability::dexterity, "stealth").advantage &&
              !module.ability_check(sheet, gear, Ability::dexterity, "acrobatics").advantage &&
              !module.ability_check(sheet, gear, Ability::wisdom, "perception").advantage,
          item + " gives Advantage on Stealth checks alone");
    check(worn_numbers(gear) == worn_numbers({}), item + " changes no other number");
}

bool move_to(CombatSession &c, Cell cell)
{
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == "move" && command.destination == cell)
        {
            return c.submit(command);
        }
    }
    return false;
}

// The hero hides behind a wall and steps out into the view of a creature;
// none when the hero fails to hide.
std::unique_ptr<CombatSession> stepped_out(const std::string &worn, const std::string &watcher,
                                           std::uint64_t seed)
{
    std::vector<Terrain> terrain(static_cast<std::size_t>(board_width) * board_height);
    for (int y = 0; y + 1 < board_height; ++y)
    {
        terrain[static_cast<std::size_t>(y * board_width + 5)] = Terrain::obstacle;
    }
    auto c =
        shared_rules().create({{board_width, board_height, std::move(terrain)},
                               {member(hero_id, nimble(), {4, 4}, {worn}), foe(watcher, {9, 3})}},
                              seed);
    test::keep_initiative(*c);
    turn_of(*c, hero_id);
    check(submit(*c, "hide") && logged(*c, "(advantage)"), "The wearer hides with Advantage");
    if (!unit(*c, hero_id).hidden)
    {
        return nullptr;
    }
    check(move_to(*c, {4, 5}) && move_to(*c, {5, 5}) && move_to(*c, {6, 5}), "Step into view");
    return c;
}

// The cloak also takes 5 from a watcher's Passive Perception and gives its
// search Disadvantage; the boots do neither.
void elvenkind_hides()
{
    int unnoticed = 0, searched = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto boots = stepped_out("boots_of_elvenkind", "keen", seed);
        const auto cloak = stepped_out("cloak_of_elvenkind", "keen", seed);
        if (boots && cloak)
        {
            // The same dice hide both; only a wearer of the boots can be the one seen.
            const bool seen = !unit(*boots, hero_id).hidden;
            const bool cloak_seen = !unit(*cloak, hero_id).hidden;
            check(seen || !cloak_seen, "The cloak is no easier to notice than the boots");
            unnoticed += seen && !cloak_seen ? 1 : 0;
        }
        for (const std::string worn : {"boots_of_elvenkind", "cloak_of_elvenkind"})
        {
            const auto c = stepped_out(worn, "unaware", seed);
            if (!c || !unit(*c, hero_id).hidden)
            {
                continue;
            }
            turn_of(*c, foe_id);
            check(submit(*c, "search"), "The creature searches");
            const bool twice = logged(*c, "rolls again against a Cloak of Elvenkind");
            check(twice == (worn == "cloak_of_elvenkind"),
                  "A search for the cloak's wearer has Disadvantage");
            searched += twice ? 1 : 0;
        }
    }
    check(unnoticed > 0 && searched > 0, "The cloak hides its wearer better");
}

void boots_of_elvenkind_case()
{
    elven_stealth("boots_of_elvenkind");
    check(!refused({"boots_of_elvenkind", "cloak_of_elvenkind"}) &&
              refused({"boots_of_elvenkind", "boots_of_elvenkind"}),
          "One pair of boots, beside a cloak");
}

void cloak_of_elvenkind_case()
{
    elven_stealth("cloak_of_elvenkind");
    elvenkind_hides();
}

// --- The later games' worn items (MAGIC-8) ----------------------------------------------

// A character's Hit Points, saves and checks under gear.
int save_with(const Character &wearer, const std::vector<std::string> &gear, Ability ability)
{
    return *shared_rules().saving_throw_bonus(wearer.sheet(), gear, ability);
}

int check_with(const Character &wearer, const std::vector<std::string> &gear, Ability ability,
               std::string_view skill = {})
{
    return shared_rules().ability_check(wearer.sheet(), gear, ability, skill).total;
}

// Adds its bonus, or its curse's penalty, to Armor Class and saves.
void guard_case(const std::string &key)
{
    const auto bare = worn_numbers({});
    for (int bonus = 1; bonus <= 5; ++bonus)
    {
        check(worn_numbers({item_key(key, bonus)}) == changed(bare, bonus, bonus),
              key + " adds its bonus to Armor Class and saves");
    }
    check(worn_numbers({item_key(key, 2), "ring_of_protection+1"}) == changed(bare, 3, 3),
          key + " counts beside a Ring of Protection");
}

void ring_of_vulnerability_case()
{
    check(worn_numbers({"ring_of_vulnerability-3:cursed"}) == changed(worn_numbers({}), -3, -3),
          "The ring takes 3 from Armor Class and saves");
}

// An item that moves one ability score, by what it does to its save and check.
void score_case(const std::string &item, const Character &wearer, Ability ability, int score)
{
    const int natural = wearer.sheet().scores[ability];
    const int change = (score - 10 - ((score - 10) % 2 != 0 && score < 10 ? 1 : 0)) / 2 -
                       modifier(wearer, ability);
    check(score != natural, item + " moves the score");
    check(save_with(wearer, {item}, ability) == save_with(wearer, {}, ability) + change &&
              check_with(wearer, {item}, ability) == check_with(wearer, {}, ability) + change,
          item + " makes the score " + std::to_string(score));
}

void girdle_of_giant_strength_case()
{
    const auto bare = worn_numbers({"longsword"});
    for (const int bonus : {1, 3, 5, 6})
    {
        const auto girdle = item_key("girdle_of_giant_strength", bonus);
        const int gain = (18 + bonus - 10) / 2 - modifier(strong(), Ability::strength);
        const auto profile = shared_rules().character_profile(
            strong().sheet(), std::vector<std::string>{"longsword", girdle});
        check(profile.melee_attack_bonus == bare.attack + gain,
              girdle + " adds its Strength to attacks");
        score_case(girdle, strong(), Ability::strength, 18 + bonus);
    }
    check(save_with(strong(), {"girdle_of_giant_strength+3", "gauntlets_of_ogre_power"},
                    Ability::strength) ==
              save_with(strong(), {"girdle_of_giant_strength+3"}, Ability::strength),
          "The better Strength counts");
}

// A creature's hit of one damage type on the wearer.
int struck_by_type(const std::string &type, const std::vector<std::string> &gear,
                   std::uint64_t seed)
{
    auto c = begin({member(hero_id, veteran(), {2, 1}, gear), foe("strike-" + type, {1, 1})}, seed);
    turn_of(*c, foe_id);
    check(submit(*c, "melee", hero_id), "Strike the wearer");
    return lost(*c, hero_id);
}

void ward_case(const std::string &item, const std::string &type, bool immune)
{
    int hits = 0;
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
    {
        const int full = struck_by_type(type, {}, seed), taken = struck_by_type(type, {item}, seed);
        check(taken == (immune ? 0 : full / 2), item + " against " + type);
        hits += full > 1 ? 1 : 0;
    }
    check(hits > 0, "Some blow of " + type + " lands");
}

// The d20 of a save against a Stinking Cloud, which leaves one Poisoned.
int cloud_save(const std::vector<std::string> &gear, std::uint64_t seed)
{
    auto c = begin({member(hero_id, veteran(), {7, 1}, gear),
                    member(foe_id, wizard(), {1, 1}, {}, {{"scroll:arcane:stinking_cloud"}},
                           Side::opposition)},
                   seed);
    turn_of(*c, foe_id);
    aim_and_cast(*c, "stinking_cloud_scroll", {7, 1});
    turn_of(*c, hero_id);
    return last_roll(*c, "Hero1 Constitution save").natural;
}

// Advantage on that save: the better of the first die and another.
void resilience_case(const std::string &item)
{
    int better = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const int one = cloud_save({}, seed), best = cloud_save({item}, seed);
        check(best >= one, item + " never lowers a save");
        better += best > one ? 1 : 0;
    }
    check(better >= 4, item + " gives Advantage on saves against the Poisoned condition");
}

void periapt_of_proof_case()
{
    const std::string periapt = "periapt_of_proof_against_poison";
    ward_case(periapt, "poison", true);
    for (const bool worn : {false, true})
    {
        bool poisoned = false;
        for (std::uint64_t seed = 1; seed <= 12; ++seed)
        {
            auto c = begin(
                {member(hero_id, veteran(), {2, 1},
                        worn ? std::vector<std::string>{periapt} : std::vector<std::string>{}),
                 foe("venomous", {1, 1})},
                seed);
            turn_of(*c, foe_id);
            check(submit(*c, "melee", hero_id), "Sting the wearer");
            poisoned = poisoned || shows(*c, hero_id, "Poisoned");
        }
        check(poisoned == !worn, "The periapt's wearer is never Poisoned");
    }
}

void gauntlets_of_dexterity_case()
{
    // The original's steps: 4 up to 6, 2 up to 13 and 1 above.
    score_case("gauntlets_of_dexterity", strong(), Ability::dexterity,
               strong().sheet().scores[Ability::dexterity] + 2);
    const int quick = nimble().sheet().scores[Ability::dexterity];
    check(quick > 13, "The nimble one has a high Dexterity");
    score_case("gauntlets_of_dexterity", nimble(), Ability::dexterity, quick + 1);
    check(armor_class_with(nimble(), {"gauntlets_of_dexterity"}) ==
              armor_class_with(nimble(), {}) + (quick % 2),
          "Armor Class follows Dexterity");
}

void gauntlets_of_fumbling_case()
{
    const int quick = nimble().sheet().scores[Ability::dexterity];
    score_case("gauntlets_of_fumbling:cursed", nimble(), Ability::dexterity, quick - 2);
    check(armor_class_with(nimble(), {"gauntlets_of_fumbling:cursed"}) ==
              armor_class_with(nimble(), {}) - 1,
          "Armor Class follows Dexterity down");
}

void gloves_of_thievery_case()
{
    const std::vector<std::string> gloves{"gloves_of_thievery"};
    check(check_with(nimble(), gloves, Ability::dexterity, "sleight_of_hand") ==
                  check_with(nimble(), {}, Ability::dexterity, "sleight_of_hand") + 5 &&
              check_with(nimble(), gloves, Ability::dexterity, "stealth") ==
                  check_with(nimble(), {}, Ability::dexterity, "stealth") &&
              worn_numbers(gloves) == worn_numbers({}),
          "The gloves add 5 to Sleight of Hand checks alone");
}

void robe_of_powerlessness_case()
{
    const std::string robe = "robe_of_powerlessness:cursed";
    score_case(robe, strong(), Ability::strength, 3);
    score_case(robe, wizard(), Ability::intelligence, 3);
}

void robe_of_vermin_case()
{
    check(casts_magic_missile(wizard(), {}) &&
              !casts_magic_missile(wizard(), {"robe_of_vermin:cursed"}),
          "The robe's wearer cannot cast a spell");
}

void ioun_stone_case(const std::string &stone, Ability ability)
{
    score_case(stone, strong(), ability, strong().sheet().scores[ability] + 2);
    const std::vector<std::string> three{"ioun_stone_of_agility", "ioun_stone_of_insight",
                                         "ioun_stone_of_intellect"};
    auto four = three;
    four.emplace_back("ioun_stone_of_leadership");
    check(!refused(three) && refused(four), "Three Ioun Stones orbit one head");
}

void boots_of_speed_case()
{
    const auto bare = worn_numbers({});
    auto fast = bare;
    fast.speed *= 2;
    check(worn_numbers({"boots_of_speed"}) == fast, "The boots double Speed");
}

// Adds its enchantment to Armor Class alone.
void helm_case()
{
    ward_case("helm_of_cold_resistance", "cold", false);
    check(worn_numbers({"helm_of_cold_resistance+2"}) == changed(worn_numbers({}), 2, 0),
          "The helm adds its bonus to Armor Class");
}

void eyes_of_charming_case()
{
    const std::vector<std::string> eyes{"eyes_of_charming"};
    auto c = begin({member(hero_id, strong(), {1, 1}, eyes), foe("person", {3, 1})});
    check(submit(*c, "charm_person_innate", foe_id) &&
              last_roll(*c, "Foe Wisdom save").against == 13 && shows(*c, foe_id, "Charmed") &&
              !unit(*c, hero_id).action,
          "The lenses charm a creature that fails a DC 13 save");
    next_turn_of(*c, hero_id);
    check(!offered(*c, "charm_person_innate"), "The lenses work once in a fight");
}

void periapt_of_health_case()
{
    resilience_case("periapt_of_health");
    Spread healed;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = begin({wounded(member(hero_id, veteran(), {1, 1}, {"periapt_of_health"}), 1),
                        foe("dummy", {8, 1})},
                       seed);
        check(submit(*c, "potion_of_healing_innate_bonus", hero_id), "Heal with the periapt");
        healed.add(unit(*c, hero_id).hit_points - 1);
        check(unit(*c, hero_id).action && !unit(*c, hero_id).bonus_action &&
                  !offered(*c, "potion_of_healing_innate_bonus"),
              "The periapt heals once, as a Bonus Action");
    }
    check(healed.fits(2, 4, 2), "The periapt heals 2d4 + 2");
}

void mirror_case()
{
    for (const bool ready : {false, true})
    {
        int turned = 0;
        for (std::uint64_t seed = 1; seed <= 12; ++seed)
        {
            auto c = begin(
                {member(hero_id, strong(), {2, 1},
                        ready ? std::vector<std::string>{"mirror"} : std::vector<std::string>{}),
                 foe("gazer", {1, 1})},
                seed);
            turn_of(*c, foe_id);
            aim_and_cast(*c, "petrifying_gaze", {2, 1});
            turned += shows(*c, hero_id, "Restrained") || shows(*c, hero_id, "Petrif") ? 1 : 0;
        }
        check((turned > 0) == !ready, "A readied mirror guards against the gaze");
    }
}

// Invisible by a Magic action, again and again; an attack ends it.
void ring_of_invisibility_case()
{
    auto c =
        begin({member(hero_id, strong(), {1, 1}, {"ring_of_invisibility"}), foe("dummy", {2, 1})});
    for (int turn = 0; turn < 2; ++turn)
    {
        check(submit(*c, "ring_of_invisibility_innate", hero_id) &&
                  shows(*c, hero_id, "Invisible") && !unit(*c, hero_id).action,
              "The ring hides its wearer");
        next_turn_of(*c, hero_id);
        check(shows(*c, hero_id, "Invisible") && submit(*c, "melee", foe_id) &&
                  !shows(*c, hero_id, "Invisible"),
              "It lasts until the wearer attacks");
        next_turn_of(*c, hero_id);
    }
}

void ring_of_blinking_case()
{
    auto c = begin({member(hero_id, strong(), {1, 1}, {"ring_of_blinking"}), foe("dummy", {2, 1})});
    check(submit(*c, "blink_innate", hero_id) && shows(*c, hero_id, "Blink") &&
              !offered(*c, "blink_innate"),
          "The ring casts Blink once");
}

void ring_of_protection_from_evil_case()
{
    for (const auto &[enemy, warded] : {std::pair{"corpse", true}, {"dummy", false}})
    {
        auto c = begin({member(hero_id, strong(), {1, 1}, {"ring_of_protection_from_evil"}),
                        foe(enemy, {2, 1})});
        turn_of(*c, foe_id);
        check(submit(*c, "melee", hero_id) && logged(*c, "(disadvantage)") == warded,
              "The ring wards against the " + std::string(enemy));
    }
}

// One prepared spell of the ring's levels each fight, without its slot.
void ring_of_wizardry_case()
{
    const auto fight = [](const std::string &ring, const Character &wearer)
    {
        return begin({member(hero_id, wearer, {1, 1}, {ring}), foe("dummy", {3, 1})});
    };
    auto c = fight("ring_of_wizardry+3", wizard());
    const auto cast = [&c](const std::string &verb)
    {
        const int before = lost(*c, foe_id);
        while (submit(*c, verb, foe_id))
        {
        }
        check(lost(*c, foe_id) > before, "Cast " + verb);
        next_turn_of(*c, hero_id);
    };
    cast("magic_missile_innate");
    check(!offered(*c, "magic_missile_innate"), "The ring works once in a fight");
    // Both slots of a first-level Wizard are left.
    cast("magic_missile");
    cast("magic_missile");
    check(!offered(*c, "magic_missile"), "The ring's spell spends no slot of the Wizard's two");
    check(!offered(*fight("ring_of_wizardry+5", wizard()), "magic_missile_innate") &&
              !offered(*fight("ring_of_wizardry+3", strong()), "magic_missile_innate") &&
              !offered(*fight("ring_of_wizardry+3", cleric()), "cure_wounds_innate"),
          "The ring holds a Wizard's spells of its own levels");
}

// The original's curses bind these as they bind its weapons.
void cursed_worn_items()
{
    constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    cursed_item(original_item(63, {0, 0, 0x8A}, 0, true), "gauntlets_of_fumbling:cursed", curse);
    cursed_item(original_item(64, {0, 0, 0x8C}, 0, true), "hat_of_stupidity:cursed", curse);
    cursed_item(original_item(65, {0, 0, 0x8D}, 0, true), "robe_of_powerlessness:cursed", curse);
    cursed_item(original_item(66, {0, 74, 0x80}, 0, true), "robe_of_vermin:cursed", curse);
    cursed_item(original_item(46, {0, 36, 0x80}, -3, true), "ring_of_vulnerability-3:cursed",
                GoldBoxGame::secret_of_the_silver_blades);
}

// What a rest gives back is the character's own: a fight fought in gear that
// raises Charisma or Wisdom leaves a state the camp accepts.
void worn_scores_and_camp()
{
    auto draft = drafted("bard");
    const auto bard = raised(draft);
    const std::vector<std::string> stones{"ioun_stone_of_leadership", "ioun_stone_of_insight"};
    auto c = begin({member(hero_id, bard, {1, 1}, stones), foe("dummy", {3, 1})});
    const auto state = unit(*c, hero_id).persistent;
    check(!shared_rules().status_effects(bard.sheet(), state).size(),
          "Camp reads the state of one who fought in Ioun Stones");
}

void worn_items()
{
    for (const auto &item : catalog::worn_items)
    {
        const auto info = shared_rules().equipment_info(item.key);
        check(info.slot == EquipmentSlot::worn && info.hands == 0,
              std::string(item.key) + " is worn and needs no hand");
    }
    run_cases("Worn items", keys_of(catalog::worn_items),
              {{"ring_of_protection", ring_of_protection_case},
               {"ring_of_fire_resistance", ring_of_fire_resistance_case},
               {"ring_of_feather_falling", ring_of_feather_falling_case},
               {"bracers", bracers_case},
               {"cloak_of_displacement", cloak_of_displacement_case},
               {"gauntlets_of_ogre_power", gauntlets_case},
               {"necklace", necklace_case},
               {"boots_of_elvenkind", boots_of_elvenkind_case},
               {"cloak_of_elvenkind", cloak_of_elvenkind_case},
               {"cloak_of_protection",
                []
                {
                    guard_case("cloak_of_protection");
                }},
               {"belt_of_protection",
                []
                {
                    guard_case("belt_of_protection");
                }},
               {"girdle_of_giant_strength", girdle_of_giant_strength_case},
               {"girdle_of_the_dwarves",
                []
                {
                    ward_case("girdle_of_the_dwarves", "poison", false);
                    resilience_case("girdle_of_the_dwarves");
                }},
               {"gauntlets_of_dexterity", gauntlets_of_dexterity_case},
               {"gauntlets_of_fumbling", gauntlets_of_fumbling_case},
               {"gloves_of_thievery", gloves_of_thievery_case},
               {"hat_of_stupidity",
                []
                {
                    score_case("hat_of_stupidity:cursed", wizard(), Ability::intelligence, 7);
                }},
               {"helm_of_cold_resistance", helm_case},
               {"robe_of_powerlessness", robe_of_powerlessness_case},
               {"robe_of_vermin", robe_of_vermin_case},
               {"ioun_stone_of_agility",
                []
                {
                    ioun_stone_case("ioun_stone_of_agility", Ability::dexterity);
                }},
               {"ioun_stone_of_insight",
                []
                {
                    ioun_stone_case("ioun_stone_of_insight", Ability::wisdom);
                }},
               {"ioun_stone_of_intellect",
                []
                {
                    ioun_stone_case("ioun_stone_of_intellect", Ability::intelligence);
                }},
               {"ioun_stone_of_leadership",
                []
                {
                    ioun_stone_case("ioun_stone_of_leadership", Ability::charisma);
                }},
               {"boots_of_speed", boots_of_speed_case},
               {"eyes_of_charming", eyes_of_charming_case},
               {"periapt_of_health", periapt_of_health_case},
               {"periapt_of_proof_against_poison", periapt_of_proof_case},
               {"mirror", mirror_case},
               {"ring_of_invisibility", ring_of_invisibility_case},
               {"ring_of_blinking", ring_of_blinking_case},
               {"ring_of_cold_resistance",
                []
                {
                    ward_case("ring_of_cold_resistance", "cold", false);
                }},
               {"ring_of_electrical_immunity",
                []
                {
                    ward_case("ring_of_electrical_immunity", "lightning", true);
                }},
               {"ring_of_protection_from_evil", ring_of_protection_from_evil_case},
               {"ring_of_vulnerability", ring_of_vulnerability_case},
               {"ring_of_wizardry", ring_of_wizardry_case}});
    cursed_worn_items();
    worn_scores_and_camp();
}

// --- Thrown gear (GEAR-1) ---------------------------------------------------------------

// The hero throws a flask at a creature, which saves with Dexterity against DC 8
// + Dexterity + Proficiency, or has it take effect in full.
std::unique_ptr<CombatSession> flask_thrown(const std::string &flask, const std::string &enemy,
                                            std::uint64_t seed)
{
    auto c = begin({member(hero_id, nimble(), {1, 1}, {}, {{flask, 2}, {"torch"}}),
                    foe(enemy, {2, 1}), foe("dummy", {6, 1}, other_id)},
                   seed);
    const auto verb = "throw_" + flask;
    check(offered(*c, verb, foe_id) && !offered(*c, verb, other_id),
          flask + " can be thrown 20 feet and no farther");
    check(submit(*c, verb, foe_id) && !unit(*c, hero_id).action &&
              last_roll(*c, "Foe Dexterity save").against ==
                  8 + modifier(nimble(), Ability::dexterity) + proficiency,
          flask + " takes the attack and calls for a Dexterity save");
    const auto left = unit(*c, hero_id).items.thrown_gear_left;
    check(std::find(left.begin(), left.end(), std::pair{flask, 1U}) != left.end(),
          flask + " is used up");
    return c;
}

void acid_case()
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        damage.add(lost(*flask_thrown("acid", "frail", seed), foe_id));
        check(lost(*flask_thrown("acid", "stout", seed), foe_id) == 0, "A save avoids the Acid");
    }
    check(damage.fits(2, 6, 0), "Acid deals 2d6");
}

void alchemists_fire_case()
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= 24; ++seed)
    {
        auto c = flask_thrown("alchemists_fire", "frail", seed);
        damage.add(lost(*c, foe_id));
        check(unit(*c, foe_id).burning, "Alchemist's Fire sets the target burning");
        const int before = lost(*c, foe_id);
        turn_of(*c, foe_id);
        const int burned = lost(*c, foe_id) - before;
        check(burned >= 1 && burned <= 4 && submit(*c, "extinguish") && !unit(*c, foe_id).burning &&
                  unit(*c, foe_id).prone,
              "It burns 1d4 at the start of its turn until it drops Prone to put it out");
        auto saved = flask_thrown("alchemists_fire", "stout", seed);
        check(lost(*saved, foe_id) == 0 && !unit(*saved, foe_id).burning, "A save avoids the fire");
    }
    check(damage.fits(1, 4, 0), "Alchemist's Fire deals 1d4");
}

void oil_case()
{
    bool burned = false;
    for (std::uint64_t seed = 1; seed <= 6; ++seed)
    {
        for (const std::string enemy : {"frail", "stout"})
        {
            auto c = flask_thrown("oil", enemy, seed);
            const bool oiled = enemy == "frail";
            check(lost(*c, foe_id) == 0 && unit(*c, foe_id).oiled == oiled,
                  "Oil covers a target that fails its save");
            for (const int extra : {5, 0})
            {
                next_turn_of(*c, hero_id);
                const auto blow = strike(*c, "torch");
                const bool hit = blow.attack.natural > 1;
                burned = burned || (hit && oiled && extra);
                check(blow.damage == (hit ? 1 + (oiled ? extra : 0) : 0) || !hit,
                      "Oil adds 5 to the next Fire damage alone");
                if (!hit)
                {
                    break;
                }
            }
        }
    }
    check(burned, "Some Torch burns the oil");
}

void thrown_gear()
{
    for (const auto &item : catalog::thrown_gear_items)
    {
        const auto info = shared_rules().equipment_info(item.key);
        check(info.slot == EquipmentSlot::carried && info.weight_hundredths == 100U,
              std::string(item.key) + " is a pound of carried gear");
    }
    run_cases("Thrown gear", keys_of(catalog::thrown_gear_items),
              {{"acid", acid_case}, {"alchemists_fire", alchemists_fire_case}, {"oil", oil_case}});
}

// --- Carried gear the conversion makes ------------------------------------------------

const Character &rogue(int level)
{
    static std::map<int, Character> made;
    const auto found = made.find(level);
    return found != made.end()
               ? found->second
               : made.emplace(level, raised(drafted("rogue", 10, 15), level)).first->second;
}

// The Rogue beside an enemy her ally threatens, so Sneak Attack applies.
std::unique_ptr<CombatSession> ambush(int level, const std::string &carried,
                                      const std::string &enemy, std::uint64_t seed)
{
    std::vector<Carried> pack;
    if (!carried.empty())
    {
        pack.push_back({carried, 2});
    }
    return begin({member(hero_id, rogue(level), {1, 1}, {"dagger"}, pack),
                  foe(enemy, {2, 1}),
                  {other_id, "dummy", "Ally", Side::party, {3, 1}}},
                 seed);
}

// Cunning Strike's Poison (Rogue 5) needs the kit, and does not use it up.
void poisoners_kit_case()
{
    check(!offered(*ambush(5, "", "frail", 1), "melee_poison") &&
              !offered(*ambush(4, "poisoners_kit", "frail", 1), "melee_poison"),
          "Poison takes a Rogue of level 5 and the kit");
    bool poisoned = false;
    for (std::uint64_t seed = 1; seed <= 6; ++seed)
    {
        for (const std::string enemy : {"frail", "stout"})
        {
            auto c = ambush(5, "poisoners_kit", enemy, seed);
            check(submit(*c, "melee_poison", foe_id), "A Rogue with the kit poisons");
            const bool hit = lost(*c, foe_id) > 0;
            poisoned = poisoned || hit;
            check(shows(*c, foe_id, "Poisoned") == (hit && enemy == "frail"),
                  "The target is Poisoned unless it makes its Constitution save");
            check(!hit || last_roll(*c, "Foe Constitution save").against ==
                              8 + modifier(rogue(5), Ability::dexterity) + 3,
                  "The save's DC is 8 + Dexterity + Proficiency");
            next_turn_of(*c, hero_id);
            check(offered(*c, "melee_poison"), "The kit stays");
        }
    }
    check(poisoned, "Some attack hits");
}

// A Bonus Action coats the weapon; its next hit adds 1d4 Poison damage.
void basic_poison_case()
{
    check(!offered(*ambush(1, "", "dummy", 1), "coat_weapon"), "No coat without a vial");
    Spread poison;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        auto c = ambush(1, "basic_poison", "dummy", seed);
        check(submit(*c, "coat_weapon") && !unit(*c, hero_id).bonus_action &&
                  uses_left(*c, hero_id) == 1,
              "Coating takes a Bonus Action and a vial");
        const auto blow = strike(*c, "melee");
        const auto log = c->snapshot().log();
        const auto line = std::find_if(log.begin(), log.end(),
                                       [](const auto &text)
                                       {
                                           return text.find("Poison damage from Basic Poison") !=
                                                  std::string::npos;
                                       });
        check((line != log.end()) == (blow.damage > 0), "The next hit adds the poison");
        if (line != log.end())
        {
            const auto digit = line->find_first_of("0123456789");
            poison.add(std::stoi(line->substr(digit)));
        }
    }
    check(poison.fits(1, 4, 0), "Basic Poison deals 1d4");
}

// A Rogue's attempts at a DC 15 lock with an item in the pack.
std::vector<DoorAttempt> lock_attempts(Camp &camp, unsigned count)
{
    std::vector<DoorAttempt> attempts;
    for (unsigned n = 0; n < count; ++n)
    {
        for (const auto &attempt : camp.party.try_door(DoorMethod::pick, 15))
        {
            attempts.push_back(attempt);
        }
    }
    return attempts;
}

// LOCK-1: twice as many faces of the d20 pick a lock; the tools stay.
void thieves_tools_case()
{
    Camp bare(rogue(1)), equipped(rogue(1));
    const auto tools = equipped.collect(original_item(authored_item::thieves_tools));
    const auto winning_faces = [](const DoorAttempt &attempt)
    {
        const int bonus = attempt.roll.total - attempt.roll.die;
        return std::clamp(21 - (attempt.difficulty - bonus), 0, 20);
    };
    const auto plain = lock_attempts(bare, 1).at(0), with = lock_attempts(equipped, 1).at(0);
    check(!plain.thieves_tools && plain.difficulty == 15 && with.thieves_tools &&
              winning_faces(with) == std::min(20, 2 * winning_faces(plain)) &&
              equipped.holds(tools),
          "Thieves' Tools double the faces that pick a lock");
}

// SECRET-1: Advantage on the check, and each Pick uses up a set.
void magic_lock_picks_case()
{
    Camp camp(rogue(1));
    const auto picks = camp.collect(original_item(authored_item::magic_lock_picks));
    const std::array<std::string, 1> gear{"magic_lock_picks"};
    check(shared_rules()
                  .ability_check(rogue(1).sheet(), gear, Ability::dexterity, "sleight_of_hand")
                  .advantage &&
              !shared_rules()
                   .ability_check(rogue(1).sheet(), gear, Ability::dexterity, "acrobatics")
                   .advantage,
          "The picks give Advantage on Sleight of Hand alone");
    check(lock_attempts(camp, 1).at(0).magic_lock_picks && !camp.holds(picks) &&
              !lock_attempts(camp, 1).at(0).magic_lock_picks,
          "One Pick uses up a set");
}

// SECRET-1: +1 to checks, Initiative and saves from the pack; a second adds
// nothing.
void stone_of_good_luck_case()
{
    Camp camp(strong());
    const auto numbers = [&camp]
    {
        return std::array<int, 4>{
            *camp.party.saving_throw_bonus(camp.id, Ability::wisdom),
            camp.party.ability_check(camp.id, Ability::strength, "athletics").total,
            srd5::initiative_bonus(camp.party.profile(camp.id)),
            camp.party.profile(camp.id).armor_class};
    };
    const auto before = numbers();
    for (int stone = 0; stone < 2; ++stone)
    {
        (void)camp.collect(original_item(authored_item::stone_of_good_luck));
        check(numbers() ==
                  std::array<int, 4>{before[0] + 1, before[1] + 1, before[2] + 1, before[3]},
              "A carried Stone of Good Luck adds 1 to checks and saves, once");
    }
}

// --- The games the SRD rules can play ---------------------------------------------------

constexpr std::array srd_games{GoldBoxGame::pool_of_radiance,
                               GoldBoxGame::curse_of_the_azure_bonds,
                               GoldBoxGame::gateway_to_the_savage_frontier,
                               GoldBoxGame::secret_of_the_silver_blades,
                               GoldBoxGame::champions_of_krynn,
                               GoldBoxGame::death_knights_of_krynn,
                               GoldBoxGame::pools_of_darkness,
                               GoldBoxGame::treasures_of_the_savage_frontier};

bool shares_pool_numbers(GoldBoxGame game)
{
    return game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier;
}

// The item types of a magic-user's and a cleric's scroll.
unsigned scroll_type(GoldBoxGame game, bool from_cleric)
{
    return (shares_pool_numbers(game) ? 61U : 39U) + (from_cleric ? 1U : 0U);
}

// --- Scrolls and Magic Ink (MAGIC-6) --------------------------------------------------

// The original's 56 spells by number (spellNames in its gdconsts.pas) and the
// SRD 5.2.1 spell, or stand-in, the user chose for each (MAGIC-6), at the level
// it is cast. A magic-user's scroll holds 9 to 21, 29 to 35 and 45 to 55, a
// cleric's the others.
struct ScrollCase
{
    std::string_view spell;
    int level;
};

constexpr std::array<ScrollCase, 56> scroll_cases{{{"bless", 1},
                                                   {"bane", 1},
                                                   {"cure_wounds", 1},
                                                   {"inflict_wounds", 1},
                                                   {"detect_magic", 1},
                                                   {"protection_from_evil_and_good", 1},
                                                   {"protection_from_evil_and_good", 1},
                                                   {"protection_from_energy", 3},
                                                   {"burning_hands", 1},
                                                   {"charm_person", 1},
                                                   {"detect_magic", 1},
                                                   {"enlarge_reduce", 2},
                                                   {"enlarge_reduce", 2},
                                                   {"friends", 1},
                                                   {"magic_missile", 1},
                                                   {"protection_from_evil_and_good", 1},
                                                   {"protection_from_evil_and_good", 1},
                                                   {"read_magic", 1},
                                                   {"shield", 1},
                                                   {"shocking_grasp", 1},
                                                   {"sleep", 1},
                                                   {"find_traps", 2},
                                                   {"hold_person", 2},
                                                   {"protection_from_energy", 3},
                                                   {"silence", 2},
                                                   {"protection_from_poison", 2},
                                                   {"snake_charm", 2},
                                                   {"spiritual_weapon", 2},
                                                   {"see_invisibility", 2},
                                                   {"invisibility", 2},
                                                   {"knock", 2},
                                                   {"mirror_image", 2},
                                                   {"ray_of_enfeeblement", 2},
                                                   {"stinking_cloud", 3},
                                                   {"enhance_ability", 2},
                                                   {"animate_dead", 3},
                                                   {"lesser_restoration", 2},
                                                   {"blindness", 2},
                                                   {"lesser_restoration", 2},
                                                   {"contagion", 5},
                                                   {"dispel_magic", 3},
                                                   {"bless", 1},
                                                   {"remove_curse", 3},
                                                   {"bestow_curse", 3},
                                                   {"blink", 3},
                                                   {"dispel_magic", 3},
                                                   {"fireball", 3},
                                                   {"haste", 3},
                                                   {"hold_person", 2},
                                                   {"invisibility@3", 3},
                                                   {"lightning_bolt", 3},
                                                   {"magic_circle", 3},
                                                   {"magic_circle", 3},
                                                   {"protection_from_normal_missiles", 3},
                                                   {"slow", 3},
                                                   {"greater_restoration", 5}}};

// What the later games' own numbers name, from each one's spellNames, where they
// differ from the 56 above or go on after them: spells of the fourth level and
// up as the SRD spell of the same name, or the nearest in what it does. A spell
// at a higher level than its own is cast from a scroll of that level: a Cure
// Critical Wounds as a fifth-level Cure Wounds, a Mass Charm as an eighth-level
// Charm Monster. No spell: the SRD has none like it.
struct LaterSpell
{
    unsigned number;
    std::string_view spell;
    int level{};
    bool divine{};
};

constexpr std::string_view no_spell = "";

// Numbered alike from Curse of the Azure Bonds on, but for the lists below.
constexpr std::array curse_spells{
    LaterSpell{58, "cure_wounds@3", 3, true},      // Cure Serious Wounds
    LaterSpell{66, "inflict_wounds@3", 3, true},   // Cause Serious Wounds
    LaterSpell{67, "lesser_restoration", 2, true}, // Neutralize Poison
    LaterSpell{68, no_spell},                      // Poison
    LaterSpell{69, "magic_circle", 3, true},
    LaterSpell{70, no_spell},                    // Sticks to Snakes
    LaterSpell{71, "cure_wounds@5", 5, true},    // Cure Critical Wounds
    LaterSpell{72, "inflict_wounds@5", 5, true}, // Cause Critical Wounds
    LaterSpell{73, "dispel_evil_and_good", 5, true},
    LaterSpell{74, "flame_strike", 5, true},
    LaterSpell{75, "raise_dead", 5, true},
    LaterSpell{76, no_spell}, // Slay Living
    LaterSpell{77, "detect_magic", 1, true},
    LaterSpell{78, "entangle", 1, true},
    LaterSpell{79, "faerie_fire", 1, true},
    LaterSpell{80, no_spell}, // Invisibility to Animals
    LaterSpell{81, "charm_monster", 4},
    LaterSpell{82, "confusion", 4},
    LaterSpell{83, "dimension_door", 4},
    LaterSpell{84, "fear", 3},
    LaterSpell{85, "fire_shield", 4},
    LaterSpell{86, no_spell}, // Fumble
    LaterSpell{87, "ice_storm", 4},
    LaterSpell{88, "globe_of_invulnerability", 6}, // Minor Globe of Invulnerability
    LaterSpell{89, "remove_curse", 3},
    LaterSpell{90, "animate_dead", 3},
    LaterSpell{91, "cloudkill", 5},
    LaterSpell{92, "cone_of_cold", 5},
    LaterSpell{93, "befuddlement", 8}, // Feeblemind
    LaterSpell{94, "hold_monster", 5},
    LaterSpell{100, "bestow_curse", 3},
};

// The gods' gifts of the Krynn games.
constexpr std::array krynn_spells{
    LaterSpell{101, "magic_circle", 3, true}, LaterSpell{102, "silence", 2, true},
    LaterSpell{103, "detect_magic", 1, true}, LaterSpell{104, "remove_curse", 3, true},
    LaterSpell{105, "bless", 1, true},        LaterSpell{106, "charm_person", 1},
    LaterSpell{107, "burning_hands", 1},
};

constexpr std::array secret_spells{
    LaterSpell{36, "heal", 6, true},
    LaterSpell{56, "harm", 6, true},
    LaterSpell{90, "barkskin", 2, true},
    LaterSpell{96, "charm_person", 1, true}, // Charm Person or Mammal
    LaterSpell{98, "cure_wounds", 1, true},
    LaterSpell{110, "circle_of_death", 6}, // Death Spell
    LaterSpell{111, "disintegrate", 6},
    LaterSpell{112, "globe_of_invulnerability", 6},
    LaterSpell{113, "greater_restoration", 5}, // Stone to Flesh
    LaterSpell{114, "flesh_to_stone", 6},
    LaterSpell{115, "delayed_blast_fireball", 7},
    LaterSpell{116, "invisibility@7", 7}, // Mass Invisibility
    LaterSpell{117, "power_word_stun", 8},
};

// Pools of Darkness and Treasures of the Savage Frontier add these to Secret's.
constexpr std::array darkness_spells{
    LaterSpell{101, "blade_barrier", 6, true},
    LaterSpell{102, "greater_restoration", 5, true}, // Restoration
    LaterSpell{103, no_spell},                       // Energy Drain
    LaterSpell{104, no_spell},                       // Destruction
    LaterSpell{105, "resurrection", 7, true},
    LaterSpell{106, "lesser_restoration", 2, true},     // Cure Disease
    LaterSpell{107, "lesser_restoration", 2, true},     // Neutralize Poison
    LaterSpell{108, no_spell},                          // Hold Animal
    LaterSpell{109, "protection_from_energy", 3, true}, // Protection from Fire
    LaterSpell{118, no_spell},                          // Fire Touch
    LaterSpell{119, no_spell},                          // Iron Skin
    LaterSpell{120, "charm_monster@8", 8},              // Mass Charm
    LaterSpell{121, "irresistible_dance", 6},
    LaterSpell{122, "mind_blank", 8},
    LaterSpell{123, "blindness@8", 8}, // Power Word Blind
    LaterSpell{124, no_spell},         // Meteor Swarm
    LaterSpell{125, no_spell},         // Power Word Kill
    LaterSpell{126, no_spell},         // Monster Summoning
};

constexpr std::array death_knights_spells{
    LaterSpell{2, "barkskin", 2, true},
    LaterSpell{4, "charm_person", 1, true}, // Charm Person or Mammal
    LaterSpell{7, "resurrection", 7, true},
    LaterSpell{17, "greater_restoration", 5, true}, // Restoration
    LaterSpell{36, no_spell},
    LaterSpell{40, "harm", 6, true},
    LaterSpell{53, "heal", 6, true},
    LaterSpell{56, "circle_of_death", 6}, // Death Spell
    LaterSpell{60, "disintegrate", 6},
    LaterSpell{63, "globe_of_invulnerability", 6},
    LaterSpell{66, "greater_restoration", 5}, // Stone to Flesh
    LaterSpell{72, "flesh_to_stone", 6},
    LaterSpell{90, no_spell}, // Iron Skin
    LaterSpell{98, no_spell}, // Fire Touch
    LaterSpell{108, "delayed_blast_fireball", 7},
    LaterSpell{109, "invisibility@7", 7}, // Mass Invisibility
    LaterSpell{110, "power_word_stun", 8},
    LaterSpell{111, "charm_monster@8", 8}, // Mass Charm
    LaterSpell{112, "mind_blank", 8},
    LaterSpell{113, "irresistible_dance", 6},
    LaterSpell{114, "blindness@8", 8}, // Power Word Blind
};

bool divine(std::size_t number)
{
    return number <= 8 || (number >= 22 && number <= 28) || (number >= 36 && number <= 44) ||
           number == 56;
}

// The spell a game's number names on a scroll; no spell for a number without one.
LaterSpell scroll_spell(GoldBoxGame game, unsigned number)
{
    // Each game's own list before the ones it shares.
    std::vector<std::span<const LaterSpell>> lists;
    switch (game)
    {
    case GoldBoxGame::champions_of_krynn:
        lists = {krynn_spells, curse_spells};
        break;
    case GoldBoxGame::death_knights_of_krynn:
        lists = {death_knights_spells, krynn_spells, curse_spells};
        break;
    case GoldBoxGame::secret_of_the_silver_blades:
        lists = {secret_spells, curse_spells};
        break;
    case GoldBoxGame::pools_of_darkness:
    case GoldBoxGame::treasures_of_the_savage_frontier:
        lists = {darkness_spells, secret_spells, curse_spells};
        break;
    case GoldBoxGame::curse_of_the_azure_bonds:
    case GoldBoxGame::gateway_to_the_savage_frontier:
        lists = {curse_spells};
        break;
    default:
        break;
    }
    for (const auto list : lists)
    {
        const auto named = std::ranges::find(list, number, &LaterSpell::number);
        if (named != list.end())
        {
            return *named;
        }
    }
    if (number == 0 || number > scroll_cases.size())
    {
        return {number, no_spell};
    }
    const auto &shared = scroll_cases[number - 1];
    return {number, shared.spell, shared.level, divine(number)};
}

std::string scroll_key(const std::string &spells, bool from_cleric)
{
    return (from_cleric ? "scroll:divine:" : "scroll:arcane:") + spells;
}

// Who a scroll's spell is read on, in reading_fight()'s places.
enum class Reads
{
    self,
    enemy,
    area
};

// A spell read in a fight: its command, the damage it deals (no dice: none), the
// save the enemy makes, and what its target then shows or the log then says.
struct FightReading
{
    std::string verb;
    Reads target{};
    std::string save, shown, said;
    int dice{}, sides{}, bonus{};
};

const std::map<std::string, FightReading> &fight_readings()
{
    static const std::map<std::string, FightReading> readings{
        {"bless", {"bless_scroll", Reads::self, "", "", "Hero1 gains Bless"}},
        {"bane", {"bane_scroll", Reads::enemy, "Charisma", "", "Foe is weakened by Bane"}},
        {"inflict_wounds",
         {"inflict_wounds_scroll", Reads::enemy, "Constitution", "", "Necrotic damage", 2, 10}},
        {"protection_from_evil_and_good",
         {"protection_from_evil_and_good_scroll", Reads::self, "", "",
          "Hero1 gains Protection from Evil and Good"}},
        // The reader chooses the damage type: the original's Resist Fire and
        // Resist Cold both leave it open.
        {"protection_from_energy",
         {"protection_from_energy_fire_scroll", Reads::self, "", "Protection from Energy",
          "Hero1 gains Resistance to Fire damage"}},
        {"burning_hands",
         {"burning_hands_scroll", Reads::area, "Dexterity", "", "Fire damage", 3, 6}},
        {"charm_person", {"charm_person_scroll", Reads::enemy, "Wisdom", "Charmed", ""}},
        {"enlarge_reduce", {"reduce_scroll", Reads::enemy, "Constitution", "Reduced", ""}},
        {"magic_missile", {"magic_missile_scroll", Reads::enemy, "", "", "force damage", 3, 4, 3}},
        {"shocking_grasp",
         {"shocking_grasp_scroll", Reads::enemy, "", "", "cannot make Opportunity Attacks", 1, 8}},
        {"sleep", {"sleep_scroll", Reads::area, "Wisdom", "Incapacitated", ""}},
        {"hold_person", {"hold_person_scroll", Reads::enemy, "Wisdom", "Paralyzed", ""}},
        {"silence", {"silence_scroll", Reads::area, "", "", "Hero1 casts Silence"}},
        {"protection_from_poison",
         {"protection_from_poison_scroll", Reads::self, "", "",
          "Hero1 gains Protection from Poison"}},
        {"spiritual_weapon",
         {"spiritual_weapon_scroll", Reads::enemy, "", "", "Hero1 -> Foe", 1, 8,
          modifier(cleric(), Ability::wisdom)}},
        {"see_invisibility",
         {"see_invisibility_scroll", Reads::self, "", "", "Hero1 gains See Invisibility"}},
        {"invisibility", {"invisibility_scroll", Reads::self, "", "Invisible", ""}},
        {"invisibility@3", {"invisibility_scroll_3", Reads::self, "", "Invisible", ""}},
        {"mirror_image", {"mirror_image_scroll", Reads::self, "", "Mirror Image", ""}},
        {"ray_of_enfeeblement",
         {"ray_of_enfeeblement_scroll", Reads::enemy, "Constitution", "Enfeebled", ""}},
        {"stinking_cloud",
         {"stinking_cloud_scroll", Reads::area, "", "", "Hero1 casts Stinking Cloud"}},
        {"enhance_ability",
         {"enhance_ability_scroll", Reads::self, "", "Enhance Ability (Strength)", ""}},
        {"blindness", {"blindness_scroll", Reads::enemy, "Constitution", "Blinded", ""}},
        {"contagion",
         {"contagion_strength_scroll", Reads::enemy, "Constitution", "Poisoned (Contagion)",
          "Necrotic damage", 11, 8}},
        {"dispel_magic", {"dispel_magic_scroll", Reads::area, "", "", "Hero1 casts Dispel Magic"}},
        {"bestow_curse", {"bestow_curse_wisdom_scroll", Reads::enemy, "Wisdom", "Cursed", ""}},
        {"blink", {"blink_scroll", Reads::self, "", "Blink", ""}},
        {"fireball", {"fireball_scroll", Reads::area, "Dexterity", "", "Fire damage", 8, 6}},
        {"haste", {"haste_scroll", Reads::self, "", "Haste", ""}},
        {"lightning_bolt",
         {"lightning_bolt_scroll", Reads::area, "Dexterity", "", "Lightning damage", 8, 6}},
        {"magic_circle",
         {"magic_circle_undead_scroll", Reads::area, "", "",
          "Hero1 begins a Magic Circle against Undead"}},
        {"protection_from_normal_missiles",
         {"protection_from_normal_missiles_scroll", Reads::self, "",
          "Protection From Normal Missiles", ""}},
        {"slow", {"slow_scroll", Reads::area, "Wisdom", "Slow", ""}},
        // The later games'. Inflict Wounds gains 1d10 for each level above its
        // first.
        {"inflict_wounds@3",
         {"inflict_wounds_scroll_3", Reads::enemy, "Constitution", "", "Necrotic damage", 4, 10}},
        {"inflict_wounds@5",
         {"inflict_wounds_scroll_5", Reads::enemy, "Constitution", "", "Necrotic damage", 6, 10}},
        {"dispel_evil_and_good",
         {"dispel_evil_and_good_scroll", Reads::self, "", "", "Hero1 gains Dispel Evil and Good"}},
        // 5d6 Fire and 5d6 Radiant.
        {"flame_strike",
         {"flame_strike_scroll", Reads::area, "Dexterity", "", "Radiant damage", 10, 6}},
        {"entangle", {"entangle_scroll", Reads::area, "Strength", "Restrained", ""}},
        {"faerie_fire", {"faerie_fire_scroll", Reads::area, "Dexterity", "Faerie Fire", ""}},
        {"charm_monster", {"charm_monster_scroll", Reads::enemy, "Wisdom", "Charmed", ""}},
        {"charm_monster@8", {"charm_monster_scroll_8", Reads::enemy, "Wisdom", "Charmed", ""}},
        {"confusion", {"confusion_scroll", Reads::area, "Wisdom", "Confused", ""}},
        {"fear", {"fear_scroll", Reads::area, "Wisdom", "Frightened", ""}},
        {"fire_shield", {"fire_shield_warm_scroll", Reads::self, "", "Fire Shield", ""}},
        {"globe_of_invulnerability",
         {"globe_of_invulnerability_scroll", Reads::self, "", "Concentrating",
          "globe rises around Hero1"}},
        {"cone_of_cold",
         {"cone_of_cold_scroll", Reads::area, "Constitution", "", "Cold damage", 8, 8}},
        {"befuddlement",
         {"befuddlement_scroll", Reads::enemy, "Intelligence", "Befuddled", "Psychic damage", 10,
          12}},
        {"hold_monster", {"hold_monster_scroll", Reads::enemy, "Wisdom", "Paralyzed", ""}},
        {"barkskin", {"barkskin_scroll", Reads::self, "", "Barkskin", ""}},
        {"blade_barrier",
         {"blade_barrier_vertical_scroll", Reads::area, "Dexterity", "", "Force damage", 6, 10}},
        {"circle_of_death",
         {"circle_of_death_scroll", Reads::area, "Constitution", "", "Necrotic damage", 8, 8}},
        {"disintegrate",
         {"disintegrate_scroll", Reads::enemy, "Dexterity", "", "Force damage", 10, 6, 40}},
        {"flesh_to_stone",
         {"flesh_to_stone_scroll", Reads::enemy, "Constitution", "Restrained", ""}},
        {"invisibility@7", {"invisibility_scroll_7", Reads::self, "", "Invisible", ""}},
        {"irresistible_dance",
         {"irresistible_dance_scroll", Reads::enemy, "Wisdom", "Charmed", ""}},
        {"mind_blank", {"mind_blank_scroll", Reads::self, "", "Mind Blank", ""}},
        {"blindness@8", {"blindness_scroll_8", Reads::enemy, "Constitution", "Blinded", ""}}};
    return readings;
}

// The reader with a scroll, next to an enemy.
std::unique_ptr<CombatSession> reading_fight(const Character &reader, const std::string &scroll,
                                             const std::string &enemy, std::uint64_t seed = 5)
{
    return begin({member(hero_id, reader, {1, 1}, {}, {{scroll}}), foe(enemy, {2, 1})}, seed);
}

// Reads a spell, aiming each of its missiles and choosing its creatures alike.
void read_spell(CombatSession &c, const std::string &verb, Reads target)
{
    if (target == Reads::area)
    {
        aim_and_cast(c, verb, {2, 1});
        return;
    }
    const auto chosen = target == Reads::self ? hero_id : foe_id;
    check(submit(c, verb, chosen), "Read " + verb);
    while (submit(c, "spell_cast") || submit(c, verb, chosen))
    {
    }
}

// The SRD's scroll DC: 13 for a spell of level 1 or 2, 15 for 3 or 4, 17 for 5
// or 6, 18 for 7 or 8.
int scroll_difficulty(int level)
{
    return level <= 2 ? 13 : level <= 4 ? 15 : level <= 6 ? 17 : 18;
}

// Read in a fight, a scroll's spell has its effect at the scroll's DC, takes the
// action and is gone from the scroll.
void read_in_a_fight(const std::string &scroll, const Character &reader, int level,
                     const FightReading &e)
{
    Spread damage;
    for (std::uint64_t seed = 1; seed <= (e.dice ? 30U : 2U); ++seed)
    {
        auto c = reading_fight(reader, scroll, "frail", seed);
        read_spell(*c, e.verb, e.target);
        // These two are cast with a Bonus Action.
        const auto reading = unit(*c, hero_id);
        const bool bonus_action =
            e.verb == "spiritual_weapon_scroll" || e.verb == "barkskin_scroll";
        check(uses_left(*c, hero_id) == 0 && !offered(*c, e.verb) &&
                  reading.action == bonus_action && reading.bonus_action != bonus_action,
              scroll + " is erased by the action that reads it");
        const bool attack = logged(*c, "Hero1 -> Foe");
        const auto roll = attack ? last_roll(*c, "Hero1 -> Foe") : Roll{};
        const bool plain = !attack || (roll.natural > 1 && roll.natural < 20);
        check(!attack || roll.bonus == scroll_difficulty(level) - 8,
              scroll + "'s attack bonus is its DC less 8");
        check(!plain || e.said.empty() || logged(*c, e.said), scroll + " says " + e.said);
        check(e.shown.empty() || shows(*c, e.target == Reads::self ? hero_id : foe_id, e.shown),
              scroll + " leaves its target " + e.shown);
        check(e.save.empty() ||
                  last_roll(*c, "Foe " + e.save + " save").against == scroll_difficulty(level),
              scroll + "'s save has the scroll's DC");
        check(e.dice || lost(*c, foe_id) == 0, scroll + " deals no damage");
        if (plain)
        {
            damage.add(lost(*c, foe_id));
        }
        if (!e.save.empty() && !e.dice)
        {
            auto resisted = reading_fight(reader, scroll, "stout", seed);
            read_spell(*resisted, e.verb, e.target);
            check(!shows(*resisted, foe_id, e.shown.empty() ? "Bane" : e.shown),
                  "A save avoids " + scroll);
        }
    }
    check(!e.dice || damage.averages(e.dice, e.sides, e.bonus),
          scroll + " deals " + std::to_string(damage.least) + " to " + std::to_string(damage.most));
    check(!offered(*reading_fight(veteran(), scroll, "frail"), e.verb) &&
              !offered(*reading_fight(&reader == &wizard() ? cleric() : wizard(), scroll, "frail"),
                       e.verb),
          "Neither a Fighter nor the other kind of caster reads " + scroll);
    check(!offered(*reading_fight(reader, scroll + ":unidentified", "frail"), e.verb),
          scroll + " must be identified first");
}

// An ally of many Hit Points beside the reader, with one left.
Participant dying_ally()
{
    auto ally = wounded({hero_id, "frail", "Ally", Side::party, {1, 2}}, 1);
    ally.id = other_id;
    return ally;
}

// Cures, read where there is something to cure: Cure Wounds heals 2d8, and 2d8
// more for each level above its first.
void cure_wounds_scroll(int level)
{
    const std::string at_level = level > 1 ? "@" + std::to_string(level) : "",
                      verb = "cure_wounds_scroll" + (level > 1 ? "_" + std::to_string(level) : "");
    const auto patient = dying_ally();
    Spread healed;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = begin(
            {member(hero_id, cleric(), {1, 1}, {}, {{"scroll:divine:cure_wounds" + at_level}}),
             patient, foe("dummy", {40, 5})},
            seed);
        const int before = unit(*c, other_id).hit_points;
        check(submit(*c, verb, other_id), "Read Cure Wounds" + at_level);
        healed.add(unit(*c, other_id).hit_points - before);
        check(uses_left(*c, hero_id) == 0, "Cure Wounds is erased");
    }
    check(healed.averages(2 * level, 8, modifier(cleric(), Ability::wisdom)),
          "Cure Wounds" + at_level + " heals " + std::to_string(2 * level) + "d8");
}

void heal_scroll()
{
    auto c = begin({member(hero_id, cleric(), {1, 1}, {}, {{"scroll:divine:heal"}}), dying_ally(),
                    foe("dummy", {40, 5})});
    check(submit(*c, "heal_scroll", other_id) && unit(*c, other_id).hit_points == 71 &&
              uses_left(*c, hero_id) == 0,
          "Heal restores 70 Hit Points");
}

// Harm deals 14d6 Necrotic damage and lowers the maximum by as much.
void harm_scroll()
{
    Spread harm;
    for (std::uint64_t seed = 1; seed <= 30; ++seed)
    {
        auto c = reading_fight(cleric(), "scroll:divine:harm", "frail", seed);
        read_spell(*c, "harm_scroll", Reads::enemy);
        const auto harmed = unit(*c, foe_id);
        check(harmed.hit_points == harmed.max_hit_points && uses_left(*c, hero_id) == 0 &&
                  last_roll(*c, "Foe Constitution save").against == scroll_difficulty(6),
              "Harm lowers the Hit Point maximum by its damage");
        harm.add(1000 - harmed.hit_points);
    }
    check(harm.averages(14, 6, 0), "Harm deals 14d6");
}

void power_word_stun_scroll()
{
    for (const auto &[enemy, stunned] : {std::pair{"giant-snake", true}, {"frail", false}})
    {
        auto c = reading_fight(wizard(), "scroll:arcane:power_word_stun", enemy);
        read_spell(*c, "power_word_stun_scroll", Reads::enemy);
        check(shows(*c, foe_id, "Stunned") == stunned && uses_left(*c, hero_id) == 0,
              "Power Word Stun stuns a creature of 150 Hit Points or fewer");
    }
}

// Ice Storm: 2d10 Bludgeoning and 4d6 Cold damage, a Dexterity save for half.
void ice_storm_scroll()
{
    Spread hail, cold;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = reading_fight(wizard(), "scroll:arcane:ice_storm", "frail", seed);
        read_spell(*c, "ice_storm_scroll", Reads::area);
        check(last_roll(*c, "Foe Dexterity save").against == scroll_difficulty(4) &&
                  uses_left(*c, hero_id) == 0,
              "Ice Storm's save has the scroll's DC");
        for (const auto &line : c->snapshot().log())
        {
            constexpr std::string_view start = "Foe takes ";
            if (line.starts_with(start))
            {
                (line.find("Cold") != std::string::npos ? cold : hail)
                    .add(std::stoi(line.substr(start.size())));
            }
        }
    }
    check(hail.averages(2, 10, 0) && cold.averages(4, 6, 0), "Ice Storm's hail and cold");
}

// Cloudkill's fog: 5d8 Poison damage, a Constitution save for half.
void cloudkill_scroll()
{
    Spread fog;
    for (std::uint64_t seed = 1; seed <= 30; ++seed)
    {
        auto c = begin({member(hero_id, wizard(), {1, 1}, {}, {{"scroll:arcane:cloudkill"}}),
                        foe("frail", {15, 1})},
                       seed);
        aim_and_cast(*c, "cloudkill_scroll", {15, 1});
        fog.add(lost(*c, foe_id));
        check(last_roll(*c, "Foe Constitution save").against == scroll_difficulty(5) &&
                  uses_left(*c, hero_id) == 0,
              "Cloudkill's save has the scroll's DC");
    }
    check(fog.averages(5, 8, 0), "Cloudkill's fog deals 5d8");
}

// Delayed Blast Fireball's bead waits until the spell ends, for 12d6 Fire damage
// and 1d6 more for each turn of the reader's it waited.
void delayed_blast_scroll()
{
    Spread blast;
    for (std::uint64_t seed = 1; seed <= 30; ++seed)
    {
        auto c = begin(
            {member(hero_id, wizard(), {1, 1}, {}, {{"scroll:arcane:delayed_blast_fireball"}}),
             foe("frail", {20, 1})},
            seed);
        aim_and_cast(*c, "delayed_blast_fireball_scroll", {20, 1});
        check(lost(*c, foe_id) == 0 && uses_left(*c, hero_id) == 0, "The bead waits");
        next_turn_of(*c, hero_id);
        check(submit(*c, "detonate"), "End the spell");
        blast.add(lost(*c, foe_id));
    }
    check(blast.averages(13, 6, 0), "The bead bursts for 13d6 after a turn");
}

void dimension_door_scroll()
{
    auto c = begin({member(hero_id, wizard(), {1, 1}, {}, {{"scroll:arcane:dimension_door"}}),
                    foe("dummy", {2, 1})});
    aim_and_cast(*c, "dimension_door_scroll", {50, 4});
    check(unit(*c, hero_id).cell == (Cell{50, 4}) && uses_left(*c, hero_id) == 0,
          "Dimension Door takes the reader across the field");
}

// Raise Dead returns the dead with 1 Hit Point, Resurrection with all of them;
// a scroll asks for no offering.
void raising_scroll(std::uint8_t number, GoldBoxGame game, const std::string &spell, bool whole)
{
    Camp camp(cleric(), game);
    const auto fallen = camp.party.add_pc(strong());
    auto state = camp.party.checkpoint();
    const auto dead = std::ranges::find(state.roster, fallen, &PartyMember::id);
    const int full = dead->vitals.hit_points;
    test::set_condition(camp.party.rule_module(), *dead, 0, true,
                        [](catalog::EffectState &effects)
                        {
                            catalog::apply_spell_benefit(effects, {.scope = 9, .actor = 99}, "Foe",
                                                         catalog::EffectKind::deceased, 0);
                        });
    camp.party.restore(std::move(state));
    const auto scroll = camp.collect(original_item(scroll_type(game, true), {number, 0, 0}));
    check(camp.definition(scroll) == "scroll:divine:" + spell &&
              camp.party.read_scroll(camp.id, scroll, fallen, "0:" + spell).worked &&
              !camp.holds(scroll),
          spell + " is read in camp");
    const auto &risen = camp.party.member(fallen).vitals;
    check(!risen.dead && risen.hit_points == (whole ? full : 1), spell + " brings the dead back");
}

// A scroll that harms an ally and then ends the harm, each spell erased as it is
// read.
void cure_after_harm(const std::string &spells, const std::string &harm, const std::string &cure,
                     const std::string &harmed)
{
    const auto scroll = scroll_key(spells, true);
    auto c = begin({member(hero_id, cleric(), {1, 1}, {}, {{scroll}}),
                    {other_id, "frail", "Ally", Side::party, {2, 1}},
                    foe("dummy", {40, 5})});
    check(!offered(*c, cure), scroll + " cures nothing yet");
    check(submit(*c, harm, other_id) && shows(*c, other_id, harmed) &&
              uses_left(*c, hero_id) == 0b10,
          scroll + " loses its first spell alone");
    next_turn_of(*c, hero_id);
    check(submit(*c, cure, other_id) && !shows(*c, other_id, harmed) && uses_left(*c, hero_id) == 0,
          cure + " ends " + harmed);
}

void snake_charm_scroll()
{
    for (const std::string enemy : {"giant-snake", "frail"})
    {
        auto c = reading_fight(cleric(), "scroll:divine:snake_charm", enemy);
        const bool snake = enemy == "giant-snake";
        check(submit(*c, "snake_charm_scroll", hero_id) == snake &&
                  logged(*c, "Foe is charmed by Snake Charm") == snake &&
                  shows(*c, foe_id, "Incapacitated") == snake,
              "Snake Charm holds a snake alone");
    }
}

// Animate Dead is read on a slain humanoid's corpse, beside the reader.
void animate_dead_scroll()
{
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
    {
        auto c = begin({member(hero_id, cleric(), {1, 1}, {}, {{"scroll:divine:animate_dead"}}),
                        member(other_id, strong(), {2, 2}, {"longsword"}), foe("mortal", {2, 1}),
                        foe("dummy", {40, 5}, 98)},
                       seed);
        check(!offered(*c, "animate_dead_scroll"), "No corpse, no Animate Dead");
        turn_of(*c, other_id);
        check(submit(*c, "melee", foe_id), "Attack the mortal");
        turn_of(*c, hero_id);
        const bool dead = unit(*c, foe_id).hit_points == 0;
        check(offered(*c, "animate_dead_scroll", foe_id) == dead,
              "Animate Dead is read on a corpse");
        if (dead)
        {
            check(submit(*c, "animate_dead_scroll", foe_id) && uses_left(*c, hero_id) == 0 &&
                      shows(*c, hero_id, "Concentrating"),
                  "Reading Animate Dead begins its rite and erases it");
            return;
        }
    }
    throw test::CheckFailure("The Fighter never slays the mortal");
}

// Enlarge is read on an ally, and one written at a higher level still enlarges.
void enlarge_scroll()
{
    for (const auto &[level, verb] :
         {std::pair<std::string, std::string>{"", "enlarge_scroll"}, {"@3", "enlarge_scroll_3"}})
    {
        auto c = reading_fight(wizard(), "scroll:arcane:enlarge_reduce" + level, "frail");
        read_spell(*c, verb, Reads::self);
        check(shows(*c, hero_id, "Enlarged") && uses_left(*c, hero_id) == 0,
              "Enlarge" + level + " enlarges the reader");
    }
}

// Read in camp: the scroll goes, and the spell's effect stands.
void read_in_camp(std::uint8_t number, const std::string &spell,
                  const std::function<bool(const Camp &)> &in_effect)
{
    Camp camp(divine(number) ? cleric() : wizard());
    const auto scroll = camp.collect(original_item(divine(number) ? 62 : 61, {number, 0, 0}));
    const auto actions = camp.party.scroll_actions(camp.id, scroll);
    check(actions.size() == 1 && actions.front().id == "0:" + spell && !in_effect(camp),
          spell + " can be read in camp");
    camp.party.read_scroll(camp.id, scroll, camp.id, actions.front().id);
    check(in_effect(camp) && !camp.holds(scroll), spell + " is read in camp and used up");
}

void read_magic_scroll()
{
    Camp camp(wizard());
    auto unknown = original_item(61, {47, 0, 0});
    unknown.stored.name_components = {0, 1, 2};
    unknown.stored.hidden_name_words = 6;
    const auto hidden = camp.collect(unknown);
    const auto scroll = camp.collect(original_item(61, {18, 0, 0}));
    const auto as_known = [&camp, hidden]
    {
        const auto &reader = camp.party.member(camp.id);
        return rules_definition(reader, reader.character.inventory().find(hidden)->get());
    };
    check(as_known() == "scroll:arcane:fireball:unidentified" &&
              camp.party.scroll_actions(camp.id, hidden).empty(),
          "An unidentified scroll offers nothing");
    camp.party.read_scroll(camp.id, scroll, camp.id, "0:read_magic");
    check(as_known() == "scroll:arcane:fireball" && !camp.holds(scroll),
          "Read Magic reveals the reader's scrolls");
}

// Neither is read, though a Wizard may copy it: Shield is a Reaction and Knock
// opens doors, where the rules offer only a member's own spells.
void unread_scroll(const std::string &spell)
{
    const auto scroll = "scroll:arcane:" + spell;
    check(!offered(*reading_fight(wizard(), scroll, "frail"), spell + "_scroll") &&
              shared_rules()
                  .scroll_actions(wizard().sheet(), Camp(wizard()).party.member(1).vitals, scroll)
                  .empty(),
          spell + " is not read from a scroll");
}

// The case of each spell a scroll holds that a plain reading in a fight cannot
// show.
const std::map<std::string, Case> &special_readings()
{
    static const std::map<std::string, Case> cases{
        {"cure_wounds",
         []
         {
             cure_wounds_scroll(1);
         }},
        {"cure_wounds@3",
         []
         {
             cure_wounds_scroll(3);
         }},
        {"cure_wounds@5",
         []
         {
             cure_wounds_scroll(5);
         }},
        {"heal", heal_scroll},
        {"harm", harm_scroll},
        {"power_word_stun", power_word_stun_scroll},
        {"ice_storm", ice_storm_scroll},
        {"cloudkill", cloudkill_scroll},
        {"delayed_blast_fireball", delayed_blast_scroll},
        {"dimension_door", dimension_door_scroll},
        {"raise_dead",
         []
         {
             raising_scroll(75, GoldBoxGame::curse_of_the_azure_bonds, "raise_dead", false);
         }},
        {"resurrection",
         []
         {
             raising_scroll(105, GoldBoxGame::pools_of_darkness, "resurrection", true);
         }},
        {"snake_charm", snake_charm_scroll},
        {"animate_dead", animate_dead_scroll},
        {"read_magic", read_magic_scroll},
        {"lesser_restoration",
         []
         {
             cure_after_harm("blindness,lesser_restoration", "blindness_scroll",
                             "lesser_restoration_blinded_scroll", "Blinded");
         }},
        {"greater_restoration",
         []
         {
             cure_after_harm("bestow_curse,greater_restoration", "bestow_curse_wisdom_scroll",
                             "greater_restoration_curse_scroll", "Cursed");
         }},
        {"remove_curse",
         []
         {
             cure_after_harm("bestow_curse,remove_curse", "bestow_curse_wisdom_scroll",
                             "remove_curse_scroll", "Cursed");
         }},
        {"detect_magic",
         []
         {
             for (const auto number : std::array<std::uint8_t, 2>{5, 11})
             {
                 read_in_camp(number, "detect_magic",
                              [](const Camp &camp)
                              {
                                  return camp.party.detecting_magic();
                              });
             }
         }},
        {"find_traps",
         []
         {
             read_in_camp(22, "find_traps",
                          [](const Camp &camp)
                          {
                              return camp.party.finding_traps();
                          });
         }},
        {"friends",
         []
         {
             const int charisma = wizard().sheet().scores[Ability::charisma];
             read_in_camp(14, "friends",
                          [charisma](const Camp &camp)
                          {
                              const int raised = camp.party.reaction_charisma(camp.id) - charisma;
                              return raised >= 2 && raised <= 8;
                          });
         }},
        {"shield",
         []
         {
             unread_scroll("shield");
         }},
        {"knock", []
         {
             unread_scroll("knock");
         }}};
    return cases;
}

// Each game's spell numbers name every spell a scroll of it can hold; each
// becomes the spell of the tables above, and does what that spell does when read.
void scrolls()
{
    std::vector<std::string> spells;
    std::map<std::string, Case> cases;
    for (const auto game : srd_games)
    {
        for (unsigned number = 1; number < 256; ++number)
        {
            const auto expected = scroll_spell(game, number);
            const std::string spell(expected.spell);
            for (const bool from_cleric : {false, true})
            {
                const auto type = scroll_type(game, from_cleric);
                check(equipment_conversion(
                          original_item(type, {static_cast<std::uint8_t>(number), 0, 0}), game) ==
                          (spell.empty() ? "por:unsupported:" + std::to_string(type)
                                         : scroll_key(spell, from_cleric)),
                      std::string(game_folder(game)) + " spell " + std::to_string(number) +
                          " becomes " + (spell.empty() ? "nothing" : spell));
            }
            if (spell.empty() || cases.contains(spell))
            {
                continue;
            }
            if (const auto special = special_readings().find(spell);
                special != special_readings().end())
            {
                spells.push_back(spell);
                cases.insert(*special);
            }
            else if (const auto reading = fight_readings().find(spell);
                     reading != fight_readings().end())
            {
                spells.push_back(spell);
                cases.emplace(spell,
                              [expected, &e = reading->second]
                              {
                                  read_in_a_fight(
                                      scroll_key(std::string(expected.spell), expected.divine),
                                      expected.divine ? cleric() : wizard(), expected.level, e);
                              });
            }
            else
            {
                throw test::CheckFailure("A scroll's spell without a case: " + spell);
            }
        }
    }
    run_cases("Scroll spells", spells, cases);
    enlarge_scroll();
}

// --- Magic Ink --------------------------------------------------------------------

// A bottle copies a level-3 spell into a Wizard's spellbook if its level is 3 or
// more: six hours, the bottle and the scroll's spell.
void magic_ink_case(unsigned level)
{
    static const auto scholar = raised(drafted("wizard"), 5);
    Camp camp(scholar);
    std::uint64_t scroll{};
    for (const auto number : std::array<std::uint8_t, 5>{47, 48, 51, 55, 45})
    {
        scroll = camp.collect(original_item(61, {number, 0, 0}));
        if (!camp.party.copyable_spells(camp.id, scroll).empty())
        {
            break;
        }
    }
    check(camp.party.copyable_spells(camp.id, scroll).size() == 1,
          "A level-3 spell the Wizard lacks");
    const auto bottle = camp.collect(original_item(authored_item::magic_ink + level - 1));
    check(rules::magic_ink_level(camp.definition(bottle)) == level, "The bottle's level");
    const auto before = camp.party.state().time_minutes;
    const auto copy = [&]
    {
        camp.party.copy_scroll_spell(camp.id, scroll, 0);
    };
    if (level < 3)
    {
        check(test::throws(copy) && camp.holds(bottle) && camp.holds(scroll),
              "Ink of a lower level does not serve");
        return;
    }
    copy();
    check(!camp.holds(bottle) && !camp.holds(scroll) &&
              camp.party.state().time_minutes == before + 360,
          "Copying takes the ink, the scroll and two hours a level");
}

// --- The gear the conversion alone names ------------------------------------------------

// The definition of an original item the rules do nothing with.
constexpr std::string_view unsupported = "por:unsupported:";

// Whether a case above has checked a definition: the item, and the power its key
// adds.
bool covered(const std::string &key)
{
    if (proven().contains(key))
    {
        return true;
    }
    const auto parsed = parse_item_key(key);
    const auto power =
        std::string(rules::detail::item_power_names.at(static_cast<std::size_t>(parsed.power)));
    return proven().contains(std::string(parsed.base)) &&
           (power.empty() || proven().contains(power));
}

// Every definition the original records can become: each game's item types, with
// each power and mark. A definition no case above covers must have one here.
void other_gear()
{
    std::map<std::string, Case> cases{{"poisoners_kit", poisoners_kit_case},
                                      {"basic_poison", basic_poison_case},
                                      {"thieves_tools", thieves_tools_case},
                                      {"magic_lock_picks", magic_lock_picks_case},
                                      {"stone_of_good_luck", stone_of_good_luck_case}};
    for (unsigned level = 1; level <= 9; ++level)
    {
        cases.emplace(level == 1 ? "magic_ink" : "magic_ink:" + std::to_string(level),
                      [level]
                      {
                          magic_ink_case(level);
                      });
    }
    std::set<std::string> gear;
    const auto note = [&gear](const por::Equipment &item, GoldBoxGame game)
    {
        const auto key = equipment_conversion(item, game);
        if (!key.starts_with(unsupported) && !parse_scroll_key(key) && !covered(key))
        {
            gear.insert(key);
        }
    };
    for (const auto game : srd_games)
    {
        for (unsigned type = 0; type < 256; ++type)
        {
            for (unsigned power = 0; power < 256; ++power)
            {
                for (const auto mark : std::array<std::uint8_t, 4>{0, 0x80, 0x84, 0x86})
                {
                    for (const auto charges : std::array<std::uint8_t, 2>{0, 1})
                    {
                        note(original_item(type, {charges, static_cast<std::uint8_t>(power), mark}),
                             game);
                    }
                }
            }
        }
    }
    run_cases("Converted items", {gear.begin(), gear.end()}, cases);
}

// --- The original games' items ----------------------------------------------------------

// What an original item should become, by its type and the power it holds
// (record byte 61; 0 for none). Types are named by the games' own word lists
// (nameParts and itemNames in their gdconsts.pas): Pool of Radiance, Curse of the
// Azure Bonds and Gateway to the Savage Frontier share one numbering, the other
// games a second.
struct ItemRow
{
    unsigned type, power;
    std::string_view key;
};

// Goods, ammunition (AMMO-UNLIMITED), clothes, keys, maps and quest items: the
// rules do nothing with them on purpose (docs/CAMPAIGN-GUIDE.md, the shops' stock
// with no conversion).
constexpr std::string_view trade = "";
constexpr std::string_view scroll_row = "scroll";

// Types 1 to 59 of Pool's numbering without a power. SRD 5.2.1 lacks most of the
// polearms, the composite bows and Banded Mail; which weapon or armor stands for
// each is the project's choice, recorded only in item_conversion.cpp.
constexpr std::array<std::string_view, 60> pool_types{trade,
                                                      "battleaxe",
                                                      "handaxe",
                                                      "glaive",
                                                      "halberd",
                                                      "glaive",
                                                      "quarterstaff",
                                                      "club",
                                                      "dagger",
                                                      "dart",
                                                      "glaive",
                                                      "glaive",
                                                      "flail",
                                                      "pike",
                                                      "glaive",
                                                      "glaive",
                                                      "glaive",
                                                      "glaive",
                                                      "halberd",
                                                      "halberd",
                                                      "warhammer",
                                                      "javelin",
                                                      "quarterstaff",
                                                      "mace",
                                                      "morningstar",
                                                      "pike",
                                                      "war_pick",
                                                      "pike",
                                                      trade,
                                                      "pike",
                                                      "scimitar",
                                                      "spear",
                                                      "pike",
                                                      "quarterstaff",
                                                      "longsword",
                                                      "longsword",
                                                      "longsword",
                                                      "shortsword",
                                                      "greatsword",
                                                      "trident",
                                                      "glaive",
                                                      "longbow",
                                                      "shortbow",
                                                      "longbow",
                                                      "shortbow",
                                                      "longbow",
                                                      "light_crossbow",
                                                      "sling",
                                                      trade,
                                                      trade,
                                                      "leather",
                                                      "padded",
                                                      "studded_leather",
                                                      "ring_mail",
                                                      "scale_mail",
                                                      "chain_mail",
                                                      "splint",
                                                      "splint",
                                                      "plate",
                                                      "shield"};

// Types 1 to 37 of the later numbering, whose names need no stand-ins but the
// composite and fine bows'.
constexpr std::array<std::string_view, 38> later_types{
    trade,       "battleaxe",  "handaxe",    "club",           "dagger",     "dart",
    "warhammer", "javelin",    "mace",       "morningstar",    "war_pick",   "pike",
    trade,       "scimitar",   "spear",      "quarterstaff",   "longsword",  "longsword",
    "longsword", "shortsword", "greatsword", "trident",        "longbow",    "shortbow",
    "longbow",   "shortbow",   "longbow",    "light_crossbow", "sling",      "sling",
    trade,       "leather",    "ring_mail",  "scale_mail",     "chain_mail", "splint",
    "plate",     "shield"};

// Read alike in all three games of Pool's numbering.
constexpr std::array shared_rows{
    ItemRow{61, 0, scroll_row},
    ItemRow{62, 0, scroll_row},
    ItemRow{71, 0, trade}, // Mirrors and holy symbols.
    ItemRow{73, 0, trade}, // Arrows.
    ItemRow{77, 0, "bracers"},
    ItemRow{78, 51, "wand:lightning_bolts"},
    ItemRow{85, 0, trade}, // Holy water.
    ItemRow{86, 0, "oil"},
    ItemRow{87, 0, trade}, // Giants' boulders.
    ItemRow{89, 0, trade},
    ItemRow{92, 89, "cloak_of_displacement"},
    ItemRow{93, 0, "ring_of_protection"},
    ItemRow{98, 0, trade}, // A manticore's spine.
};

constexpr std::array pool_rows{
    ItemRow{21, 83, "javelin:lightning"},
    ItemRow{36, 22, "longsword:flame_tongue"},
    ItemRow{36, 82, "longsword:evil"},
    ItemRow{36, 240, "longsword:good"},
    ItemRow{38, 3, "greatsword:undead"},
    ItemRow{63, 38, "gauntlets_of_ogre_power"},
    ItemRow{67, 72, "cloak_of_elvenkind"},
    ItemRow{67, 89, "cloak_of_displacement"},
    ItemRow{68, 0, trade}, // Clothes, jewelry, art and other treasure.
    ItemRow{69, 0, trade},
    ItemRow{69, 27, "ring_of_feather_falling"},
    ItemRow{69, 56, "ring_of_invisibility"},
    ItemRow{69, 61, "ring_of_fire_resistance"},
    ItemRow{70, 0, trade}, // And a Bag of Holding.
    ItemRow{70, 3, "potion_of_greater_healing"},
    ItemRow{70, 80, "potion_of_speed"},
    ItemRow{70, 82, "potion_of_giant_strength"},
    ItemRow{70, 85, "potion_of_healing"},
    ItemRow{70, 86, "dust_of_disappearance"},
    ItemRow{70, 87, "necklace_of_missiles"},
    ItemRow{70, 90, "manual_of_bodily_health"},
    ItemRow{71, 3, "potion_of_greater_healing"},
    ItemRow{71, 80, "potion_of_speed"},
    ItemRow{71, 81, "restorative_ointment"}, // Keoghtum's.
    ItemRow{71, 83, "javelin:lightning"},
    ItemRow{71, 85, "potion_of_healing"},
    ItemRow{72, 0, trade},
    ItemRow{74, 0, trade},
    ItemRow{75, 0, trade}, // A key.
    ItemRow{76, 0, "necklace"},
    ItemRow{78, 47, "wand:fireballs"},
    ItemRow{78, 84, "wand:paralysis"},
    ItemRow{79, 88, "wand:magic_missiles"},
    ItemRow{82, 0, trade}, // The Efreeti Bottle: its script opens it.
    ItemRow{84, 82, "potion_of_giant_strength"},
    ItemRow{90, 0, "ring_of_feather_falling"},
    ItemRow{91, 0, trade}, // A pass.
};

// Curse of the Azure Bonds and Gateway, whose powers are numbered anew.
constexpr std::array curse_rows{
    ItemRow{21, 51, "javelin:lightning"},
    ItemRow{36, 6, "longsword:flame_tongue"},
    ItemRow{36, 75, "longsword"}, // Bane of dragons, frost brand and berserker:
    ItemRow{36, 76, "longsword"}, // only their enchantment is converted.
    ItemRow{36, 77, "longsword"},
    ItemRow{60, 95, "scroll_of_protection_from_dragon_breath"},
    ItemRow{60, 96, "scroll_of_protection_from_paralyzation"},
    ItemRow{64, 0, trade}, // A plain helm.
    ItemRow{66, 74, "robe_of_vermin"},
    ItemRow{67, 0, "cloak_of_protection"},
    ItemRow{69, 0, "ring_of_protection"},
    ItemRow{69, 56, "ring_of_invisibility"},
    ItemRow{70, 0, trade}, // An ore.
    ItemRow{70, 47, "necklace_of_missiles"},
    ItemRow{70, 63, "dust_of_disappearance"},
    ItemRow{70, 64, "necklace_of_missiles"},
    ItemRow{71, 3, "potion_of_healing"},
    ItemRow{71, 57, "potion_of_speed"},
    ItemRow{71, 97, "potion_of_invisibility"},
    ItemRow{71, 99, "potion_of_greater_healing"},
    ItemRow{78, 61, "wand:paralysis"},
    ItemRow{79, 15, "wand:magic_missiles"},
    ItemRow{79, 47, "wand:fireballs"},
    ItemRow{79, 87, "wand:ice_storm"},
    ItemRow{79, 98, "wand:defoliation"},
    ItemRow{79, 65, "wand:magic_missiles"},
    ItemRow{84, 0, trade}, // Random treasure's potion without a power.
    ItemRow{84, 59, "potion_of_giant_strength"},
    ItemRow{94, 0, "mace"}, // Drow and elfin arms.
    ItemRow{95, 0, "chain_mail:elven"},
    ItemRow{96, 0, "chain_mail:elven"},
    ItemRow{97, 0, "longsword"},
    ItemRow{100, 0, "dart"},  // Of the Hornet's Nest.
    ItemRow{101, 0, "sling"}, // The Staff Sling.
};

constexpr std::array later_rows{
    ItemRow{7, 51, "javelin:lightning"},
    ItemRow{7, 60, "javelin:lightning"},
    ItemRow{8, 117, "mace"},        // Disruption, and banes of giants and reptiles:
    ItemRow{15, 2, "quarterstaff"}, // the weapon beneath the power.
    ItemRow{18, 75, "longsword"},
    ItemRow{18, 77, "longsword"},
    ItemRow{18, 115, "longsword"},
    ItemRow{20, 75, "greatsword"},
    ItemRow{20, 77, "greatsword"},
    ItemRow{36, 61, "plate"},
    ItemRow{37, 72, "shield"},
    ItemRow{38, 95, "scroll_of_protection_from_dragon_breath"},
    ItemRow{39, 0, scroll_row},
    ItemRow{40, 0, scroll_row},
    ItemRow{41, 0, trade}, // Helm, belt, robe, cloak, boots and ring.
    ItemRow{42, 0, trade},
    ItemRow{43, 0, trade},
    ItemRow{44, 0, trade},
    ItemRow{45, 0, trade},
    ItemRow{46, 0, trade},
    ItemRow{47, 0, trade}, // Gems and papers.
    ItemRow{41, 10, "helm_of_cold_resistance"},
    ItemRow{45, 9, "boots_of_speed"},
    ItemRow{45, 74, "boots_of_speed"},
    ItemRow{46, 6, "ring_of_electrical_immunity"},
    ItemRow{46, 10, "ring_of_cold_resistance"},
    ItemRow{46, 36, "ring_of_vulnerability"},
    ItemRow{46, 37, "ring_of_blinking"},
    ItemRow{46, 45, "ring_of_protection_from_evil"},
    ItemRow{46, 56, "ring_of_invisibility"},
    ItemRow{46, 61, "ring_of_fire_resistance"},
    ItemRow{47, 10, "eyes_of_charming"},
    ItemRow{47, 57, "potion_of_speed"},
    ItemRow{47, 62, "potion_of_healing"},
    ItemRow{47, 63, trade}, // An Elixir of Youth: no rule ages anyone.
    ItemRow{47, 64, "necklace_of_missiles"},
    ItemRow{47, 76, "periapt_of_health"},
    ItemRow{47, 78, "stone_of_good_luck"},
    ItemRow{47, 96, trade}, // Death Knights' has no use of its own.
    ItemRow{47, 97, "potion_of_invisibility"},
    ItemRow{47, 99, "potion_of_greater_healing"},
    ItemRow{47, 116, "periapt_of_proof_against_poison"},
    ItemRow{48, 3, "potion_of_healing"},
    ItemRow{48, 72, "mirror"},
    ItemRow{48, 99, "potion_of_greater_healing"},
    ItemRow{50, 0, "bracers"},
    ItemRow{51, 47, "wand:fireballs"},
    ItemRow{51, 51, "wand:lightning_bolts"},
    ItemRow{51, 61, "wand:paralysis"},
    ItemRow{51, 65, "wand:magic_missiles"},
    ItemRow{51, 87, "wand:ice_storm"},
    ItemRow{51, 92, "wand:cold"},
    ItemRow{51, 113, "wand:stone_to_flesh"},
    ItemRow{52, 47, "wand:fireballs"},
    ItemRow{52, 51, "wand:lightning_bolts"},
    ItemRow{52, 65, "wand:magic_missiles"},
    ItemRow{52, 87, "wand:ice_storm"},
    ItemRow{53, 59, "potion_of_giant_strength"},
    ItemRow{54, 0, trade}, // A canary and boulders.
    ItemRow{55, 0, trade},
    ItemRow{56, 0, trade},
    ItemRow{57, 0, trade},
    ItemRow{58, 89, "cloak_of_displacement"},
    ItemRow{59, 0, "ring_of_protection"},
    ItemRow{60, 117, "mace"},
    ItemRow{61, 0, "chain_mail:elven"}, // Elfin and drow arms.
    ItemRow{62, 0, "chain_mail:elven"},
    ItemRow{63, 0, "longsword"},
    ItemRow{66, 0, "dart"},
    ItemRow{67, 0, "quarterstaff"}, // The Krynn games' hoopak, plate and dragonlance.
    ItemRow{67, 7, "quarterstaff"},
    ItemRow{68, 0, "plate"},
    ItemRow{69, 114, "pike:dragons"},
    ItemRow{70, 0, "flail"},
    ItemRow{71, 0, "halberd"},
    ItemRow{72, 0, "gauntlets_of_ogre_power"},
    ItemRow{73, 115, "longsword"}, // A vorpal one.
    ItemRow{74, 0, trade},         // Blessed Bolts: ammunition.
    ItemRow{75, 0, "cloak_of_protection"},
    ItemRow{77, 0, "belt_of_protection"},
    ItemRow{87, 0, "alchemists_fire"}, // Treasures' firepot.
    ItemRow{92, 1, "quarterstaff"},    // A Staff of Striking.
};

// The items a power of record byte 62 alone names, whatever their type.
struct PowerRow
{
    std::uint8_t power, argument;
    std::string_view key;
};

constexpr std::array power_rows{
    PowerRow{0x81, 0, "ring_of_wizardry"},
    PowerRow{0x82, 0, "gauntlets_of_dexterity"},
    PowerRow{0x85, 3, "girdle_of_giant_strength+3"},
    PowerRow{0x85, 5, "girdle_of_giant_strength+5"},
    PowerRow{0x85, 6, "girdle_of_giant_strength+6"},
    PowerRow{0x86, 0, "girdle_of_the_dwarves"},
    PowerRow{0x88, 1, "ioun_stone_of_intellect"},
    PowerRow{0x88, 2, "ioun_stone_of_insight"},
    PowerRow{0x88, 3, "ioun_stone_of_agility"},
    PowerRow{0x88, 5, "ioun_stone_of_leadership"},
    PowerRow{0x8A, 0, "gauntlets_of_fumbling"},
    PowerRow{0x8B, 0, "gloves_of_thievery"},
    PowerRow{0x8C, 0, "hat_of_stupidity"},
    PowerRow{0x8D, 0, "robe_of_powerlessness"},
};

struct Found
{
    GoldBoxGame game;
    por::Equipment item;
    std::string place;

    // The power it holds: a scroll's bytes are its spells instead.
    [[nodiscard]] unsigned power() const
    {
        const auto &codes = item.stored.effect_codes;
        const unsigned type = item.stored.type;
        const bool scroll =
            shares_pool_numbers(game) ? type == 61 || type == 62 : type == 39 || type == 40;
        return !scroll && (codes[0] || codes[1] || codes[2]) ? codes[1] : 0U;
    }

    // Treasures of the Savage Frontier marks its papers, maps and quest items,
    // which its scripts read, with byte 62.
    [[nodiscard]] bool scripted() const
    {
        const unsigned mark = item.stored.effect_codes[2];
        return game == GoldBoxGame::treasures_of_the_savage_frontier && item.stored.type >= 45 &&
               item.stored.type <= 47 && mark >= 0x0E && mark <= 0x11;
    }

    [[nodiscard]] std::string name() const
    {
        return std::string(game_folder(game)) + " item type " + std::to_string(item.stored.type) +
               " power " + std::to_string(power()) + " (" + place + ")";
    }
};

std::optional<std::string_view> row_key(std::span<const ItemRow> rows, unsigned type,
                                        unsigned power)
{
    const auto row = std::find_if(rows.begin(), rows.end(),
                                  [&](const ItemRow &candidate)
                                  {
                                      return candidate.type == type && candidate.power == power;
                                  });
    return row == rows.end() ? std::nullopt : std::optional(row->key);
}

// What the item should become; none for an item the tables lack.
std::optional<std::string_view> expected_item(const Found &found)
{
    const unsigned type = found.item.stored.type, power = found.power();
    if (found.scripted())
    {
        return trade;
    }
    if (const auto named = std::ranges::find_if(power_rows,
                                                [&](const PowerRow &row)
                                                {
                                                    return row.power ==
                                                               found.item.stored.effect_codes[2] &&
                                                           row.argument == power;
                                                });
        found.game != GoldBoxGame::pool_of_radiance && named != power_rows.end())
    {
        return named->key;
    }
    // Treasures' flask of oil has its firepot's type; its last word names it.
    constexpr std::uint8_t oil_word = 169;
    if (found.game == GoldBoxGame::treasures_of_the_savage_frontier && type == 87 &&
        found.item.stored.name_components[2] == oil_word)
    {
        return "oil";
    }
    if (!shares_pool_numbers(found.game))
    {
        return !power && type && type < later_types.size() ? later_types.at(type)
                                                           : row_key(later_rows, type, power);
    }
    if (!power && type && type < pool_types.size())
    {
        return pool_types.at(type);
    }
    const auto own = found.game == GoldBoxGame::pool_of_radiance ? row_key(pool_rows, type, power)
                                                                 : row_key(curse_rows, type, power);
    return own ? own : row_key(shared_rows, type, power);
}

// Its whole definition: the row's item with the record's own enchantment and
// curse, or a scroll's spells by its game's numbers.
std::string expected_definition(const Found &found, std::string_view row)
{
    const auto &raw = found.item.stored;
    const auto nothing = std::string(unsupported) + std::to_string(raw.type);
    if (row == trade)
    {
        return nothing;
    }
    if (row == scroll_row)
    {
        std::string spells;
        for (const unsigned number : raw.effect_codes)
        {
            if (const auto spell = scroll_spell(found.game, number).spell; !spell.empty())
            {
                spells += (spells.empty() ? "" : ",") + std::string(spell);
            }
        }
        return spells.empty() ? nothing
                              : scroll_key(spells, raw.type == scroll_type(found.game, true));
    }
    auto parsed = parse_item_key(row);
    // Gateway names a bane of the Undead by its words alone.
    constexpr std::uint8_t undead_word = 253;
    if (shares_pool_numbers(found.game) &&
        std::find(raw.name_components.begin(), raw.name_components.end(), undead_word) !=
            raw.name_components.end())
    {
        parsed.power = ItemPower::bane_undead;
    }
    // Its curse alone is the item's, and a wizardry ring's bonus its levels.
    const bool curses = row == "gauntlets_of_fumbling" || row == "hat_of_stupidity" ||
                        row == "robe_of_powerlessness" || row == "robe_of_vermin";
    if (curses)
    {
        return item_key(row, 0, raw.cursed_raw ? ItemPower::cursed : ItemPower::none);
    }
    if (row == "ring_of_wizardry")
    {
        const bool low_levels =
            shares_pool_numbers(found.game) || found.game == GoldBoxGame::champions_of_krynn;
        return item_key(row, low_levels ? 3 : 5);
    }
    if (parsed.power == ItemPower::elven)
    {
        return item_key(parsed.base, std::max<int>(1, raw.magic_bonus), parsed.power);
    }
    const bool enchanted =
        !row.starts_with("wand:") && row != "javelin:lightning" &&
        (row == "bracers" || row == "cloak_of_protection" || row == "belt_of_protection" ||
         row == "helm_of_cold_resistance" || row == "ring_of_vulnerability" ||
         row == "ring_of_protection" || row == "necklace" ||
         shared_rules().equipment_info(parsed.base).slot == EquipmentSlot::weapon ||
         shared_rules().equipment_info(parsed.base).slot == EquipmentSlot::armor ||
         shared_rules().equipment_info(parsed.base).slot == EquipmentSlot::shield);
    return item_key(parsed.base, enchanted ? raw.magic_bonus : parsed.bonus,
                    enchanted && raw.cursed_raw ? ItemPower::cursed : parsed.power);
}

// How many the inventory counts: a stack's items, or one item's charges, doses or
// missiles.
unsigned expected_quantity(const Found &found, std::string_view row)
{
    const auto &raw = found.item.stored;
    if (raw.stack_size > 1)
    {
        return raw.stack_size;
    }
    const bool charged = row.starts_with("wand:") || row.starts_with("potion_") ||
                         row == "javelin:lightning" || row == "dust_of_disappearance" ||
                         row == "necklace_of_missiles" || row == "manual_of_bodily_health" ||
                         row == "restorative_ointment" || row.starts_with("scroll_of_");
    // An original scroll without a charge is read once.
    return charged ? std::max<unsigned>(1, raw.effect_codes[0]) : 1U;
}

// Every item of an installed game: its item lists and definitions, what its
// monsters and characters carry, and what its random treasure makes.
std::vector<Found> installed_items(GoldBoxGame game, const std::filesystem::path &folder)
{
    std::vector<Found> items;
    const auto naming = por::detail::read_item_naming(folder, game);
    const por::detail::AreaFiles files(folder, naming.templates, naming.words, game);
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        const auto file = entry.path().filename().string();
        if (file.starts_with("ITEM") && file.ends_with(".DAX") && file != "ITEM0.DAX")
        {
            for (const auto &[record, list] : files.item_lists(file))
            {
                for (const auto &item : list)
                {
                    items.push_back({game, item, file + " " + std::to_string(record)});
                }
            }
        }
    }
    // Secret of the Silver Blades and the games before it have no list of
    // definitions.
    if (!shares_pool_numbers(game) && game != GoldBoxGame::secret_of_the_silver_blades)
    {
        for (const auto &[number, item] : load_item_definitions(folder, game))
        {
            items.push_back({game, item, "definition " + std::to_string(number)});
        }
    }
    check(!items.empty(), std::string(game_folder(game)) + " has items");
    const auto creatures = por::CreatureCatalog::load(folder, game);
    for (const auto &[id, creature] : creatures.all())
    {
        for (const auto &item : creature.equipment)
        {
            items.push_back({game, item, "a creature's gear"});
        }
    }
    return items;
}

// What Pool's shops sell, from the installed lists their records name, and the
// gear OpenGoldBox adds to them.
std::vector<Found> shop_items(const std::filesystem::path &folder)
{
    constexpr auto pool = GoldBoxGame::pool_of_radiance;
    std::map<std::string, std::map<unsigned, std::vector<por::Equipment>>> lists;
    std::vector<Found> items;
    for (const auto &shop : load_shop_data(source_folder / "data/shops").shops)
    {
        for (const auto &offering : shop.offerings)
        {
            if (offering.archive.empty())
            {
                const auto item = original_item(offering.item_type);
                check(covered(equipment_conversion(item, pool)),
                      "Shop gear " + std::to_string(offering.item_type) + " has a case");
                continue;
            }
            if (folder.empty())
            {
                continue;
            }
            if (!lists.contains(offering.archive))
            {
                const auto naming = por::detail::read_item_naming(folder, pool);
                const por::detail::AreaFiles files(folder, naming.templates, naming.words, pool);
                lists[offering.archive] = files.item_lists(offering.archive);
            }
            auto item = lists.at(offering.archive).at(offering.record).at(offering.index);
            check(item.stored.type == offering.item_type, "A shop's record names its item");
            item.stored.magic_bonus += offering.magic_bonus;
            items.push_back({pool, item, "a shop's stock"});
        }
    }
    return items;
}

// Each item becomes the one the tables name, which a case above has proved, or
// nothing where they say so.
void converted_items(const std::vector<Found> &items)
{
    std::set<std::string> unlisted, faults, unproven;
    for (const auto &found : items)
    {
        const auto row = expected_item(found);
        if (!row)
        {
            unlisted.insert(found.name());
            continue;
        }
        const auto expected = expected_definition(found, *row);
        const auto made = equipment_conversion(found.item, found.game);
        if (const auto count = carried_quantity(found.item, found.game);
            count != expected_quantity(found, *row))
        {
            faults.insert(found.name() + " counts " + std::to_string(count));
        }
        if (made != expected)
        {
            faults.insert(found.name() + " becomes " + made + ", not " + expected);
            continue;
        }
        if (const auto scroll = parse_scroll_key(made))
        {
            for (const auto &spell : scroll->spells)
            {
                const auto name =
                    std::string(spell.id) + (spell.level ? "@" + std::to_string(spell.level) : "");
                if (!proven().contains(name))
                {
                    unproven.insert(name);
                }
            }
        }
        else if (!made.starts_with(unsupported) && !covered(made))
        {
            unproven.insert(made);
        }
    }
    check(unlisted.empty(),
          "Original items no table lists: " + joined({unlisted.begin(), unlisted.end()}));
    check(faults.empty(),
          "Original items converted wrongly: " + joined({faults.begin(), faults.end()}));
    check(unproven.empty(),
          "Converted items without a case: " + joined({unproven.begin(), unproven.end()}));
}

// Many rolls of each game's random treasure, Pool of Radiance's by its own table,
// whose rolls that make nothing are no item.
std::vector<Found> random_items()
{
    std::vector<Found> items;
    std::uint32_t state = 1;
    const auto roll = [&state](unsigned sides)
    {
        state = state * 1664525U + 1013904223U;
        return (state >> 16) % sides + 1;
    };
    for (const auto game :
         {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
          GoldBoxGame::gateway_to_the_savage_frontier, GoldBoxGame::secret_of_the_silver_blades,
          GoldBoxGame::champions_of_krynn})
    {
        std::set<unsigned> rolled;
        for (int hoard = 0; hoard < 400; ++hoard)
        {
            for (auto &record : por::random_treasure_items(
                     10, roll, game, por::TreasureAmmunition::all, por::PoolTreasure::own))
            {
                rolled.insert(record.type);
                por::Equipment item;
                item.stored = std::move(record);
                items.push_back({game, std::move(item), "random treasure"});
            }
        }
        for (const auto type : por::random_treasure_types(game))
        {
            check(rolled.contains(type), "Random treasure rolls type " + std::to_string(type));
        }
        if (game == GoldBoxGame::pool_of_radiance)
        {
            // The kinds Pool's table alone rolls (eclvm.pas, EclTreasure).
            for (const unsigned type : {67, 69, 70, 78, 92})
            {
                check(rolled.contains(type), "Pool rolls type " + std::to_string(type));
            }
        }
    }
    return items;
}

// Every game the SRD rules can play.
void original_items()
{
    std::string absent;
    for (const auto game : srd_games)
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            absent += " " + std::string(game_folder(game));
            continue;
        }
        converted_items(installed_items(game, folder));
    }
    converted_items(random_items());
    converted_items(shop_items(test::installed_game_folder(GoldBoxGame::pool_of_radiance)));
    if (!absent.empty())
    {
        std::cout << "Not installed, so their items were not read:" << absent << '\n';
    }
}

// --- Where an item's game counts --------------------------------------------------------

// An item an older build saved, by what it was saved as: every game's items were
// read by Pool of Radiance's numbers until 2026-12-23.
struct SavedItem
{
    std::string_view what;
    por::Equipment record;
    std::string_view was, now;
    unsigned saved{}, kept{}; // How many: charges, doses or items.
    bool readied{}, stays_readied{};
};

// Puts the items in the pack as the older build kept them.
CampaignParty saved_party(GoldBoxGame game, std::span<const SavedItem> items, bool shield)
{
    Camp camp(strong(), game);
    std::vector<std::uint64_t> ids;
    for (const auto &item : items)
    {
        ids.push_back(camp.collect(item.record));
    }
    auto state = camp.party.checkpoint();
    auto &holder = state.roster.front();
    auto inventory = holder.character.inventory();
    holder.equipped.clear();
    for (std::size_t n = 0; n < items.size(); ++n)
    {
        inventory.redefine(ids[n], std::string(items[n].was));
        inventory.set_quantity(ids[n], items[n].saved);
        if (items[n].readied)
        {
            holder.equipped.push_back(ids[n]);
        }
    }
    if (shield)
    {
        holder.equipped.push_back(inventory.add({.definition_id = "shield", .name = "Shield"}));
    }
    holder.character.replace_inventory(std::move(inventory));
    camp.party.restore(std::move(state));
    return std::move(camp.party);
}

SavedCampaign reloaded(const CampaignParty &party, GoldBoxGame game)
{
    return decode_campaign(encode_campaign(party, nullptr, "items", game), *srd5::character_rules(),
                           shared_rules(), "items", nullptr);
}

// Each saved item loads as what its own game's numbers make it.
void older_save(GoldBoxGame game, const std::vector<SavedItem> &items, bool shield = false)
{
    const std::string name(game_folder(game));
    auto loaded = reloaded(saved_party(game, items, shield), game);
    check(loaded.game == game, name + "'s save names its game");
    Camp camp(strong(), game);
    camp.party.restore(std::move(loaded.party));
    const auto &holder = camp.party.member(camp.party.state().slots.front());
    const auto pack = holder.character.inventory().items();
    check(pack.size() == items.size() + (shield ? 1 : 0), name + "'s save keeps every item");
    std::size_t readied = shield ? 1 : 0;
    for (std::size_t n = 0; n < items.size(); ++n)
    {
        const auto &item = items[n];
        const auto label = name + "'s saved " + std::string(item.what);
        check(pack[n].definition_id == item.now, label + " loads as " + pack[n].definition_id);
        check(pack[n].quantity == item.kept,
              label + " keeps " + std::to_string(pack[n].quantity) + " of it");
        check(holder.item_sources.at(pack[n].id).stored.hidden_name_words ==
                  item.record.stored.hidden_name_words,
              label + " is known as it was");
        check((std::ranges::find(holder.equipped, pack[n].id) != holder.equipped.end()) ==
                  item.stays_readied,
              label + (item.stays_readied ? " stays readied" : " goes to the pack"));
        readied += item.stays_readied;
    }
    check(holder.equipped.size() == readied, name + "'s save readies nothing else");
    // Saved again, it loads as it is.
    const auto bytes = encode_campaign(camp.party, nullptr, "items", game);
    camp.party.restore(reloaded(camp.party, game).party);
    check(encode_campaign(camp.party, nullptr, "items", game) == bytes,
          name + "'s mended save stays as it is");
}

// A definition that neither conversion gives its record is still refused.
void mismatched_save(GoldBoxGame game, unsigned type)
{
    const SavedItem wrong{"changed item", original_item(type), "battleaxe", "", 1, 0, false, false};
    check(test::throws(
              [&]
              {
                  (void)reloaded(saved_party(game, {&wrong, 1}, false), game);
              }),
          std::string(game_folder(game)) + "'s save with a changed item is refused");
}

void older_saves()
{
    constexpr auto pool = GoldBoxGame::pool_of_radiance,
                   secret = GoldBoxGame::secret_of_the_silver_blades;
    auto unknown_sword = original_item(18, {}, 1);
    unknown_sword.stored.hidden_name_words = 6;
    older_save(pool, {{"Long Sword", original_item(36), "longsword", "longsword", 1, 1, true, true},
                      {"plain ring", original_item(69), "ring_of_fire_resistance",
                       "por:unsupported:69", 1, 1, true, false},
                      {"Ring of Fire Resistance", original_item(69, {0, 61, 0x81}),
                       "ring_of_fire_resistance", "ring_of_fire_resistance", 1, 1, true, true},
                      {"half-used wand", original_item(79, {30, 88, 0}), "wand:magic_missiles",
                       "wand:magic_missiles", 12, 12, false, false},
                      {"scroll", original_item(61, {47, 0, 0}), "scroll:arcane:fireball",
                       "scroll:arcane:fireball", 1, 1, false, false}});
    older_save(secret,
               {{"Long Sword +1", unknown_sword, "halberd+1", "longsword+1", 1, 1, true, true},
                {"Plate Mail", original_item(36), "longsword", "plate", 1, 1, false, false},
                {"Extra Healing potion", original_item(47, {3, 99, 0}), "por:unsupported:47",
                 "potion_of_greater_healing", 1, 3, false, false},
                {"wand of ice", original_item(51, {10, 87, 0}), "necklace_of_missiles",
                 "wand:ice_storm", 4, 4, false, false},
                // Until MAGIC-8 the rules had nothing for these.
                {"Rod of Cold", original_item(51, {10, 92, 0}), "por:unsupported:51", "wand:cold",
                 1, 10, false, false},
                {"cloak +1", original_item(75, {}, 1), "por:unsupported:75",
                 "cloak_of_protection+1", 1, 1, false, false},
                {"scroll", original_item(39, {47, 114, 0}), "por:unsupported:39",
                 "scroll:arcane:fireball,flesh_to_stone", 1, 1, false, false}});
    // A shield misidentified as a sword can still occupy its corrected slot.
    // A two-handed sword beside an occupied shield slot goes to the pack.
    older_save(secret, {{"Shield", original_item(37), "shortsword", "shield", 1, 1, true, true}});
    older_save(
        secret,
        {{"Two-Handed Sword", original_item(20), "warhammer", "greatsword", 1, 1, true, false}},
        true);
    mismatched_save(pool, 36);
    mismatched_save(secret, 18);
}

// SRD characters never cross from game to game, so a party's items have the
// numbers of the game it plays. Under the original rules an import renumbers
// the items or keeps numbers both games share: what an item is stays the same.
void imports()
{
    Camp from(strong()), to(strong(), GoldBoxGame::curse_of_the_azure_bonds);
    (void)from.collect(original_item(36));
    const auto before = to.party.state().roster.size();
    check(test::throws(
              [&]
              {
                  (void)to.party.bring_across(from.party.member(from.id));
              }) &&
              to.party.state().roster.size() == before,
          "The SRD rules take in no character from another game");

    constexpr auto gateway = GoldBoxGame::gateway_to_the_savage_frontier,
                   treasures = GoldBoxGame::treasures_of_the_savage_frontier,
                   champions = GoldBoxGame::champions_of_krynn,
                   death_knights = GoldBoxGame::death_knights_of_krynn,
                   secret = GoldBoxGame::secret_of_the_silver_blades,
                   darkness = GoldBoxGame::pools_of_darkness;

    struct Crossing
    {
        GoldBoxGame from, to;
        std::function<CampaignParty::ItemConversion(const std::filesystem::path &)> items;
        // The types both games have, by the game it leaves.
        std::vector<std::pair<unsigned, std::string_view>> types;
    };

    const std::vector<Crossing> crossings{
        {gateway,
         treasures,
         gateway_items_for_treasures,
         {{36, "longsword"},
          {55, "chain_mail"},
          {58, "plate"},
          {59, "shield"},
          {77, "bracers"},
          {93, "ring_of_protection"}}},
        {champions,
         death_knights,
         champions_items_for_death_knights,
         {{18, "longsword"}, {34, "chain_mail"}, {36, "plate"}, {37, "shield"}, {50, "bracers"}}},
        {secret,
         darkness,
         secret_items_for_darkness,
         {{18, "longsword"}, {34, "chain_mail"}, {36, "plate"}, {37, "shield"}, {50, "bracers"}}}};
    for (const auto &crossing : crossings)
    {
        const auto folder = test::installed_game_folder(crossing.to);
        if (folder.empty())
        {
            continue;
        }
        const auto convert = crossing.items(folder);
        for (const auto &[type, key] : crossing.types)
        {
            const auto item = original_item(type, {}, 2);
            const auto taken = convert(item);
            const auto wanted = std::string(key) + "+2";
            check(equipment_conversion(item, crossing.from) == wanted && taken &&
                      equipment_conversion(*taken, crossing.to) == wanted,
                  std::string(game_folder(crossing.from)) + "'s " + wanted + " crosses into " +
                      std::string(game_folder(crossing.to)));
        }
    }
}

// How a member looks with one item readied: the option's id.
std::string look(GoldBoxGame game, const por::Equipment &item)
{
    static const auto looks =
        por::CombatBodyCatalog::load(source_folder / "data/art/combat-body-looks.tsv",
                                     source_folder / "data/art/combat-weapon-options.tsv");
    Camp camp(strong(), game);
    camp.party.equip(camp.id, camp.collect(item));
    return por::resolve_combat_appearance(camp.party.member(camp.id), looks).selection.combination;
}

// The party's art shows what an item is, whatever number its game gives it.
void combat_looks()
{
    constexpr auto pool = GoldBoxGame::pool_of_radiance,
                   secret = GoldBoxGame::secret_of_the_silver_blades;

    struct Look
    {
        unsigned pool_type, secret_type;
        std::array<std::uint8_t, 3> pool_effects{}, secret_effects{};
        std::string_view shown;
    };

    for (const auto &e :
         std::array{Look{36, 18, {}, {}, "type_36"},                      // Long Sword
                    Look{38, 20, {}, {}, "type_38"},                      // Two-Handed Sword
                    Look{20, 6, {}, {}, "type_20"},                       // Hammer
                    Look{58, 36, {}, {}, "type_0"},                       // Plate Mail
                    Look{59, 37, {}, {}, "type_0_shield"},                // Shield
                    Look{93, 59, {}, {}, "type_0"},                       // Ring of Protection
                    Look{69, 46, {0, 61, 0x81}, {0, 61, 0x81}, "type_0"}, // Ring of Fire Resistance
                    Look{21, 7, {1, 83, 0}, {1, 60, 0}, "type_21"}})      // Javelin of Lightning
    {
        const auto own = look(pool, original_item(e.pool_type, e.pool_effects, 1)),
                   later = look(secret, original_item(e.secret_type, e.secret_effects, 1));
        check(own == e.shown && later == e.shown,
              "Pool's type " + std::to_string(e.pool_type) + " looks like " + own +
                  ", Secret's type " + std::to_string(e.secret_type) + " like " + later);
    }
}

// What the scripts' PARTY STRENGTH makes of one item readied.
unsigned strength_with(GoldBoxGame game, unsigned type, int bonus)
{
    Camp camp(strong(), game);
    auto state = camp.party.checkpoint();
    state.roster.front().vitals.hit_points = 5;
    camp.party.restore(std::move(state));
    camp.party.equip(camp.id, camp.collect(original_item(type, {}, bonus)));
    return por::party_strength(camp.party);
}

// Shops, scripts and monsters read an item by its game's numbers too.
void other_readers()
{
    constexpr auto pool = GoldBoxGame::pool_of_radiance,
                   secret = GoldBoxGame::secret_of_the_silver_blades;
    // A +5 weapon is worth 5 x 5 of the strength's tenths; a ring is no weapon.
    constexpr unsigned plain = (5 + 5) / 10, armed = (5 + 5 + 25) / 10;
    check(strength_with(pool, 18, 0) == plain && strength_with(pool, 18, 5) == armed &&
              strength_with(secret, 71, 0) == plain && strength_with(secret, 71, 5) == armed,
          "A halberd's bonus counts by both games' numbers");

    // A shop pays half the price of what is left: 10 of Secret's 20 charges.
    auto wand = original_item(51, {20, 61, 0});
    wand.stored.value = 4000;
    check(shop_offer(wand, 10, 0, {}, secret) == 750,
          "Half a wand's charges sell for " + std::to_string(shop_offer(wand, 10, 0, {}, secret)));

    // A monster brings its game's wand and potion into a fight, and nothing else.
    por::Creature guard;
    guard.equipment = {wand, original_item(18), original_item(47, {2, 62, 0})};
    const auto gear = por::fighting_gear(guard, nullptr, secret);
    check(gear.size() == 2 && gear[0].definition == "wand:paralysis" && gear[0].quantity == 20 &&
              gear[1].definition == "potion_of_healing" && gear[1].quantity == 2,
          "A creature fights with its wand and potion");

    // A party made without a game refuses items instead of guessing their numbers.
    CampaignParty nowhere(rules());
    const auto id = nowhere.add_pc(strong());
    check(test::throws(
              [&]
              {
                  nowhere.take_item(id, original_item(36), ItemAcquisition::shop_or_loot);
              }) &&
              nowhere.member(id).character.inventory().empty(),
          "A party without a game takes no items");
}

} // namespace

int main()
{
    try
    {
        weapons();
        armor();
        enchantments();
        powers();
        magic_items();
        worn_items();
        thrown_gear();
        scrolls();
        other_gear();
        original_items();
        older_saves();
        imports();
        combat_looks();
        other_readers();
        std::cout << "SRD item catalog tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
