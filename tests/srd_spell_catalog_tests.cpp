// A behavior check for every row of the SRD module's spell table: SRD spells,
// item powers, monster powers and class powers. The first check reads the table
// itself and fails, naming the entry, when a row has no case here.
//
// Expected numbers come from the text of SRD 5.2.1 (chapter "Spells", printed
// pages 107 to 176) and, for the game's recorded departures from it and its
// stand-ins, from docs/FEATS-GUIDE.md, docs/SPELLCASTING-GUIDE.md and
// docs/SRD-CONTENT-REFERENCE.md. None is read from the table under test.
#include "class_spell_lists.h"
#include "combat_fixture.h"
#include "opengold/campaign_party.h"
#include "opengold/character.h"
#include "opengold/character_creator.h"
#include "opengold/coin_purse.h"
#include "opengold/dice.h"
#include "opengold/rules.h"
#include "opengold/rolf_tour.h"
#include "opengold/scroll_key.h"
#include "opengold/srd5.h"
#include "spell_table.h"
#include "test_support.h"
#include "tour_access.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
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
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace opengold;
using namespace opengold::rules;
namespace table = opengold::srd5::detail;

namespace
{
using opengold::test::check;
using opengold::test::logged;
using table::CharacterClass;

// ---------------------------------------------------------------------------
// The cast: creatures and characters every case shares.
// ---------------------------------------------------------------------------

constexpr std::array<std::string_view, 6> ability_names{"Strength",     "Dexterity", "Constitution",
                                                        "Intelligence", "Wisdom",    "Charisma"};

// A creature with 1000 Hit Points that acts last. Its melee attack hits on
// anything but a natural 1, for 1d2 and `strength` more.
std::string creature_rows(const std::string &name, int armor_class, int strength,
                          const std::array<int, 6> &saves, std::string_view type = "humanoid",
                          int initiative = -10, int casting = 0, int hit_points = 1000)
{
    std::string rows = "creature " + name + " " + std::to_string(armor_class) + " " +
                       std::to_string(hit_points) + " " + std::to_string(initiative) +
                       " 30 30 1 2 " + std::to_string(strength) + " 0 0 0 0 0 0 0 0 " +
                       std::to_string(casting) + " 4 0\nsaves " + name;
    for (const int save : saves)
    {
        rows += " " + std::to_string(save);
    }
    return rows + "\ntype " + name + " " + std::string(type) + "\n";
}

std::array<int, 6> all_saves(int bonus)
{
    std::array<int, 6> saves{};
    saves.fill(bonus);
    return saves;
}

std::array<int, 6> all_saves_but(std::size_t ability, int bonus, int other)
{
    auto saves = all_saves(other);
    saves.at(ability) = bonus;
    return saves;
}

// Every spell with a level, as an innate power of `name`, cast without a slot
// at the spell's own level.
std::string knows_every_spell(const std::string &name)
{
    std::string row = "innate " + name + " A 15 action";
    for (const auto &spell : table::spell_table())
    {
        if (spell.level > 0)
        {
            row += " " + std::string(spell.id);
        }
    }
    return row + "\n";
}

constexpr int always = 30; // a save bonus that beats every Difficulty Class here
constexpr int never = -10; // and one that reaches none

// Creatures that act first and hold one monster power each, with the Difficulty
// Class and the Recharge of the SRD's stat block that has it.
std::string monster_powers()
{
    std::string rows;
    for (const std::string name : {"basilisk_like", "ankheg_like", "bronze_like", "legend"})
    {
        rows += creature_rows(name, 1, 0, all_saves(always), "monstrosity", 20, 10);
    }
    return rows + "petrifying_gaze basilisk_like 12 4\nbreath ankheg_like acid_spray 12 6\n" +
           "breath bronze_like lightning_breath 19 5\nmultiattack bronze_like 3\n" +
           "repulsion_breath bronze_like 19\nlegendary legend 3 thunderclap\n";
}

// The SRD rules plus the creatures the cases use:
// - weak fails every save and strong makes every one, as does friend, who
//   often acts before them; inept_N fails only ability N's saves and apt_N
//   makes only those;
// - brute is weak and hits for 31 or 32; armored has AC 40;
// - immune_<type> is weak and takes no damage of the type;
// - bones is Undead, wolfish a Beast and spirit a Fiend, all weak;
// - plated wears metal armor; frail has 100 Hit Points;
// - mage acts first and knows every spell: DC 18, attacks at +10, and, being a
//   creature, adds no modifier to damage. rival is the same but acts last, as
//   does novice, which fails every save; clumsy attacks at only +5;
// - wavering may make or fail a save; a snake is one to Snake Charm.
const RulesModule &test_rules()
{
    static const std::unique_ptr<RulesModule> rules = []
    {
        const auto path =
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/rules/srd-5.2.1/combat.rules";
        std::ifstream in(path);
        check(bool(in), "Read the SRD combat rules");
        std::string text{std::istreambuf_iterator<char>(in), {}};
        text += "\n" + creature_rows("weak", 1, 0, all_saves(never)) +
                creature_rows("strong", 1, 0, all_saves(always)) +
                creature_rows("friend", 1, 0, all_saves(always), "humanoid", 5) +
                creature_rows("brute", 1, 30, all_saves(never)) +
                creature_rows("armored", 40, 0, all_saves(never)) +
                creature_rows("bones", 1, 30, all_saves(never), "undead") +
                creature_rows("wolfish", 1, 0, all_saves(never), "beast") +
                creature_rows("spirit", 1, 30, all_saves(never), "fiend") +
                creature_rows("plated", 1, 0, all_saves(never)) +
                "equipment plated metal_armor test plate\n" +
                creature_rows("frail", 1, 0, all_saves(never), "humanoid", -10, 0, 100);
        for (std::size_t ability = 0; ability < ability_names.size(); ++ability)
        {
            const auto number = std::to_string(ability);
            text += creature_rows("inept_" + number, 1, 0, all_saves_but(ability, never, always)) +
                    creature_rows("apt_" + number, 1, 0, all_saves_but(ability, always, never));
        }
        for (const std::string type :
             {"acid", "bludgeoning", "cold", "fire", "force", "lightning", "necrotic", "piercing",
              "poison", "psychic", "radiant", "slashing", "thunder"})
        {
            text += creature_rows("immune_" + type, 1, 0, all_saves(never)) + "affinity immune_" +
                    type + " ward immunity " + type + "\n";
        }
        text += creature_rows("mage", 1, 0, all_saves(always), "humanoid", 20, 10) +
                knows_every_spell("mage") +
                creature_rows("rival", 1, 0, all_saves(always), "humanoid", -10, 10) +
                knows_every_spell("rival") +
                creature_rows("novice", 1, 0, all_saves(never), "humanoid", -10, 10) +
                knows_every_spell("novice") +
                "creature clumsy 1 1000 -10 30 5 1 2 0 0 0 0 0 0 0 0 0 0 4 0\n" +
                creature_rows("wavering", 1, 0, all_saves(2)) +
                creature_rows("snake", 1, 0, all_saves(always), "beast") + monster_powers();
        return srd5::parse_content(text);
    }();
    return *rules;
}

// The classes by the letter this file's tables use.
struct ClassLetter
{
    char letter{};
    CharacterClass klass{};
    std::string_view name;
    std::size_t casting_ability{}; // its place in CharacterDraft::rolls
};

constexpr std::array caster_classes{ClassLetter{'B', CharacterClass::bard, "bard", 5},
                                    ClassLetter{'C', CharacterClass::cleric, "cleric", 4},
                                    ClassLetter{'D', CharacterClass::druid, "druid", 4},
                                    ClassLetter{'P', CharacterClass::paladin, "paladin", 5},
                                    ClassLetter{'R', CharacterClass::ranger, "ranger", 4},
                                    ClassLetter{'S', CharacterClass::sorcerer, "sorcerer", 5},
                                    ClassLetter{'K', CharacterClass::warlock, "warlock", 5},
                                    ClassLetter{'W', CharacterClass::wizard, "wizard", 3}};

const ClassLetter &class_of(char letter)
{
    const auto *const found =
        std::find_if(caster_classes.data(), caster_classes.data() + caster_classes.size(),
                     [&](const ClassLetter &row)
                     {
                         return row.letter == letter;
                     });
    check(found != caster_classes.data() + caster_classes.size(), "A known class letter");
    return *found;
}

// The class level at which the SRD gives a class slots of the spell's level:
// 1, 3, 5 and so on, but 1, 5, 9 and 13 for the Paladin and the Ranger.
constexpr unsigned unlock_level(char klass, unsigned spell_level)
{
    if (spell_level < 2)
    {
        return 1;
    }
    const bool half_caster = klass == 'P' || klass == 'R';
    return half_caster ? 4 * spell_level - 3 : 2 * spell_level - 1;
}

// Fills every training group still open with its first options.
void fill_training(CharacterDraft &draft)
{
    const auto creation = srd5::character_rules();
    for (bool filled = true; filled;)
    {
        filled = false;
        for (const auto &group : creation->training_options(draft))
        {
            if (draft.training.contains(group.id))
            {
                continue;
            }
            for (unsigned n = 0; n < group.count; ++n)
            {
                draft.training[group.id].push_back(group.options.at(n).id);
            }
            filled = true;
            break;
        }
    }
}

struct Origin
{
    std::string species{"human"};
    std::string cantrip; // known besides the class's usual ones, when not empty
    std::string spell;   // prepared at its last level-up, when not empty
};

std::vector<std::string> starting_cantrips(char klass)
{
    switch (klass)
    {
    case 'B':
        return {"vicious_mockery", "starry_wisp"};
    case 'C':
        return {"sacred_flame", "guidance", "resistance"};
    case 'D':
        return {"shillelagh", "produce_flame"};
    case 'S':
        return {"sorcerous_burst", "fire_bolt", "ray_of_frost", "shocking_grasp"};
    case 'K':
        return {"eldritch_blast", "chill_touch"};
    case 'W':
        return {"fire_bolt", "ray_of_frost", "chill_touch"};
    default:
        return {};
    }
}

std::vector<std::string> starting_spells(char klass)
{
    switch (klass)
    {
    case 'B':
        return {"cure_wounds", "healing_word", "sleep", "bane"};
    case 'C':
        return {"cure_wounds", "healing_word", "bless", "shield_of_faith"};
    case 'D':
        return {"cure_wounds", "entangle", "faerie_fire", "thunderwave"};
    case 'P':
        return {"cure_wounds", "searing_smite"};
    case 'R':
        return {"cure_wounds", "ensnaring_strike"};
    case 'S':
        return {"magic_missile", "shield"};
    case 'K':
        return {"hex", "hellish_rebuke"};
    default:
        return {"magic_missile", "burning_hands", "shield",
                "mage_armor",    "false_life",    "thunderwave"};
    }
}

// The choices of the level-up to `level`, `spell` among them when not empty.
AdvancementChoice level_up(const CharacterSheet &sheet, unsigned level, const std::string &spell)
{
    auto choice = test_rules().default_advancement(sheet);
    if (spell.empty() ||
        std::find(choice.spells.begin(), choice.spells.end(), spell) != choice.spells.end())
    {
        return choice;
    }
    if (choice.spell_learning)
    {
        const auto book = choice.spell_learning->find("spellbook:" + std::to_string(level));
        if (book != choice.spell_learning->end())
        {
            if (!std::erase(choice.spells, book->second.front()))
            {
                choice.spells.pop_back();
            }
            book->second.front() = spell;
            choice.spells.push_back(spell);
            return choice;
        }
    }
    choice.spells.back() = spell;
    return choice;
}

// A character of the class and level: 18 (+4) in its spellcasting ability and
// 15 in the others, raised by the rules' default level-ups. Built once each.
const Character &hero_character(char klass, unsigned level, const Origin &origin = {})
{
    static std::map<std::string, Character> built;
    const auto key =
        klass + std::to_string(level) + origin.species + "," + origin.cantrip + "," + origin.spell;
    if (const auto found = built.find(key); found != built.end())
    {
        return found->second;
    }
    const auto &row = class_of(klass);
    CharacterDraft draft;
    draft.race = origin.species;
    draft.gender = "female";
    draft.character_class = row.name;
    draft.background = "sage";
    draft.alignment = "neutral_good";
    draft.name = "Hero";
    draft.rolled = true;
    for (auto &roll : draft.rolls)
    {
        roll = {{6, 5, 4, 1}, 3};
    }
    draft.rolls.at(row.casting_ability) = {{6, 6, 6, 1}, 3};
    auto cantrips = starting_cantrips(klass);
    if (!origin.cantrip.empty() &&
        std::find(cantrips.begin(), cantrips.end(), origin.cantrip) == cantrips.end())
    {
        cantrips.front() = origin.cantrip;
    }
    draft.cantrips = std::move(cantrips);
    const auto spells = starting_spells(klass);
    if (klass == 'W')
    {
        const std::vector<std::string> prepared(spells.begin(), spells.begin() + 4);
        draft.spells = SpellChoices{{{"spellbook:1", spells}}, prepared, {}, {}};
    }
    else
    {
        draft.spells = SpellChoices{{}, spells, {}, {}};
    }
    fill_training(draft);
    Character made(*srd5::character_rules(), draft, {});
    VitalState life{made.sheet().hit_points, false, {}};
    while (made.sheet().level < static_cast<int>(level))
    {
        const auto next = static_cast<unsigned>(made.sheet().level) + 1;
        const auto learned = next == level ? origin.spell : std::string();
        check(made.advance(test_rules(), life, level_up(made.sheet(), next, learned)),
              "An ordinary level-up");
    }
    return built.emplace(key, std::move(made)).first->second;
}

const CharacterSheet &hero(char klass, unsigned level, const Origin &origin = {})
{
    return hero_character(klass, level, origin).sheet();
}

// Writes the spells into a Wizard's book over the latest ones it learned.
void write_in_book(CharacterSheet &sheet, const std::vector<std::string> &spells)
{
    auto entry = sheet.grants.rbegin();
    for (const auto &spell : spells)
    {
        const bool written = std::any_of(sheet.grants.begin(), sheet.grants.end(),
                                         [&](const auto &grant)
                                         {
                                             return grant.id == "spell:" + spell;
                                         });
        if (written)
        {
            continue;
        }
        entry = std::find_if(entry, sheet.grants.rend(),
                             [&](const auto &grant)
                             {
                                 return grant.id.starts_with("spell:") &&
                                        grant.source_id == "class:wizard:spellcasting" &&
                                        grant.choices.contains("access") &&
                                        grant.choices.at("access") == "spellbook" &&
                                        std::find(spells.begin(), spells.end(),
                                                  grant.id.substr(6)) == spells.end();
                             });
        check(entry != sheet.grants.rend(), "A spellbook entry to replace");
        std::erase(sheet.prepared_spells, entry->id.substr(6));
        entry->id = "spell:" + spell;
    }
}

// The hero's sheet with `spells` prepared in place of its first ones.
CharacterSheet preparing(char klass, unsigned level, const std::vector<std::string> &spells)
{
    auto sheet = hero(klass, level);
    if (klass == 'W')
    {
        write_in_book(sheet, spells);
    }
    auto &prepared = sheet.prepared_spells;
    for (const auto &spell : spells)
    {
        std::erase(prepared, spell);
    }
    for (std::size_t n = 0; n < spells.size(); ++n)
    {
        if (n < prepared.size())
        {
            prepared[n] = spells[n];
        }
        else
        {
            prepared.push_back(spells[n]);
        }
    }
    return sheet;
}

// ---------------------------------------------------------------------------
// Running a fight.
// ---------------------------------------------------------------------------

using Fight = std::unique_ptr<CombatSession>;

Participant creature(EntityId id, std::string kind, Cell cell, Side side = Side::opposition)
{
    Participant made;
    made.id = id;
    made.name = "Creature " + std::to_string(id);
    made.definition = std::move(kind);
    made.side = side;
    made.cell = cell;
    return made;
}

Participant character(EntityId id, const CharacterSheet &sheet, Cell cell,
                      const std::vector<std::string> &gear = {"quarterstaff"},
                      std::optional<VitalState> state = {})
{
    Participant made;
    made.id = id;
    made.name = "Hero " + std::to_string(id);
    made.definition = "campaign-character";
    made.cell = cell;
    made.character_profile = test_rules().character_profile(sheet, gear).data;
    made.state = std::move(state);
    return made;
}

constexpr EntityId caster = 1, target = 2, ally = 3, other = 4;

CombatantView unit(const CombatSession &c, EntityId id)
{
    for (const auto &combatant : c.snapshot().combatants)
    {
        if (combatant.id == id)
        {
            return combatant;
        }
    }
    throw std::runtime_error("Missing combatant " + std::to_string(id));
}

int hit_points(const CombatSession &c, EntityId id)
{
    return unit(c, id).hit_points;
}

bool offered(const CombatSession &c, std::string_view verb, EntityId at = 0)
{
    const auto commands = c.legal_commands();
    return std::any_of(commands.begin(), commands.end(),
                       [&](const auto &command)
                       {
                           return command.verb == verb && (!at || command.target == at);
                       });
}

bool submit(CombatSession &c, std::string_view verb, EntityId at = 0)
{
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == verb && (!at || command.target == at))
        {
            return c.submit(command);
        }
    }
    return false;
}

bool submit_cell(CombatSession &c, std::string_view verb, Cell cell)
{
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == verb && command.destination == cell)
        {
            return c.submit(command);
        }
    }
    return false;
}

void end_turn(CombatSession &c)
{
    // A creature that must flee ends its turn only once it has run.
    for (unsigned steps = 0; steps < 4 && !offered(c, "end") && !offered(c, "decline"); ++steps)
    {
        check(submit(c, "move") || submit(c, "dash"), "Run");
    }
    check(submit(c, "end") || submit(c, "decline"), "End a turn");
}

void to_turn(CombatSession &c, EntityId id)
{
    for (unsigned turns = 0; c.snapshot().actor != id && turns < 40; ++turns)
    {
        end_turn(c);
    }
    check(c.snapshot().actor == id, "Reach the turn of " + std::to_string(id));
}

// The start of the creature's next turn, ending its present one.
void to_next_turn(CombatSession &c, EntityId id)
{
    if (c.snapshot().actor == id)
    {
        end_turn(c);
    }
    to_turn(c, id);
}

constexpr int field_width = 24, field_height = 12;

// A fight on an open field, on combatant 1's turn.
Fight fight(std::vector<Participant> participants, std::uint64_t seed = 1,
            Cell field = {field_width, field_height}, std::span<const Cell> walls = {})
{
    Encounter encounter;
    const auto squares = static_cast<std::size_t>(field.x) * static_cast<std::size_t>(field.y);
    encounter.battlefield.width = field.x;
    encounter.battlefield.height = field.y;
    encounter.battlefield.terrain = std::vector<Terrain>(squares);
    for (const auto wall : walls)
    {
        encounter.battlefield.terrain[wall.y * field.x + wall.x] = Terrain::obstacle;
    }
    encounter.battlefield.plants = std::vector<bool>(squares, true);
    encounter.participants = std::move(participants);
    auto c = test_rules().create(encounter, seed);
    opengold::test::keep_initiative(*c);
    to_turn(*c, caster);
    return c;
}

// The fight on the first seed that puts combatants 1, 3 and 2 in that order, so
// that the ally acts before the creature the caster picked.
Fight fight_in_order(const std::vector<Participant> &participants)
{
    for (std::uint64_t seed = 1; seed <= 200; ++seed)
    {
        auto c = fight(participants, seed);
        const auto order = c->snapshot().combatants;
        if (order.at(0).id == caster && order.at(1).id == ally && order.at(2).id == target)
        {
            return c;
        }
    }
    throw std::runtime_error("No seed orders the fight");
}

// The same fight, to try something without changing the first.
Fight copy_of(const CombatSession &c)
{
    return test_rules().restore(c.save());
}

// Casts at a creature, stopping there when the spell could take more, or at a
// square when the spell is aimed at one, or on the caster itself.
void cast(CombatSession &c, const std::string &verb, EntityId at)
{
    const auto commands = c.legal_commands();
    const bool aims = std::any_of(commands.begin(), commands.end(),
                                  [&](const auto &command)
                                  {
                                      return command.verb == verb && command.aims_area;
                                  });
    if (aims)
    {
        const auto cell = unit(c, at).cell;
        check(submit(c, verb) && submit_cell(c, "area_move", cell) && submit(c, "area_cast"),
              "Aim " + verb);
        return;
    }
    check(submit(c, verb, at) || submit(c, verb), "Cast " + verb);
    // Each dart or ray of a spell is aimed on its own: all at the one creature.
    while (c.snapshot().spell_targeting)
    {
        check(submit(c, "spell_cast") || submit(c, verb, at), "Finish casting " + verb);
    }
    if (c.snapshot().area_targeting)
    {
        check(submit(c, "area_cast"), "Finish casting " + verb);
    }
}

void cast_at(CombatSession &c, const std::string &verb, Cell cell)
{
    check(submit(c, verb) && submit_cell(c, "area_move", cell) && submit(c, "area_cast"),
          "Cast " + verb + " at a square");
}

void fireball_stops_at_wall()
{
    std::array<Cell, field_height> wall;
    for (int y = 0; y < field_height; ++y)
    {
        wall[y] = {9, y};
    }
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party),
               creature(ally, "friend", {8, 6}, Side::party), creature(target, "inept_1", {10, 5})},
              1, {field_width, field_height}, wall);
    check(submit(*c, "fireball_innate") && submit_cell(*c, "area_move", {10, 5}),
          "The caster can send Fireball toward the wall");
    const auto aiming = c->snapshot().area_targeting;
    check(aiming && aiming->projectile && aiming->projectile->wall &&
              aiming->projectile->wall->point.x == 9.0 &&
              aiming->projectile->wall->point.y == 5.5 &&
              std::ranges::find(aiming->cells, Cell{8, 6}) != aiming->cells.end() &&
              std::ranges::find(aiming->cells, Cell{10, 5}) == aiming->cells.end(),
          "Fireball's displayed impact and blast stop on the near side of the wall");
    check(submit(*c, "area_cast") && unit(*c, ally).hit_points < 1000 &&
              unit(*c, target).hit_points == 1000,
          "Fireball damages the near-side creature but never the target behind the wall");
}

void area_aims_at_solid_terrain()
{
    const Cell wall{5, 5};
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, "inept_1", {6, 5})},
              1, {field_width, field_height}, std::array{wall, Cell{23, 5}});
    check(submit(*c, "stinking_cloud_innate") && submit_cell(*c, "area_move", wall),
          "Stinking Cloud can be centered on a wall");
    const auto aiming = c->snapshot().area_targeting;
    check(aiming && !aiming->cells.empty() &&
              std::ranges::find(aiming->cells, wall) == aiming->cells.end(),
          "SRD's cloud preview excludes the wall and includes reachable ground");
    check(!submit_cell(*c, "area_move", {23, 5}) && submit(*c, "area_cast"),
          "An out-of-range wall is unavailable without losing the chosen aim");
    const auto &covered = c->snapshot().obscured;
    check(std::ranges::find(covered, wall) == covered.end() &&
              std::ranges::find(covered, Cell{6, 5}) != covered.end(),
          "The persistent cloud occupies open terrain only");
}

// Whether the game shows the creature a condition whose name starts so.
bool shows(const CombatSession &c, EntityId id, std::string_view condition)
{
    const auto effects = unit(c, id).status_effects;
    return std::any_of(effects.begin(), effects.end(),
                       [&](const auto &shown)
                       {
                           return shown.name.source.starts_with(condition);
                       });
}

bool concentrating(const CombatSession &c, EntityId id)
{
    return unit(c, id).status.find("Concentrating") != std::string::npos;
}

// Spell slots of a level left: the saved state lists them after its tag and
// Second Winds.
unsigned slots(const VitalState &state, unsigned level)
{
    std::istringstream in(state.resources);
    std::string tag;
    unsigned winds{}, count{};
    in >> tag >> winds;
    for (unsigned n = 1; n <= level; ++n)
    {
        in >> count;
    }
    return count;
}

std::size_t log_size(const CombatSession &c)
{
    return c.snapshot().log().size();
}

// The log lines from line `since` on that contain `text`.
std::vector<std::string> lines_with(const CombatSession &c, std::string_view text,
                                    std::size_t since = 0)
{
    std::vector<std::string> found;
    const auto log = c.snapshot().log();
    for (auto line = since; line < log.size(); ++line)
    {
        if (log[line].find(text) != std::string::npos)
        {
            found.push_back(log[line]);
        }
    }
    return found;
}

// Whether the creature was asked for a saving throw, from log line `since` on.
bool asked_to_save(const CombatSession &c, EntityId id, std::size_t since = 0)
{
    const auto name = unit(c, id).name + " ";
    const auto saves = lines_with(c, " save: ", since);
    return std::any_of(saves.begin(), saves.end(),
                       [&](const auto &line)
                       {
                           return line.starts_with(name);
                       });
}

// ---------------------------------------------------------------------------
// Dice.
// ---------------------------------------------------------------------------

struct Dice
{
    int count{}, sides{}, bonus{};
};

std::vector<RolledDie> observed_dice;

void observe_die(int sides, int result)
{
    observed_dice.push_back({sides, result});
}

class DiceWatch
{
  public:
    DiceWatch()
    {
        observed_dice.clear();
        dice_observer.store(&observe_die);
    }

    ~DiceWatch()
    {
        dice_observer.store(nullptr);
    }

    DiceWatch(const DiceWatch &) = delete;
    DiceWatch &operator=(const DiceWatch &) = delete;
    DiceWatch(DiceWatch &&) = delete;
    DiceWatch &operator=(DiceWatch &&) = delete;
};

// The dice the rules roll while an action runs, in order.
template <class Action> std::vector<RolledDie> dice_of(Action &&act)
{
    const DiceWatch watch;
    std::forward<Action>(act)();
    return observed_dice;
}

// The results of the dice with that many sides.
std::vector<int> results(const std::vector<RolledDie> &rolled, int sides)
{
    std::vector<int> found;
    for (const auto &die : rolled)
    {
        if (die.sides == sides)
        {
            found.push_back(die.result);
        }
    }
    return found;
}

int count_of(const std::vector<RolledDie> &rolled, int sides)
{
    return static_cast<int>(results(rolled, sides).size());
}

int total(std::span<const int> values)
{
    int sum = 0;
    for (const int value : values)
    {
        sum += value;
    }
    return sum;
}

int sum_of(const std::vector<RolledDie> &rolled, int sides)
{
    return total(results(rolled, sides));
}

std::string text_of(const Dice &dice)
{
    return std::to_string(dice.count) + "d" + std::to_string(dice.sides) +
           (dice.bonus ? " + " + std::to_string(dice.bonus) : "");
}

// ---------------------------------------------------------------------------
// Attacks, for the effects that change them.
// ---------------------------------------------------------------------------

// One attack on the attacker's turn (its next, if it has acted), the target
// declining every reaction.
struct Attack
{
    std::string roll; // the log's line
    int damage{};
    std::vector<RolledDie> dice;

    [[nodiscard]] bool hit() const
    {
        return roll.find(" hits ") != std::string::npos;
    }

    [[nodiscard]] bool advantage() const
    {
        return roll.find("(advantage)") != std::string::npos;
    }

    [[nodiscard]] bool disadvantage() const
    {
        return roll.find("(disadvantage)") != std::string::npos;
    }

    // What it added to the d20.
    [[nodiscard]] int bonus() const
    {
        return std::stoi(roll.substr(roll.find(" + ", roll.find("d20 ")) + 3));
    }

    [[nodiscard]] bool critical() const
    {
        return roll.find("d20 20 ") != std::string::npos;
    }
};

Attack attack(CombatSession &c, EntityId attacker, EntityId defender,
              std::string_view verb = "melee")
{
    to_turn(c, attacker);
    if (!offered(c, verb, defender))
    {
        to_next_turn(c, attacker);
    }
    const auto since = log_size(c);
    const int before = hit_points(c, defender);
    auto dice = dice_of(
        [&]
        {
            check(submit(c, verb, defender), "Attack with " + std::string(verb));
        });
    while (submit(c, "decline"))
    {
    }
    const auto rolls = lines_with(c, " -> " + unit(c, defender).name + ": d20 ", since);
    check(!rolls.empty(), "An attack roll is logged");
    return {rolls.front(), before - hit_points(c, defender), std::move(dice)};
}

struct Struck
{
    Fight fight;
    Attack attack;
};

using Setup = std::function<Fight(std::uint64_t)>;

// The first seed's fight in which the attack hits without a natural 20, whose
// extra dice would blur the numbers.
Struck first_hit(const Setup &setup, EntityId attacker, EntityId defender,
                 std::string_view verb = "melee")
{
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c = setup(seed);
        auto struck = attack(*c, attacker, defender, verb);
        if (struck.hit() && !struck.critical())
        {
            return {std::move(c), std::move(struck)};
        }
    }
    throw std::runtime_error("No seed hits");
}

// Runs `act` for successive seeds until it returns true.
void on_some_seed(const std::string &what, const std::function<bool(std::uint64_t)> &act)
{
    for (std::uint64_t seed = 1; seed <= 80; ++seed)
    {
        if (act(seed))
        {
            return;
        }
    }
    check(false, "No seed shows " + what);
}

// How a creature rolled its save against a spell cast at it.
enum class SaveRoll
{
    even,   // one d20
    better, // the higher of two
    worse,  // the lower of two
};

// The first save the creature makes, on a seed whose two dice differ.
SaveRoll save_against(const Setup &setup, EntityId from, const std::string &verb, EntityId saver)
{
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto c = setup(seed);
        to_turn(*c, from);
        const auto since = log_size(*c);
        const auto dice = results(dice_of(
                                      [&]
                                      {
                                          cast(*c, verb, saver);
                                      }),
                                  20);
        const auto saves = lines_with(*c, unit(*c, saver).name + " ", since);
        const auto save = std::find_if(saves.begin(), saves.end(),
                                       [](const auto &line)
                                       {
                                           return line.find(" save: d20 ") != std::string::npos;
                                       });
        check(save != saves.end(), verb + " asks for a save");
        if (dice.size() == 1)
        {
            return SaveRoll::even;
        }
        check(dice.size() == 2, verb + " asks for one save");
        if (dice[0] == dice[1])
        {
            continue;
        }
        const int counted = std::stoi(save->substr(save->find(" d20 ") + 5));
        return counted == std::max(dice[0], dice[1]) ? SaveRoll::better : SaveRoll::worse;
    }
    throw std::runtime_error("No seed rolls two different dice");
}

// Spells that ask for a save with each ability, in the abilities' order.
constexpr std::array<std::string_view, 6> asks_for{
    "telekinesis_innate",  "disintegrate_innate",      "blight_innate",
    "befuddlement_innate", "phantasmal_killer_innate", "banishment_innate"};

// ---------------------------------------------------------------------------
// What each spell's heading says: level, classes, range, casting time and
// Concentration.
// ---------------------------------------------------------------------------

// `classes` are the SRD's lists: B Bard, C Cleric, D Druid, P Paladin,
// R Ranger, S Sorcerer, K Warlock, W Wizard.
struct Listed
{
    std::string_view id;
    unsigned level{};
    std::string_view classes;
    int range{};         // in feet; 0 when its case, or none, measures it
    bool bonus_action{}; // cast with a Bonus Action
    bool concentration{};
    bool fights{true}; // cast on a turn of a fight, so its cost is checked here
};

// The recorded departures from the SRD's headings:
// - Spiritual Weapon, Arcane Sword and Conjure Fey are aimed at the creature
//   the summoned thing strikes, 5 feet beyond the spell's own range;
// - Call Lightning's bolt falls within the 60 feet of its cloud, Revivify
//   reaches 10 feet, and the minute of casting that Magic Circle and
//   Regenerate take is ten rounds of Concentration (FEATS-GUIDE.md, under the
//   four spells' names);
// - Find Traps, cast in camp, is the Cleric's alone, and Enhance Ability is
//   only on scrolls (SRD-CONTENT-REFERENCE.md, MAGIC-6).
constexpr std::array listed_spells{
    Listed{.id = "chill_touch", .level = 0, .classes = "SKW", .range = 5},
    Listed{.id = "shocking_grasp", .level = 0, .classes = "SW", .range = 5},
    Listed{.id = "eldritch_blast", .level = 0, .classes = "K", .range = 120},
    Listed{.id = "ray_of_frost", .level = 0, .classes = "SW", .range = 60},
    Listed{.id = "sacred_flame", .level = 0, .classes = "C", .range = 60},
    Listed{.id = "poison_spray", .level = 0, .classes = "DSKW", .range = 30},
    Listed{.id = "fire_bolt", .level = 0, .classes = "SW", .range = 120},
    Listed{.id = "magic_missile", .level = 1, .classes = "SW", .range = 120},
    Listed{.id = "scorching_ray", .level = 2, .classes = "SW", .range = 120},
    Listed{.id = "blindness", .level = 2, .classes = "BCSW", .range = 120},
    Listed{.id = "cure_wounds", .level = 1, .classes = "BCDPR", .range = 5},
    Listed{.id = "inflict_wounds", .level = 1, .classes = "C", .range = 5},
    Listed{.id = "divine_smite", .level = 1, .classes = "P", .bonus_action = true, .fights = false},
    Listed{
        .id = "searing_smite", .level = 1, .classes = "P", .bonus_action = true, .fights = false},
    Listed{.id = "shining_smite",
           .level = 2,
           .classes = "P",
           .bonus_action = true,
           .concentration = true,
           .fights = false},
    Listed{.id = "ensnaring_strike",
           .level = 1,
           .classes = "R",
           .bonus_action = true,
           .concentration = true,
           .fights = false},
    Listed{.id = "entangle", .level = 1, .classes = "DR", .range = 90, .concentration = true},
    Listed{.id = "fog_cloud", .level = 1, .classes = "DRSW", .range = 120, .concentration = true},
    Listed{.id = "guiding_bolt", .level = 1, .classes = "C", .range = 120},
    Listed{.id = "bane", .level = 1, .classes = "BCK", .range = 30, .concentration = true},
    Listed{
        .id = "hold_person", .level = 2, .classes = "BCDSKW", .range = 60, .concentration = true},
    Listed{.id = "sanctuary", .level = 1, .classes = "C", .range = 30, .bonus_action = true},
    Listed{.id = "warding_bond", .level = 2, .classes = "CP", .range = 5},
    Listed{.id = "protection_from_poison", .level = 2, .classes = "CDPR", .range = 5},
    Listed{.id = "resistance", .level = 0, .classes = "CD", .range = 5, .concentration = true},
    Listed{.id = "guidance", .level = 0, .classes = "CD", .range = 5, .concentration = true},
    Listed{.id = "silence", .level = 2, .classes = "BCR", .range = 120, .concentration = true},
    Listed{.id = "spiritual_weapon",
           .level = 2,
           .classes = "C",
           .range = 65,
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "prayer_of_healing", .level = 2, .classes = "CP", .fights = false},
    Listed{.id = "burning_hands", .level = 1, .classes = "SW"},
    Listed{.id = "thunderwave", .level = 1, .classes = "BDSW"},
    Listed{.id = "shatter", .level = 2, .classes = "BSW", .range = 60},
    Listed{.id = "mage_armor", .level = 1, .classes = "SW", .range = 5},
    Listed{.id = "false_life", .level = 1, .classes = "SW"},
    Listed{.id = "expeditious_retreat",
           .level = 1,
           .classes = "SKW",
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "ray_of_sickness", .level = 1, .classes = "SW", .range = 60},
    Listed{.id = "ice_knife", .level = 1, .classes = "DSW", .range = 60},
    Listed{.id = "chromatic_orb", .level = 1, .classes = "SW", .range = 90},
    Listed{.id = "acid_splash", .level = 0, .classes = "SW", .range = 60},
    Listed{.id = "sleep", .level = 1, .classes = "BSW", .range = 60, .concentration = true},
    Listed{
        .id = "hideous_laughter", .level = 1, .classes = "BKW", .range = 30, .concentration = true},
    Listed{.id = "color_spray", .level = 1, .classes = "BSW"},
    Listed{.id = "grease", .level = 1, .classes = "SW", .range = 60},
    Listed{.id = "web", .level = 2, .classes = "SW", .range = 60, .concentration = true},
    Listed{.id = "shield", .level = 1, .classes = "SW", .fights = false},
    Listed{.id = "misty_step", .level = 2, .classes = "SKW", .bonus_action = true},
    Listed{.id = "acid_arrow", .level = 2, .classes = "W", .range = 90},
    Listed{.id = "mind_spike", .level = 2, .classes = "SKW", .range = 120, .concentration = true},
    Listed{.id = "ray_of_enfeeblement",
           .level = 2,
           .classes = "KW",
           .range = 60,
           .concentration = true},
    Listed{.id = "blur", .level = 2, .classes = "SW", .concentration = true},
    Listed{.id = "mirror_image", .level = 2, .classes = "BSKW"},
    Listed{.id = "magic_weapon", .level = 2, .classes = "PRSW", .range = 5, .bonus_action = true},
    Listed{.id = "invisibility", .level = 2, .classes = "BSKW", .range = 5, .concentration = true},
    Listed{.id = "see_invisibility", .level = 2, .classes = "BSW"},
    Listed{.id = "darkness", .level = 2, .classes = "SKW", .range = 60, .concentration = true},
    Listed{
        .id = "flaming_sphere", .level = 2, .classes = "DSW", .range = 60, .concentration = true},
    Listed{
        .id = "enlarge_reduce", .level = 2, .classes = "BDSW", .range = 30, .concentration = true},
    Listed{.id = "true_strike", .level = 0, .classes = "BSKW"},
    Listed{.id = "dragons_breath",
           .level = 2,
           .classes = "SW",
           .range = 5,
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "charm_person", .level = 1, .classes = "BDSKW", .range = 30},
    Listed{.id = "gust_of_wind", .level = 2, .classes = "DRSW", .concentration = true},
    Listed{.id = "sorcerous_burst", .level = 0, .classes = "S", .range = 120},
    Listed{.id = "hex",
           .level = 1,
           .classes = "K",
           .range = 90,
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "hellish_rebuke", .level = 1, .classes = "K", .range = 60, .fights = false},
    Listed{.id = "vicious_mockery", .level = 0, .classes = "B", .range = 60},
    Listed{.id = "starry_wisp", .level = 0, .classes = "BD", .range = 60},
    Listed{.id = "dissonant_whispers", .level = 1, .classes = "B", .range = 60},
    Listed{.id = "faerie_fire", .level = 1, .classes = "BD", .range = 60, .concentration = true},
    Listed{.id = "knock", .level = 2, .classes = "BSW", .fights = false},
    Listed{.id = "spare_the_dying", .level = 0, .classes = "CD", .range = 15},
    Listed{.id = "aid", .level = 2, .classes = "BCDPR", .range = 30},
    Listed{.id = "lesser_restoration",
           .level = 2,
           .classes = "BCDPR",
           .range = 5,
           .bonus_action = true},
    Listed{.id = "shield_of_faith",
           .level = 1,
           .classes = "CP",
           .range = 60,
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "heroism", .level = 1, .classes = "BP", .range = 5, .concentration = true},
    Listed{.id = "bless", .level = 1, .classes = "CP", .range = 30, .concentration = true},
    Listed{.id = "protection_from_evil_and_good",
           .level = 1,
           .classes = "CDPKW",
           .range = 5,
           .concentration = true},
    Listed{.id = "command", .level = 1, .classes = "BCP", .range = 60},
    Listed{.id = "hunters_mark",
           .level = 1,
           .classes = "R",
           .range = 90,
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "longstrider", .level = 1, .classes = "BDRW", .range = 5},
    Listed{.id = "goodberry", .level = 1, .classes = "DR", .fights = false},
    Listed{.id = "divine_favor", .level = 1, .classes = "P", .bonus_action = true},
    Listed{.id = "healing_word", .level = 1, .classes = "BCD", .range = 60, .bonus_action = true},
    Listed{.id = "shillelagh", .level = 0, .classes = "D", .bonus_action = true},
    Listed{.id = "produce_flame", .level = 0, .classes = "D", .bonus_action = true},
    Listed{.id = "barkskin", .level = 2, .classes = "DR", .range = 5, .bonus_action = true},
    Listed{.id = "flame_blade",
           .level = 2,
           .classes = "DS",
           .bonus_action = true,
           .concentration = true},
    Listed{.id = "moonbeam", .level = 2, .classes = "D", .range = 120, .concentration = true},
    Listed{.id = "spike_growth", .level = 2, .classes = "DR", .range = 150, .concentration = true},
    Listed{.id = "heat_metal", .level = 2, .classes = "BD", .range = 60, .concentration = true},
    Listed{.id = "magic_circle", .level = 3, .classes = "CPKW", .concentration = true},
    Listed{.id = "protection_from_energy",
           .level = 3,
           .classes = "CDRSW",
           .range = 5,
           .concentration = true},
    Listed{
        .id = "conjure_animals", .level = 3, .classes = "DR", .range = 60, .concentration = true},
    Listed{.id = "wind_wall", .level = 3, .classes = "DR", .range = 120, .concentration = true},
    Listed{
        .id = "mass_healing_word", .level = 3, .classes = "BC", .range = 60, .bonus_action = true},
    Listed{.id = "spirit_guardians", .level = 3, .classes = "C", .concentration = true},
    Listed{.id = "bestow_curse", .level = 3, .classes = "BCW", .range = 5, .concentration = true},
    Listed{.id = "animate_dead", .level = 3, .classes = "CW", .range = 10},
    Listed{.id = "contagion", .level = 5, .classes = "CD", .range = 5},
    Listed{.id = "dispel_evil_and_good", .level = 5, .classes = "CP", .concentration = true},
    Listed{.id = "flame_strike", .level = 5, .classes = "C", .range = 60},
    Listed{
        .id = "insect_plague", .level = 5, .classes = "CDS", .range = 300, .concentration = true},
    Listed{.id = "mass_cure_wounds", .level = 5, .classes = "BCD", .range = 60},
    Listed{.id = "greater_restoration", .level = 5, .classes = "BCDPR", .range = 5},
    Listed{.id = "raise_dead", .level = 5, .classes = "BCP", .fights = false},
    Listed{.id = "blade_barrier", .level = 6, .classes = "C", .range = 90, .concentration = true},
    Listed{.id = "create_undead", .level = 6, .classes = "CKW", .range = 10},
    Listed{.id = "harm", .level = 6, .classes = "C", .range = 60},
    Listed{.id = "heal", .level = 6, .classes = "CD", .range = 60},
    Listed{.id = "heroes_feast", .level = 6, .classes = "BCD", .fights = false},
    Listed{.id = "sunbeam", .level = 6, .classes = "CDSW", .concentration = true},
    Listed{.id = "true_seeing", .level = 6, .classes = "BCSKW", .range = 5},
    Listed{.id = "word_of_recall", .level = 6, .classes = "C", .fights = false},
    Listed{
        .id = "conjure_celestial", .level = 7, .classes = "C", .range = 90, .concentration = true},
    Listed{.id = "divine_word", .level = 7, .classes = "C", .bonus_action = true},
    Listed{.id = "fire_storm", .level = 7, .classes = "CDS", .range = 150},
    Listed{.id = "regenerate", .level = 7, .classes = "BCD", .range = 5, .concentration = true},
    Listed{.id = "resurrection", .level = 7, .classes = "BC", .fights = false},
    Listed{.id = "antimagic_field", .level = 8, .classes = "CW", .concentration = true},
    Listed{.id = "earthquake", .level = 8, .classes = "CDS", .concentration = true},
    Listed{.id = "holy_aura", .level = 8, .classes = "C", .concentration = true},
    Listed{.id = "sunburst", .level = 8, .classes = "CDSW", .range = 150},
    Listed{.id = "fireball", .level = 3, .classes = "SW", .range = 150},
    Listed{.id = "lightning_bolt", .level = 3, .classes = "SW"},
    Listed{.id = "counterspell", .level = 3, .classes = "SKW", .range = 60, .fights = false},
    Listed{.id = "haste", .level = 3, .classes = "SW", .range = 30, .concentration = true},
    Listed{.id = "hypnotic_pattern",
           .level = 3,
           .classes = "BSKW",
           .range = 120,
           .concentration = true},
    Listed{.id = "fear", .level = 3, .classes = "BSKW", .concentration = true},
    Listed{.id = "sleet_storm", .level = 3, .classes = "DSW", .range = 150, .concentration = true},
    Listed{
        .id = "stinking_cloud", .level = 3, .classes = "BSW", .range = 90, .concentration = true},
    Listed{.id = "vampiric_touch", .level = 3, .classes = "SKW", .concentration = true},
    Listed{.id = "blink", .level = 3, .classes = "SW"},
    Listed{.id = "tiny_hut", .level = 3, .classes = "BW", .fights = false},
    Listed{.id = "black_tentacles", .level = 4, .classes = "W", .range = 90, .concentration = true},
    Listed{.id = "blight", .level = 4, .classes = "DSKW", .range = 30},
    Listed{.id = "charm_monster", .level = 4, .classes = "BDSKW", .range = 30},
    Listed{.id = "compulsion", .level = 4, .classes = "B", .range = 30, .concentration = true},
    Listed{.id = "confusion", .level = 4, .classes = "BDSW", .range = 90, .concentration = true},
    Listed{.id = "dimension_door", .level = 4, .classes = "BSKW"},
    Listed{.id = "fire_shield", .level = 4, .classes = "DSW"},
    Listed{.id = "greater_invisibility",
           .level = 4,
           .classes = "BSW",
           .range = 5,
           .concentration = true},
    Listed{.id = "ice_storm", .level = 4, .classes = "DSW", .range = 300},
    Listed{.id = "phantasmal_killer",
           .level = 4,
           .classes = "BW",
           .range = 120,
           .concentration = true},
    Listed{.id = "polymorph", .level = 4, .classes = "BDSW", .range = 60, .concentration = true},
    Listed{
        .id = "resilient_sphere", .level = 4, .classes = "W", .range = 30, .concentration = true},
    Listed{.id = "vitriolic_sphere", .level = 4, .classes = "SW", .range = 150},
    Listed{.id = "wall_of_fire", .level = 4, .classes = "DSW", .range = 120, .concentration = true},
    Listed{.id = "faithful_hound", .level = 4, .classes = "W", .range = 30},
    Listed{.id = "conjure_minor_elementals", .level = 4, .classes = "DW", .concentration = true},
    Listed{.id = "arcane_hand", .level = 5, .classes = "SW", .range = 120, .concentration = true},
    Listed{.id = "cloudkill", .level = 5, .classes = "SW", .range = 120, .concentration = true},
    Listed{.id = "cone_of_cold", .level = 5, .classes = "DSW"},
    Listed{
        .id = "conjure_elemental", .level = 5, .classes = "DW", .range = 60, .concentration = true},
    Listed{
        .id = "dominate_person", .level = 5, .classes = "BSW", .range = 60, .concentration = true},
    Listed{.id = "hold_monster", .level = 5, .classes = "BSKW", .range = 90, .concentration = true},
    Listed{.id = "summon_dragon", .level = 5, .classes = "SW", .range = 60, .concentration = true},
    Listed{.id = "wall_of_force", .level = 5, .classes = "W", .range = 120, .concentration = true},
    Listed{
        .id = "wall_of_stone", .level = 5, .classes = "DSW", .range = 120, .concentration = true},
    Listed{.id = "animate_objects", .level = 5, .classes = "BSW", .concentration = true},
    Listed{.id = "mislead", .level = 5, .classes = "BKW", .concentration = true},
    Listed{.id = "telekinesis", .level = 5, .classes = "SW", .range = 60, .concentration = true},
    Listed{.id = "chain_lightning", .level = 6, .classes = "SW", .range = 150},
    Listed{.id = "circle_of_death", .level = 6, .classes = "SKW", .range = 150},
    Listed{.id = "contingency", .level = 6, .classes = "W", .fights = false},
    Listed{.id = "disintegrate", .level = 6, .classes = "SW", .range = 60},
    Listed{.id = "eyebite", .level = 6, .classes = "BSKW", .concentration = true},
    Listed{
        .id = "flesh_to_stone", .level = 6, .classes = "DSW", .range = 60, .concentration = true},
    Listed{.id = "freezing_sphere", .level = 6, .classes = "SW", .range = 300},
    Listed{.id = "globe_of_invulnerability", .level = 6, .classes = "SW", .concentration = true},
    Listed{.id = "irresistible_dance",
           .level = 6,
           .classes = "BW",
           .range = 30,
           .concentration = true},
    Listed{.id = "magic_jar", .level = 6, .classes = "W"},
    Listed{.id = "wall_of_ice", .level = 6, .classes = "W", .range = 120, .concentration = true},
    Listed{.id = "arcane_sword", .level = 7, .classes = "BW", .range = 95, .concentration = true},
    Listed{.id = "delayed_blast_fireball",
           .level = 7,
           .classes = "SW",
           .range = 150,
           .concentration = true},
    Listed{.id = "finger_of_death", .level = 7, .classes = "SKW", .range = 60},
    Listed{.id = "forcecage", .level = 7, .classes = "BKW", .range = 100, .concentration = true},
    Listed{.id = "prismatic_spray", .level = 7, .classes = "BSW"},
    Listed{
        .id = "reverse_gravity", .level = 7, .classes = "DSW", .range = 100, .concentration = true},
    Listed{.id = "call_lightning", .level = 3, .classes = "D", .range = 60, .concentration = true},
    Listed{.id = "antilife_shell", .level = 5, .classes = "D", .concentration = true},
    Listed{.id = "giant_insect", .level = 4, .classes = "D", .range = 60, .concentration = true},
    Listed{.id = "conjure_fey", .level = 6, .classes = "D", .range = 65, .concentration = true},
    Listed{.id = "wall_of_thorns", .level = 6, .classes = "D", .range = 120, .concentration = true},
    Listed{.id = "animal_shapes", .level = 8, .classes = "D", .range = 30},
    Listed{.id = "simulacrum", .level = 7, .classes = "W", .fights = false},
    Listed{.id = "befuddlement", .level = 8, .classes = "BDKW", .range = 150},
    Listed{.id = "dominate_monster",
           .level = 8,
           .classes = "BSKW",
           .range = 60,
           .concentration = true},
    Listed{.id = "incendiary_cloud",
           .level = 8,
           .classes = "DSW",
           .range = 150,
           .concentration = true},
    Listed{.id = "maze", .level = 8, .classes = "W", .range = 60, .concentration = true},
    Listed{.id = "mind_blank", .level = 8, .classes = "BW", .range = 5},
    Listed{.id = "power_word_stun", .level = 8, .classes = "BSKW", .range = 60},
    Listed{.id = "stoneskin", .level = 4, .classes = "DRSW", .range = 5, .concentration = true},
    Listed{.id = "conjure_woodland_beings", .level = 4, .classes = "DR", .concentration = true},
    Listed{
        .id = "dominate_beast", .level = 4, .classes = "DRS", .range = 60, .concentration = true},
    Listed{.id = "plant_growth", .level = 3, .classes = "BDR", .range = 150},
    Listed{.id = "revivify", .level = 3, .classes = "CDPR", .range = 10},
    Listed{.id = "remove_curse", .level = 3, .classes = "CPKW", .range = 5},
    Listed{.id = "beacon_of_hope", .level = 3, .classes = "C", .concentration = true},
    Listed{.id = "dispel_magic", .level = 3, .classes = "BCDPRSKW", .range = 120},
    Listed{.id = "death_ward", .level = 4, .classes = "CP", .range = 5},
    Listed{.id = "aura_of_life", .level = 4, .classes = "CP", .concentration = true},
    Listed{.id = "freedom_of_movement", .level = 4, .classes = "BCDR", .range = 5},
    Listed{.id = "guardian_of_faith", .level = 4, .classes = "C", .range = 30},
    Listed{.id = "banishment", .level = 4, .classes = "CPSKW", .range = 30, .concentration = true},
    Listed{.id = "slow", .level = 3, .classes = "BSW", .range = 120, .concentration = true},
    Listed{.id = "tsunami", .level = 8, .classes = "D", .concentration = true},
    Listed{.id = "reincarnate", .level = 5, .classes = "D", .fights = false},
    Listed{.id = "identify", .level = 1, .classes = "BW", .fights = false},
    Listed{.id = "detect_magic",
           .level = 1,
           .classes = "BCDPRSKW",
           .concentration = true,
           .fights = false},
    Listed{.id = "enhance_ability", .level = 2, .classes = "", .range = 5, .concentration = true},
    Listed{.id = "find_traps", .level = 2, .classes = "C", .fights = false},
    Listed{.id = "teleport", .level = 7, .classes = "BSW", .fights = false},
};

// The classes' lists: exactly the SRD's classes may store the spell, from the
// level that gives them slots of its level and no earlier. Levels stop at 15,
// and a Warlock's spells above level 5 are its Mystic Arcanum, not on the list.
// A subclass, a fighting style or a patron may add others.
void check_class_lists(const Listed &spell)
{
    for (const auto &row : caster_classes)
    {
        const auto stores = [&](unsigned level)
        {
            const auto allowed = table::allowed_spells(row.klass, level);
            return std::find(allowed.begin(), allowed.end(), spell.id) != allowed.end();
        };
        const auto first = unlock_level(row.letter, spell.level);
        if (spell.classes.find(row.letter) == std::string_view::npos ||
            (row.letter == 'K' && spell.level > 5) || first > 15)
        {
            continue;
        }
        check(stores(first) && (first == 1 || !stores(first - 1)),
              std::string(row.name) + " learns it at level " + std::to_string(first));
    }
}

// The spells with a level that a character may store although its class's SRD
// list lacks them: a Fiend Warlock's, a Draconic Sorcerer's, a Devotion
// Paladin's and a Circle of the Land Druid's subclass spells.
constexpr std::array<std::pair<char, std::string_view>, 26> subclass_spells{
    {{'D', "burning_hands"},
     {'D', "ray_of_sickness"},
     {'D', "sleep"},
     {'D', "web"},
     {'D', "misty_step"},
     {'D', "blur"},
     {'D', "fireball"},
     {'D', "lightning_bolt"},
     {'D', "stinking_cloud"},
     {'K', "burning_hands"},
     {'K', "command"},
     {'K', "scorching_ray"},
     {'K', "fireball"},
     {'K', "stinking_cloud"},
     {'K', "fire_shield"},
     {'K', "wall_of_fire"},
     {'K', "insect_plague"},
     {'S', "command"},
     {'P', "beacon_of_hope"},
     {'P', "freedom_of_movement"},
     {'P', "guardian_of_faith"},
     {'W', "friends"},
     {'W', "read_magic"},
     {'W', "protection_from_normal_missiles"},
     {'C', "snake_charm"},
     {'C', "find_traps"}}};

// No class stores a spell with a level that neither its SRD list nor the table
// above gives it.
void check_nothing_unlisted()
{
    for (const auto &row : caster_classes)
    {
        for (const auto &id : table::allowed_spells(row.klass, 15))
        {
            const auto *const spell =
                std::find_if(listed_spells.data(), listed_spells.data() + listed_spells.size(),
                             [&](const Listed &candidate)
                             {
                                 return candidate.id == id;
                             });
            const bool on_list =
                spell != listed_spells.data() + listed_spells.size() &&
                (!spell->level || spell->classes.find(row.letter) != std::string_view::npos);
            const bool added =
                std::find(subclass_spells.begin(), subclass_spells.end(),
                          std::pair{row.letter, std::string_view(id)}) != subclass_spells.end();
            check(on_list || added, std::string(row.name) + " should not store " + id);
        }
    }
}

// Whether the verb casts this spell, whatever its form, by the given means:
// "enlarge_innate" is "enlarge_reduce" with "_innate".
bool casts(const std::string &verb, std::string_view id, std::string_view means)
{
    if (!verb.ends_with(means))
    {
        return false;
    }
    const auto *const spell =
        table::find_spell(std::string_view(verb).substr(0, verb.size() - means.size()));
    return spell != nullptr && spell->id == id;
}

int squares_between(Cell a, Cell b)
{
    return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}

// The range: a creature, an ally or a square exactly that far away may be
// chosen, and nothing farther.
void check_range(const Listed &spell)
{
    // These need a corpse or something to cure, so their own cases measure them.
    static constexpr std::array<std::string_view, 6> elsewhere{
        "lesser_restoration", "greater_restoration", "animate_dead", "create_undead",
        "revivify",           "remove_curse"};
    if (!spell.range || !spell.level || !spell.fights ||
        std::find(elsewhere.begin(), elsewhere.end(), spell.id) != elsewhere.end())
    {
        return;
    }
    const int reach = spell.range / 5;
    const Cell from{0, 1};
    std::vector<Participant> crowd{creature(caster, "mage", from, Side::party)};
    EntityId next = 2;
    for (const int squares : {reach, reach + 1})
    {
        crowd.push_back(creature(next++, "plated", {squares, 0}));
        crowd.push_back(creature(next++, "wolfish", {squares, 1}));
        auto friendly = character(next++, hero('P', 5), {squares, 2});
        friendly.state = VitalState{1, false, {}};
        crowd.push_back(std::move(friendly));
    }
    constexpr Cell long_field{64, 3};
    const auto c = fight(std::move(crowd), 1, long_field);
    int farthest = -1;
    std::string aimed;
    for (const auto &command : c->legal_commands())
    {
        if (!casts(command.verb, spell.id, "_innate"))
        {
            continue;
        }
        if (command.aims_area)
        {
            aimed = command.verb;
            break;
        }
        farthest = std::max(farthest, squares_between(from, unit(*c, command.target).cell));
    }
    if (!aimed.empty())
    {
        // Alone on the field, so that nothing stands on the last square.
        const auto alone =
            fight({creature(caster, "mage", from, Side::party), creature(target, "weak", {63, 1})},
                  1, long_field);
        check(submit(*alone, aimed), "Start aiming");
        for (const auto &aim : alone->legal_commands())
        {
            if (aim.verb == "area_move")
            {
                farthest = std::max(farthest, squares_between(from, aim.destination));
            }
        }
    }
    check(farthest == reach, "It reaches " + std::to_string(spell.range) + " feet, not " +
                                 std::to_string(farthest * 5));
}

// The cost of a cast by the last class that has the spell: one slot of its
// level, the action or the Bonus Action but not both, and Concentration only
// when the heading says so. Cantrips take no slot.
void check_cost(const Listed &spell)
{
    // These need a corpse, a dying ally or something to cure.
    static constexpr std::array<std::string_view, 7> elsewhere{
        "spare_the_dying", "lesser_restoration", "greater_restoration", "animate_dead",
        "create_undead",   "revivify",           "remove_curse"};
    if (!spell.fights || spell.classes.empty() ||
        std::find(elsewhere.begin(), elsewhere.end(), spell.id) != elsewhere.end())
    {
        return;
    }
    char klass = spell.classes.back();
    if (unlock_level(klass, spell.level) > 15)
    {
        klass = spell.classes.front();
    }
    const std::string id(spell.id);
    const auto sheet = spell.level ? preparing(klass, unlock_level(klass, spell.level), {id})
                                   : hero(klass, 5, {"human", id});
    auto hurt = character(ally, hero('P', 5), {0, 5});
    hurt.state = VitalState{1, false, {}};
    const auto c = fight({character(caster, sheet, {0, 4}), std::move(hurt),
                          creature(target, "plated", {1, 4}), creature(other, "wolfish", {1, 5})});
    std::optional<Command> offer;
    for (const auto &command : c->legal_commands())
    {
        // At a foe rather than at a friend, when the spell takes either.
        if (casts(command.verb, id, "") && (!offer || command.target == target))
        {
            offer = command;
        }
    }
    check(offer.has_value(), "A character with the spell is offered it");
    const auto before = unit(*c, caster);
    if (offer->aims_area)
    {
        // As far off as may be, so that a wide area spares the caster.
        const int away = spell.id == "earthquake" ? 23 : std::clamp(spell.range / 5, 2, 20);
        cast_at(*c, offer->verb, {away, 4});
    }
    else
    {
        cast(*c, offer->verb, offer->target);
    }
    const auto after = unit(*c, caster);
    check(!spell.level ||
              slots(after.persistent, spell.level) + 1 == slots(before.persistent, spell.level),
          "It spends one slot of level " + std::to_string(spell.level));
    check(after.bonus_action != spell.bonus_action && after.action == spell.bonus_action,
          spell.bonus_action ? "It takes a Bonus Action" : "It takes the action");
    check(concentrating(*c, caster) == spell.concentration,
          spell.concentration ? "It needs Concentration" : "It needs no Concentration");
}

// ---------------------------------------------------------------------------
// Damage against a saving throw.
// ---------------------------------------------------------------------------

// Where the struck creature stands from the caster.
enum class Aim
{
    near, // beside it
    far,  // three squares away
    afar, // eight squares away, so that a wide area spares the caster
};

// When the spell asks for the save and deals its damage.
enum class Strikes
{
    at_once,
    turn_start,  // as the creature's turn starts
    turn_end,    // as it ends its turn
    caster_turn, // as the caster's next turn starts
};

struct SaveDamage
{
    std::string_view id;
    std::string_view form; // what the verb adds to the ID: a wall's direction
    Aim aim{Aim::far};
    Ability save{};
    Dice dice;
    std::string_view type;
    bool half{true};  // a success halves it; otherwise it costs nothing
    int extra_dice{}; // for each slot level above the spell's own
    Dice second;      // a second damage of its own type
    std::string_view second_type{};
    int second_extra{};
    Strikes when{Strikes::at_once};
};

constexpr std::array save_damage_spells{
    SaveDamage{
        "inflict_wounds", "", Aim::near, Ability::constitution, {2, 10}, "Necrotic", true, 1},
    SaveDamage{"burning_hands", "", Aim::near, Ability::dexterity, {3, 6}, "Fire", true, 1},
    SaveDamage{"thunderwave", "", Aim::near, Ability::constitution, {2, 8}, "Thunder", true, 1},
    SaveDamage{"shatter", "", Aim::far, Ability::constitution, {3, 8}, "Thunder", true, 1},
    SaveDamage{"mind_spike", "", Aim::far, Ability::wisdom, {3, 8}, "Psychic", true, 1},
    SaveDamage{"dissonant_whispers", "", Aim::far, Ability::wisdom, {3, 6}, "Psychic", true, 1},
    SaveDamage{"moonbeam", "", Aim::far, Ability::constitution, {2, 10}, "Radiant", true, 1},
    SaveDamage{"flaming_sphere",
               "",
               Aim::far,
               Ability::dexterity,
               {2, 6},
               "Fire",
               true,
               1,
               {},
               "",
               0,
               Strikes::turn_end},
    SaveDamage{"conjure_animals",
               "",
               Aim::far,
               Ability::dexterity,
               {3, 10},
               "Slashing",
               false,
               1,
               {},
               "",
               0,
               Strikes::turn_end},
    SaveDamage{"wind_wall", "_vertical", Aim::far, Ability::strength, {4, 8}, "Bludgeoning"},
    SaveDamage{"spirit_guardians",
               "",
               Aim::near,
               Ability::wisdom,
               {3, 8},
               "Radiant",
               true,
               1,
               {},
               "",
               0,
               Strikes::turn_end},
    SaveDamage{"fireball", "", Aim::far, Ability::dexterity, {8, 6}, "Fire", true, 1},
    SaveDamage{"lightning_bolt", "", Aim::far, Ability::dexterity, {8, 6}, "Lightning", true, 1},
    SaveDamage{"call_lightning", "", Aim::far, Ability::dexterity, {3, 10}, "Lightning", true, 1},
    SaveDamage{"blight", "", Aim::far, Ability::constitution, {8, 8}, "Necrotic", true, 1},
    SaveDamage{"ice_storm",
               "",
               Aim::far,
               Ability::dexterity,
               {2, 10},
               "Bludgeoning",
               true,
               1,
               {4, 6},
               "Cold"},
    SaveDamage{"phantasmal_killer", "", Aim::far, Ability::wisdom, {4, 10}, "Psychic", true, 1},
    SaveDamage{"vitriolic_sphere", "", Aim::far, Ability::dexterity, {10, 4}, "Acid", true, 2},
    SaveDamage{
        "wall_of_fire", "_vertical_east", Aim::far, Ability::dexterity, {5, 8}, "Fire", true, 1},
    SaveDamage{"black_tentacles", "", Aim::far, Ability::strength, {3, 6}, "Bludgeoning", false},
    SaveDamage{"faithful_hound",
               "",
               Aim::far,
               Ability::dexterity,
               {4, 8},
               "Force",
               false,
               0,
               {},
               "",
               0,
               Strikes::caster_turn},
    SaveDamage{"conjure_woodland_beings",
               "",
               Aim::near,
               Ability::wisdom,
               {5, 8},
               "Force",
               true,
               1,
               {},
               "",
               0,
               Strikes::turn_end},
    SaveDamage{
        "contagion", "_strength", Aim::near, Ability::constitution, {11, 8}, "Necrotic", false},
    SaveDamage{"flame_strike",
               "",
               Aim::far,
               Ability::dexterity,
               {5, 6},
               "Fire",
               true,
               1,
               {5, 6},
               "Radiant",
               1},
    SaveDamage{"insect_plague", "", Aim::far, Ability::constitution, {4, 10}, "Piercing", true, 1},
    SaveDamage{"cone_of_cold", "", Aim::near, Ability::constitution, {8, 8}, "Cold", true, 1},
    SaveDamage{"cloudkill", "", Aim::afar, Ability::constitution, {5, 8}, "Poison", true, 1},
    SaveDamage{"conjure_elemental",
               "_air",
               Aim::far,
               Ability::dexterity,
               {8, 8},
               "Lightning",
               false,
               1,
               {},
               "",
               0,
               Strikes::turn_start},
    SaveDamage{"blade_barrier", "_vertical", Aim::far, Ability::dexterity, {6, 10}, "Force"},
    SaveDamage{"harm", "", Aim::far, Ability::constitution, {14, 6}, "Necrotic"},
    SaveDamage{"sunbeam", "", Aim::far, Ability::constitution, {6, 8}, "Radiant"},
    SaveDamage{"chain_lightning", "", Aim::far, Ability::dexterity, {10, 8}, "Lightning"},
    SaveDamage{"circle_of_death", "", Aim::far, Ability::constitution, {8, 8}, "Necrotic", true, 2},
    SaveDamage{"disintegrate", "", Aim::far, Ability::dexterity, {10, 6, 40}, "Force", false, 3},
    SaveDamage{"freezing_sphere", "", Aim::far, Ability::constitution, {10, 6}, "Cold", true, 1},
    SaveDamage{"wall_of_ice", "_vertical", Aim::far, Ability::dexterity, {10, 6}, "Cold", true, 2},
    SaveDamage{
        "wall_of_thorns", "_vertical", Aim::far, Ability::dexterity, {7, 8}, "Piercing", true, 1},
    SaveDamage{"conjure_celestial", "", Aim::far, Ability::dexterity, {6, 12}, "Radiant", true, 1},
    SaveDamage{"fire_storm", "", Aim::far, Ability::dexterity, {7, 10}, "Fire"},
    SaveDamage{"finger_of_death", "", Aim::far, Ability::constitution, {7, 8, 30}, "Necrotic"},
    SaveDamage{"sunburst", "", Aim::far, Ability::constitution, {12, 6}, "Radiant"},
    SaveDamage{"incendiary_cloud", "", Aim::afar, Ability::dexterity, {10, 8}, "Fire"},
    SaveDamage{"tsunami", "_vertical", Aim::far, Ability::strength, {6, 10}, "Bludgeoning"},
    SaveDamage{"befuddlement", "", Aim::far, Ability::intelligence, {10, 12}, "Psychic"},
};

constexpr Cell caster_square{8, 5};

constexpr Cell struck_square(Aim aim)
{
    switch (aim)
    {
    case Aim::near:
        return {9, 5};
    case Aim::far:
        return {11, 5};
    case Aim::afar:
        break;
    }
    return {16, 5};
}

struct Blow
{
    std::vector<RolledDie> dice;
    int damage{};
};

// Casts at a creature of the kind and returns what it cost it.
Blow blow(const SaveDamage &spell, Participant from, const std::string &kind,
          const std::string &verb)
{
    from.cell = caster_square;
    auto c = fight({std::move(from), creature(target, kind, struck_square(spell.aim))});
    // What appears near a creature appears beside it, not on it.
    const bool beside = spell.when != Strikes::at_once && spell.aim == Aim::far;
    const auto cast_it = [&]
    {
        if (beside)
        {
            const auto cell = struck_square(spell.aim);
            cast_at(*c, verb, {cell.x, cell.y + 1});
        }
        else
        {
            cast(*c, verb, target);
        }
    };
    const auto strike = [&]
    {
        switch (spell.when)
        {
        case Strikes::at_once:
            cast_it();
            return;
        case Strikes::turn_start:
            to_turn(*c, target);
            return;
        case Strikes::turn_end:
            end_turn(*c);
            return;
        case Strikes::caster_turn:
            to_turn(*c, caster);
            return;
        }
    };
    if (spell.when != Strikes::at_once)
    {
        cast_it();
    }
    if (spell.when == Strikes::turn_end || spell.when == Strikes::caster_turn)
    {
        to_turn(*c, target);
    }
    check(hit_points(*c, target) == 1000, "It costs nothing before its time");
    auto dice = dice_of(strike);
    return {std::move(dice), 1000 - hit_points(*c, target)};
}

std::string lowercase(std::string_view text)
{
    std::string lowered(text);
    lowered.front() = static_cast<char>(lowered.front() - 'A' + 'a');
    return lowered;
}

// The number of dice of each size that a damage row rolls `steps` slot levels
// above the spell's own.
std::map<int, int> dice_rolled(const SaveDamage &spell, int steps)
{
    std::map<int, int> counts{{spell.dice.sides, spell.dice.count + steps * spell.extra_dice}};
    if (spell.second.count)
    {
        counts[spell.second.sides] += spell.second.count + steps * spell.second_extra;
    }
    return counts;
}

void check_dice(const Blow &struck, const std::map<int, int> &expected, const std::string &what)
{
    for (const auto &[sides, count] : expected)
    {
        check(count_of(struck.dice, sides) == count,
              what + " rolls " + std::to_string(count) + "d" + std::to_string(sides) + ", not " +
                  std::to_string(count_of(struck.dice, sides)));
    }
}

// The spell's dice, its total on a failed save with its one ability, half or
// nothing on a success, no damage of its type to an immune creature, and the
// dice a higher slot adds.
void check_save_damage(const SaveDamage &spell)
{
    const auto verb = std::string(spell.id) + std::string(spell.form) + "_innate";
    const auto number = std::to_string(static_cast<unsigned>(spell.save));
    const auto by_mage = [&](const std::string &kind)
    {
        return blow(spell, creature(caster, "mage", {}, Side::party), kind, verb);
    };
    const auto failed = by_mage("inept_" + number);
    check_dice(failed, dice_rolled(spell, 0), "It");
    auto first = results(failed.dice, spell.dice.sides);
    first.resize(static_cast<std::size_t>(spell.dice.count));
    const int first_total = total(first) + spell.dice.bonus;
    int second_total = 0;
    if (spell.second.count)
    {
        second_total = sum_of(failed.dice, spell.second.sides) -
                       (spell.second.sides == spell.dice.sides ? total(first) : 0);
    }
    check(failed.damage == first_total + second_total,
          "A failed save costs the dice's total, " + std::to_string(first_total + second_total) +
              ", not " + std::to_string(failed.damage));

    const int spared = spell.half ? first_total / 2 + second_total / 2 : 0;
    const auto saved = by_mage("apt_" + number);
    check(saved.damage == spared, "A successful save costs " + std::to_string(spared) + ", not " +
                                      std::to_string(saved.damage));

    const auto immune = by_mage("immune_" + lowercase(spell.type));
    check(immune.damage == second_total, "Immunity to " + std::string(spell.type) +
                                             " spares it, but it took " +
                                             std::to_string(immune.damage));

    const auto &listed = *std::find_if(listed_spells.begin(), listed_spells.end(),
                                       [&](const Listed &row)
                                       {
                                           return row.id == spell.id;
                                       });
    if (!spell.extra_dice || listed.level >= 8)
    {
        return;
    }
    const auto sheet = preparing(listed.classes.front(), 15, {std::string(spell.id)});
    for (int steps = 0; steps <= 1; ++steps)
    {
        auto higher = std::string(spell.id) + std::string(spell.form);
        if (steps)
        {
            higher += "_" + std::to_string(listed.level + 1);
        }
        const auto struck = blow(spell, character(caster, sheet, {}), "weak", higher);
        check_dice(struck, dice_rolled(spell, steps),
                   "A slot of level " +
                       std::to_string(listed.level + static_cast<unsigned>(steps)));
    }
}

// ---------------------------------------------------------------------------
// Damage on a spell attack.
// ---------------------------------------------------------------------------

struct AttackDamage
{
    std::string_view id;
    std::string_view form;
    char klass{};     // the character that casts it
    unsigned level{}; // at this level
    Aim aim{Aim::far};
    Dice dice; // with the casting modifier, when the spell adds it
    std::string_view type;
    int extra_dice{};
    bool half_on_miss{}; // Acid Arrow, and a Wizard's Potent Cantrip
};

constexpr std::array attack_spells{
    AttackDamage{"chill_touch", "", 'W', 1, Aim::near, {1, 10}, "Necrotic"},
    AttackDamage{"chill_touch", "", 'S', 5, Aim::near, {2, 10}, "Necrotic"},
    AttackDamage{"shocking_grasp", "", 'S', 1, Aim::near, {1, 8}, "Lightning"},
    AttackDamage{"shocking_grasp", "", 'S', 5, Aim::near, {2, 8}, "Lightning"},
    AttackDamage{"ray_of_frost", "", 'S', 1, Aim::far, {1, 8}, "Cold"},
    AttackDamage{"ray_of_frost", "", 'S', 11, Aim::far, {3, 8}, "Cold"},
    AttackDamage{"poison_spray", "", 'S', 1, Aim::far, {1, 12}, "Poison"},
    AttackDamage{"poison_spray", "", 'S', 5, Aim::far, {2, 12}, "Poison"},
    AttackDamage{"fire_bolt", "", 'S', 1, Aim::far, {1, 10}, "Fire"},
    AttackDamage{"fire_bolt", "", 'S', 11, Aim::far, {3, 10}, "Fire"},
    AttackDamage{"starry_wisp", "", 'B', 1, Aim::far, {1, 8}, "Radiant"},
    AttackDamage{"starry_wisp", "", 'B', 5, Aim::far, {2, 8}, "Radiant"},
    AttackDamage{"guiding_bolt", "", 'C', 3, Aim::far, {4, 6}, "Radiant", 1},
    AttackDamage{"spiritual_weapon", "", 'C', 5, Aim::far, {1, 8, 5}, "Force", 1},
    AttackDamage{"ray_of_sickness", "", 'S', 3, Aim::far, {2, 8}, "Poison", 1},
    AttackDamage{"chromatic_orb", "_acid", 'S', 3, Aim::far, {3, 8}, "Acid", 1},
    AttackDamage{"acid_arrow", "", 'W', 5, Aim::far, {4, 4}, "Acid", 1, true},
    AttackDamage{"vampiric_touch", "", 'S', 7, Aim::near, {3, 6}, "Necrotic", 1},
    AttackDamage{"arcane_sword", "", 'B', 13, Aim::far, {4, 12, 5}, "Force"},
    AttackDamage{"conjure_fey", "", 'D', 13, Aim::far, {3, 12, 5}, "Psychic", 1},
};

// The attack's dice on a hit, twice as many on a natural 20, none on a natural
// 1 or against immunity, and one more for each higher slot level.
void check_attack_damage(const AttackDamage &spell)
{
    const std::string id(spell.id);
    const auto *const listed =
        std::find_if(listed_spells.data(), listed_spells.data() + listed_spells.size(),
                     [&](const Listed &row)
                     {
                         return row.id == spell.id;
                     });
    const auto sheet = listed->level ? preparing(spell.klass, spell.level, {id})
                                     : hero(spell.klass, spell.level, {"human", id});
    const auto shot = [&](const std::string &kind, const std::string &verb, std::uint64_t seed)
    {
        auto c = fight({character(caster, sheet, caster_square),
                        creature(target, kind, struck_square(spell.aim))},
                       seed);
        const auto dice = dice_of(
            [&]
            {
                cast(*c, verb, target);
            });
        return Blow{dice, 1000 - hit_points(*c, target)};
    };
    const auto verb = id + std::string(spell.form);
    bool hit = false, critical = false, missed = false;
    for (std::uint64_t seed = 1; seed <= 200 && !(hit && critical && missed); ++seed)
    {
        const auto struck = shot("weak", verb, seed);
        const int natural = results(struck.dice, 20).front();
        const int rolled = sum_of(struck.dice, spell.dice.sides);
        if (natural == 1)
        {
            check(struck.damage == (spell.half_on_miss ? rolled / 2 : 0), "A miss");
            missed = true;
            continue;
        }
        const int count = spell.dice.count * (natural == 20 ? 2 : 1);
        check(count_of(struck.dice, spell.dice.sides) == count,
              "It rolls " + std::to_string(count) + "d" + std::to_string(spell.dice.sides) +
                  ", not " + std::to_string(count_of(struck.dice, spell.dice.sides)));
        check(struck.damage == rolled + spell.dice.bonus,
              "It deals " + text_of(spell.dice) + ": rolled " + std::to_string(rolled) +
                  ", dealt " + std::to_string(struck.damage));
        (natural == 20 ? critical : hit) = true;
        if (natural != 20)
        {
            check(shot("immune_" + lowercase(spell.type), verb, seed).damage == 0,
                  "Immunity to " + std::string(spell.type) + " spares it");
            if (spell.extra_dice)
            {
                const auto higher =
                    shot("weak", verb + "_" + std::to_string(listed->level + 1), seed);
                check(count_of(higher.dice, spell.dice.sides) == count + spell.extra_dice,
                      "A slot one level higher adds dice");
            }
        }
    }
    check(hit && critical && missed, "Hits, critical hits and misses were all seen");
}

// ---------------------------------------------------------------------------
// Conditions, by what they do to a creature.
// ---------------------------------------------------------------------------

// What an effect does to the creature that suffers it, as others would see it.
enum Hindrance : unsigned
{
    cannot_act = 1,     // offered no attack on its turn
    cannot_move = 2,    // offered no movement
    attacks_poorly = 4, // Disadvantage on its attack rolls
    struck_easily = 8,  // Advantage on melee attack rolls against it
    is_prone = 16,
    is_gone = 32,       // off the field
    spares_caster = 64, // may attack the caster's ally but not the caster
    must_flee = 128,    // may move only away from the caster
};

constexpr std::array<std::pair<Hindrance, std::string_view>, 8> hindrance_names{
    {{cannot_act, "cannot act"},
     {cannot_move, "cannot move"},
     {attacks_poorly, "attacks poorly"},
     {struck_easily, "is struck easily"},
     {is_prone, "is Prone"},
     {is_gone, "is gone"},
     {spares_caster, "spares the caster"},
     {must_flee, "must flee"}}};

std::string names_of(unsigned hindrances)
{
    std::string names;
    for (const auto &[hindrance, name] : hindrance_names)
    {
        if (hindrances & hindrance)
        {
            names += (names.empty() ? "" : ", ") + std::string(name);
        }
    }
    return names.empty() ? "nothing" : names;
}

// What the creature `target` suffers now, on the caster's turn: each finding
// is made on a copy of the fight. The caster and its ally stand beside it.
unsigned hindrances(const CombatSession &c)
{
    unsigned found = 0;
    if (unit(c, target).banished)
    {
        return is_gone;
    }
    const auto struck = copy_of(c);
    found |= attack(*struck, ally, target).advantage() ? struck_easily : 0U;
    const auto acting = copy_of(c);
    to_turn(*acting, target);
    found |= unit(*acting, target).prone ? is_prone : 0U;
    std::vector<Cell> steps;
    for (const auto &command : acting->legal_commands())
    {
        if (command.verb == "move")
        {
            steps.push_back(command.destination);
        }
    }
    const auto from = unit(*acting, caster).cell;
    const int apart = squares_between(from, unit(*acting, target).cell);
    const bool only_away = std::all_of(steps.begin(), steps.end(),
                                       [&](Cell cell)
                                       {
                                           return squares_between(from, cell) > apart;
                                       });
    found |= steps.empty() ? cannot_move : only_away ? must_flee : 0U;
    const bool strikes_caster = offered(*acting, "melee", caster),
               strikes_ally = offered(*acting, "melee", ally);
    found |= !strikes_caster && !strikes_ally ? cannot_act : 0U;
    found |= !strikes_caster && strikes_ally ? spares_caster : 0U;
    if (strikes_ally)
    {
        found |= attack(*acting, target, ally).disadvantage() ? attacks_poorly : 0U;
    }
    return found;
}

struct Affliction
{
    std::string_view id;
    std::string_view form;
    Ability save{};
    unsigned suffers{};         // on a failed save, and none of it on a success
    unsigned also_when_saved{}; // what even a success costs
};

constexpr unsigned paralyzed = cannot_act | cannot_move | struck_easily;
constexpr unsigned restrained = cannot_move | attacks_poorly | struck_easily;
// An Incapacitated creature can only end its turn (FEATS-GUIDE.md, "Hideous
// Laughter"), so one that has fallen does not crawl.
constexpr unsigned laid_low = cannot_act | cannot_move | is_prone | struck_easily;
constexpr unsigned blinded = attacks_poorly | struck_easily;

constexpr std::array afflictions{
    Affliction{"blindness", "", Ability::constitution, blinded},
    Affliction{"hold_person", "", Ability::wisdom, paralyzed},
    Affliction{"hold_monster", "", Ability::wisdom, paralyzed},
    Affliction{"wand_of_paralysis", "", Ability::constitution, paralyzed},
    Affliction{"entangle", "", Ability::strength, restrained},
    Affliction{"web", "", Ability::dexterity, restrained},
    Affliction{"black_tentacles", "", Ability::strength, restrained},
    Affliction{"flesh_to_stone", "", Ability::constitution, restrained, cannot_move},
    Affliction{"telekinesis", "", Ability::strength, restrained},
    Affliction{"hideous_laughter", "", Ability::wisdom, laid_low},
    Affliction{"color_spray", "", Ability::constitution, blinded},
    Affliction{"faerie_fire", "", Ability::dexterity, struck_easily},
    Affliction{"charm_person", "", Ability::wisdom, spares_caster},
    Affliction{"charm_monster", "", Ability::wisdom, spares_caster},
    Affliction{"hypnotic_pattern", "", Ability::wisdom, cannot_act | cannot_move},
    Affliction{"fear", "", Ability::wisdom, cannot_act | must_flee},
    Affliction{"stinking_cloud", "", Ability::constitution, cannot_act},
    Affliction{"grease", "", Ability::dexterity, is_prone | attacks_poorly | struck_easily},
    // Nobody sees anybody in the storm, so its attack rolls are even.
    Affliction{"sleet_storm", "", Ability::dexterity, is_prone},
    Affliction{"irresistible_dance", "", Ability::wisdom,
               cannot_move | attacks_poorly | struck_easily, cannot_move},
    Affliction{"eyebite", "_asleep", Ability::wisdom, laid_low},
    Affliction{"eyebite", "_panicked", Ability::wisdom, cannot_act | must_flee},
    Affliction{"eyebite", "_sickened", Ability::wisdom, attacks_poorly},
    Affliction{"ray_of_enfeeblement", "", Ability::constitution, attacks_poorly, attacks_poorly},
    Affliction{"banishment", "", Ability::charisma, is_gone},
};

// The caster and its ally with the creature between them.
Fight around(const std::string &kind)
{
    return fight_in_order({creature(caster, "mage", {8, 5}, Side::party),
                           creature(target, kind, {9, 5}),
                           creature(ally, "friend", {10, 5}, Side::party)});
}

Fight afflicted(const std::string &verb, const std::string &kind)
{
    auto c = around(kind);
    cast(*c, verb, target);
    return c;
}

void check_affliction(const Affliction &spell)
{
    const auto verb = std::string(spell.id) + std::string(spell.form) + "_innate";
    const auto number = std::to_string(static_cast<unsigned>(spell.save));
    const auto failed = hindrances(*afflicted(verb, "inept_" + number));
    check(failed == spell.suffers,
          "A failed save: the creature " + names_of(spell.suffers) + ", but " + names_of(failed));
    const auto saved = hindrances(*afflicted(verb, "apt_" + number));
    check(saved == spell.also_when_saved, "A successful save: the creature " +
                                              names_of(spell.also_when_saved) + ", but " +
                                              names_of(saved));
}

// ---------------------------------------------------------------------------
// Cantrips that ask for a save, and spells that throw several darts or rays.
// ---------------------------------------------------------------------------

struct SaveCantrip
{
    std::string_view id;
    char klass{};
    Ability save{};
    int sides{};
    std::string_view type;
};

constexpr std::array save_cantrips{
    SaveCantrip{"sacred_flame", 'C', Ability::dexterity, 8, "Radiant"},
    SaveCantrip{"vicious_mockery", 'B', Ability::wisdom, 6, "Psychic"},
    SaveCantrip{"acid_splash", 'S', Ability::dexterity, 6, "Acid"},
};

// One die, two from level 5; all of it on a failed save, nothing on a success.
void check_save_cantrip(const SaveCantrip &spell)
{
    const std::string id(spell.id);
    const auto number = std::to_string(static_cast<unsigned>(spell.save));
    for (const auto &[level, count] : {std::pair{1U, 1}, {5U, 2}})
    {
        const auto cast_at_kind = [&](const std::string &kind)
        {
            const auto c =
                fight({character(caster, hero(spell.klass, level, {"human", id}), {8, 5}),
                       creature(target, kind, {11, 5})});
            auto dice = dice_of(
                [&]
                {
                    cast(*c, id, target);
                });
            return Blow{std::move(dice), 1000 - hit_points(*c, target)};
        };
        const auto failed = cast_at_kind("inept_" + number);
        check(count_of(failed.dice, spell.sides) == count, "It rolls a die for each tier");
        check(failed.damage == sum_of(failed.dice, spell.sides), "A failed save takes the dice");
        check(cast_at_kind("apt_" + number).damage == 0, "A successful save takes nothing");
        check(cast_at_kind("immune_" + lowercase(spell.type)).damage == 0,
              "The damage is " + std::string(spell.type));
    }
}

// Vicious Mockery: Disadvantage on the creature's next attack roll, and only
// that one, before the end of its next turn.
void vicious_mockery()
{
    const auto c =
        fight({character(caster, hero('B', 1), {8, 5}), creature(target, "inept_4", {9, 5})});
    cast(*c, "vicious_mockery", target);
    check(attack(*c, target, caster).disadvantage(), "Its next attack roll has Disadvantage");
    check(!attack(*c, target, caster).disadvantage(), "The one after has none");
}

// Eldritch Blast: one beam, two from level 5 and three from 11, each its own
// attack roll for 1d10; a Warlock of level 5 has Agonizing Blast here, which
// adds its Charisma modifier (+5) to each.
void eldritch_blast()
{
    for (const auto &[level, beams, bonus] :
         {std::tuple{1U, 1, 0}, std::tuple{5U, 2, 5}, std::tuple{11U, 3, 5}})
    {
        on_some_seed("every beam hitting",
                     [&](std::uint64_t seed)
                     {
                         const auto c = fight({character(caster, hero('K', level), {8, 5}),
                                               creature(target, "weak", {11, 5})},
                                              seed);
                         const auto dice = dice_of(
                             [&]
                             {
                                 cast(*c, "eldritch_blast", target);
                             });
                         check(count_of(dice, 20) == beams, "Each beam is an attack roll");
                         const auto rolls = results(dice, 20);
                         if (std::any_of(rolls.begin(), rolls.end(),
                                         [](int roll)
                                         {
                                             return roll == 1 || roll == 20;
                                         }))
                         {
                             return false;
                         }
                         check(count_of(dice, 10) == beams && 1000 - hit_points(*c, target) ==
                                                                  sum_of(dice, 10) + beams * bonus,
                               "Each beam deals 1d10");
                         return true;
                     });
    }
}

// Magic Missile: three darts of 1d4 + 1 Force that never miss, and one more
// for each slot level above 1.
void magic_missile()
{
    const auto sheet = preparing('S', 5, {"magic_missile"});
    for (const auto &[verb, darts] : {std::pair{"magic_missile", 3}, {"magic_missile_3", 5}})
    {
        const auto cast_at_kind = [&](const std::string &kind)
        {
            const auto c =
                fight({character(caster, sheet, {8, 5}), creature(target, kind, {11, 5})});
            auto dice = dice_of(
                [&]
                {
                    cast(*c, verb, target);
                });
            return Blow{std::move(dice), 1000 - hit_points(*c, target)};
        };
        const auto struck = cast_at_kind("armored");
        check(count_of(struck.dice, 20) == 0 && count_of(struck.dice, 4) == darts,
              "Its darts roll no attack");
        check(struck.damage == sum_of(struck.dice, 4) + darts, "Each dart deals 1d4 + 1");
        check(cast_at_kind("immune_force").damage == 0, "The damage is Force");
    }
}

// Scorching Ray: three rays, each an attack roll for 2d6 Fire, and one more
// for each slot level above 2.
void scorching_ray()
{
    const auto sheet = preparing('S', 5, {"scorching_ray"});
    for (const auto &[verb, rays] : {std::pair{"scorching_ray", 3}, {"scorching_ray_3", 4}})
    {
        on_some_seed("every ray hitting",
                     [&](std::uint64_t seed)
                     {
                         const auto c = fight(
                             {character(caster, sheet, {8, 5}), creature(target, "weak", {11, 5})},
                             seed);
                         const auto dice = dice_of(
                             [&]
                             {
                                 cast(*c, verb, target);
                             });
                         const auto rolls = results(dice, 20);
                         check(static_cast<int>(rolls.size()) == rays, "Each ray attacks");
                         if (std::any_of(rolls.begin(), rolls.end(),
                                         [](int roll)
                                         {
                                             return roll == 1 || roll == 20;
                                         }))
                         {
                             return false;
                         }
                         check(count_of(dice, 6) == 2 * rays &&
                                   1000 - hit_points(*c, target) == sum_of(dice, 6),
                               "Each ray deals 2d6");
                         return true;
                     });
    }
    const auto c =
        fight({character(caster, sheet, {8, 5}), creature(target, "immune_fire", {11, 5})});
    cast(*c, "scorching_ray", target);
    check(hit_points(*c, target) == 1000, "The damage is Fire");
}

// Sorcerous Burst: 1d8, 2d8 from level 5, of the type chosen; each 8 adds a
// d8, at most the Charisma modifier's number of them.
void sorcerous_burst()
{
    bool again = false;
    for (const auto &[level, count] : {std::pair{1U, 1}, {5U, 2}})
    {
        for (std::uint64_t seed = 1; seed <= 40; ++seed)
        {
            const auto c = fight({character(caster, hero('S', level), {8, 5}),
                                  creature(target, "immune_cold", {11, 5})},
                                 seed);
            const auto colder = copy_of(*c);
            const auto dice = dice_of(
                [&]
                {
                    cast(*c, "sorcerous_burst_acid", target);
                });
            cast(*colder, "sorcerous_burst_cold", target);
            check(hit_points(*colder, target) == 1000, "The damage is of the chosen type");
            const auto eights = results(dice, 8);
            const int natural = results(dice, 20).front();
            if (natural == 1 || natural == 20)
            {
                continue;
            }
            const auto added = std::count(eights.begin(), eights.end(), 8);
            check(static_cast<std::ptrdiff_t>(eights.size()) ==
                      count + std::min<std::ptrdiff_t>(added, 4),
                  "Each 8 adds a die");
            check(1000 - hit_points(*c, target) == total(eights), "It deals every die");
            again = again || added > 0;
        }
    }
    check(again, "Some 8 was rolled");
}

// Chill Touch: the creature cannot regain Hit Points until the end of the
// caster's next turn.
void chill_touch()
{
    const auto healed = [](bool chilled)
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                return fight({character(caster, hero('S', 1, {"human", "chill_touch"}), {8, 5}),
                              creature(target, "weak", {9, 5}), creature(ally, "rival", {10, 5}),
                              creature(other, "rival", {10, 4})},
                             seed);
            },
            caster, target, chilled ? "chill_touch" : "fire_bolt");
        to_turn(*struck.fight, ally);
        const int before = hit_points(*struck.fight, target);
        cast(*struck.fight, "cure_wounds_innate", target);
        return hit_points(*struck.fight, target) > before;
    };
    check(healed(false) && !healed(true), "A chilled creature is not healed");
}

// Shocking Grasp: no Opportunity Attacks until the start of the creature's next
// turn. The caster walks away from it, unharmed.
void shocking_grasp()
{
    const auto provokes = [](const std::string &verb)
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                return fight(
                    {character(caster, hero('S', 1), {8, 5}), creature(target, "brute", {9, 5})},
                    seed);
            },
            caster, target, verb);
        check(submit_cell(*struck.fight, "move", {5, 5}), "Walk away");
        return offered(*struck.fight, "opportunity", caster) ||
               !lines_with(*struck.fight, "Creature 2 -> Hero 1").empty();
    };
    check(provokes("fire_bolt") && !provokes("shocking_grasp"),
          "A shocked creature makes no Opportunity Attack");
}

// Ray of Frost: 10 feet less Speed until the start of the caster's next turn.
void ray_of_frost()
{
    const auto struck = first_hit(
        [](std::uint64_t seed)
        {
            return fight(
                {character(caster, hero('S', 1), {8, 5}), creature(target, "weak", {11, 5})}, seed);
        },
        caster, target, "ray_of_frost");
    to_turn(*struck.fight, target);
    check(unit(*struck.fight, target).movement_feet == 20, "Its Speed is 20 feet instead of 30");
    to_next_turn(*struck.fight, target);
    check(unit(*struck.fight, target).movement_feet == 30, "And 30 again a turn later");
}

// Starry Wisp: an Invisible creature struck is seen until the end of the
// caster's next turn, so attack rolls against it have no Disadvantage.
void starry_wisp()
{
    const auto hidden = [](const std::string &verb)
    {
        auto struck = first_hit(
            [](std::uint64_t seed)
            {
                return fight(
                    {character(caster, hero('B', 1), {8, 5}), creature(target, "rival", {9, 5})},
                    seed);
            },
            caster, target, verb);
        to_turn(*struck.fight, target);
        cast(*struck.fight, "invisibility_innate", target);
        return attack(*struck.fight, caster, target).disadvantage();
    };
    check(hidden("melee") && !hidden("starry_wisp"), "Invisibility does not hide it");
}

// Spare the Dying: a creature at 0 Hit Points becomes Stable, so it rolls no
// Death Saving Throw.
void spare_the_dying()
{
    const auto saves_rolled = [](bool spared)
    {
        auto fallen = character(ally, hero('P', 5), {10, 5});
        fallen.state = VitalState{0, false, {}};
        const auto c = fight({character(caster, hero('C', 1, {"human", "spare_the_dying"}), {8, 5}),
                              std::move(fallen), creature(target, "weak", {20, 5})});
        const auto since = log_size(*c);
        if (spared)
        {
            cast(*c, "spare_the_dying", ally);
            check(!offered(*c, "spare_the_dying", ally), "A Stable creature needs it no more");
        }
        to_next_turn(*c, caster);
        return !lines_with(*c, " death save: ", since).empty();
    };
    check(saves_rolled(false) && !saves_rolled(true), "A Stable creature rolls no death saves");
}

// Shillelagh: the staff's attacks use Wisdom (+4) and a d8, a d10 from level 5.
void shillelagh()
{
    for (const auto &[level, sides, modifier] : {std::tuple{1U, 8, 4}, std::tuple{5U, 10, 5}})
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                auto c = fight(
                    {character(caster, hero('D', level), {8, 5}), creature(target, "weak", {9, 5})},
                    seed);
                cast(*c, "shillelagh", caster);
                return c;
            },
            caster, target);
        check(count_of(struck.attack.dice, sides) == 1 &&
                  struck.attack.damage == sum_of(struck.attack.dice, sides) + modifier,
              "It deals 1d" + std::to_string(sides) + " + " + std::to_string(modifier));
    }
}

// Produce Flame: while the flame lasts, a Magic action hurls it for 1d8 Fire,
// 2d8 from level 5, as a ranged spell attack within 60 feet.
void produce_flame()
{
    for (const auto &[level, count] : {std::pair{1U, 1}, {5U, 2}})
    {
        const auto hurled = first_hit(
            [&](std::uint64_t seed)
            {
                auto c = fight({character(caster, hero('D', level), {4, 5}),
                                creature(target, "weak", {16, 5}), creature(other, "weak", {17, 5}),
                                creature(ally, "immune_fire", {5, 5})},
                               seed);
                check(!offered(*c, "hurl_flame"), "No flame to hurl yet");
                cast(*c, "produce_flame", caster);
                check(!offered(*c, "hurl_flame", other), "65 feet is too far");
                return c;
            },
            caster, target, "hurl_flame");
        check(count_of(hurled.attack.dice, 8) == count &&
                  hurled.attack.damage == sum_of(hurled.attack.dice, 8),
              "The flame deals " + std::to_string(count) + "d8");
        check(attack(*hurled.fight, caster, ally, "hurl_flame").damage == 0, "The damage is Fire");
    }
}

// True Strike: one weapon attack with the spellcasting ability (+4, not the
// Dexterity or Strength of +2) and, from level 5, 1d6 Radiant more.
void true_strike()
{
    for (const auto &[level, count, modifier] : {std::tuple{1U, 0, 4}, std::tuple{5U, 1, 5}})
    {
        const auto struck_as = [&](const std::string &kind)
        {
            return first_hit(
                [&](std::uint64_t seed)
                {
                    return fight({character(caster, hero('S', level, {"human", "true_strike"}),
                                            {8, 5}, {"dagger"}),
                                  creature(target, kind, {9, 5})},
                                 seed);
                },
                caster, target, "true_strike");
        };
        const auto struck = struck_as("weak");
        check(count_of(struck.attack.dice, 4) == 1 && count_of(struck.attack.dice, 6) == count,
              "The dagger's d4 and a d6 for each tier above the first");
        check(struck.attack.damage ==
                  sum_of(struck.attack.dice, 4) + sum_of(struck.attack.dice, 6) + modifier,
              "The spellcasting modifier is added");
        const auto warded = struck_as("immune_radiant");
        check(warded.attack.damage == sum_of(warded.attack.dice, 4) + modifier,
              "The d6 is Radiant damage");
    }
}

// Resistance: the first damage of the chosen type each turn is 1d4 less.
void resistance()
{
    for (const auto &[verb, fewer] : {std::pair{"resistance_slashing", true},
                                      {"resistance_bludgeoning", true},
                                      {"resistance_fire", false}})
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                auto c = fight({character(caster, hero('C', 5), {8, 5}),
                                creature(ally, "friend", {8, 6}, Side::party),
                                creature(target, "brute", {9, 6})},
                               seed);
                cast(*c, verb, ally);
                return c;
            },
            target, ally);
        const int dealt = sum_of(struck.attack.dice, 2) + 30;
        const int warded = sum_of(struck.attack.dice, 4);
        if (fewer && !warded)
        {
            continue; // a brute has one damage type, the other of the two
        }
        check(count_of(struck.attack.dice, 4) == (fewer ? 1 : 0) &&
                  struck.attack.damage == dealt - warded,
              std::string(verb) + " takes its d4 off");
    }
}

// Guidance: 1d4 more on checks with the chosen skill, such as the Athletics
// check that breaks free of Entangle's vines, and on no other.
void guidance()
{
    for (const auto &[verb, dice] : {std::pair{"guidance_athletics", 1}, {"guidance_medicine", 0}})
    {
        on_some_seed("the ally caught",
                     [&](std::uint64_t seed)
                     {
                         const auto c = fight({character(caster, hero('C', 1), {8, 5}),
                                               character(ally, hero('P', 1), {8, 6}),
                                               creature(target, "rival", {14, 5})},
                                              seed);
                         cast(*c, verb, ally);
                         to_turn(*c, target);
                         cast(*c, "entangle_innate", ally);
                         to_turn(*c, ally);
                         if (!offered(*c, "escape") || !concentrating(*c, caster))
                         {
                             return false;
                         }
                         const auto rolled = dice_of(
                             [&]
                             {
                                 check(submit(*c, "escape"), "Try to break free");
                             });
                         check(count_of(rolled, 4) == dice, "The check's d4s");
                         return true;
                     });
    }
}

// ---------------------------------------------------------------------------
// Healing.
// ---------------------------------------------------------------------------

struct Healing
{
    std::string_view id;
    char klass{};
    unsigned level{};
    Dice dice; // with the caster's modifier
    int extra_dice{};
    int extra_flat{}; // for each slot level above the spell's own
};

constexpr std::array healing_spells{
    Healing{"cure_wounds", 'B', 5, {2, 8, 5}, 2},
    Healing{"healing_word", 'B', 5, {2, 4, 5}, 2},
    Healing{"mass_healing_word", 'B', 7, {2, 4, 5}, 1},
    Healing{"mass_cure_wounds", 'B', 11, {5, 8, 5}, 1},
    Healing{"heal", 'D', 13, {0, 8, 70}, 0, 10},
};

// A wounded ally regains exactly the dice and the modifier, more from a higher
// slot; a creature with no wound is not offered the healing or gains nothing.
void check_healing(const Healing &spell)
{
    const std::string id(spell.id);
    const auto sheet = preparing(spell.klass, spell.level, {id});
    const auto *const listed =
        std::find_if(listed_spells.data(), listed_spells.data() + listed_spells.size(),
                     [&](const Listed &row)
                     {
                         return row.id == spell.id;
                     });
    for (int steps = 0; steps <= 1; ++steps)
    {
        auto hurt = character(ally, hero('P', 15), {8, 6});
        hurt.state = VitalState{1, false, {}};
        const auto c = fight(
            {character(caster, sheet, {8, 5}), std::move(hurt), creature(target, "weak", {20, 5})});
        const auto verb = steps ? id + "_" + std::to_string(listed->level + 1) : id;
        const auto dice = dice_of(
            [&]
            {
                cast(*c, verb, ally);
            });
        const int healed = hit_points(*c, ally) - 1;
        check(count_of(dice, spell.dice.sides) == spell.dice.count + steps * spell.extra_dice,
              verb + " rolls its dice");
        check(healed ==
                  sum_of(dice, spell.dice.sides) + spell.dice.bonus + steps * spell.extra_flat,
              verb + " heals " + text_of(spell.dice) + ", not " + std::to_string(healed));
    }
}

// Mass Healing Word and Mass Cure Wounds heal up to six creatures at once.
void check_mass_healing(const std::string &id, unsigned level)
{
    const auto c = [&]
    {
        std::vector<Participant> wounded{character(caster, preparing('B', level, {id}), {8, 5}),
                                         creature(target, "weak", {20, 5})};
        for (EntityId n = 3; n <= 9; ++n)
        {
            auto hurt = character(n, hero('P', 15), {static_cast<int>(n) + 2, 6});
            hurt.state = VitalState{1, false, {}};
            wounded.push_back(std::move(hurt));
        }
        return fight(std::move(wounded));
    }();
    if (id == "mass_cure_wounds")
    {
        cast_at(*c, id, {8, 5});
    }
    else
    {
        for (EntityId n = 3; n <= 8; ++n)
        {
            check(submit(*c, id, n), "Choose a creature");
        }
    }
    int healed = 0;
    for (EntityId n = 3; n <= 9; ++n)
    {
        healed += hit_points(*c, n) > 1 ? 1 : 0;
    }
    check(healed == 6, "Six creatures are healed, not " + std::to_string(healed));
}

void mass_healing_word()
{
    check_mass_healing("mass_healing_word", 7);
}

void mass_cure_wounds()
{
    check_mass_healing("mass_cure_wounds", 11);
}

// Heal also ends the Blinded and Poisoned conditions.
void heal()
{
    for (const std::string harm : {"blindness_innate", "ray_of_sickness_innate"})
    {
        on_some_seed("the harm taking hold",
                     [&](std::uint64_t seed)
                     {
                         const auto c =
                             fight({character(caster, preparing('D', 13, {"heal"}), {8, 5}),
                                    character(ally, hero('P', 5), {8, 6}),
                                    creature(target, "rival", {9, 6})},
                                   seed);
                         to_turn(*c, target);
                         cast(*c, harm, ally);
                         const auto sick = copy_of(*c);
                         if (!attack(*sick, ally, target).disadvantage())
                         {
                             return false;
                         }
                         to_turn(*c, caster);
                         cast(*c, "heal", ally);
                         check(!attack(*c, ally, target).disadvantage(), "Heal ends " + harm);
                         return true;
                     });
    }
}

// ---------------------------------------------------------------------------
// Protections and help of levels 1 and 2.
// ---------------------------------------------------------------------------

// The mage beside its ally, and a brute beside both, after the mage's cast on
// `on`; no cast when `verb` is empty.
Setup warded(const std::string &verb, EntityId on = ally, const std::string &foe = "brute")
{
    return [=](std::uint64_t seed)
    {
        auto c =
            fight({creature(caster, "mage", {8, 5}, Side::party),
                   creature(ally, "friend", {8, 6}, Side::party), creature(target, foe, {9, 6})},
                  seed);
        if (!verb.empty())
        {
            cast(*c, verb, on);
        }
        return c;
    };
}

int armor_class(const CombatSession &c, EntityId id)
{
    return unit(c, id).armor_class;
}

void shield_of_faith()
{
    const auto c = warded("shield_of_faith_innate")(1);
    check(armor_class(*c, ally) == 1 + 2, "The ally gains 2 Armor Class");
    cast(*c, "end", caster);
    to_next_turn(*c, caster);
    cast(*c, "bless_innate", caster);
    check(armor_class(*c, ally) == 1, "Another Concentration spell ends it");
}

void barkskin()
{
    const auto c = warded("barkskin_innate")(1);
    check(armor_class(*c, ally) == 17, "The ally's Armor Class is 17");
    const auto armored =
        fight({creature(caster, "mage", {8, 5}, Side::party),
               creature(ally, "armored", {8, 6}, Side::party), creature(target, "weak", {20, 5})});
    cast(*armored, "barkskin_innate", ally);
    check(armor_class(*armored, ally) == 40, "A higher Armor Class stays");
}

// Mage Armor: 13 + the Dexterity modifier for a character without armor.
void mage_armor()
{
    const auto sheet = preparing('S', 1, {"mage_armor"});
    const int modifier = (sheet.scores[Ability::dexterity] - 10) / 2;
    const auto worn = [&](const std::vector<std::string> &gear)
    {
        return fight({character(caster, sheet, {8, 5}, gear), creature(target, "weak", {20, 5})});
    };
    const auto c = worn({"quarterstaff"});
    check(armor_class(*c, caster) <= 13 + modifier, "Unarmored before");
    cast(*c, "mage_armor", caster);
    check(armor_class(*c, caster) == 13 + modifier, "Its Armor Class is 13 + Dexterity");
    check(!offered(*worn({"quarterstaff", "leather"}), "mage_armor"), "Not over armor");
}

// Longstrider: 10 feet more Speed.
void longstrider()
{
    const auto c = warded("longstrider_innate")(1);
    to_next_turn(*c, ally);
    check(unit(*c, ally).movement_feet == 40, "The ally's Speed is 40 feet instead of 30");
}

// Expeditious Retreat: a Dash at once, and one as a Bonus Action later.
void expeditious_retreat()
{
    const auto c = fight({character(caster, preparing('S', 1, {"expeditious_retreat"}), {8, 5}),
                          creature(target, "weak", {20, 5})});
    const int speed = unit(*c, caster).movement_feet;
    cast(*c, "expeditious_retreat", caster);
    check(unit(*c, caster).movement_feet == 2 * speed, "It dashes at once");
    to_next_turn(*c, caster);
    check(submit(*c, "retreat_dash"), "A Dash is offered on a later turn");
    const auto dashed = unit(*c, caster);
    check(dashed.movement_feet == 2 * speed && dashed.action && !dashed.bonus_action,
          "It is a Bonus Action");
}

// False Life: 2d4 + 4 Temporary Hit Points, and 5 more for each slot level
// above 1.
void false_life()
{
    const auto sheet = preparing('S', 5, {"false_life"});
    for (const auto &[verb, bonus] : {std::pair{"false_life", 4}, {"false_life_3", 14}})
    {
        const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "weak", {20, 5})});
        const auto dice = dice_of(
            [&]
            {
                cast(*c, verb, caster);
            });
        check(count_of(dice, 4) == 2 &&
                  unit(*c, caster).temporary_hp.amount == sum_of(dice, 4) + bonus,
              std::string(verb) + " gives 2d4 + " + std::to_string(bonus));
    }
}

// Aid: three creatures' maximum and current Hit Points rise by 5, and by 5 more
// for each slot level above 2.
void aid()
{
    const auto sheet = preparing('C', 5, {"aid"});
    for (const auto &[verb, raise] : {std::pair{"aid", 5}, {"aid_3", 10}})
    {
        const auto c =
            fight({character(caster, sheet, {8, 5}), character(ally, hero('P', 5), {8, 6}),
                   character(other, hero('P', 5), {8, 7}),
                   creature(5, "friend", {8, 8}, Side::party), creature(target, "weak", {20, 5})});
        const auto before = unit(*c, ally);
        for (const EntityId chosen : {ally, other, EntityId{5}})
        {
            check(submit(*c, verb, chosen), "Choose a creature");
        }
        const auto after = unit(*c, ally);
        check(after.max_hit_points == before.max_hit_points + raise &&
                  after.hit_points == before.hit_points + raise &&
                  hit_points(*c, 5) == 1000 + raise,
              std::string(verb) + " raises them by " + std::to_string(raise));
        check(!c->snapshot().spell_targeting && hit_points(*c, caster) == sheet.hit_points,
              "It takes three creatures");
    }
}

// Blur: attack rolls against the caster have Disadvantage.
void blur()
{
    check(attack(*warded("blur_innate", caster)(1), target, caster).disadvantage() &&
              !attack(*warded("")(1), target, caster).disadvantage(),
          "Its attacker has Disadvantage");
}

// Mirror Image: each hit rolls a d6 for each duplicate left, and a 3 or higher
// destroys one instead of hurting the caster, until none of the three is left.
void mirror_image()
{
    bool struck_through = false;
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
    {
        const auto c = warded("mirror_image_innate", caster)(seed);
        int duplicates = 3;
        while (duplicates > 0)
        {
            to_next_turn(*c, target);
            const int before = hit_points(*c, caster);
            const auto dice = dice_of(
                [&]
                {
                    check(submit(*c, "melee", caster), "Attack the caster");
                });
            const auto images = results(dice, 6);
            if (images.empty())
            {
                continue; // a miss
            }
            check(static_cast<int>(images.size()) == duplicates, "A d6 for each duplicate");
            const bool deceived = std::any_of(images.begin(), images.end(),
                                              [](int die)
                                              {
                                                  return die >= 3;
                                              });
            check((hit_points(*c, caster) == before) == deceived, "A 3 or higher takes the blow");
            duplicates -= deceived ? 1 : 0;
            struck_through = struck_through || !deceived;
        }
        const auto after = first_hit(
            [&](std::uint64_t)
            {
                return copy_of(*c);
            },
            target, caster);
        check(results(after.attack.dice, 6).empty() && after.attack.damage > 0,
              "With the last duplicate the spell ends");
    }
    check(struck_through, "Some blow found the caster");
}

// Sanctuary: an attacker makes a Wisdom save or loses the attack; the ward ends
// when its bearer attacks.
void sanctuary()
{
    const auto stopped = warded("sanctuary_innate", ally, "inept_4")(1);
    to_turn(*stopped, target);
    check(submit(*stopped, "melee", ally) && hit_points(*stopped, ally) == 1000 &&
              lines_with(*stopped, " -> Creature 3: d20").empty() &&
              !offered(*stopped, "melee", ally),
          "A failed save loses the attack");
    check(first_hit(warded("sanctuary_innate", ally, "apt_4"), target, ally).attack.damage > 0,
          "A successful save goes through");
    const auto spent = warded("sanctuary_innate", ally, "inept_4")(1);
    (void)attack(*spent, ally, target);
    check(!attack(*spent, target, ally).roll.empty(), "Its bearer's attack ends the ward");
}

// Warding Bond: 1 more Armor Class and saves, half damage, and the caster takes
// the same damage.
void warding_bond()
{
    const auto struck = first_hit(warded("warding_bond_innate"), target, ally);
    check(armor_class(*struck.fight, ally) == 2, "The ally gains 1 Armor Class");
    const int dealt = sum_of(struck.attack.dice, 2) + 30;
    check(struck.attack.damage == dealt / 2, "The ally takes half the damage");
    check(hit_points(*struck.fight, caster) == 1000 - dealt / 2, "The caster takes as much");
}

// What a spell of the rival's costs the ally after the mage's cast on it.
int rival_costs(const std::string &ward, const std::string &spell, std::uint64_t seed = 1)
{
    const auto c =
        fight({creature(caster, "mage", {8, 5}, Side::party),
               creature(ally, "weak", {8, 6}, Side::party), creature(target, "rival", {16, 6})},
              seed);
    if (!ward.empty())
    {
        cast(*c, ward, ally);
    }
    to_turn(*c, target);
    const int before = hit_points(*c, ally);
    cast(*c, spell, ally);
    return before - hit_points(*c, ally);
}

// Protection from Poison: Resistance to Poison damage, and no more Poisoned.
void protection_from_poison()
{
    const std::string ward = "protection_from_poison_innate";
    const int full = rival_costs("", "cloudkill_innate");
    check(full > 1 && rival_costs(ward, "cloudkill_innate") == full / 2, "Poison is halved");
    check(rival_costs(ward, "fireball_innate") == rival_costs("", "fireball_innate"),
          "Fire is not");
    const auto poisoned = first_hit(
        [](std::uint64_t seed)
        {
            return fight({creature(caster, "mage", {8, 5}, Side::party),
                          creature(ally, "brute", {8, 6}, Side::party),
                          creature(target, "rival", {9, 6})},
                         seed);
        },
        target, ally, "ray_of_sickness_innate");
    const auto cured = copy_of(*poisoned.fight);
    check(attack(*poisoned.fight, ally, target).disadvantage(), "The ally is Poisoned");
    to_turn(*cured, caster);
    cast(*cured, ward, ally);
    check(!attack(*cured, ally, target).disadvantage(), "The spell ends it");
}

void protection_from_energy()
{
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 5> blasts{
        {{"acid", "vitriolic_sphere_innate"},
         {"cold", "cone_of_cold_innate"},
         {"fire", "fireball_innate"},
         {"lightning", "lightning_bolt_innate"},
         {"thunder", "shatter_innate"}}};
    for (std::size_t n = 0; n < blasts.size(); ++n)
    {
        const std::string blast(blasts[n].second);
        const auto with = [&](std::size_t ward)
        {
            return rival_costs("protection_from_energy_" +
                                   std::string(blasts[ward % blasts.size()].first) + "_innate",
                               blast);
        };
        const int full = rival_costs("", blast);
        check(full > 1 && with(n) == full / 2 && with(n + 1) == full,
              std::string(blasts[n].first) + " damage alone is halved");
    }
}

void stoneskin()
{
    const auto struck = first_hit(warded("stoneskin_innate"), target, ally);
    check(struck.attack.damage == (sum_of(struck.attack.dice, 2) + 30) / 2,
          "A weapon's damage is halved");
    check(rival_costs("stoneskin_innate", "fireball_innate") == rival_costs("", "fireball_innate"),
          "Fire is not");
}

// Silence: no Thunder damage within 20 feet of its center.
void silence()
{
    const auto shatter_costs = [](Cell stands)
    {
        const auto c = fight({creature(caster, "mage", {0, 0}, Side::party),
                              creature(ally, "weak", stands, Side::party),
                              creature(target, "rival", {10, 10})});
        cast_at(*c, "silence_innate", {10, 4});
        to_turn(*c, target);
        cast(*c, "shatter_innate", ally);
        return 1000 - hit_points(*c, ally);
    };
    check(shatter_costs({14, 4}) == 0, "20 feet away Thunder does nothing");
    check(shatter_costs({16, 4}) > 0, "30 feet away it does");
}

// Whether the mage can see, and so aim a spell that needs sight at, a creature
// that many squares from the middle of the area the spell covers.
bool seen_through(const std::string &verb, int squares)
{
    const auto c =
        fight({creature(caster, "mage", {0, 5}, Side::party),
               creature(target, "weak", {10 + squares, 5}), creature(other, "weak", {1, 0})});
    if (!verb.empty())
    {
        cast_at(*c, verb, {10, 5});
        to_next_turn(*c, caster);
    }
    return offered(*c, "blindness_innate", target);
}

// Fog Cloud: a Heavily Obscured 20-foot radius, 40 feet from a level-2 slot.
void fog_cloud()
{
    check(seen_through("", 4) && !seen_through("fog_cloud_innate", 4), "Nobody is seen in it");
    const auto sheet = preparing('S', 5, {"fog_cloud", "blindness"});
    for (const auto &[verb, squares, hidden] :
         {std::tuple{"fog_cloud", -4, true}, std::tuple{"fog_cloud", -6, false},
          std::tuple{"fog_cloud_2", -6, true}})
    {
        const auto c =
            fight({character(caster, sheet, {0, 5}), creature(target, "weak", {14 + squares, 5}),
                   creature(other, "weak", {1, 0})});
        cast_at(*c, verb, {14, 5});
        to_next_turn(*c, caster);
        check(offered(*c, "blindness", target) != hidden,
              std::string(verb) + (hidden ? " hides" : " does not hide") + " a creature " +
                  std::to_string(-squares * 5) + " feet from its center");
    }
}

// Darkness: a 15-foot radius that nobody sees into.
void darkness()
{
    check(!seen_through("darkness_innate", 3) && seen_through("darkness_innate", -4),
          "It hides what is within 15 feet of its center");
}

// Invisibility: the creature attacks with Advantage and is attacked with
// Disadvantage, until it attacks. Greater Invisibility lasts through that.
void check_invisibility(const std::string &verb, bool lasts)
{
    const auto c = warded(verb)(1);
    const auto attacked = copy_of(*c);
    check(attack(*attacked, target, ally).disadvantage(), "It is hard to hit");
    check(attack(*c, ally, target).advantage(), "It attacks with Advantage");
    check(attack(*c, ally, target).advantage() == lasts,
          lasts ? "Attacking does not end it" : "Attacking ends it");
}

void invisibility()
{
    check_invisibility("invisibility_innate", false);
}

void greater_invisibility()
{
    check_invisibility("greater_invisibility_innate", true);
}

// Whether the ally finds an Invisible rival hard to hit after the mage's cast.
bool misses_the_invisible(const std::string &verb, EntityId seer)
{
    const auto c = warded(verb, seer, "rival")(1);
    to_turn(*c, target);
    cast(*c, "invisibility_innate", target);
    return attack(*c, seer, target).disadvantage();
}

void see_invisibility()
{
    check(misses_the_invisible("", caster) &&
              !misses_the_invisible("see_invisibility_innate", caster),
          "The caster sees the Invisible rival");
}

// True Seeing: the creature touched sees the Invisible, and into Darkness.
void true_seeing()
{
    check(misses_the_invisible("", ally) && !misses_the_invisible("true_seeing_innate", ally),
          "The ally sees the Invisible rival");
}

// Magic Weapon: 1 more to attack and damage rolls, 2 from a level-3 slot.
void magic_weapon()
{
    const auto sheet = preparing('P', 9, {"magic_weapon"});
    const auto bonus = [&](const std::string &verb)
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                auto c = fight({character(caster, sheet, {8, 5}, {"longsword"}),
                                creature(target, "weak", {9, 5})},
                               seed);
                if (!verb.empty())
                {
                    cast(*c, verb, caster);
                }
                return c;
            },
            caster, target);
        const auto &dice = struck.attack.dice;
        return std::pair{struck.attack.bonus(),
                         struck.attack.damage - sum_of(dice, 8) - sum_of(dice, 10)};
    };
    const auto plain = bonus("");
    for (const auto &[verb, plus] : {std::pair{"magic_weapon", 1}, {"magic_weapon_3", 2}})
    {
        check(bonus(verb) == std::pair{plain.first + plus, plain.second + plus},
              std::string(verb) + " adds " + std::to_string(plus));
    }
}

// Divine Favor: 1d4 Radiant more on each weapon hit.
void divine_favor()
{
    const auto struck_as = [](const std::string &kind)
    {
        return first_hit(
            [&](std::uint64_t seed)
            {
                auto c =
                    fight({character(caster, preparing('P', 1, {"divine_favor"}), {8, 5}, {"mace"}),
                           creature(target, kind, {9, 5})},
                          seed);
                cast(*c, "divine_favor", caster);
                return c;
            },
            caster, target);
    };
    const auto struck = struck_as("weak"), warded_off = struck_as("immune_radiant");
    check(count_of(struck.attack.dice, 4) == 1, "A hit rolls a d4 more");
    check(struck.attack.damage - warded_off.attack.damage == sum_of(struck.attack.dice, 4),
          "It is Radiant damage");
}

// Heroism: Temporary Hit Points equal to the caster's modifier (+4) at the start
// of each of the creature's turns, and no Frightened condition.
void heroism()
{
    const auto sheet = preparing('B', 1, {"heroism"});
    const auto heartened = [&](bool cast_it, std::uint64_t seed)
    {
        auto c = fight({character(caster, sheet, {2, 5}), character(ally, hero('P', 5), {3, 5}),
                        creature(target, "rival", {5, 5})},
                       seed);
        if (cast_it)
        {
            cast(*c, "heroism", ally);
        }
        return c;
    };
    const auto c = heartened(true, 1);
    to_next_turn(*c, ally);
    check(unit(*c, ally).temporary_hp.amount == 4, "It gains 4 Temporary Hit Points a turn");
    // Fear's cone comes from the rival, whom a Frightened creature must flee.
    unsigned shaken = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        for (const bool heroic : {false, true})
        {
            const auto scared = heartened(heroic, seed);
            to_turn(*scared, target);
            cast(*scared, "fear_innate", ally);
            to_turn(*scared, ally);
            const bool afraid = !offered(*scared, "end");
            check(!heroic || !afraid, "It cannot be Frightened");
            shaken += afraid ? 1U : 0U;
        }
    }
    check(shaken > 0, "Fear works on it otherwise");
}

// Protection from Evil and Good: Disadvantage for a Fiend's or an Undead's
// attack rolls against the creature, not for a Humanoid's.
void protection_from_evil_and_good()
{
    for (const auto &[kind, hindered] :
         {std::pair{"spirit", true}, {"bones", true}, {"brute", false}})
    {
        const auto c = warded("protection_from_evil_and_good_innate", ally, kind)(1);
        check(attack(*c, target, ally).disadvantage() == hindered,
              std::string(kind) + (hindered ? " attacks poorly" : " attacks as ever"));
    }
}

// Dispel Evil and Good: the same for the caster itself, and Dismissal sends a
// Fiend that fails a Charisma save home.
void dispel_evil_and_good()
{
    for (const auto &[kind, hindered] : {std::pair{"spirit", true}, {"brute", false}})
    {
        const auto c = warded("dispel_evil_and_good_innate", caster, kind)(1);
        check(attack(*c, target, caster).disadvantage() == hindered,
              std::string(kind) + (hindered ? " attacks poorly" : " attacks as ever"));
        to_next_turn(*c, caster);
        check(offered(*c, "dispel_dismissal", target) == hindered, "Only a Fiend is dismissed");
        if (hindered)
        {
            check(submit(*c, "dispel_dismissal", target), "Dismiss the Fiend");
            check(c->snapshot().outcome != Outcome::ongoing || unit(*c, target).banished ||
                      unit(*c, target).dead,
                  "It is gone");
        }
    }
}

// ---------------------------------------------------------------------------
// Smites, marks and curses: what they add to a hit.
// ---------------------------------------------------------------------------

// A smite as it follows a Paladin's hit with a mace, whose own die is a d6.
struct Smite
{
    std::vector<RolledDie> dice;
    int damage{};
    Fight fight;
};

Smite smite(char klass, const std::string &spell, const std::string &verb, const std::string &foe)
{
    const auto sheet = preparing(klass, 9, {spell});
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto c =
            fight({character(caster, sheet, {8, 5}, {"longsword"}), creature(target, foe, {9, 5}),
                   creature(ally, "friend", {10, 5}, Side::party)},
                  seed);
        const auto struck = attack(*c, caster, target);
        if (!struck.hit() || struck.critical())
        {
            continue;
        }
        const int before = hit_points(*c, target);
        auto dice = dice_of(
            [&]
            {
                check(submit(*c, verb, target), "Follow the hit with " + verb);
            });
        const int damage = before - hit_points(*c, target);
        return {std::move(dice), damage, std::move(c)};
    }
    throw std::runtime_error("No seed hits");
}

// Divine Smite: 2d8 Radiant, 1d8 more for each slot level above 1 and against
// a Fiend or an Undead.
void divine_smite()
{
    for (const auto &[verb, foe, count] :
         {std::tuple{"divine_smite", "weak", 2}, std::tuple{"divine_smite_3", "weak", 4},
          std::tuple{"divine_smite", "bones", 3}, std::tuple{"divine_smite", "spirit", 3}})
    {
        const auto struck = smite('P', "divine_smite", verb, foe);
        check(count_of(struck.dice, 8) == count && struck.damage == sum_of(struck.dice, 8),
              std::string(verb) + " on a " + foe + " deals " + std::to_string(count) + "d8");
    }
    check(smite('P', "divine_smite", "divine_smite", "immune_radiant").damage == 0,
          "The damage is Radiant");
}

// Searing Smite: 1d6 Fire at once and at the start of each of the creature's
// turns until a Constitution save, each 1d6 more for each slot level above 1.
void searing_smite()
{
    for (const auto &[verb, count] : {std::pair{"searing_smite", 1}, {"searing_smite_2", 2}})
    {
        for (const auto &[foe, burns] : {std::pair{"inept_2", 2}, {"apt_2", 1}})
        {
            const auto struck = smite('P', "searing_smite", verb, foe);
            check(count_of(struck.dice, 6) == count && struck.damage == sum_of(struck.dice, 6),
                  "The hit burns for " + std::to_string(count) + "d6");
            auto &c = *struck.fight;
            for (int turn = 1; turn <= 2; ++turn)
            {
                const int before = hit_points(c, target);
                const auto dice = dice_of(
                    [&]
                    {
                        to_next_turn(c, target);
                    });
                check(count_of(dice, 6) == (turn <= burns ? count : 0) &&
                          before - hit_points(c, target) == sum_of(dice, 6),
                      "Its turn starts with the burn until it saves");
            }
        }
    }
    check(smite('P', "searing_smite", "searing_smite", "immune_fire").damage == 0,
          "The damage is Fire");
}

// Shining Smite: 2d6 Radiant, 1d6 more for each slot level above 2; attack
// rolls against the creature have Advantage and it cannot be Invisible.
void shining_smite()
{
    for (const auto &[verb, count] : {std::pair{"shining_smite", 2}, {"shining_smite_3", 3}})
    {
        const auto struck = smite('P', "shining_smite", verb, "rival");
        check(count_of(struck.dice, 6) == count && struck.damage == sum_of(struck.dice, 6),
              std::string(verb) + " deals " + std::to_string(count) + "d6");
        check(concentrating(*struck.fight, caster), "It takes Concentration");
        check(attack(*struck.fight, ally, target).advantage(), "The creature is easy to hit");
        to_turn(*struck.fight, target);
        cast(*struck.fight, "invisibility_innate", target);
        check(attack(*struck.fight, ally, target).advantage(), "Invisibility does not help it");
    }
    check(smite('P', "shining_smite", "shining_smite", "immune_radiant").damage == 0,
          "The damage is Radiant");
}

// Ensnaring Strike: a Strength save or Restrained, for 1d6 Piercing at the
// start of each of the creature's turns, 1d6 more for each slot level above 1.
void ensnaring_strike()
{
    for (const auto &[verb, count] : {std::pair{"ensnaring_strike", 1}, {"ensnaring_strike_2", 2}})
    {
        const auto struck = smite('R', "ensnaring_strike", verb, "inept_0");
        auto &c = *struck.fight;
        const int before = hit_points(c, target);
        const auto dice = dice_of(
            [&]
            {
                to_next_turn(c, target);
            });
        check(count_of(dice, 6) == count && before - hit_points(c, target) == sum_of(dice, 6),
              "The vines deal " + std::to_string(count) + "d6 a turn");
        check(!offered(c, "move") && attack(c, target, caster).disadvantage(),
              "The creature is Restrained");
    }
    const auto free = smite('R', "ensnaring_strike", "ensnaring_strike", "apt_0");
    to_turn(*free.fight, target);
    check(offered(*free.fight, "move"), "A successful save avoids the vines");
    const auto warded_off = smite('R', "ensnaring_strike", "ensnaring_strike", "immune_piercing");
    const int before = hit_points(*warded_off.fight, target);
    to_next_turn(*warded_off.fight, target);
    check(hit_points(*warded_off.fight, target) == before, "The damage is Piercing");
}

// Hex and Hunter's Mark: 1d6 more on each of the caster's hits, Necrotic for
// Hex and Force for Hunter's Mark, and none on another's hits or creature.
void check_mark(const std::string &verb, char klass, std::string_view type)
{
    const auto marked = [&](const std::string &foe, EntityId attacker, EntityId defender)
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                auto c =
                    fight({character(caster, preparing(klass, 1, {verb}), {8, 5}, {"longsword"}),
                           creature(target, foe, {9, 5}), creature(other, foe, {8, 4}),
                           creature(ally, "friend", {10, 5}, Side::party)},
                          seed);
                cast(*c, verb, target);
                return c;
            },
            attacker, defender);
        const auto bonus =
            struck.attack.damage - sum_of(struck.attack.dice, 8) - sum_of(struck.attack.dice, 10);
        return std::pair{results(struck.attack.dice, 6), bonus};
    };
    const auto [dice, bonus] = marked("weak", caster, target);
    const auto [spent, plain] = marked("immune_" + std::string(type), caster, target);
    check(dice.size() == 1 && spent.size() == 1 && bonus - plain == total(dice),
          "A hit deals 1d6 " + std::string(type) + " more");
    check(marked("weak", caster, other).first.empty(), "Another creature is not marked");
    check(marked("weak", ally, target).first.empty(), "Another's hit adds nothing");
}

void hex()
{
    check_mark("hex", 'K', "necrotic");
}

void hunters_mark()
{
    check_mark("hunters_mark", 'R', "force");
}

// Bless and Bane: 1d4 more, or less, on attack rolls and saving throws, for
// three creatures and one more for each slot level above 1.
void check_blessing(const std::string &spell, bool blesses)
{
    const auto fight_after = [&](const std::string &verb)
    {
        std::vector<Participant> all{character(caster, preparing('C', 3, {spell}), {8, 5}),
                                     creature(target, blesses ? "rival" : "friend", {9, 5})};
        for (const EntityId id : {3, 5, 6, 7, 8})
        {
            all.push_back(creature(id, blesses ? "friend" : "weak",
                                   {static_cast<int>(id) + 5, id == 3 ? 6 : 4},
                                   blesses ? Side::party : Side::opposition));
        }
        auto c = fight(std::move(all));
        for (const EntityId id : {3, 5, 6, 7, 8})
        {
            if (offered(*c, verb, id))
            {
                check(submit(*c, verb, id), "Choose a creature");
            }
        }
        return c;
    };
    const auto touched = [&](const CombatSession &c)
    {
        int count = 0;
        for (const EntityId id : {3, 5, 6, 7, 8})
        {
            count += shows(c, id, blesses ? "Bless" : "Bane") ? 1 : 0;
        }
        return count;
    };
    check(touched(*fight_after(spell)) == 3, "It takes three creatures");
    check(touched(*fight_after(spell + "_2")) == 4, "And four from a level-2 slot");
    const auto c = fight_after(spell);
    const auto saving = copy_of(*c);
    to_next_turn(*saving, blesses ? target : caster);
    const auto dice = dice_of(
        [&]
        {
            cast(*saving, blesses ? "blindness_innate" : "sacred_flame", 3);
        });
    check(count_of(dice, 4) == 1, "A saving throw takes its d4");
    const auto rolled = attack(*c, 3, blesses ? target : caster);
    const int change = sum_of(rolled.dice, 4);
    check(count_of(rolled.dice, 4) == 1 && rolled.bonus() == (blesses ? 30 + change : 30 - change),
          "An attack roll takes its d4");
}

void bless()
{
    check_blessing("bless", true);
}

void bane()
{
    check_blessing("bane", false);
}

// Ice Knife: a spell attack for 1d10 Piercing, then, hit or miss, 2d6 Cold to
// each creature within 5 feet that fails a Dexterity save, 1d6 more for each
// slot level above 1.
void ice_knife()
{
    const auto sheet = preparing('S', 5, {"ice_knife"});
    for (const auto &[verb, count] : {std::pair{"ice_knife", 2}, {"ice_knife_3", 4}})
    {
        const auto struck = first_hit(
            [&](std::uint64_t seed)
            {
                return fight({character(caster, sheet, {8, 5}), creature(target, "weak", {14, 5}),
                              creature(ally, "weak", {15, 5}), creature(other, "apt_1", {14, 6}),
                              creature(5, "weak", {16, 5})},
                             seed);
            },
            caster, target, verb);
        const auto &dice = struck.attack.dice;
        const int cold = sum_of(dice, 6);
        check(count_of(dice, 10) == 1 && count_of(dice, 6) == count, "It rolls its dice");
        check(struck.attack.damage == sum_of(dice, 10) + cold, "The knife and the burst hurt it");
        check(hit_points(*struck.fight, ally) == 1000 - cold, "The burst hurts one beside it");
        check(hit_points(*struck.fight, other) == 1000, "A successful save takes nothing");
        check(hit_points(*struck.fight, 5) == 1000, "10 feet away is too far");
    }
    const auto missed =
        fight({character(caster, sheet, {8, 5}), creature(target, "armored", {14, 5})});
    const auto burst = dice_of(
        [&]
        {
            cast(*missed, "ice_knife", target);
        });
    check(count_of(burst, 10) == 0 && 1000 - hit_points(*missed, target) == sum_of(burst, 6),
          "A miss still bursts");
}

// Flame Blade: a Magic action's melee spell attack for 3d6 + the spellcasting
// modifier (+5) Fire, 1d6 more for each slot level above 2.
void flame_blade()
{
    const auto sheet = preparing('D', 5, {"flame_blade"});
    const auto slash = [&](const std::string &verb, const std::string &foe)
    {
        return first_hit(
                   [&](std::uint64_t seed)
                   {
                       auto c =
                           fight({character(caster, sheet, {8, 5}), creature(target, foe, {9, 5}),
                                  creature(other, "weak", {10, 5})},
                                 seed);
                       cast(*c, verb, caster);
                       check(unit(*c, caster).action && !unit(*c, caster).bonus_action,
                             "The casting is a Bonus Action");
                       check(!offered(*c, "flame_blade_strike", other), "10 feet is out of reach");
                       return c;
                   },
                   caster, target, "flame_blade_strike")
            .attack;
    };
    for (const auto &[verb, count] : {std::pair{"flame_blade", 3}, {"flame_blade_3", 4}})
    {
        const auto struck = slash(verb, "weak");
        check(count_of(struck.dice, 6) == count && struck.damage == sum_of(struck.dice, 6) + 5,
              std::string(verb) + " deals " + std::to_string(count) + "d6 + 5");
    }
    check(slash("flame_blade", "immune_fire").damage == 0, "The damage is Fire");
}

// Conjure Minor Elementals: 2d8 more of the chosen type on each of the caster's
// hits within 15 feet, 1d8 more for each slot level above 4.
void conjure_minor_elementals()
{
    const auto sheet = preparing('W', 9, {"conjure_minor_elementals"});
    const auto bolt = [&](const std::string &verb, const std::string &foe, int distance)
    {
        return first_hit(
                   [&](std::uint64_t seed)
                   {
                       auto c = fight({character(caster, sheet, {8, 5}),
                                       creature(target, foe, {8 + distance, 5})},
                                      seed);
                       cast(*c, verb, caster);
                       return c;
                   },
                   caster, target, "fire_bolt")
            .attack;
    };
    for (const std::string type : {"acid", "cold", "fire", "lightning"})
    {
        const auto verb = "conjure_minor_elementals_" + type;
        const auto struck = bolt(verb, "weak", 3);
        check(count_of(struck.dice, 8) == 2 &&
                  struck.damage == sum_of(struck.dice, 10) + sum_of(struck.dice, 8),
              "A hit deals 2d8 more");
        const auto warded_off = bolt(verb, "immune_" + type, 3);
        check(warded_off.damage == (type == "fire" ? 0 : sum_of(warded_off.dice, 10)),
              "It is " + type + " damage");
    }
    check(count_of(bolt("conjure_minor_elementals_cold_5", "weak", 3).dice, 8) == 3,
          "A level-5 slot adds a die");
    check(count_of(bolt("conjure_minor_elementals_cold", "weak", 4).dice, 8) == 0,
          "20 feet away is too far");
    // The ground there is Difficult Terrain for enemies.
    const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "weak", {9, 5})});
    cast(*c, "conjure_minor_elementals_cold", caster);
    to_turn(*c, target);
    check(!submit_cell(*c, "move", {9, 10}), "An enemy crosses it at half Speed");
}

// Enlarge/Reduce: weapon hits deal 1d4 more or 1d4 less (never below 1), with
// Advantage or Disadvantage on Strength saves.
void enlarge_reduce()
{
    const auto blow = [](const std::string &verb, const std::string &foe)
    {
        return first_hit(
                   [&](std::uint64_t seed)
                   {
                       auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                                       creature(ally, "friend", {8, 6}, Side::party),
                                       creature(target, foe, {9, 6})},
                                      seed);
                       cast(*c, verb, verb.starts_with("enlarge") ? ally : target);
                       return c;
                   },
                   verb.starts_with("enlarge") ? ally : target,
                   verb.starts_with("enlarge") ? target : ally)
            .attack;
    };
    const auto larger = blow("enlarge_innate", "weak");
    check(count_of(larger.dice, 4) == 1 &&
              larger.damage == sum_of(larger.dice, 2) + sum_of(larger.dice, 4),
          "An enlarged creature hits for 1d4 more");
    const auto smaller = blow("reduce_innate", "brute");
    check(count_of(smaller.dice, 4) == 1 &&
              smaller.damage == sum_of(smaller.dice, 2) + 30 - sum_of(smaller.dice, 4),
          "A reduced creature hits for 1d4 less");
    const auto saved = blow("reduce_innate", "apt_2");
    check(count_of(saved.dice, 4) == 0, "A successful Constitution save avoids it");
    // Strength saves: Advantage for the larger, Disadvantage for the smaller.
    const auto strength_save = [](const std::string &verb, EntityId on, EntityId from)
    {
        return save_against(
            [&](std::uint64_t seed)
            {
                auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                                creature(target, "novice", {10, 5}),
                                creature(ally, "rival", {8, 6}, Side::party)},
                               seed);
                cast(*c, verb, on);
                return c;
            },
            from, "telekinesis_innate", on);
    };
    check(strength_save("enlarge_innate", ally, target) == SaveRoll::better,
          "An enlarged creature has Advantage on Strength saves");
    check(strength_save("reduce_innate", target, ally) == SaveRoll::worse,
          "A reduced creature has Disadvantage on them");
}

// ---------------------------------------------------------------------------
// Reactions.
// ---------------------------------------------------------------------------

// Hellish Rebuke: 2d10 Fire to a creature that has just hurt the caster, half
// on a Dexterity save, and 1d10 more for each slot level above 1.
void hellish_rebuke()
{
    for (const auto &[level, count] : {std::pair{1U, 2}, {3U, 3}, {5U, 4}})
    {
        for (const std::string foe : {"inept_1", "apt_1", "immune_fire"})
        {
            const auto c =
                fight({character(caster, preparing('K', level, {"hellish_rebuke"}), {8, 5}),
                       creature(target, foe, {9, 5})});
            to_turn(*c, target);
            while (!offered(*c, "rebuke"))
            {
                to_turn(*c, target);
                check(submit(*c, "melee", caster) || submit(*c, "end"), "Attack the Warlock");
            }
            const auto dice = dice_of(
                [&]
                {
                    check(submit(*c, "rebuke"), "Rebuke the attacker");
                });
            const int full = sum_of(dice, 10);
            check(count_of(dice, 10) == count, "The rebuke rolls its d10s");
            check(1000 - hit_points(*c, target) == (foe == "inept_1" ? full
                                                    : foe == "apt_1" ? full / 2
                                                                     : 0),
                  "The rebuke burns " + foe);
            check(!unit(*c, caster).reaction, "It takes the Reaction");
        }
    }
}

// Shield: 5 more Armor Class against the triggering attack and until the
// caster's next turn, and no damage from Magic Missile.
void shield()
{
    const auto sheet = preparing('S', 1, {"shield"});
    const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "rival", {9, 5})});
    const int before = armor_class(*c, caster);
    to_turn(*c, target);
    cast(*c, "magic_missile_innate", caster);
    check(offered(*c, "shield"), "Magic Missile may be answered");
    check(submit(*c, "shield"), "Cast Shield");
    check(hit_points(*c, caster) == sheet.hit_points, "It stops Magic Missile");
    check(armor_class(*c, caster) == before + 5, "The caster gains 5 Armor Class");
    to_turn(*c, caster);
    check(armor_class(*c, caster) == before, "Until its next turn");

    bool turned = false;
    for (std::uint64_t seed = 1; seed <= 60 && !turned; ++seed)
    {
        const auto attacked =
            fight({character(caster, sheet, {8, 5}), creature(target, "clumsy", {9, 5})}, seed);
        to_turn(*attacked, target);
        check(submit(*attacked, "melee", caster), "Attack the caster");
        if (offered(*attacked, "shield"))
        {
            const auto struck = copy_of(*attacked);
            while (submit(*struck, "decline"))
            {
            }
            check(submit(*attacked, "shield"), "Cast Shield");
            turned = hit_points(*attacked, caster) == sheet.hit_points &&
                     hit_points(*struck, caster) < sheet.hit_points;
        }
    }
    check(turned, "Shield turns a hit into a miss");
}

// Counterspell: a foe's casting fails unless it makes a Constitution save.
void counterspell()
{
    const auto sheet = preparing('S', 5, {"counterspell"});
    for (const bool counters : {true, false})
    {
        const auto c =
            fight({character(caster, sheet, {8, 5}), creature(ally, "weak", {8, 7}, Side::party),
                   creature(target, "rival", {12, 5})});
        to_turn(*c, target);
        check(submit(*c, "power_word_stun_innate", ally), "The rival casts");
        check(offered(*c, "counterspell"), "The Sorcerer may counter it");
        const auto since = log_size(*c);
        check(submit(*c, counters ? "counterspell" : "decline"), "Answer it");
        check(asked_to_save(*c, target, since) == counters, "The rival saves to keep its spell");
        check(slots(unit(*c, caster).persistent, 3) == (counters ? 1U : 2U),
              "It spends a level-3 slot");
    }
    const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "novice", {12, 5})});
    to_turn(*c, target);
    cast(*c, "blight_innate", caster);
    check(submit(*c, "counterspell") && hit_points(*c, caster) == sheet.hit_points,
          "The spell of a creature that fails is lost");
}

// ---------------------------------------------------------------------------
// Teleports, haste and other changes to a creature's turn.
// ---------------------------------------------------------------------------

// A teleport: the caster stands on the chosen square, up to `squares` away,
// past a creature that would bar its walk.
void check_teleport(const std::string &verb, int squares, bool bonus_action)
{
    const auto c =
        fight({creature(caster, "mage", {0, 5}, Side::party), creature(target, "brute", {1, 5})});
    const auto far = copy_of(*c);
    cast_at(*c, verb, {squares, 5});
    check(unit(*c, caster).cell == Cell{squares, 5}, "It stands on the square chosen");
    check(lines_with(*c, "Creature 2 -> Creature 1").empty(), "And provokes no attack");
    const auto after = unit(*c, caster);
    check(after.action == bonus_action && after.bonus_action != bonus_action, "Its action");
    if (squares + 1 < field_width)
    {
        check(submit(*far, verb) && !submit_cell(*far, "area_move", {squares + 1, 5}),
              "A square farther is out of range");
    }
}

void misty_step()
{
    check_teleport("misty_step_innate", 6, true);
}

// Dimension Door reaches 500 feet, across the field, and takes an ally along.
void dimension_door()
{
    check_teleport("dimension_door_innate", field_width - 1, false);
    const auto c =
        fight({character(caster, preparing('W', 7, {"dimension_door"}), {0, 5}),
               creature(ally, "friend", {0, 6}, Side::party), creature(target, "weak", {5, 5})});
    check(submit(*c, "dimension_door_with", ally) && submit_cell(*c, "area_move", {20, 5}) &&
              submit(*c, "area_cast"),
          "Take the ally along");
    check(squares_between(unit(*c, ally).cell, {20, 5}) == 1, "The ally arrives beside it");
}

// Haste, by spell or by potion: Speed doubles, 2 more Armor Class, Advantage on
// Dexterity saves and one more attack; lethargy follows its end.
void check_haste(const std::string &verb)
{
    const auto c = fight_in_order({creature(caster, "mage", {8, 5}, Side::party),
                                   creature(ally, "friend", {9, 5}, Side::party),
                                   creature(target, "rival", {10, 5})});
    cast(*c, verb, ally);
    check(armor_class(*c, ally) == 3, "It gains 2 Armor Class");
    to_turn(*c, ally);
    check(unit(*c, ally).movement_feet == 60, "Its Speed doubles");
    check(submit(*c, "melee", target) && submit(*c, "melee", target) &&
              !offered(*c, "melee", target),
          "It attacks twice");
    check(save_against(
              [&](std::uint64_t seed)
              {
                  auto hasted = fight({creature(caster, "mage", {8, 5}, Side::party),
                                       creature(ally, "friend", {9, 5}, Side::party),
                                       creature(target, "rival", {10, 5})},
                                      seed);
                  cast(*hasted, verb, ally);
                  return hasted;
              },
              target, "disintegrate_innate", ally) == SaveRoll::better,
          "It has Advantage on Dexterity saves");
}

void haste()
{
    check_haste("haste_innate");
    const auto c = fight_in_order({creature(caster, "mage", {8, 5}, Side::party),
                                   creature(ally, "friend", {9, 5}, Side::party),
                                   creature(target, "weak", {10, 5})});
    cast(*c, "haste_innate", ally);
    to_next_turn(*c, caster);
    cast(*c, "blur_innate", caster);
    to_turn(*c, ally);
    check(!offered(*c, "melee") && !offered(*c, "move"), "Its end leaves the creature lethargic");
}

// The potion lasts without anyone's Concentration.
void potion_of_speed()
{
    check_haste("potion_of_speed_innate");
    const auto c = warded("potion_of_speed_innate")(1);
    check(!concentrating(*c, caster), "It takes no Concentration");
}

// Slow: half Speed, 2 less Armor Class, no Reaction, and an action or a Bonus
// Action but not both; a Wisdom save at the end of each turn ends it.
void slow()
{
    const auto c = afflicted("slow_innate", "inept_4");
    check(armor_class(*c, target) == 1 - 2, "It loses 2 Armor Class");
    check(!unit(*c, target).reaction, "It takes no Reactions");
    to_turn(*c, target);
    check(unit(*c, target).movement_feet == 15, "Its Speed is halved");
    check(submit(*c, "melee", caster) && !unit(*c, target).bonus_action,
          "Its action costs its Bonus Action");
    const auto saved = afflicted("slow_innate", "apt_4");
    check(armor_class(*saved, target) == 1, "A successful Wisdom save avoids it");
}

// Blink: at the end of each of the caster's turns a d6; on 4 to 6 it is away
// until its next turn.
void blink()
{
    unsigned away = 0, there = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        const auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                              creature(ally, "friend", {20, 5}, Side::party),
                              creature(target, "brute", {9, 5})},
                             seed);
        cast(*c, "blink_innate", caster);
        const auto dice = dice_of(
            [&]
            {
                end_turn(*c);
            });
        const auto rolls = results(dice, 6);
        check(rolls.size() == 1, "A d6 as the turn ends");
        const bool gone = rolls.front() >= 4;
        to_turn(*c, target);
        check(offered(*c, "melee", caster) != gone, "On 4 or more nothing reaches it");
        to_turn(*c, caster);
        check(!unit(*c, caster).banished, "It is back on its next turn");
        (gone ? away : there) += 1;
    }
    check(away > 0 && there > 0, "The d6 goes both ways");
}

// Command: a creature that fails a Wisdom save obeys the word on its next turn.
void command()
{
    const auto obeys = [](const std::string &word, const std::string &kind)
    {
        auto c =
            fight({creature(caster, "mage", {8, 5}, Side::party), creature(target, kind, {12, 5})});
        cast(*c, "command_" + word + "_innate", target);
        to_next_turn(*c, caster);
        return c;
    };
    const auto place = [](const CombatSession &c)
    {
        return squares_between(unit(c, caster).cell, unit(c, target).cell);
    };
    check(place(*obeys("approach", "inept_4")) == 1, "Approach brings it beside the caster");
    check(place(*obeys("flee", "inept_4")) > 4 + 6, "Flee makes it run");
    check(unit(*obeys("grovel", "inept_4"), target).prone, "Grovel lays it Prone");
    const auto halted =
        fight({creature(caster, "mage", {8, 5}, Side::party), creature(target, "inept_4", {9, 5})});
    cast(*halted, "command_halt_innate", target);
    const auto rounds = halted->snapshot().round;
    end_turn(*halted);
    check(halted->snapshot().actor == caster && halted->snapshot().round > rounds,
          "Halt takes its turn away");
    for (const std::string word : {"approach", "flee"})
    {
        check(place(*obeys(word, "apt_4")) == 4, "A creature that saves ignores " + word);
    }
}

// Compulsion: a failed Wisdom save Charms the creature, and each round the
// caster's Bonus Action names the way it must walk.
void compulsion()
{
    for (const auto &[kind, walks] : {std::pair{"inept_4", true}, {"apt_4", false}})
    {
        const auto c =
            fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, kind, {6, 5})});
        cast(*c, "compulsion_innate", target);
        check(shows(*c, target, "Charmed") == walks, "Only a failed save Charms it");
        if (!walks)
        {
            continue;
        }
        check(offered(*c, "compulsion_heading"), "The caster names a heading");
        cast_at(*c, "compulsion_heading", {20, 5});
        check(!unit(*c, caster).bonus_action, "It takes the Bonus Action");
        to_next_turn(*c, caster);
        check(unit(*c, target).cell.x == 12, "The creature walks its 30 feet that way");
    }
}

void compulsion_heading()
{
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, "inept_4", {8, 5})});
    check(!offered(*c, "compulsion_heading"), "No heading without Compulsion");
    cast(*c, "compulsion_innate", target);
    cast_at(*c, "compulsion_heading", {0, 5});
    to_next_turn(*c, caster);
    check(unit(*c, target).cell.x < 8, "Another heading leads the other way");
}

// Confusion: no Bonus Actions or Reactions, and a d10 decides each turn: 1 it
// wanders, 2 to 6 it does nothing, 7 and 8 it strikes at random, 9 and 10 it
// acts freely.
void confusion()
{
    std::set<int> seen;
    for (std::uint64_t seed = 1; seed <= 40; ++seed)
    {
        const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                              creature(target, "inept_4", {10, 5}),
                              creature(ally, "friend", {11, 6}, Side::party)},
                             seed);
        cast(*c, "confusion_innate", target);
        check(!unit(*c, target).reaction, "It takes no Reactions");
        while (c->snapshot().actor == ally)
        {
            end_turn(*c);
        }
        const auto from = unit(*c, target).cell;
        const auto dice = dice_of(
            [&]
            {
                end_turn(*c);
                while (c->snapshot().actor == ally)
                {
                    end_turn(*c);
                }
            });
        const auto rolls = results(dice, 10);
        check(rolls.size() == 1, "A d10 as its turn starts");
        const int fate = rolls.front();
        seen.insert(fate);
        const bool acts = c->snapshot().actor == target && offered(*c, "melee", ally);
        const bool struck = !lines_with(*c, "Creature 2 -> ").empty();
        const bool moved = unit(*c, target).cell != from;
        check(acts == (fate >= 9), "Only a 9 or 10 leaves it free: " + std::to_string(fate));
        check(struck == (fate == 7 || fate == 8), "A 7 or 8 strikes someone in reach");
        check(moved == (fate == 1), "A 1 sends it wandering");
    }
    check(seen.contains(1) && seen.contains(7) && seen.contains(9), "The d10 goes every way");
    check(shows(*afflicted("confusion_innate", "inept_4"), target, "Confused") &&
              !shows(*afflicted("confusion_innate", "apt_4"), target, "Confused"),
          "A Wisdom save avoids it");
}

// ---------------------------------------------------------------------------
// Control of another creature.
// ---------------------------------------------------------------------------

// Domination: a failed save puts the creature under the caster's control, so
// that it may strike its own side.
void check_domination(const std::string &verb, Ability save, const std::string &spared = {})
{
    const auto number = std::to_string(static_cast<unsigned>(save));
    const auto turned = [&](const std::string &kind)
    {
        const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                              creature(target, kind, {6, 5}), creature(other, "weak", {7, 5})});
        cast(*c, verb, target);
        return unit(*c, target).side == Side::party && shows(*c, target, "Dominated");
    };
    check(turned("inept_" + number), "A failed save puts it under the caster's control");
    check(!turned("apt_" + number), "A successful save does not");
    if (!spared.empty())
    {
        const auto c = fight(
            {creature(caster, "mage", {2, 5}, Side::party), creature(target, spared, {6, 5})});
        check(!offered(*c, verb, target), "It works on no " + spared);
    }
}

void dominate_person()
{
    check_domination("dominate_person_innate", Ability::wisdom, "wolfish");
}

void dominate_monster()
{
    check_domination("dominate_monster_innate", Ability::wisdom);
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, "spirit", {6, 5})});
    check(offered(*c, "dominate_monster_innate", target), "Any creature will do");
}

// Dominate Beast: a Beast only.
void dominate_beast()
{
    const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                          creature(target, "wolfish", {6, 5}), creature(other, "weak", {7, 5})});
    check(!offered(*c, "dominate_beast_innate", other), "It works on no Humanoid");
    cast(*c, "dominate_beast_innate", target);
    check(unit(*c, target).side == Side::party, "The Beast fights for the caster");
}

// Magic Jar: the caster's body lies helpless while it rides the Humanoid.
void magic_jar()
{
    check_domination("magic_jar_innate", Ability::charisma, "wolfish");
    const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                          creature(target, "inept_5", {6, 5}), creature(other, "weak", {7, 5})});
    cast(*c, "magic_jar_innate", target);
    check(!offered(*c, "melee") && !offered(*c, "move"), "The caster's body does nothing");
    to_turn(*c, target);
    check(submit(*c, "leave_host"), "Return to the body");
    to_next_turn(*c, caster);
    check(offered(*c, "move"), "The caster is itself again");
}

// Polymorph: a failed Wisdom save gives the creature a Beast's statistics, with
// Temporary Hit Points equal to the Beast's.
void polymorph()
{
    struct Form
    {
        std::string_view name;
        int armor_class{}, hit_points{}, speed{};
    };

    for (const auto &form :
         {Form{"wolf", 12, 11, 40}, Form{"boar", 11, 13, 40}, Form{"giant_lizard", 12, 19, 40},
          Form{"giant_snake", 13, 13, 30}, Form{"tiger", 13, 30, 40}})
    {
        const auto verb = "polymorph_" + std::string(form.name) + "_innate";
        const auto c = afflicted(verb, "inept_4");
        const auto beast = unit(*c, target);
        check(beast.armor_class == form.armor_class &&
                  beast.temporary_hp.amount == form.hit_points && beast.form == form.name,
              "It becomes a " + std::string(form.name));
        to_turn(*c, target);
        check(unit(*c, target).movement_feet == form.speed, "With the Beast's Speed");
        check(unit(*afflicted(verb, "apt_4"), target).form.empty(), "A Wisdom save avoids it");
    }
    const auto c = afflicted("polymorph_wolf_innate", "inept_4");
    cast(*c, "end", caster);
    to_next_turn(*c, caster);
    cast(*c, "fireball_innate", target);
    check(unit(*c, target).form.empty() && hit_points(*c, target) < 1000,
          "It is itself again once the Temporary Hit Points are gone");
}

// Animal Shapes: willing creatures take a Beast's form.
void animal_shapes()
{
    const auto c =
        fight({creature(caster, "mage", {8, 5}, Side::party),
               creature(ally, "friend", {9, 5}, Side::party), creature(target, "weak", {20, 5})});
    check(submit(*c, "animal_shapes_wolf_innate", ally), "Choose the ally");
    check(submit(*c, "spell_cast"), "Cast with one creature");
    const auto wolf = unit(*c, ally);
    check(wolf.armor_class == 12 && wolf.temporary_hp.amount == 11 && wolf.hit_points == 1000,
          "The ally is a Wolf with its own Hit Points");
    check(unit(*c, caster).form.empty() && !concentrating(*c, caster), "Nobody else changes");
}

// Maze: no save; the creature is gone until a DC 20 Intelligence check.
void maze()
{
    for (const auto &[kind, returns] : {std::pair{"inept_3", false}, {"apt_3", true}})
    {
        const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                              creature(target, kind, {6, 5}), creature(other, "weak", {20, 5})});
        cast(*c, "maze_innate", target);
        check(unit(*c, target).banished, "The creature is lost at once");
        to_next_turn(*c, caster);
        check(unit(*c, target).banished != returns, "Its check decides whether it finds the way");
        check(concentrating(*c, caster) != returns, "The spell ends when it does");
    }
}

// Power Word Stun: 150 Hit Points or fewer, Stunned until a Constitution save;
// more, Speed 0 until the caster's next turn.
void power_word_stun()
{
    check(hindrances(*afflicted("power_word_stun_innate", "strong")) == cannot_move,
          "A creature with more Hit Points only stops");
    const auto c = afflicted("power_word_stun_innate", "frail");
    check((hindrances(*c) & paralyzed) == paralyzed, "One with 150 or fewer is Stunned");
    to_next_turn(*c, target);
    to_next_turn(*c, caster);
    check(shows(*c, target, "Stunned"), "Until a Constitution save");
}

// Resilient Sphere: nothing passes in or out, and the creature only rolls it.
void resilient_sphere()
{
    const auto c = afflicted("resilient_sphere_innate", "inept_1");
    const auto struck = copy_of(*c);
    to_turn(*struck, ally);
    check(!offered(*struck, "melee", target), "Nothing reaches it");
    to_turn(*c, target);
    check(!offered(*c, "melee") && unit(*c, target).movement_feet == 15,
          "It rolls the sphere at half Speed");
    const auto saved = afflicted("resilient_sphere_innate", "apt_1");
    to_turn(*saved, ally);
    check(offered(*saved, "melee", target), "A Dexterity save avoids it");
}

// Bestow Curse: one curse of four, on a failed Wisdom save.
void bestow_curse()
{
    const auto disadvantaged_save =
        [](const std::string &curse, std::size_t tested, const std::string &kind)
    {
        return save_against(
                   [&](std::uint64_t seed)
                   {
                       auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                                       creature(ally, "rival", {8, 6}, Side::party),
                                       creature(target, kind, {9, 5})},
                                      seed);
                       cast(*c, "bestow_curse_" + curse + "_innate", target);
                       return c;
                   },
                   ally, std::string(asks_for.at(tested)), target) == SaveRoll::worse;
    };
    for (std::size_t n = 0; n < ability_names.size(); ++n)
    {
        const auto curse = lowercase(ability_names[n]);
        check(disadvantaged_save(curse, n, "weak"), "Its " + curse + " saves have Disadvantage");
        check(!disadvantaged_save(curse, (n + 1) % 6, "weak"), "And no others");
    }
    check(!disadvantaged_save("strength", 0, "apt_4"), "A Wisdom save avoids it");

    const auto spiteful = [](EntityId defender)
    {
        const auto c = afflicted("bestow_curse_attacks_innate", "weak");
        return attack(*c, target, defender).disadvantage();
    };
    check(spiteful(caster) && !spiteful(ally), "Disadvantage on attacks against the caster alone");
    const auto idle = afflicted("bestow_curse_dodge_innate", "weak");
    to_turn(*idle, target);
    check(!offered(*idle, "melee"), "A failed save each turn leaves only the Dodge action");
    const auto drained = afflicted("bestow_curse_necrotic_innate", "weak");
    const int before = hit_points(*drained, target);
    to_next_turn(*drained, caster);
    const auto dice = dice_of(
        [&]
        {
            check(submit(*drained, "melee", target), "The caster strikes");
        });
    check(count_of(dice, 8) >= 1 &&
              before - hit_points(*drained, target) == sum_of(dice, 2) + sum_of(dice, 8),
          "The caster's hits deal 1d8 more");
}

// Heat Metal: 2d8 Fire whatever the save, 1d8 more for each slot level above 2;
// a failed Constitution save costs Disadvantage on attack rolls. Only metal
// armor will do, and a Bonus Action repeats it.
void heat_metal()
{
    const auto sheet = preparing('D', 5, {"heat_metal"});
    for (const auto &[verb, count] : {std::pair{"heat_metal", 2}, {"heat_metal_3", 3}})
    {
        const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "plated", {9, 5}),
                              creature(other, "weak", {9, 6})});
        check(!offered(*c, verb, other), "It needs metal armor");
        const auto dice = dice_of(
            [&]
            {
                cast(*c, verb, target);
            });
        check(count_of(dice, 8) == count && 1000 - hit_points(*c, target) == sum_of(dice, 8),
              "The metal burns for " + std::to_string(count) + "d8");
        check(attack(*c, target, caster).disadvantage(), "It attacks with Disadvantage");
        to_turn(*c, caster);
        const int before = hit_points(*c, target);
        const auto again = dice_of(
            [&]
            {
                check(submit(*c, "heat_metal_again", target), "Heat it again");
            });
        check(before - hit_points(*c, target) == sum_of(again, 8) && !unit(*c, caster).bonus_action,
              "A Bonus Action burns it again");
    }
}

// ---------------------------------------------------------------------------
// Areas, walls, auras and summoned creatures.
// ---------------------------------------------------------------------------

// Fog, spikes and plants: how many of its 30 feet of movement a creature
// crosses eastward from the caster's area's middle in one turn.
int squares_walked(CombatSession &c, EntityId who)
{
    to_next_turn(c, who);
    const auto from = unit(c, who).cell;
    int farthest = 0;
    for (const auto &command : c.legal_commands())
    {
        if (command.verb == "move" && command.destination.y == from.y)
        {
            farthest = std::max(farthest, command.destination.x - from.x);
        }
    }
    return farthest;
}

// Spike Growth: Difficult Terrain within 20 feet, and 2d4 Piercing for each 5
// feet a creature walks there.
void spike_growth()
{
    for (const auto &[kind, hurt] : {std::pair{"weak", true}, {"immune_piercing", false}})
    {
        const auto c = fight({creature(caster, "mage", {0, 0}, Side::party),
                              creature(target, kind, {10, 5}), creature(other, "weak", {15, 5})});
        cast_at(*c, "spike_growth_innate", {10, 5});
        check(squares_walked(*c, target) == 3, "It walks at half Speed");
        const auto dice = dice_of(
            [&]
            {
                check(submit_cell(*c, "move", {12, 5}), "Walk 10 feet");
            });
        check(count_of(dice, 4) == 4 &&
                  1000 - hit_points(*c, target) == (hurt ? sum_of(dice, 4) : 0),
              "Each 5 feet costs 2d4 Piercing");
        check(squares_walked(*c, other) == 6, "25 feet from its center the ground is clear");
    }
}

// Plant Growth: 4 feet of movement for each foot within 100 feet.
void plant_growth()
{
    const auto c =
        fight({creature(caster, "mage", {0, 0}, Side::party), creature(target, "weak", {5, 5})});
    cast_at(*c, "plant_growth_innate", {5, 5});
    check(squares_walked(*c, target) == 1, "It walks 5 feet of its 30");
}

// Gust of Wind: a 60-foot Line, 10 feet wide; a failed Strength save pushes 15
// feet away from the caster, at the casting and at the end of a turn in it.
void gust_of_wind()
{
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, "inept_0", {6, 5}),
               creature(other, "apt_0", {8, 5}), creature(ally, "inept_0", {6, 9})});
    cast_at(*c, "gust_of_wind_innate", {6, 5});
    check(unit(*c, other).cell == Cell{8, 5}, "A successful save holds its ground");
    check(unit(*c, ally).cell == Cell{6, 9}, "Beside the Line nothing happens");
    check(unit(*c, target).cell.x > 6, "A failed save is pushed away");
    const auto alone =
        fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, "inept_0", {6, 5})});
    cast_at(*alone, "gust_of_wind_innate", {6, 5});
    check(unit(*alone, target).cell == Cell{9, 5}, "By 15 feet");
    to_next_turn(*alone, caster);
    check(unit(*alone, target).cell == Cell{12, 5}, "And again as its turn ends there");
}

// A push goes straight away from its source, not along the nearest diagonal:
// Thunderwave moves a creature 10 feet by the line between the two.
void pushed_straight_away()
{
    struct Push
    {
        Cell from, to;
    };

    for (const auto &[from, to] :
         {Push{{10, 5}, {12, 5}}, Push{{10, 7}, {12, 9}}, Push{{10, 6}, {12, 7}},
          Push{{9, 7}, {10, 9}}, Push{{6, 4}, {4, 3}}, Push{{7, 3}, {6, 1}}})
    {
        const auto c = fight(
            {creature(caster, "mage", {8, 5}, Side::party), creature(target, "inept_2", from)});
        cast_at(*c, "thunderwave_innate", from);
        check(unit(*c, target).cell == to, "From " + std::to_string(from.x) + "," +
                                               std::to_string(from.y) + " it goes to " +
                                               std::to_string(unit(*c, target).cell.x) + "," +
                                               std::to_string(unit(*c, target).cell.y));
    }
}

// Earthquake: a creature within 100 feet that fails a Dexterity save falls
// Prone and loses Concentration, at once and at the end of each caster's turn.
void earthquake()
{
    const auto c = fight({creature(caster, "mage", {0, 5}, Side::party),
                          creature(target, "novice", {23, 5}), creature(other, "apt_1", {22, 6})},
                         1);
    const auto calm = copy_of(*c);
    cast_at(*c, "earthquake_innate", {20, 5});
    check(unit(*c, target).prone && !unit(*c, other).prone, "Only a failed save falls");
    check(squares_walked(*c, other) == 3 || field_width - 1 - unit(*c, other).cell.x < 3,
          "The ground is Difficult Terrain");
    to_turn(*calm, target);
    cast(*calm, "blur_innate", target);
    check(concentrating(*calm, target), "The novice concentrates");
    to_next_turn(*calm, caster);
    cast_at(*calm, "earthquake_innate", {20, 5});
    check(!concentrating(*calm, target), "The tremor breaks its Concentration");
    const auto since = log_size(*calm);
    end_turn(*calm);
    check(asked_to_save(*calm, target, since), "The ground shakes again as the turn ends");
}

// Reverse Gravity: a failed Dexterity save falls 100 feet up for 3d6
// Bludgeoning, hangs there, and falls back for 3d6 more when the spell ends.
void reverse_gravity()
{
    const auto c =
        fight({creature(caster, "mage", {0, 5}, Side::party), creature(target, "inept_1", {15, 5}),
               creature(other, "apt_1", {16, 5}), creature(ally, "friend", {15, 6}, Side::party)});
    const auto up = dice_of(
        [&]
        {
            cast_at(*c, "reverse_gravity_innate", {15, 5});
        });
    const int fallen = 1000 - hit_points(*c, target);
    check(count_of(up, 6) == 3 && fallen == sum_of(up, 6), "It falls up for 3d6");
    check(hit_points(*c, other) == 1000, "A successful save avoids it");
    const auto hanging = copy_of(*c);
    to_turn(*hanging, target);
    check(!offered(*hanging, "move") && !offered(*hanging, "melee"),
          "It neither moves nor strikes");
    to_next_turn(*c, caster);
    const auto down = dice_of(
        [&]
        {
            cast(*c, "blur_innate", caster);
        });
    check(count_of(down, 6) == 3 && 1000 - hit_points(*c, target) == fallen + sum_of(down, 6),
          "It falls back for 3d6");
}

// Antilife Shell: no living creature walks or strikes across a 10-foot
// Emanation; an Undead does.
void antilife_shell()
{
    for (const auto &[kind, passes] : {std::pair{"brute", false}, {"bones", true}})
    {
        const auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                              creature(target, kind, {12, 5}), creature(other, "weak", {20, 5})});
        cast(*c, "antilife_shell_innate", caster);
        to_turn(*c, target);
        check(submit_cell(*c, "move", {9, 5}) == passes,
              std::string(kind) + (passes ? " walks in" : " is kept out"));
        check(offered(*c, "melee", caster) == passes, "And so with its blows");
    }
}

// Antimagic Field: no spell is cast in it or on what stands in it, and spells
// on a creature there are suppressed.
void antimagic_field()
{
    const auto c =
        fight({creature(caster, "mage", {8, 5}, Side::party), creature(target, "rival", {14, 5}),
               creature(ally, "friend", {9, 5}, Side::party)});
    const auto open = copy_of(*c);
    cast(*c, "antimagic_field_innate", caster);
    to_turn(*c, target);
    to_turn(*open, target);
    check(offered(*open, "blight_innate", ally) && !offered(*c, "blight_innate", ally),
          "No spell reaches a creature in it");
    cast_at(*c, "fireball_innate", {9, 5});
    check(hit_points(*c, ally) == 1000 && hit_points(*c, caster) == 1000,
          "Nor does an area of one");
    to_next_turn(*c, caster);
    check(!offered(*c, "magic_missile_innate"), "The caster casts none either");
    const auto held =
        fight({creature(caster, "mage", {8, 5}, Side::party),
               creature(ally, "mage", {8, 7}, Side::party), creature(target, "weak", {9, 5})});
    cast(*held, "stoneskin_innate", caster);
    to_turn(*held, ally);
    const int before = armor_class(*held, ally);
    cast(*held, "shield_of_faith_innate", ally);
    check(armor_class(*held, ally) == before + 2, "Shield of Faith works");
    to_next_turn(*held, caster);
    cast(*held, "antimagic_field_innate", caster);
    check(armor_class(*held, ally) == before, "The field suppresses it");
}

// Holy Aura: allies within 30 feet have Advantage on saves and are attacked
// with Disadvantage; a Fiend or an Undead that hits one is Blinded.
void holy_aura()
{
    const auto shining = [](const std::string &foe, bool shines)
    {
        return [=](std::uint64_t seed)
        {
            auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                            creature(ally, "friend", {9, 5}, Side::party),
                            creature(target, foe, {10, 5})},
                           seed);
            if (shines)
            {
                cast(*c, "holy_aura_innate", caster);
            }
            return c;
        };
    };
    check(attack(*shining("brute", true)(1), target, ally).disadvantage() &&
              !attack(*shining("brute", false)(1), target, ally).disadvantage(),
          "An ally is attacked with Disadvantage");
    check(save_against(shining("rival", true), target, "disintegrate_innate", ally) ==
                  SaveRoll::better &&
              save_against(shining("rival", false), target, "disintegrate_innate", ally) ==
                  SaveRoll::even,
          "An ally saves with Advantage");
    for (const auto &[foe, blinds] : {std::pair{"spirit", true}, {"brute", false}})
    {
        const auto struck = first_hit(shining(foe, true), target, ally);
        check(shows(*struck.fight, target, "Blinded") == blinds,
              "A hit blinds only a Fiend or an Undead");
    }
}

// Magic Circle: after a minute's casting, a creature of the type cannot walk
// into its 10-foot radius and attacks those inside with Disadvantage.
void magic_circle()
{
    const auto sheet = preparing('C', 5, {"magic_circle"});
    for (const auto &[kind, kept_out] : {std::pair{"spirit", true}, {"brute", false}})
    {
        const auto c =
            fight({character(caster, sheet, {8, 5}), creature(ally, "friend", {9, 5}, Side::party),
                   creature(target, kind, {12, 5})});
        cast_at(*c, "magic_circle_fiend", {8, 5});
        for (int turn = 0; turn < 10; ++turn)
        {
            check(concentrating(*c, caster), "The casting holds Concentration for a minute");
            to_next_turn(*c, caster);
        }
        to_turn(*c, target);
        check(submit_cell(*c, "move", {10, 5}) != kept_out,
              std::string(kind) + (kept_out ? " cannot enter" : " walks in"));
        if (kept_out)
        {
            check(submit_cell(*c, "move", {11, 5}), "Stop at the edge");
        }
        else
        {
            check(!attack(*c, target, ally).disadvantage(), "Another creature attacks as ever");
        }
    }
    const auto ringed =
        fight({character(caster, sheet, {8, 5}), creature(ally, "friend", {10, 5}, Side::party),
               creature(target, "spirit", {11, 5})});
    cast_at(*ringed, "magic_circle_fiend", {8, 5});
    for (int turn = 0; turn < 10; ++turn)
    {
        to_next_turn(*ringed, caster);
    }
    check(attack(*ringed, target, ally).disadvantage(), "A Fiend attacks one inside poorly");
}

// Globe of Invulnerability: spells of level 5 or lower from outside do nothing
// within 10 feet; one of level 6 does.
void globe_of_invulnerability()
{
    const auto c =
        fight({creature(caster, "mage", {8, 5}, Side::party),
               creature(ally, "weak", {9, 5}, Side::party), creature(target, "rival", {14, 5})});
    cast(*c, "globe_of_invulnerability_innate", caster);
    to_turn(*c, target);
    check(!offered(*c, "dominate_monster_innate") || offered(*c, "harm_innate", ally),
          "A level-6 spell is cast");
    check(!offered(*c, "blight_innate", ally), "A level-4 spell is not");
    const auto flames = copy_of(*c);
    cast_at(*flames, "fireball_innate", {9, 5});
    check(hit_points(*flames, ally) == 1000, "A Fireball spares those inside");
    cast(*c, "harm_innate", ally);
    check(hit_points(*c, ally) < 1000, "Harm passes");
}

// A wall raised across the field between the caster and a foe.
struct Barrier
{
    std::string_view verb;
    bool stops_sight{}, stops_spells{}, stops_shots{};
};

void check_barrier(const Barrier &barrier, Cell at, Cell stands)
{
    const std::string verb(barrier.verb);
    const auto c =
        fight({creature(caster, "mage", {2, 5}, Side::party),
               creature(ally, "friend", {2, 7}, Side::party), creature(target, "rival", stands)});
    const auto open = copy_of(*c);
    cast_at(*c, verb, at);
    to_turn(*c, target);
    to_turn(*open, target);
    check(offered(*open, "magic_missile_innate", ally), "Nothing stops a spell before");
    check(offered(*c, "magic_missile_innate", ally) != barrier.stops_spells,
          verb + (barrier.stops_spells ? " stops spells" : " lets spells pass"));
    const auto crosses = [&](const CombatSession &field)
    {
        const auto commands = field.legal_commands();
        return std::any_of(commands.begin(), commands.end(),
                           [&](const auto &command)
                           {
                               return command.verb == "move" &&
                                      (stands.x > at.x ? command.destination.x < at.x
                                                       : command.destination.x > at.x);
                           });
    };
    check(crosses(*open) && !crosses(*c), verb + " bars the way");
}

void wall_of_force()
{
    check_barrier({"wall_of_force_vertical_innate", false, true, true}, {8, 5}, {10, 5});
}

void wall_of_stone()
{
    check_barrier({"wall_of_stone_vertical_innate", true, true, true}, {8, 5}, {10, 5});
}

// Forcecage: nothing walks out of the box or the cage; spells pass the cage's
// bars and not the box's walls, and weapons neither.
void forcecage()
{
    for (const auto &[form, spells_pass] : {std::pair{"cage", true}, {"box", false}})
    {
        const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                              creature(ally, "friend", {8, 5}, Side::party),
                              creature(target, "rival", {11, 5})});
        cast_at(*c, "forcecage_" + std::string(form) + "_innate", {11, 5});
        to_turn(*c, target);
        const auto commands = c->legal_commands();
        check(std::none_of(commands.begin(), commands.end(),
                           [](const auto &command)
                           {
                               return command.verb == "move" &&
                                      squares_between(command.destination, {11, 5}) > 4;
                           }),
              "It cannot walk out");
        check(offered(*c, "magic_missile_innate", caster) == spells_pass,
              std::string(form) + (spells_pass ? " lets spells pass" : " stops spells"));
    }
}

// Beacon of Hope: Advantage on Wisdom saves, and healing at its maximum.
void beacon_of_hope()
{
    const auto lit = [](bool cast_it)
    {
        return [=](std::uint64_t seed)
        {
            auto hurt = creature(ally, "weak", {9, 5}, Side::party);
            hurt.state = VitalState{500, false, {}};
            auto c = fight({creature(caster, "mage", {8, 5}, Side::party), std::move(hurt),
                            creature(target, "rival", {14, 5})},
                           seed);
            if (cast_it)
            {
                cast(*c, "beacon_of_hope_innate", caster);
            }
            return c;
        };
    };
    check(save_against(lit(true), target, "phantasmal_killer_innate", ally) == SaveRoll::better &&
              save_against(lit(false), target, "phantasmal_killer_innate", ally) == SaveRoll::even,
          "Advantage on Wisdom saves");
    const auto c = lit(true)(1);
    to_next_turn(*c, caster);
    cast(*c, "cure_wounds_innate", ally);
    // The mage's modifier is its +10 to hit less a Proficiency Bonus of 2.
    check(hit_points(*c, ally) == 500 + 16 + 8, "Cure Wounds heals its full 16 + 8");
}

// Aura of Life: Necrotic damage halved, and a dying ally regains 1 Hit Point at
// the start of its turn.
void aura_of_life()
{
    const auto under = [](bool shines, const std::string &spell)
    {
        const auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                              creature(ally, "weak", {9, 5}, Side::party),
                              creature(target, "rival", {14, 5})});
        if (shines)
        {
            cast(*c, "aura_of_life_innate", caster);
        }
        to_turn(*c, target);
        cast(*c, spell, ally);
        return 1000 - hit_points(*c, ally);
    };
    check(under(true, "blight_innate") == under(false, "blight_innate") / 2,
          "Necrotic damage is halved");
    check(under(true, "cone_of_cold_innate") == under(false, "cone_of_cold_innate"), "Cold is not");
    auto fallen = character(ally, hero('P', 5), {9, 5});
    fallen.state = VitalState{0, false, {}};
    const auto c = fight({creature(caster, "mage", {8, 5}, Side::party), std::move(fallen),
                          creature(target, "weak", {20, 5})});
    cast(*c, "aura_of_life_innate", caster);
    to_next_turn(*c, caster);
    check(hit_points(*c, ally) == 1, "A dying ally stirs");
}

// Guardian of Faith: an enemy that comes within 10 feet makes a Dexterity save
// against 20 Radiant damage, half on a success; it is gone after 60.
void guardian_of_faith()
{
    for (const auto &[kind, damage] :
         {std::pair{"inept_1", 20}, {"apt_1", 10}, {"immune_radiant", 0}})
    {
        const auto c =
            fight({creature(caster, "mage", {2, 5}, Side::party), creature(target, kind, {12, 5})});
        cast_at(*c, "guardian_of_faith_innate", {7, 5});
        to_turn(*c, target);
        check(hit_points(*c, target) == 1000, "25 feet away it is safe");
        check(submit_cell(*c, "move", {9, 5}), "Come within 10 feet");
        check(1000 - hit_points(*c, target) == damage,
              std::string(kind) + " takes " + std::to_string(damage));
        for (int turn = 0; turn < 6; ++turn)
        {
            to_next_turn(*c, target);
        }
        check(1000 - hit_points(*c, target) == (damage ? 60 : 0), "It deals 60 in all");
    }
}

// Regenerate: after a minute's casting 4d8 + 15 Hit Points, then 1 more at the
// start of each of the creature's turns.
void regenerate()
{
    auto hurt = creature(ally, "friend", {9, 5}, Side::party);
    hurt.state = VitalState{500, false, {}};
    const auto c = fight({creature(caster, "mage", {8, 5}, Side::party), std::move(hurt),
                          creature(target, "weak", {20, 5})});
    cast(*c, "regenerate_innate", ally);
    std::vector<RolledDie> dice;
    for (int turn = 0; turn < 12 && dice.empty(); ++turn)
    {
        check(hit_points(*c, ally) == 500, "Not before the minute is over");
        const auto rolled = dice_of(
            [&]
            {
                to_next_turn(*c, caster);
            });
        if (count_of(rolled, 8) > 0)
        {
            dice = rolled;
        }
    }
    const int healed = 500 + sum_of(dice, 8) + 15;
    check(count_of(dice, 8) == 4 && hit_points(*c, ally) == healed, "It regains 4d8 + 15");
    to_next_turn(*c, ally);
    check(hit_points(*c, ally) == healed + 1, "And 1 at the start of its turn");
}

// Death Ward: the drop to 0 Hit Points leaves 1, once.
void death_ward()
{
    auto doomed = character(ally, hero('P', 5), {9, 6});
    doomed.state = VitalState{5, false, {}};
    const auto struck = first_hit(
        [&](std::uint64_t seed)
        {
            auto c = fight({creature(caster, "mage", {8, 5}, Side::party), doomed,
                            creature(target, "brute", {10, 6})},
                           seed);
            cast(*c, "death_ward_innate", ally);
            return c;
        },
        target, ally);
    check(hit_points(*struck.fight, ally) == 1, "The first deadly blow leaves 1 Hit Point");
    while (hit_points(*struck.fight, ally) > 0)
    {
        (void)attack(*struck.fight, target, ally);
    }
    check(hit_points(*struck.fight, ally) == 0, "The next does not");
}

// Freedom of Movement: Difficult Terrain costs nothing extra, and nothing
// Paralyzes or Restrains the creature.
void freedom_of_movement()
{
    const auto bound = [](bool freed, const std::string &harm)
    {
        auto c = fight({creature(caster, "mage", {8, 5}, Side::party),
                        creature(ally, "weak", {9, 5}, Side::party),
                        creature(target, "rival", {14, 9})});
        if (freed)
        {
            cast(*c, "freedom_of_movement_innate", ally);
        }
        to_turn(*c, target);
        cast(*c, harm, ally);
        return c;
    };
    for (const std::string harm : {"hold_person_innate", "web_innate", "entangle_innate"})
    {
        check(squares_walked(*bound(false, harm), ally) == 0 &&
                  squares_walked(*bound(true, harm), ally) == 6,
              harm + " has no hold on it");
    }
    check(squares_walked(*bound(false, "spike_growth_innate"), ally) == 3 &&
              squares_walked(*bound(true, "spike_growth_innate"), ally) == 6,
          "Difficult Terrain does not slow it");
}

// Mind Blank: Immunity to Psychic damage and to being Charmed.
void mind_blank()
{
    check(rival_costs("", "mind_spike_innate") > 0 &&
              rival_costs("mind_blank_innate", "mind_spike_innate") == 0,
          "Immunity to Psychic damage");
    check(rival_costs("mind_blank_innate", "fireball_innate") > 0, "And to no other");
    for (const bool blank : {false, true})
    {
        const auto c =
            fight({creature(caster, "mage", {8, 5}, Side::party),
                   creature(ally, "weak", {8, 6}, Side::party), creature(target, "rival", {9, 6})});
        if (blank)
        {
            cast(*c, "mind_blank_innate", ally);
        }
        to_turn(*c, target);
        cast(*c, "charm_monster_innate", ally);
        check(shows(*c, ally, "Charmed") != blank, "Immunity to Charmed");
    }
}

// Fire Shield: the warm shield resists Cold and answers a melee hit with 2d8
// Fire; the chill one resists Fire and answers with 2d8 Cold.
void fire_shield()
{
    const auto costs = [](const std::string &shield, const std::string &spell)
    {
        const auto c = fight(
            {creature(caster, "mage", {8, 5}, Side::party), creature(target, "rival", {14, 5})}, 2);
        if (!shield.empty())
        {
            cast(*c, shield, caster);
        }
        to_turn(*c, target);
        cast(*c, spell, caster);
        return 1000 - hit_points(*c, caster);
    };
    for (const auto &[shield, resisted, other_spell, answer] :
         {std::tuple{"fire_shield_warm_innate", "cone_of_cold_innate", "fireball_innate", "fire"},
          std::tuple{"fire_shield_chill_innate", "fireball_innate", "cone_of_cold_innate", "cold"}})
    {
        check(costs(shield, resisted) == costs("", resisted) / 2, "It resists one element");
        check(costs(shield, other_spell) == costs("", other_spell), "And not the other");
        for (const bool immune : {false, true})
        {
            const auto struck = first_hit(
                warded(shield, caster, immune ? "immune_" + std::string(answer) : "brute"), target,
                caster);
            check(count_of(struck.attack.dice, 8) == 2 &&
                      1000 - hit_points(*struck.fight, target) ==
                          (immune ? 0 : sum_of(struck.attack.dice, 8)),
                  "It answers a melee hit with 2d8 " + std::string(answer));
        }
    }
}

// A summoned creature goes with its caster's Concentration.
void check_vanishes(CombatSession &c, std::size_t combatants_before)
{
    to_next_turn(c, caster);
    cast(c, offered(c, "blur_innate") ? "blur_innate" : "fog_cloud", caster);
    check(c.snapshot().combatants.size() == combatants_before,
          "It vanishes when the caster turns to another spell");
}

// Mislead: the caster is Invisible, and a foe's attack on its double passes
// through.
void mislead()
{
    const auto c =
        fight({creature(caster, "mage", {8, 5}, Side::party), creature(target, "brute", {6, 5})});
    const auto since = c->snapshot().combatants.size();
    cast(*c, "mislead_innate", caster);
    check(c->snapshot().combatants.size() == since + 1, "A double appears");
    check(shows(*c, caster, "Invisible"), "The caster is Invisible");
    EntityId double_id = 0;
    for (const auto &combatant : c->snapshot().combatants)
    {
        double_id = combatant.id != caster && combatant.id != target ? combatant.id : double_id;
    }
    check(double_id != 0 && unit(*c, double_id).name.find("Creature 1") != std::string::npos,
          "It looks like the caster");
    to_turn(*c, target);
    const int whole = hit_points(*c, double_id);
    check(submit(*c, "melee", double_id) && hit_points(*c, double_id) == whole,
          "An attack passes through it");
    to_next_turn(*c, target);
    check(!offered(*c, "melee", double_id), "Foes ignore it after");
    check_vanishes(*c, since);
}

// The creature a summoning spell brings: the newest combatant.
CombatantView summoned(const CombatSession &c)
{
    const auto combatants = c.snapshot().combatants;
    return *std::max_element(combatants.begin(), combatants.end(),
                             [](const auto &a, const auto &b)
                             {
                                 return a.id < b.id;
                             });
}

// Summon Dragon: a Draconic Spirit of AC 14 + the slot level with 50 Hit
// Points, 10 more for each slot level above 5, that makes half the level in
// Rends of 1d6 + 4 + the level.
void summon_dragon()
{
    const auto sheet = preparing('W', 11, {"summon_dragon", "fog_cloud"});
    for (const auto &[verb, level] :
         {std::pair{"summon_dragon_fire", 5}, {"summon_dragon_fire_6", 6}})
    {
        const auto c = fight({character(caster, sheet, {2, 5}), creature(target, "weak", {10, 5})});
        cast_at(*c, verb, {8, 5});
        const auto dragon = summoned(*c);
        check(dragon.armor_class == 14 + level && dragon.hit_points == 50 + 10 * (level - 5) &&
                  dragon.side == Side::party,
              "The spirit grows with the slot");
        to_next_turn(*c, dragon.id);
        const int before = hit_points(*c, target);
        int hits = 0, rends = 0, dealt = 0;
        while (offered(*c, "melee", target))
        {
            const auto since = log_size(*c);
            const auto dice = dice_of(
                [&]
                {
                    check(submit(*c, "melee", target), "Rend");
                });
            for (const auto &line : lines_with(*c, " -> Creature 2: d20 ", since))
            {
                ++rends;
                hits += line.find(" hits ") != std::string::npos ? 1 : 0;
            }
            dealt += sum_of(dice, 6);
        }
        check(rends == level / 2, "Half the level in Rends");
        check(before - hit_points(*c, target) == dealt + hits * (4 + level),
              "Each deals 1d6 + 4 + the level");
        check(hits > 0, "Some Rend hits");
        check_vanishes(*c, 2);
    }
}

// The Draconic Spirit's breath: a 30-foot Cone of 2d6 of its type, half on a
// Dexterity save against the summoner's DC.
void spirit_breath()
{
    for (const std::string type : {"acid", "cold", "fire", "lightning", "poison"})
    {
        for (const std::string &kind :
             {std::string("inept_1"), std::string("apt_1"), "immune_" + type})
        {
            const auto c =
                fight({character(caster, preparing('W', 9, {"summon_dragon"}), {2, 5}),
                       creature(target, kind, {12, 5}), creature(other, "weak", {16, 5})});
            cast_at(*c, "summon_dragon_" + type, {8, 5});
            to_next_turn(*c, summoned(*c).id);
            const auto dice = dice_of(
                [&]
                {
                    cast_at(*c, "spirit_breath", {12, 5});
                });
            const int full = sum_of(dice, 6);
            check(count_of(dice, 6) == 2 &&
                      1000 - hit_points(*c, target) == (kind == "inept_1" ? full
                                                        : kind == "apt_1" ? full / 2
                                                                          : 0),
                  "The breath's 2d6 " + type + " on " + kind);
            check(hit_points(*c, other) == 1000, "Its Cone is 30 feet long");
            check(!offered(*c, "spirit_breath"), "Once a turn");
        }
    }
}

// Giant Insect: AC 11 + the slot level, 30 Hit Points and 10 more for each slot
// level above 4, half the level in jabs of 1d6 + 3 + the level Piercing and 1d4
// Poison; the spider shoots webs.
void giant_insect()
{
    const auto sheet = preparing('D', 11, {"giant_insect", "fog_cloud"});
    for (const auto &[verb, level, webs] : {std::tuple{"giant_insect_spider", 4, true},
                                            std::tuple{"giant_insect_centipede", 4, false},
                                            std::tuple{"giant_insect_wasp_6", 6, false}})
    {
        const auto c = fight({character(caster, sheet, {2, 5}), creature(target, "weak", {10, 5})});
        cast_at(*c, verb, {8, 5});
        const auto insect = summoned(*c);
        check(insect.armor_class == 11 + level && insect.hit_points == 30 + 10 * (level - 4),
              "The insect grows with the slot");
        to_next_turn(*c, insect.id);
        check(offered(*c, "ranged", target) == webs, "Only the spider shoots webs");
        int attacks = 0, hits = 0, dealt = 0;
        while (offered(*c, "melee", target))
        {
            const auto since = log_size(*c);
            const auto dice = dice_of(
                [&]
                {
                    check(submit(*c, "melee", target), "Jab");
                });
            for (const auto &line : lines_with(*c, " -> Creature 2: d20 ", since))
            {
                ++attacks;
                hits += line.find(" hits ") != std::string::npos ? 1 : 0;
            }
            dealt += sum_of(dice, 6) + sum_of(dice, 4);
        }
        check(attacks == level / 2 && hits > 0 &&
                  1000 - hit_points(*c, target) == dealt + hits * (3 + level),
              "Half the level in jabs");
        check_vanishes(*c, 2);
    }
}

// Animate Objects: as many objects as the Intelligence modifier (+5 at level
// 9), with AC 15 and 10 Hit Points, each slamming for 1d4 + 3 Force, 1d4 more
// for each slot level above 5.
void animate_objects()
{
    const auto sheet = preparing('W', 11, {"animate_objects", "fog_cloud"});
    const int modifier = (sheet.scores[Ability::intelligence] - 10) / 2;
    for (const auto &[verb, count] : {std::pair{"animate_objects", 1}, {"animate_objects_6", 2}})
    {
        const auto slammed = first_hit(
            [&](std::uint64_t seed)
            {
                auto c = fight(
                    {character(caster, sheet, {8, 5}), creature(target, "weak", {10, 5})}, seed);
                cast(*c, verb, caster);
                check(static_cast<int>(c->snapshot().combatants.size()) == 2 + modifier,
                      "One object for each point of the modifier");
                const auto object = summoned(*c);
                check(object.armor_class == 15 && object.hit_points == 10, "Its statistics");
                to_next_turn(*c, 5);
                check(offered(*c, "melee", target) || submit_cell(*c, "move", {9, 5}) ||
                          submit_cell(*c, "move", {10, 4}) || submit_cell(*c, "move", {11, 5}),
                      "Reach the creature");
                return c;
            },
            5, target);
        check(count_of(slammed.attack.dice, 4) == count &&
                  slammed.attack.damage == sum_of(slammed.attack.dice, 4) + 3,
              "A Slam deals " + std::to_string(count) + "d4 + 3");
        check_vanishes(*slammed.fight, 2);
    }
}

// Arcane Hand: the fist deals 5d8 Force, 2d8 more for each slot level above 5;
// the push is 5 feet and 5 more for each point of the modifier, unless a
// Strength save stands firm.
void arcane_hand()
{
    const auto sheet = preparing('W', 9, {"arcane_hand"});
    const auto beside =
        [&](const CharacterSheet &wizard, const std::string &verb, const std::string &kind)
    {
        return [=](std::uint64_t seed)
        {
            auto c =
                fight({character(caster, wizard, {0, 5}), creature(target, kind, {6, 5})}, seed);
            cast_at(*c, verb, {5, 5});
            return c;
        };
    };
    const auto punch = first_hit(beside(sheet, "arcane_hand", "weak"), caster, target, "hand_fist");
    check(count_of(punch.attack.dice, 8) == 5 &&
              punch.attack.damage == sum_of(punch.attack.dice, 8),
          "The fist deals 5d8");
    const auto higher = preparing('W', 11, {"arcane_hand"});
    check(count_of(first_hit(beside(higher, "arcane_hand_6", "weak"), caster, target, "hand_fist")
                       .attack.dice,
                   8) == 7,
          "And 2d8 more from a level-6 slot");
    check(first_hit(beside(sheet, "arcane_hand", "immune_force"), caster, target, "hand_fist")
                  .attack.damage == 0,
          "The damage is Force");
    const int modifier = (sheet.scores[Ability::intelligence] - 10) / 2;
    for (const auto &[kind, pushed] : {std::pair{"inept_0", true}, {"apt_0", false}})
    {
        const auto c = beside(sheet, "arcane_hand", kind)(1);
        check(submit(*c, "hand_push", target), "Forceful Hand");
        check(unit(*c, target).cell == Cell{6 + (pushed ? 1 + modifier : 0), 5},
              "The push is 5 feet more than five times the modifier");
    }
}

// Delayed Blast Fireball: 12d6 Fire within 20 feet when the bead bursts, 1d6
// more for each of the caster's turns it waited, half on a Dexterity save.
void delayed_blast_fireball()
{
    for (const int waited : {0, 2})
    {
        const auto c =
            fight({creature(caster, "mage", {0, 5}, Side::party),
                   creature(target, "inept_1", {15, 5}), creature(other, "apt_1", {19, 5}),
                   creature(ally, "immune_fire", {15, 6}), creature(5, "weak", {20, 5})});
        cast_at(*c, "delayed_blast_fireball_innate", {15, 5});
        check(hit_points(*c, target) == 1000, "The bead waits");
        for (int turn = 0; turn < waited; ++turn)
        {
            to_next_turn(*c, caster);
        }
        const auto commands = c->legal_commands();
        const auto burst =
            std::find_if(commands.begin(), commands.end(),
                         [](const auto &command)
                         {
                             return command.verb.find("burst") != std::string::npos ||
                                    command.label.find("Burst") != std::string::npos;
                         });
        check(burst != commands.end(), "It can be burst");
        const auto dice = dice_of(
            [&]
            {
                check(c->submit(*burst), "Burst the bead");
            });
        const int full = sum_of(dice, 6);
        check(count_of(dice, 6) == 12 + waited,
              "It rolls 12d6 and 1d6 for each turn it waited, not " +
                  std::to_string(count_of(dice, 6)));
        check(1000 - hit_points(*c, target) == full && 1000 - hit_points(*c, other) == full / 2,
              "Half on a successful save");
        check(hit_points(*c, ally) == 1000, "The damage is Fire");
        check(hit_points(*c, 5) == 1000, "25 feet away is too far");
    }
}

// Prismatic Spray: a d8 picks each creature's ray: 12d6 of one type, half on a
// Dexterity save; indigo Restrains and violet Blinds one that failed; an 8
// strikes with two rays.
void prismatic_spray()
{
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 5> burning{
        {{"red", "fire"},
         {"orange", "acid"},
         {"yellow", "lightning"},
         {"green", "poison"},
         {"blue", "cold"}}};
    std::set<std::string> seen;
    bool twice = false;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        const auto sprayed = [&](const std::string &kind)
        {
            auto c = fight(
                {creature(caster, "mage", {8, 5}, Side::party), creature(target, kind, {12, 5})},
                seed);
            auto dice = dice_of(
                [&]
                {
                    cast_at(*c, "prismatic_spray_innate", {12, 5});
                });
            return std::pair{std::move(c), std::move(dice)};
        };
        const auto [c, dice] = sprayed("inept_1");
        const auto struck = lines_with(*c, "is struck by the ");
        check(struck.size() == 1 || struck.size() == 2, "One ray, or two on an 8");
        twice = twice || struck.size() == 2;
        if (struck.size() == 2)
        {
            continue;
        }
        const auto at = struck.front().find("the ") + 4;
        const auto color = struck.front().substr(at, struck.front().find(' ', at) - at);
        seen.insert(color);
        check(shows(*c, target, "Restrained") == (color == "indigo") &&
                  shows(*c, target, "Blinded") == (color == "violet"),
              "Indigo Restrains and violet Blinds");
        // The ray's own dice follow the d8 that picks it.
        const auto picked = std::find_if(dice.begin(), dice.end(),
                                         [](const RolledDie &die)
                                         {
                                             return die.sides == 8;
                                         });
        const std::vector<RolledDie> ray_dice(picked, dice.end());
        const int full = sum_of(ray_dice, 6);
        const auto *const ray = std::find_if(burning.data(), burning.data() + burning.size(),
                                             [&](const auto &row)
                                             {
                                                 return row.first == color;
                                             });
        const bool burns = ray != burning.data() + burning.size();
        check(count_of(ray_dice, 6) == (burns ? 12 : 0) && 1000 - hit_points(*c, target) == full,
              "A " + color + " ray's damage");
        const auto saved = sprayed("apt_1").first;
        check(1000 - hit_points(*saved, target) == full / 2 &&
                  !shows(*saved, target, "Restrained") && !shows(*saved, target, "Blinded"),
              "A successful save halves it and stops the rest");
        if (burns)
        {
            const auto immune = sprayed("immune_" + std::string(ray->second)).first;
            check(hit_points(*immune, target) == 1000,
                  "The " + color + " ray deals " + std::string(ray->second));
        }
    }
    check(seen.size() == 7 && twice, "Every ray strikes");
}

// Sleep: enemies within 5 feet that fail a Wisdom save are drowsy, and asleep
// when they fail again at the end of their next turn. An Undead stays awake.
void sleep()
{
    const auto c = fight({creature(caster, "mage", {2, 5}, Side::party),
                          creature(ally, "weak", {9, 5}, Side::party),
                          creature(target, "inept_4", {10, 5}), creature(other, "apt_4", {11, 5}),
                          creature(5, "bones", {10, 4}), creature(6, "inept_4", {12, 5})});
    cast_at(*c, "sleep_innate", {10, 5});
    check(shows(*c, target, "Incapacitated"), "It is drowsy");
    for (const EntityId id : {ally, other, EntityId{5}, EntityId{6}})
    {
        check(!shows(*c, id, "Incapacitated"), "Number " + std::to_string(id) + " is not");
    }
    to_next_turn(*c, target);
    to_next_turn(*c, caster);
    check(shows(*c, target, "Unconscious") && unit(*c, target).prone, "Then it falls asleep");
    to_turn(*c, ally);
    check(submit(*c, "melee", target), "Strike the sleeper");
    if (hit_points(*c, target) < 1000)
    {
        check(!shows(*c, target, "Unconscious"), "Damage wakes it");
    }
}

// Dragon's Breath: the creature touched breathes a 15-foot Cone of the chosen
// type for 3d6, 1d6 more for each slot level above 2, half on a Dexterity save.
void check_dragons_breath(const std::string &verb, const std::string &type, int count)
{
    for (const std::string &kind : {std::string("inept_1"), std::string("apt_1"), "immune_" + type})
    {
        const auto c = fight({character(caster, preparing('S', 5, {"dragons_breath"}), {8, 5}),
                              creature(ally, "friend", {8, 6}, Side::party),
                              creature(target, kind, {11, 6}), creature(other, "weak", {12, 6})});
        check(!offered(*c, "dragons_breath_exhale_" + type), "Nobody breathes before");
        cast(*c, verb, ally);
        check(unit(*c, caster).action && !unit(*c, caster).bonus_action, "It is a Bonus Action");
        to_turn(*c, ally);
        const auto dice = dice_of(
            [&]
            {
                cast_at(*c, "dragons_breath_exhale_" + type, {11, 6});
            });
        const int full = sum_of(dice, 6);
        check(count_of(dice, 6) == count &&
                  1000 - hit_points(*c, target) == (kind == "inept_1" ? full
                                                    : kind == "apt_1" ? full / 2
                                                                      : 0),
              verb + " on " + kind);
        check(hit_points(*c, other) == 1000, "20 feet away is too far");
        check(!unit(*c, ally).action, "Breathing takes the action");
    }
}

void dragons_breath()
{
    for (const std::string type : {"acid", "cold", "fire", "lightning", "poison"})
    {
        check_dragons_breath("dragons_breath_" + type, type, 3);
    }
}

void dragons_breath_exhale()
{
    check_dragons_breath("dragons_breath_fire_3", "fire", 4);
}

// Divine Word: a foe that fails a Charisma save suffers by its Hit Points: 20
// or fewer it dies, to 30 it is Blinded and Stunned, to 40 Blinded, and above
// nothing; a Fiend goes home.
void divine_word()
{
    const auto spoken = [](const std::string &kind, int points)
    {
        auto hurt = creature(target, kind, {9, 5});
        hurt.state = VitalState{points, false, {}};
        auto c = fight({creature(caster, "mage", {8, 5}, Side::party), std::move(hurt),
                        creature(other, "weak", {20, 5})});
        cast(*c, "divine_word_innate", caster);
        return c;
    };
    check(unit(*spoken("inept_5", 20), target).dead, "20 Hit Points: it dies");
    const auto acts = [](CombatSession &c)
    {
        to_turn(c, target);
        return offered(c, "dash");
    };
    const auto stunned = spoken("inept_5", 30), blind = spoken("inept_5", 40);
    check(!acts(*stunned) && !unit(*stunned, target).dead, "30: Blinded and Stunned");
    const auto dazzled = spoken("inept_5", 40), hale = spoken("inept_5", 50);
    check(acts(*blind), "40: it still acts");
    check(attack(*dazzled, caster, target).advantage() &&
              !attack(*hale, caster, target).advantage(),
          "But it is Blinded, as one with 50 is not");
    check(!unit(*spoken("apt_5", 20), target).dead, "A successful save avoids it");
    const auto fiend = unit(*spoken("spirit", 1000), target);
    check(fiend.dead || fiend.banished, "A Fiend is sent home");
    check(unit(*spoken("inept_5", 40), caster).action, "It is a Bonus Action");
}

// Dispel Magic: a spell of the slot's level or lower ends; a higher one needs a
// d20 + the spellcasting modifier against 10 + its level.
void dispel_magic()
{
    const auto dispelled = [](const std::string &spell, char klass, std::uint64_t seed)
    {
        const auto c = fight({character(caster, preparing(klass, 5, {"dispel_magic"}), {8, 5}),
                              creature(target, "rival", {10, 5})},
                             seed);
        to_turn(*c, target);
        cast(*c, spell, target);
        to_next_turn(*c, caster);
        const auto dice = dice_of(
            [&]
            {
                cast_at(*c, "dispel_magic", {10, 5});
            });
        return std::pair{!shows(*c, target, spell == "stoneskin_innate" ? "Stoneskin" : "Blur"),
                         results(dice, 20)};
    };
    const auto [ended, rolled] = dispelled("blur_innate", 'C', 1);
    check(ended && rolled.empty(), "A level-2 spell ends without a check");
    unsigned kept = 0, gone = 0;
    for (std::uint64_t seed = 1; seed <= 12; ++seed)
    {
        const auto [broken, check_roll] = dispelled("stoneskin_innate", 'C', seed);
        check(check_roll.size() == 1 && broken == (check_roll.front() + 5 >= 14),
              "A level-4 spell ends on a check of 14");
        (broken ? gone : kept) += 1;
    }
    check(kept > 0 && gone > 0, "The check goes both ways");
}

// ---------------------------------------------------------------------------
// Spells of the camp and of exploring, cast through the rules' camp actions or
// the campaign that keeps what they leave.
// ---------------------------------------------------------------------------

constexpr int offering_per_level = 300; // gp, docs/FEATS-GUIDE.md, "Raise Dead"

bool camp_offers(const CharacterSheet &sheet, const VitalState &state, std::string_view action)
{
    const auto actions = test_rules().camp_actions(sheet, state);
    return std::any_of(actions.begin(), actions.end(),
                       [&](const auto &offer)
                       {
                           return offer.id == action;
                       });
}

VitalState unhurt(const CharacterSheet &sheet)
{
    return {sheet.hit_points, false, {}, {}};
}

// Casts in camp from the spell's own slot, of which one is spent.
void camp_cast(const CharacterSheet &sheet, VitalState &state, const CharacterSheet &patient,
               VitalState &patient_state, const std::string &action, unsigned slot)
{
    check(camp_offers(sheet, state, action), "The camp offers " + action);
    VitalState rested = state;
    test_rules().recover(rested, sheet);
    const auto before = slots(rested, slot);
    RandomState random{1};
    test_rules().use_camp_action(sheet, state, patient, patient_state, action, random);
    check(slots(state, slot) + 1 == before,
          "It spends one level-" + std::to_string(slot) + " slot");
}

void camp_cast_for_party(const CharacterSheet &sheet, VitalState &state,
                         std::vector<CampTarget> party, const std::string &action, unsigned slot)
{
    check(camp_offers(sheet, state, action), "The camp offers " + action);
    VitalState rested = state;
    test_rules().recover(rested, sheet);
    const auto before = slots(rested, slot);
    RandomState random{1};
    test_rules().use_party_camp_action(sheet, state, party, action, random);
    check(slots(state, slot) + 1 == before,
          "It spends one level-" + std::to_string(slot) + " slot");
}

// The member's state once the time has passed outside a fight.
VitalState after(const CharacterSheet &sheet, const VitalState &state,
                 std::chrono::milliseconds time)
{
    RandomState random{1};
    std::vector<Participant> members{character(caster, sheet, {0, 0}, {}, state)};
    test_rules().elapse(members, time, random);
    return members.front().state.value();
}

// Prayer of Healing: five of the six wounded each regain 2d8, and 1d8 more for
// each slot level above 2; no modifier. A Paladin has no feature that adds.
void prayer_of_healing()
{
    for (const auto &[action, slot, dice_each] :
         {std::tuple{"prayer_of_healing", 2U, 2}, {"prayer_of_healing_3", 3U, 3}})
    {
        const auto sheet = preparing('P', 9, {"prayer_of_healing"});
        constexpr std::size_t members = 6;
        std::vector<VitalState> states(members, VitalState{1, false, {}, {}});
        std::vector<CampTarget> party;
        for (auto &state : states)
        {
            party.push_back({sheet, state});
        }
        const auto dice = dice_of(
            [&]
            {
                camp_cast_for_party(sheet, states.front(), party, action, slot);
            });
        check(count_of(dice, 8) == 5 * dice_each, "Five creatures' dice");
        int healed = 0;
        std::size_t patients = 0;
        for (const auto &state : states)
        {
            healed += state.hit_points - 1;
            patients += state.hit_points > 1 ? 1U : 0U;
        }
        check(patients == 5 && healed == sum_of(dice, 8), "They regain the dice and nothing more");
    }
}

// Goodberry: ten berries of 1 Hit Point each, eaten at once in camp.
void goodberry()
{
    const auto sheet = preparing('R', 5, {"goodberry"});
    auto ranger = unhurt(sheet);
    VitalState patient{1, false, {}, {}};
    camp_cast(sheet, ranger, sheet, patient, "goodberry", 1);
    check(patient.hit_points == 11, "Ten berries restore 10 Hit Points");
    patient.hit_points = sheet.hit_points - 3;
    camp_cast(sheet, ranger = unhurt(sheet), sheet, patient, "goodberry", 1);
    check(patient.hit_points == sheet.hit_points, "At most to the maximum");
}

// What the character adds to an attack roll in a new fight.
int attack_bonus(const CharacterSheet &sheet, const VitalState &state)
{
    const auto c = fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                          creature(target, "weak", {9, 5})});
    return attack(*c, caster, target).bonus();
}

// The character as a brute's blows leave it in a fight: dead.
VitalState slain(const CharacterSheet &sheet)
{
    const auto c = fight({creature(caster, "friend", {0, 0}, Side::party),
                          character(ally, sheet, {8, 5}), creature(target, "brute", {9, 5})});
    for (unsigned blows = 0; blows < 20 && !unit(*c, ally).dead; ++blows)
    {
        (void)attack(*c, target, ally);
    }
    check(unit(*c, ally).dead, "The brute kills it");
    return unit(*c, ally).persistent;
}

// The dead return with `returns_with` Hit Points and a penalty of 4 to their
// D20 Tests, 1 less after each Long Rest.
void check_revival(const CharacterSheet &healer, const std::string &spell, unsigned slot,
                   const std::function<int(const CharacterSheet &)> &returns_with)
{
    const auto patient = hero('P', 3);
    const int whole = attack_bonus(patient, unhurt(patient));
    auto healer_state = unhurt(healer);
    auto body = slain(patient);
    camp_cast(healer, healer_state, patient, body, spell, slot);
    check(!body.dead && body.hit_points == returns_with(patient), "The dead member returns");
    check(test_rules().camp_action_gold(patient, spell) ==
              static_cast<unsigned>(offering_per_level * patient.level),
          "For an offering of 300 gp a level");
    for (int penalty = 4; penalty >= 0; --penalty)
    {
        check(attack_bonus(patient, body) == whole - penalty,
              "Its penalty is " + std::to_string(penalty));
        test_rules().recover(body, patient);
    }
}

void raise_dead()
{
    check_revival(preparing('C', 9, {"raise_dead"}), "raise_dead", 5,
                  [](const CharacterSheet &)
                  {
                      return 1;
                  });
}

void resurrection()
{
    check_revival(preparing('C', 13, {"resurrection"}), "resurrection", 7,
                  [](const CharacterSheet &patient)
                  {
                      return patient.hit_points;
                  });
}

// Revivify: the ally that dropped dead in this fight, with 1 Hit Point, for the
// offering the purse must hold; not one that was dead before it.
void revivify()
{
    const auto sheet = preparing('C', 5, {"revivify"});
    const auto patient = hero('P', 1);
    const auto battle = [&](int gold, const VitalState &state)
    {
        Encounter encounter;
        encounter.battlefield = {field_width, field_height,
                                 std::vector<Terrain>(static_cast<std::size_t>(field_width) *
                                                      static_cast<std::size_t>(field_height))};
        encounter.participants = {character(caster, sheet, {8, 5}),
                                  character(ally, patient, {9, 5}, {"quarterstaff"}, state),
                                  creature(target, "brute", {10, 5})};
        encounter.party_gold = static_cast<unsigned>(gold);
        auto c = test_rules().create(encounter, 1);
        opengold::test::keep_initiative(*c);
        if (!state.dead)
        {
            (void)attack(*c, target, ally); // 31 or 32: more than twice its Hit Points
            check(unit(*c, ally).dead, "The blow kills it");
        }
        to_next_turn(*c, caster);
        return c;
    };
    const auto c = battle(offering_per_level, unhurt(patient));
    cast(*c, "revivify", ally);
    check(!unit(*c, ally).dead && hit_points(*c, ally) == 1, "It revives with 1 Hit Point");
    check(c->snapshot().offerings_gold == static_cast<unsigned>(offering_per_level),
          "The offering is 300 gp for level 1");
    check(!offered(*battle(offering_per_level - 1, unhurt(patient)), "revivify"),
          "A purse too light cannot pay it");
    check(!offered(*battle(offering_per_level, {0, true, {}, {}}), "revivify"),
          "One dead before the fight died too long ago");
}

// Heroes' Feast: 2d10 more Hit Points, Resistance to Poison damage and Immunity
// to Frightened and Poisoned, for a day.
void heroes_feast()
{
    const auto sheet = preparing('C', 11, {"heroes_feast"});
    auto fed = unhurt(sheet);
    const auto hungry = fed;
    const auto dice = dice_of(
        [&]
        {
            camp_cast_for_party(sheet, fed, {{sheet, fed}}, "heroes_feast", 6);
        });
    const int raised = sum_of(dice, 10);
    check(count_of(dice, 10) == 2 && fed.hit_points == sheet.hit_points + raised &&
              test_rules().hit_point_maximum(sheet, fed) == sheet.hit_points + raised,
          "The maximum and the Hit Points rise by 2d10");
    const auto under = [&](const VitalState &state, const std::string &spell)
    {
        auto c = fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                        creature(target, "mage", {12, 5})},
                       1);
        to_next_turn(*c, target);
        cast(*c, spell, caster);
        return c;
    };
    // The same seed rolls the same dice against both.
    const int whole = sheet.hit_points - hit_points(*under(hungry, "cloudkill_innate"), caster);
    check(whole > 1 &&
              fed.hit_points - hit_points(*under(fed, "cloudkill_innate"), caster) == whole / 2,
          "Poison damage is halved");
    // Fear, and the poison of a Ray of Sickness, which hampers attack rolls.
    const auto harmed_by =
        [&](const VitalState &state, const std::string &spell, std::uint64_t seed)
    {
        const auto c = fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                              creature(target, "mage", {9, 5})},
                             seed);
        to_next_turn(*c, target);
        cast(*c, spell, caster);
        to_turn(*c, caster);
        // Fear leaves nothing but flight.
        return !offered(*c, "melee", target) || attack(*c, caster, target).disadvantage();
    };
    for (const std::string spell : {"fear_innate", "ray_of_sickness_innate"})
    {
        on_some_seed(spell,
                     [&](std::uint64_t seed)
                     {
                         check(!harmed_by(fed, spell, seed), "The fed are immune to " + spell);
                         return harmed_by(hungry, spell, seed);
                     });
    }
    // What it is immune to never shows on it.
    const auto shown = [&](const VitalState &state, std::uint64_t seed)
    {
        const auto c = fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                              creature(target, "mage", {9, 5})},
                             seed);
        to_next_turn(*c, target);
        cast(*c, "ray_of_sickness_innate", caster);
        return unit(*c, caster).status.find("Poisoned") != std::string::npos;
    };
    on_some_seed("Poisoned shown",
                 [&](std::uint64_t seed)
                 {
                     check(!shown(fed, seed), "The fed never show Poisoned");
                     return shown(hungry, seed);
                 });
    const auto later = after(sheet, fed, std::chrono::hours{24});
    check(test_rules().hit_point_maximum(sheet, later) == sheet.hit_points, "It ends after a day");
}

// Tiny Hut: for eight hours no creature interrupts the party's rest.
void tiny_hut()
{
    const auto sheet = preparing('W', 5, {"tiny_hut"});
    auto state = unhurt(sheet);
    const std::vector<std::string> wolves{"wolf"};
    const auto kept_away = [&](VitalState &member)
    {
        const std::vector<CampTarget> party{{sheet, member}};
        return test_rules().keeps_away(party, wolves);
    };
    check(!kept_away(state), "Without the hut the wolves come");
    camp_cast_for_party(sheet, state, {{sheet, state}}, "tiny_hut", 3);
    check(kept_away(state), "The hut keeps them out");
    auto late = after(sheet, state, std::chrono::hours{7});
    check(kept_away(late), "Seven hours later too");
    auto over = after(sheet, state, std::chrono::hours{8});
    check(!kept_away(over), "It ends after eight hours");
}

// Contingency: the stored False Life (2d4 + 4 Temporary Hit Points) waits for
// its trigger, then works once. Both spells spend their slots.
void contingency()
{
    const auto sheet = preparing('W', 11, {"contingency", "false_life"});
    const auto stored = [&](const std::string &trigger)
    {
        auto state = unhurt(sheet);
        camp_cast_for_party(sheet, state, {{sheet, state}}, "contingency_false_life_" + trigger, 6);
        VitalState rested = unhurt(sheet);
        test_rules().recover(rested, sheet);
        check(slots(state, 1) + 1 == slots(rested, 1), "The stored spell spends its slot too");
        return state;
    };
    const auto temporary = [](const CombatSession &c)
    {
        return unit(c, caster).temporary_hp.amount;
    };
    const auto battle = [&](const VitalState &state)
    {
        return fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                      creature(target, "brute", {9, 5}),
                      creature(ally, "friend", {0, 0}, Side::party)});
    };
    const auto ready = [](int gained)
    {
        return gained >= 6 && gained <= 12;
    };
    check(temporary(*battle(unhurt(sheet))) == 0 && ready(temporary(*battle(stored("fight")))),
          "False Life takes effect as the fight starts");

    auto waiting = stored("bloodied");
    const auto c = battle(waiting);
    check(temporary(*c) == 0, "The other waits");
    const int half = sheet.hit_points / 2;
    while (hit_points(*c, caster) > half)
    {
        check(temporary(*c) == 0, "Above half its Hit Points nothing happens");
        (void)attack(*c, target, caster);
    }
    check(ready(temporary(*c)), "It takes effect at half the Hit Points");
    check(lines_with(*c, "Contingency: ").size() == 1, "Once");
}

// The campaign's party of the one member, whose rules are the game's own.
struct Camp
{
    CampaignParty party{srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                   "data/rules/srd-5.2.1/combat.rules"),
                        GoldBoxGame::pool_of_radiance};
    MemberId id{};

    explicit Camp(const Character &member) : id(party.add_pc(member))
    {
    }

    // A member that has spent nothing yet has no record of its slots.
    [[nodiscard]] unsigned slots_left(unsigned level) const
    {
        const auto &member = party.member(id);
        auto state = member.vitals;
        if (state.resources.empty())
        {
            test_rules().recover(state, member.character.sheet());
        }
        return slots(state, level);
    }
};

// A minute before the time is up the effect still holds; then it is over.
void check_lasts(CampaignParty &party, std::chrono::minutes time,
                 const std::function<bool()> &holds)
{
    party.advance_time(time - std::chrono::minutes{1});
    check(holds(), "It holds until its last minute");
    party.advance_time(std::chrono::minutes{1});
    check(!holds(), "Then it ends");
}

// A weapon the original stores as magic, its bonus not yet known.
por::Equipment hidden_sword(int bonus)
{
    por::Equipment sword;
    sword.stored.type = 36; // a long sword
    sword.stored.magic_bonus = bonus;
    sword.stored.stack_size = 1;
    sword.stored.name_components = {0, 1, 2};
    sword.stored.hidden_name_words = 6;
    sword.decoded_name = bonus ? "Test Sword +" + std::to_string(bonus) : "Test Sword";
    sword.unidentified_name = "Sword";
    return sword;
}

std::uint64_t collect(Camp &camp, const por::Equipment &item, const std::string &reward)
{
    check(camp.party.award_loot({}, {item}, reward), "Collect it");
    return camp.party.member(camp.id).character.inventory().items().back().id;
}

// Identify: the item's magic and its bonus become known.
void identify()
{
    Camp camp(hero_character('B', 3, {"human", {}, "identify"}));
    const auto sword = collect(camp, hidden_sword(2), "test:identify");
    const auto name = [&]
    {
        return camp.party.member(camp.id).character.inventory().find(sword)->get().name;
    };
    check(name().find("unidentified") != std::string::npos, "The sword's magic is hidden");
    const auto before = camp.slots_left(1);
    check(camp.party.cast_identify(camp.id, camp.id, sword) && name().ends_with(" +2"),
          "Identify reveals its bonus");
    check(camp.slots_left(1) + 1 == before, "It spends a level-1 slot");
}

// Detect Magic: for ten minutes, which of the items carried are magic.
void detect_magic()
{
    Camp camp(hero_character('B', 3, {"human", {}, "detect_magic"}));
    const auto magic = collect(camp, hidden_sword(2), "test:magic");
    const auto plain = collect(camp, hidden_sword(0), "test:plain");
    check(!camp.party.detecting_magic(), "Nothing is sensed yet");
    camp.party.use_camp_action(camp.id, camp.id, "detect_magic");
    check(camp.party.magical(camp.id, magic) && !camp.party.magical(camp.id, plain),
          "Only the magic sword glows");
    check_lasts(camp.party, std::chrono::minutes{10},
                [&]
                {
                    return camp.party.detecting_magic();
                });
}

// Friends, the original's: 2d4 more Charisma, to at most 25, for six minutes.
void friends()
{
    Camp camp(hero_character('W', 3, {"human", {}, "friends"}));
    const int usual = camp.party.reaction_charisma(camp.id);
    camp.party.use_camp_action(camp.id, camp.id, "friends");
    const int raised = camp.party.reaction_charisma(camp.id) - usual;
    check(raised >= 2 && raised <= 8, "Charisma rises by 2d4");
    check_lasts(camp.party, std::chrono::minutes{6},
                [&]
                {
                    return camp.party.reaction_charisma(camp.id) == usual + raised;
                });
}

// Read Magic, the original's: the caster's scrolls become readable.
void read_magic()
{
    Camp camp(hero_character('W', 3, {"human", {}, "read_magic"}));
    por::Equipment scroll;
    scroll.stored.type = 61; // a magic-user's scroll
    scroll.stored.magic_bonus = 1;
    scroll.stored.effect_codes = {47, 0, 0};
    scroll.stored.stack_size = 1;
    scroll.stored.name_components = {0, 1, 2};
    scroll.stored.hidden_name_words = 6;
    const auto item = collect(camp, scroll, "test:scroll");
    const auto readable = [&]
    {
        const auto &member = camp.party.member(camp.id);
        const auto parsed = rules::parse_scroll_key(
            rules_definition(member, member.character.inventory().find(item)->get()));
        return parsed && !parsed->unidentified;
    };
    check(!readable(), "The scroll is hidden");
    camp.party.use_camp_action(camp.id, camp.id, "read_magic");
    check(readable(), "Read Magic reveals it");
}

// Find Traps, the original's: the party is warned of traps for 30 minutes.
void find_traps()
{
    Camp camp(hero_character('C', 3, {"human", {}, "find_traps"}));
    check(!camp.party.finding_traps(), "Nothing warns the party yet");
    camp.party.use_camp_action(camp.id, camp.id, "find_traps");
    check_lasts(camp.party, std::chrono::minutes{30},
                [&]
                {
                    return camp.party.finding_traps();
                });
}

// Knock opens a lock no check could, for a level-2 slot each time.
void knock()
{
    Camp camp(hero_character('W', 3, {"human", {}, "knock"}));
    constexpr int beyond_any_check = 99;
    check(camp.slots_left(2) == 2, "A level-3 Wizard has two level-2 slots");
    for (auto left = camp.slots_left(2); left > 0; --left)
    {
        check(camp.party.can_try_door(DoorMethod::knock), "Knock is offered");
        const auto tried = camp.party.try_door(DoorMethod::knock, beyond_any_check);
        check(tried.size() == 1 && tried.front().roll.total >= beyond_any_check, "The lock opens");
        check(camp.slots_left(2) + 1 == left, "A level-2 slot is spent");
    }
    check(!camp.party.can_try_door(DoorMethod::knock), "Without a slot there is no Knock");
}

// Simulacrum: a copy with half the Hit Points joins the party after twelve
// hours; no rest heals it, and a second casting destroys it.
void simulacrum()
{
    Camp camp(hero_character('W', 15, {"human", {}, "simulacrum"}));
    const int maximum = camp.party.hit_point_maximum(camp.id);
    const auto started = camp.party.state().time_minutes;
    const auto copy = camp.party.create_simulacrum(camp.id, camp.id, "simulacrum", "Copy");
    check(camp.party.is_simulacrum(copy) && camp.party.hit_point_maximum(copy) == maximum / 2 &&
              camp.party.member(copy).vitals.hit_points == maximum / 2,
          "The copy has half the Hit Points");
    check(camp.party.state().time_minutes == started + 12 * 60 && camp.slots_left(7) == 0,
          "It takes twelve hours and a level-7 slot");
    const auto &sheet = camp.party.member(copy).character.sheet();
    auto hurt = camp.party.member(copy).vitals;
    hurt.hit_points -= 5;
    test_rules().recover(hurt, sheet);
    check(hurt.hit_points == maximum / 2 - 5, "A Long Rest does not heal it");
    check(test_rules().camp_action_gold(sheet, hurt, "simulacrum_repair") == 500,
          "Its repair costs 100 gp a Hit Point");
    const auto newer = camp.party.create_simulacrum(camp.id, camp.id, "simulacrum_8", "Next");
    check(camp.party.member(copy).vitals.dead && !camp.party.member(newer).vitals.dead,
          "A second casting destroys the first copy");
}

// Reincarnate: a dead member returns whole in a body of the species rolled, for
// Raise Dead's offering and with no penalty.
void reincarnate()
{
    Camp camp(hero_character('D', 9, {"human", {}, "reincarnate"}));
    const auto fallen = camp.party.add_pc(hero_character('P', 1));
    auto state = camp.party.state();
    for (auto &member : state.roster)
    {
        if (member.id == fallen)
        {
            member.vitals = slain(member.character.sheet());
        }
    }
    coins(state.wealth, Coin::gold) = 1000;
    camp.party.restore(std::move(state));
    const auto species = camp.party.reincarnation_species();
    CharacterCreator pages(srd5::character_rules(), camp.party.rule_module(),
                           camp.party.member(fallen).character, species);
    for (unsigned page = 0; pages.step() != CreationStep::sheet && page < 20; ++page)
    {
        pages.next();
    }
    camp.party.reincarnate(*srd5::character_rules(), camp.id, fallen, "reincarnate",
                           pages.reincarnation_choices(), pages.appearance());
    const auto &body = camp.party.member(fallen);
    check(body.character.creation_data().race == species, "The new body is of the species rolled");
    check(!body.vitals.dead && body.vitals.hit_points == camp.party.hit_point_maximum(fallen),
          "It returns whole");
    check(attack_bonus(body.character.sheet(), body.vitals) ==
              attack_bonus(body.character.sheet(), unhurt(body.character.sheet())),
          "It has no penalty");
    check(coins(camp.party.state().wealth, Coin::gold) == 1000 - offering_per_level &&
              camp.slots_left(5) == 0,
          "For 300 gp a level and a level-5 slot");
}

// ---------------------------------------------------------------------------
// Travel: two made-up maps whose scripts do nothing.
// ---------------------------------------------------------------------------

constexpr unsigned temple_map = 20, far_map = 29;

struct Journey
{
    std::shared_ptr<CampaignParty> party{
        std::make_shared<CampaignParty>(srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                                   "data/rules/srd-5.2.1/combat.rules"),
                                        GoldBoxGame::pool_of_radiance)};
    std::unique_ptr<por::RolfTourSession> town;
};

void settle(por::RolfTourSession &town)
{
    for (unsigned steps = 0; steps < 200 && town.snapshot().phase != por::TourPhase::completed;
         ++steps)
    {
        check(town.snapshot().phase != por::TourPhase::faulted, town.snapshot().diagnostic);
        town.advance(.3);
    }
    check(town.snapshot().phase == por::TourPhase::completed, "The map's script ends");
}

void arrive(por::RolfTourSession &town, unsigned map, por::PartyPose pose)
{
    opengold::test::TourAccess::enter(town, map, pose);
    settle(town);
}

// The party stands in the first map, having never seen the other.
Journey journey()
{
    constexpr auto game = GoldBoxGame::curse_of_the_azure_bonds;
    // An area script's five entries, each leading to an EXIT.
    std::vector<std::uint8_t> bytes(por::ecl_memory(game).record_header_size, 0);
    for (int entry = 0; entry < 5; ++entry)
    {
        bytes.insert(bytes.end(), {1, 1, 0x14, 0x80});
    }
    bytes.push_back(0);
    auto world = std::make_shared<por::PhlanResources>();
    for (const auto map : {temple_map, far_map})
    {
        auto district = std::make_shared<por::PhlanResources>();
        district->script = map + 1;
        district->bank = 1;
        district->map.emplace();
        world->districts[map] = district;
        world->script_banks[district->script] = district->bank;
        world->programs[district->script] =
            std::make_shared<por::EclProgram>(por::EclProgram::decode(bytes, "Travel", game));
    }
    Journey made;
    made.town = std::make_unique<por::RolfTourSession>(
        por::GeoMap{}, world->programs.at(temple_map + 1), std::array<Image, 3>{}, 0x8014,
        por::WallArtSet{}, world);
    made.town->campaign_party(made.party);
    settle(*made.town);
    arrive(*made.town, temple_map, {3, 4, por::MapDirection::north});
    return made;
}

bool stands_at(const por::RolfTourSession &town, unsigned map, unsigned x, unsigned y)
{
    const auto now = town.snapshot();
    return now.area_id == map && now.pose.x == x && now.pose.y == y;
}

// Word of Recall: cast at a temple it prepares the sanctuary, to which a later
// casting brings the party back.
void word_of_recall()
{
    auto trip = journey();
    const auto id = trip.party->add_pc(hero_character('C', 13, {"human", {}, "word_of_recall"}));
    opengold::test::rejects(
        [&]
        {
            trip.town->recall(id, "word_of_recall");
        },
        "Without a sanctuary there is nowhere to go");
    check(trip.party->member(id).vitals.resources.empty(), "And nothing is spent");
    opengold::test::TourAccess::visit_temple(*trip.town);
    trip.town->recall(id, "word_of_recall");
    check(trip.town->has_sanctuary() && slots(trip.party->member(id).vitals, 6) == 0,
          "The temple becomes the sanctuary for a level-6 slot");
    arrive(*trip.town, far_map, {5, 6, por::MapDirection::east});
    check(stands_at(*trip.town, far_map, 5, 6), "The party travels away");
    trip.town->recall(id, "word_of_recall_7");
    settle(*trip.town);
    check(stands_at(*trip.town, temple_map, 3, 4), "The second casting returns it to the temple");
}

// Teleport: to a map the party has visited, and to no other.
void teleport()
{
    auto trip = journey();
    const auto id = trip.party->add_pc(hero_character('W', 13, {"human", {}, "teleport"}));
    opengold::test::rejects(
        [&]
        {
            trip.town->teleport(id, "teleport", far_map);
        },
        "An unknown place is no destination");
    arrive(*trip.town, far_map, {5, 6, por::MapDirection::east});
    arrive(*trip.town, temple_map, {3, 4, por::MapDirection::north});
    trip.town->teleport(id, "teleport", far_map);
    settle(*trip.town);
    check(stands_at(*trip.town, far_map, 5, 6) && slots(trip.party->member(id).vitals, 7) == 0,
          "The party stands where it had been, for a level-7 slot");
}

// ---------------------------------------------------------------------------
// Healing that ends a condition, and the dead that rise.
// ---------------------------------------------------------------------------

// A spell of the rival's that leaves a harm on the ally, what the game shows
// for it, and the form of the restoring spell that ends it.
struct Harm
{
    std::string_view spell, shown, cure;
    int failures{}; // the saves the ally fails later before the harm is whole
};

// The hero heals the ally that a rival has harmed.
Fight harmed(const CharacterSheet &healer, const Harm &harm)
{
    auto c = fight({character(caster, healer, {8, 5}), creature(ally, "weak", {9, 5}, Side::party),
                    creature(target, "rival", {10, 5})});
    to_turn(*c, target);
    cast(*c, std::string(harm.spell) + "_innate", ally);
    for (int turn = 0; turn < harm.failures; ++turn)
    {
        to_next_turn(*c, ally);
        end_turn(*c);
    }
    check(shows(*c, ally, harm.shown), "The ally shows " + std::string(harm.shown));
    to_turn(*c, caster);
    return c;
}

void check_restores(const std::string &spell, const CharacterSheet &healer,
                    std::span<const Harm> harms, bool bonus_action)
{
    for (const auto &harm : harms)
    {
        const auto c = harmed(healer, harm);
        const auto verb = spell + "_" + std::string(harm.cure);
        for (const auto &other_harm : harms)
        {
            check(other_harm.cure == harm.cure ||
                      !offered(*c, spell + "_" + std::string(other_harm.cure), ally),
                  "Only what ails it is offered, not " + std::string(other_harm.cure));
        }
        cast(*c, verb, ally);
        check(!shows(*c, ally, harm.shown), verb + " ends it");
        const auto after_cast = unit(*c, caster);
        check(after_cast.action == bonus_action && after_cast.bonus_action != bonus_action,
              "It takes its own kind of action");
    }
}

// Lesser Restoration, a Bonus Action: Blinded, Paralyzed or Poisoned.
void lesser_restoration()
{
    static constexpr std::array harms{Harm{"blindness", "Blinded", "blinded"},
                                      Harm{"hold_person", "Paralyzed", "paralyzed"},
                                      Harm{"ray_of_sickness", "Poisoned", "poisoned"}};
    check_restores("lesser_restoration", preparing('C', 3, {"lesser_restoration"}), harms, true);
}

// Greater Restoration, an Action: Charmed, Petrified, a curse, a lowered Hit
// Point maximum or, as Befuddlement says, that spell's effect.
void greater_restoration()
{
    static constexpr std::array harms{Harm{"charm_monster", "Charmed", "charmed"},
                                      Harm{"bestow_curse_attacks", "Cursed", "curse"},
                                      Harm{"flesh_to_stone", "Petrified", "petrified", 3},
                                      Harm{"befuddlement", "Befuddled", "befuddled"}};
    const auto healer = preparing('C', 9, {"greater_restoration"});
    check_restores("greater_restoration", healer, harms, false);

    const auto c =
        fight({character(caster, healer, {8, 5}), creature(ally, "weak", {9, 5}, Side::party),
               creature(target, "rival", {12, 5})});
    to_turn(*c, target);
    cast(*c, "harm_innate", ally);
    const int lowered = unit(*c, ally).max_hit_points;
    check(lowered < 1000, "Harm lowers the maximum");
    to_turn(*c, caster);
    cast(*c, "greater_restoration_drained", ally);
    check(unit(*c, ally).max_hit_points == 1000 && hit_points(*c, ally) == lowered,
          "The maximum returns, not the Hit Points");
}

// Remove Curse: every curse on the creature ends, and only the cursed are
// offered it.
void remove_curse()
{
    static constexpr Harm cursed{"bestow_curse_attacks", "Cursed", ""};
    const auto healer = preparing('C', 5, {"remove_curse"});
    const auto still = harmed(healer, cursed);
    check(attack(*still, ally, target).disadvantage(),
          "The curse hampers its attacks on the rival");
    const auto c = harmed(healer, cursed);
    check(offered(*c, "remove_curse", ally) && !offered(*c, "remove_curse", caster),
          "Only the cursed ally is offered it");
    cast(*c, "remove_curse", ally);
    check(!shows(*c, ally, cursed.shown) && !attack(*c, ally, target).disadvantage(),
          "The curse is gone");
}

// After ten rounds of casting, every corpse chosen rises for the party as the
// SRD's creature of `points` Hit Points.
void check_raises(const CharacterSheet &sheet, const std::string &verb, unsigned corpses,
                  int points)
{
    std::vector<Participant> participants{character(caster, sheet, {8, 5}),
                                          creature(target, "strong", {20, 10})};
    constexpr EntityId first_corpse = 10;
    for (EntityId n = 0; n <= corpses; ++n)
    {
        auto body =
            creature(first_corpse + n, "weak", {7 + static_cast<int>(n % 3), n < 3 ? 6 : 4});
        body.state = VitalState{0, true, {}, {}};
        participants.push_back(std::move(body));
    }
    const auto c = fight(std::move(participants));
    for (EntityId n = 0; n < corpses; ++n)
    {
        check(submit(*c, verb, first_corpse + n), "Choose a corpse");
    }
    check(!c->snapshot().spell_targeting && !offered(*c, verb),
          "The casting begins once it has " + std::to_string(corpses));
    const auto risen = [&]
    {
        unsigned count = 0;
        for (const auto &one : c->snapshot().combatants)
        {
            count += one.id >= first_corpse && !one.dead ? 1U : 0U;
        }
        return count;
    };
    for (unsigned round = 1; round <= 10; ++round)
    {
        check(risen() == 0, "Nothing rises before the minute is over");
        to_next_turn(*c, caster);
    }
    check(risen() == corpses, "Every corpse chosen rises, and no other");
    for (const auto &one : c->snapshot().combatants)
    {
        check(one.id < first_corpse || one.dead ||
                  (one.side == Side::party && one.hit_points == points),
              "It fights for the party with " + std::to_string(points) + " Hit Points");
    }
}

// Animate Dead: a Zombie, and two more for each slot level above 3.
void animate_dead()
{
    const auto sheet = preparing('C', 7, {"animate_dead"});
    check_raises(sheet, "animate_dead", 1, 15);
    check_raises(sheet, "animate_dead_4", 3, 15);
}

// Create Undead: three Ghouls, four from a level-7 slot.
void create_undead()
{
    const auto sheet = preparing('C', 13, {"create_undead"});
    check_raises(sheet, "create_undead", 3, 22);
    check_raises(sheet, "create_undead_7", 4, 22);
}

// ---------------------------------------------------------------------------
// The original's stand-ins and the powers of items.
// ---------------------------------------------------------------------------

// Snake Charm: each snake, in turn order, whose Hit Points still fit in the
// caster's own is Incapacitated; a hit slays it.
void snake_charm()
{
    const auto sheet = preparing('C', 5, {"snake_charm"});
    std::vector<Participant> participants{character(caster, sheet, {8, 5}),
                                          creature(target, "weak", {9, 6})};
    for (EntityId id = 10; id < 14; ++id)
    {
        auto snake = creature(id, "snake", {10 + static_cast<int>(id) - 10, 5});
        snake.state = VitalState{sheet.hit_points / 3, false, {}, {}};
        participants.push_back(std::move(snake));
    }
    const auto c = fight(std::move(participants));
    cast(*c, "snake_charm", caster);
    int pool = sheet.hit_points;
    EntityId charmed = 0;
    for (const auto &one : c->snapshot().combatants)
    {
        const bool snake = one.id >= 10;
        const bool fits = snake && one.hit_points <= pool;
        pool -= fits ? one.hit_points : 0;
        charmed = fits ? one.id : charmed;
        check(shows(*c, one.id, "Incapacitated") == fits, "Only what fits in the pool is charmed");
    }
    check(charmed != 0 && pool < sheet.hit_points / 3, "The pool runs out before the snakes");
    to_turn(*c, charmed);
    check(!offered(*c, "melee") && !offered(*c, "dash"), "The charmed snake does nothing");
    const auto slain = first_hit(
        [&](std::uint64_t seed)
        {
            auto pit = fight({character(caster, sheet, {8, 5}), creature(target, "snake", {9, 5}),
                              creature(other, "weak", {20, 5})},
                             seed);
            check(hit_points(*pit, target) == 1000, "A snake too big is not charmed");
            return pit;
        },
        caster, target);
    check(!unit(*slain.fight, target).dead, "A hit does not slay an uncharmed snake");
    on_some_seed("a slain snake",
                 [&](std::uint64_t seed)
                 {
                     auto small = creature(target, "snake", {9, 5});
                     small.state = VitalState{sheet.hit_points, false, {}, {}};
                     const auto pit = fight({character(caster, sheet, {8, 5}), std::move(small),
                                             creature(other, "weak", {20, 5})},
                                            seed);
                     cast(*pit, "snake_charm", caster);
                     return attack(*pit, caster, target).hit() && unit(*pit, target).dead;
                 });
}

// Enhance Ability, which only the original's Strength scrolls hold: Advantage
// on Strength checks, for one creature more from a scroll one level higher.
void enhance_ability()
{
    const auto reader = hero('W', 5);
    const auto escapes_with_advantage = [&](const std::string &scroll, bool both, EntityId who)
    {
        auto wizard = character(caster, reader, {8, 5});
        if (!scroll.empty())
        {
            wizard.inventory.push_back(
                {7, "scroll:arcane:enhance_ability" + scroll, 1, -1, {}, {}});
        }
        const auto c = fight({std::move(wizard), character(ally, reader, {8, 6}),
                              creature(target, "rival", {14, 5})});
        if (!scroll.empty())
        {
            const auto verb = "enhance_ability_scroll" + std::string(both ? "_3" : "");
            check(submit(*c, verb, caster) && (!both || submit(*c, verb, ally)), "Read the scroll");
            check(concentrating(*c, caster), "It takes Concentration");
        }
        for (unsigned rounds = 0; rounds < 20 && !shows(*c, who, "Restrained"); ++rounds)
        {
            to_next_turn(*c, target);
            cast(*c, "web_innate", who);
        }
        to_turn(*c, who);
        const auto since = log_size(*c);
        check(submit(*c, "escape"), "Try to break free of the web");
        return !lines_with(*c, "(advantage)", since).empty();
    };
    check(!escapes_with_advantage("", false, caster), "A plain check has no Advantage");
    check(escapes_with_advantage("@2", false, caster), "An enhanced one has");
    check(escapes_with_advantage("@3", true, ally), "A level-3 scroll enhances a second creature");
}

// Protection From Normal Missiles: a missile without magic from more than 5
// feet away misses. A magic one and one from beside do not.
void protection_from_normal_missiles()
{
    struct Shot
    {
        std::string_view bow;
        int distance; // in squares
        bool stopped;
    };

    const auto sheet = preparing('W', 5, {"protection_from_normal_missiles"});
    for (const auto &shot :
         {Shot{"longbow", 4, true}, {"longbow", 1, false}, {"longbow+1", 4, false}})
    {
        unsigned hits = 0;
        for (std::uint64_t seed = 1; seed <= 8; ++seed)
        {
            auto archer =
                character(target, hero('P', 5), {8 + shot.distance, 5}, {std::string(shot.bow)});
            archer.side = Side::opposition;
            const auto c = fight({character(caster, sheet, {8, 5}), std::move(archer)}, seed);
            cast(*c, "protection_from_normal_missiles", caster);
            hits += attack(*c, target, caster, "ranged").damage > 0 ? 1U : 0U;
        }
        check((hits == 0) == shot.stopped,
              std::string(shot.bow) + " from " + std::to_string(shot.distance) + " squares");
    }
}

// The hero, hurt to 1 Hit Point, holds two of the item.
Fight holding(const std::string &item, std::uint64_t seed = 1)
{
    auto user =
        character(caster, hero('P', 1), {8, 5}, {"quarterstaff"}, VitalState{1, false, {}, {}});
    user.inventory.push_back({7, item, 2, -1, {}, {}});
    return fight({std::move(user), creature(target, "weak", {9, 5}),
                  creature(ally, "friend", {8, 7}, Side::party),
                  creature(other, "friend", {8, 8}, Side::party)},
                 seed);
}

// A healing potion, drunk as a Bonus Action or in camp.
void check_potion(const std::string &potion, const Dice &heals)
{
    for (std::uint64_t seed = 1; seed <= 4; ++seed)
    {
        const auto c = holding(potion, seed);
        const auto dice = dice_of(
            [&]
            {
                cast(*c, potion + "_item", caster);
            });
        const auto sheet = hero('P', 1);
        check(count_of(dice, heals.sides) == heals.count, "It rolls " + text_of(heals));
        check(hit_points(*c, caster) ==
                  std::min(sheet.hit_points, 1 + sum_of(dice, heals.sides) + heals.bonus),
              "And restores as much");
        check(unit(*c, caster).action && !unit(*c, caster).bonus_action, "As a Bonus Action");
        VitalState hurt{1, false, {}, {}};
        RandomState random{seed};
        const auto camp_dice = dice_of(
            [&]
            {
                test_rules().drink_potion(sheet, hurt, potion, random);
            });
        check(hurt.hit_points ==
                  std::min(sheet.hit_points, 1 + sum_of(camp_dice, heals.sides) + heals.bonus),
              "In camp too");
    }
}

void potion_of_healing()
{
    check_potion("potion_of_healing", {2, 4, 2});
}

void potion_of_greater_healing()
{
    check_potion("potion_of_greater_healing", {4, 4, 4});
}

// A Potion of Giant Strength (Hill Giant): Strength 21, +5, for an hour.
void potion_of_giant_strength()
{
    constexpr int proficiency = 2, giants_modifier = 5;
    const auto sheet = hero('P', 1);
    check(attack_bonus(sheet, unhurt(sheet)) < proficiency + giants_modifier,
          "The hero's own Strength is lower");
    const auto drunk = first_hit(
        [](std::uint64_t seed)
        {
            auto c = holding("potion_of_giant_strength", seed);
            cast(*c, "potion_of_giant_strength_item", caster);
            return c;
        },
        caster, target);
    check(drunk.attack.bonus() == proficiency + giants_modifier, "Attacks are at +7");
    check(drunk.attack.damage ==
              sum_of(drunk.attack.dice, 8) + sum_of(drunk.attack.dice, 6) + giants_modifier,
          "Damage gains 5");
    auto state = unhurt(sheet);
    RandomState random{1};
    test_rules().drink_potion(sheet, state, "potion_of_giant_strength", random);
    check(attack_bonus(sheet, after(sheet, state, std::chrono::minutes{59})) ==
              proficiency + giants_modifier,
          "Drunk in camp it lasts into a fight");
    check(attack_bonus(sheet, after(sheet, state, std::chrono::minutes{60})) ==
              attack_bonus(sheet, unhurt(sheet)),
          "For an hour");
}

// Dust of Disappearance: the user and its allies within 10 feet are Invisible
// for 2d4 minutes, without Concentration.
void dust_of_disappearance()
{
    const auto c = holding("dust_of_disappearance");
    const auto dice = dice_of(
        [&]
        {
            cast(*c, "dust_of_disappearance_item", caster);
        });
    check(count_of(dice, 4) == 2, "It rolls 2d4");
    check(shows(*c, caster, "Invisible") && shows(*c, ally, "Invisible"),
          "The user and an ally 10 feet away vanish");
    check(!shows(*c, other, "Invisible") && !shows(*c, target, "Invisible"),
          "An ally 15 feet away and a foe do not");
    check(!concentrating(*c, caster) && !unit(*c, caster).action, "For an action");
    const auto sheet = hero('P', 1);
    const auto still_unseen = [&](int minutes)
    {
        const auto state = after(sheet, unit(*c, caster).persistent, std::chrono::minutes{minutes});
        const auto next = fight({character(caster, sheet, {8, 5}, {"quarterstaff"}, state),
                                 creature(target, "weak", {9, 5})});
        return shows(*next, caster, "Invisible");
    };
    check(still_unseen(sum_of(dice, 4) - 1) && !still_unseen(sum_of(dice, 4)),
          "It lasts as many minutes as the dice show");
}

// Whether an effect taken in camp is still on `minutes` later, and gone at the
// hour.
void check_camp_hour(const std::string &item, const std::string &shown)
{
    const auto sheet = hero('P', 1);
    auto state = unhurt(sheet);
    RandomState random{1};
    test_rules().drink_potion(sheet, state, item, random);
    const auto lasting = [&](int minutes)
    {
        const auto c = fight({character(caster, sheet, {8, 5}, {"quarterstaff"},
                                        after(sheet, state, std::chrono::minutes{minutes})),
                              creature(target, "weak", {9, 5})});
        return shows(*c, caster, shown);
    };
    check(lasting(59) && !lasting(60), "Used in camp it lasts an hour");
}

// A Potion of Invisibility: a Bonus Action, without Concentration.
void potion_of_invisibility()
{
    const auto c = holding("potion_of_invisibility");
    cast(*c, "potion_of_invisibility_item", caster);
    check(shows(*c, caster, "Invisible") && !concentrating(*c, caster) && unit(*c, caster).action &&
              !unit(*c, caster).bonus_action,
          "The drinker vanishes as a Bonus Action");
    check_camp_hour("potion_of_invisibility", "Invisible");
}

// The ring's Magic action hides its wearer alone.
void ring_of_invisibility()
{
    const auto c =
        fight({character(caster, hero('P', 1), {8, 5}, {"ring_of_invisibility"}),
               creature(target, "weak", {9, 5}), creature(ally, "friend", {8, 6}, Side::party)});
    cast(*c, "ring_of_invisibility_innate", caster);
    check(shows(*c, caster, "Invisible") && !shows(*c, ally, "Invisible") &&
              !concentrating(*c, caster) && !unit(*c, caster).action,
          "The wearer vanishes for an action");
}

// Restorative Ointment: 2d8 + 2 Hit Points for an action.
void restorative_ointment()
{
    for (std::uint64_t seed = 1; seed <= 4; ++seed)
    {
        const auto c = holding("restorative_ointment", seed);
        const auto dice = dice_of(
            [&]
            {
                cast(*c, "restorative_ointment_item", caster);
            });
        check(count_of(dice, 8) == 2 &&
                  hit_points(*c, caster) ==
                      std::min(hero('P', 1).hit_points, 1 + sum_of(dice, 8) + 2) &&
                  !unit(*c, caster).action,
              "It restores 2d8 + 2 for an action");
    }
}

// The scroll's ward, which anyone reads on a creature within reach.
void scroll_of_protection_from_dragon_breath()
{
    const std::string scroll = "scroll_of_protection_from_dragon_breath",
                      shown = "Protection from Dragon Breath";
    const auto c = holding(scroll);
    cast(*c, scroll + "_item", caster);
    check(shows(*c, caster, shown) && !shows(*c, target, shown) && !concentrating(*c, caster) &&
              !unit(*c, caster).action,
          "The ward is read for an action");
    check_camp_hour(scroll, shown);
}

// ---------------------------------------------------------------------------
// The breaths, gazes and other powers of monsters, species and classes.
// ---------------------------------------------------------------------------

struct Breath
{
    std::string_view id, monster, type;
    Ability save{};
    Dice dice;
    int difficulty{}, reach{}; // reach in feet
};

constexpr std::array breaths{
    // Adult Bronze Dragon, SRD 5.2.1: DC 19, a 90-foot Line 5 feet wide.
    Breath{"lightning_breath", "bronze_like", "Lightning", Ability::dexterity, {10, 10}, 19, 90},
    // Ankheg: DC 12, a 30-foot Line 5 feet wide.
    Breath{"acid_spray", "ankheg_like", "Acid", Ability::dexterity, {4, 6}, 12, 30},
};

// All the dice on a failed save, half on a success; the last square in reach is
// caught, the one after it and one beside the Line are not.
void check_breath(const Breath &breath)
{
    const std::string id(breath.id);
    const auto number = std::to_string(static_cast<unsigned>(breath.save));
    const int last = breath.reach / 5;
    const auto breathe = [&](const std::string &kind, Cell at)
    {
        const auto c = fight({creature(caster, std::string(breath.monster), {1, 5}, Side::party),
                              creature(target, kind, at), creature(other, "strong", {23, 0})});
        auto dice = dice_of(
            [&]
            {
                cast_at(*c, id, {1 + last, 5});
            });
        const bool asked = asked_to_save(*c, target);
        check(!asked || !lines_with(*c, " vs DC " + std::to_string(breath.difficulty)).empty(),
              "The save is against DC " + std::to_string(breath.difficulty));
        check(!offered(*c, id) && !unit(*c, caster).action, "The breath is spent, and the action");
        return Blow{std::move(dice), 1000 - hit_points(*c, target)};
    };
    const auto failed = breathe("inept_" + number, {1 + last, 5});
    const int full = sum_of(failed.dice, breath.dice.sides);
    check(count_of(failed.dice, breath.dice.sides) == breath.dice.count && failed.damage == full,
          "A failed save takes " + text_of(breath.dice));
    check(breathe("apt_" + number, {1 + last, 5}).damage == full / 2, "A success halves it");
    check(breathe("immune_" + lowercase(breath.type), {1 + last, 5}).damage == 0,
          "The damage is " + std::string(breath.type));
    check(breathe("inept_" + number, {2 + last, 5}).damage == 0, "It reaches no farther");
    check(breathe("inept_" + number, {4, 6}).damage == 0, "The Line is one square wide");
}

// A Dragonborn's breath: 1d10, 2d10 from level 5 and 3d10 from level 11, in a
// 15-foot Cone or a 30-foot Line, in place of an attack; as many uses as the
// Proficiency Bonus. A Black Dragonborn's is Acid.
void check_dragonborn(const std::string &verb, int reach)
{
    const int last = reach / 5;
    for (const auto &[level, count] : {std::pair{1U, 1}, {5U, 2}, {11U, 3}})
    {
        const auto sheet = hero('P', level, {"dragonborn", {}, {}});
        const auto breathe = [&](const std::string &kind, int squares)
        {
            const auto c =
                fight({character(caster, sheet, {1, 5}), creature(target, kind, {1 + squares, 5})});
            auto dice = dice_of(
                [&]
                {
                    cast_at(*c, verb, {1 + last, 5});
                });
            check(!offered(*c, verb), "One breath in an Attack action");
            check(offered(*c, "melee") == (level >= 5 && squares == 1), "In place of one attack");
            return Blow{std::move(dice), 1000 - hit_points(*c, target)};
        };
        const auto failed = breathe("inept_1", last);
        const int full = sum_of(failed.dice, 10);
        check(count_of(failed.dice, 10) == count && failed.damage == full,
              "It deals " + std::to_string(count) + "d10");
        check(breathe("apt_1", last).damage == full / 2, "A success halves it");
        check(breathe("immune_acid", 1).damage == 0, "The damage is the ancestry's");
        check(breathe("inept_1", last + 1).damage == 0, "It reaches no farther");
    }
    const auto c = fight({character(caster, hero('P', 5, {"dragonborn", {}, {}}), {1, 5}),
                          creature(target, "weak", {2, 5})});
    constexpr int proficiency = 3;
    for (int use = 0; use < proficiency; ++use)
    {
        check(offered(*c, verb), "A use for each point of Proficiency Bonus");
        cast_at(*c, verb, {1 + last, 5});
        to_next_turn(*c, caster);
    }
    check(!offered(*c, verb), "And no more");
}

void breath_weapon_cone()
{
    check_dragonborn("breath_weapon_cone", 15);
}

void breath_weapon_line()
{
    check_dragonborn("breath_weapon_line", 30);
}

// The Basilisk's gaze, a Bonus Action and a 30-foot Cone: a creature that fails
// a Constitution save is Restrained, and at the end of its next turn saves
// again or turns to stone.
void petrifying_gaze()
{
    const auto gazed = [](const std::string &kind, int squares, std::uint64_t seed)
    {
        auto c = fight({creature(caster, "basilisk_like", {1, 5}, Side::party),
                        creature(target, kind, {1 + squares, 5})},
                       seed);
        cast_at(*c, "petrifying_gaze", {7, 5});
        check(unit(*c, caster).action && !unit(*c, caster).bonus_action, "A Bonus Action");
        return c;
    };
    const auto stone = gazed("inept_2", 6, 1);
    check(shows(*stone, target, "Restrained") && !shows(*stone, target, "Petrified") &&
              !lines_with(*stone, " vs DC 12").empty(),
          "A failed DC 12 save Restrains 30 feet away");
    to_turn(*stone, target);
    end_turn(*stone);
    check(shows(*stone, target, "Petrified"), "A second failure petrifies");
    check(!shows(*gazed("apt_2", 6, 1), target, "Restrained"), "A success does nothing");
    check(!shows(*gazed("inept_2", 7, 1), target, "Restrained"), "35 feet away is too far");
    on_some_seed("a creature that shakes off the gaze",
                 [&](std::uint64_t seed)
                 {
                     const auto c = gazed("wavering", 3, seed);
                     const bool held = shows(*c, target, "Restrained");
                     to_turn(*c, target);
                     end_turn(*c);
                     return held && !shows(*c, target, "Restrained") &&
                            !shows(*c, target, "Petrified");
                 });
}

// Thunderclap, a dragon's Legendary Action after another creature's turn, when
// it catches two foes or more: 3d6 Thunder, nothing on a successful save, in a
// 20-foot Sphere within 90 feet.
void thunderclap()
{
    const auto clap = [](const std::string &kind, Cell second)
    {
        auto c = fight({creature(caster, "legend", {1, 5}, Side::party),
                        creature(target, kind, {12, 5}), creature(ally, kind, second)});
        const auto since = log_size(*c);
        end_turn(*c);
        const auto acting = c->snapshot().actor;
        auto dice = dice_of(
            [&]
            {
                end_turn(*c);
            });
        check(acting != caster, "Another creature's turn ends");
        const int lost = 2000 - hit_points(*c, target) - hit_points(*c, ally);
        return std::tuple{std::move(dice), lost, !lines_with(*c, "Thunder", since).empty()};
    };
    const auto [dice, lost, thundered] = clap("inept_2", {12, 7});
    check(thundered && count_of(dice, 6) == 6 && lost == sum_of(dice, 6),
          "Each creature that fails takes 3d6");
    check(std::get<1>(clap("apt_2", {12, 7})) == 0, "A success takes nothing");
    check(std::get<1>(clap("immune_thunder", {12, 7})) == 0, "The damage is Thunder");
    check(std::get<1>(clap("inept_2", {22, 11})) == 0, "One creature alone is not worth it");
}

// Repulsion Breath in place of the dragon's last Rend, when it catches two foes
// or more: a 30-foot Cone that throws those that fail a Strength save 60 feet
// away and Prone.
void repulsion_breath()
{
    const auto rend = [](const std::string &kind, Cell second)
    {
        // The farther one is thrown first, out of the nearer one's way.
        auto c = fight_in_order({creature(caster, "bronze_like", {1, 5}, Side::party),
                                 creature(target, kind, {2, 5}), creature(ally, kind, second)});
        check(submit(*c, "melee", target), "The dragon attacks");
        return c;
    };
    const auto thrown = rend("inept_0", {5, 5});
    check(lines_with(*thrown, " -> Creature 2: d20 ").size() == 2, "Two Rends, then the breath");
    check(!lines_with(*thrown, " vs DC 19").empty(), "The save is against DC 19");
    check(unit(*thrown, target).cell == Cell{14, 5} && unit(*thrown, target).prone &&
              unit(*thrown, ally).cell == Cell{17, 5} && unit(*thrown, ally).prone,
          "Each is thrown 60 feet away and Prone");
    const auto firm = rend("apt_0", {5, 5});
    check(unit(*firm, target).cell == Cell{2, 5} && !unit(*firm, target).prone,
          "A successful save stands");
    const auto alone = rend("inept_0", {20, 5});
    check(lines_with(*alone, " -> Creature 2: d20 ").size() == 3 &&
              unit(*alone, target).cell == Cell{2, 5},
          "Against one foe the dragon Rends three times");
}

// Cloud's Jaunt, a Goliath's: a Bonus Action to teleport up to 30 feet.
void clouds_jaunt()
{
    const auto sheet = hero('P', 1, {"goliath", {}, {}});
    const auto c = fight({character(caster, sheet, {1, 5}), creature(target, "weak", {2, 5})});
    check(submit(*c, "clouds_jaunt"), "The jaunt is offered");
    check(!submit_cell(*c, "area_move", {8, 5}) || !submit(*c, "area_cast"), "Not 35 feet");
    check(submit_cell(*c, "area_move", {7, 5}) && submit(*c, "area_cast"), "But 30");
    check(unit(*c, caster).cell == Cell{7, 5} && unit(*c, caster).action &&
              !unit(*c, caster).bonus_action && !offered(*c, "opportunity"),
          "It crosses at once, for a Bonus Action");
    to_next_turn(*c, caster);
    cast_at(*c, "clouds_jaunt", {1, 5});
    to_next_turn(*c, caster);
    check(!offered(*c, "clouds_jaunt"), "Twice, the Proficiency Bonus, and no more");
}

// Land's Aid: in a 10-foot Sphere, 2d6 Necrotic to the foes, half on a
// successful Constitution save, and 2d6 Hit Points to an ally. 3d6 from Druid
// level 10 and 4d6 from 14.
void lands_aid()
{
    for (const auto &[level, count] : {std::pair{3U, 2}, {10U, 3}, {14U, 4}})
    {
        const auto aid = [&](const std::string &kind)
        {
            auto friendly = creature(ally, "weak", {12, 6}, Side::party);
            friendly.state = VitalState{1, false, {}, {}};
            const auto c = fight({character(caster, hero('D', level), {4, 5}),
                                  creature(target, kind, {12, 5}), std::move(friendly)});
            const auto dice = dice_of(
                [&]
                {
                    cast_at(*c, "lands_aid", {12, 5});
                });
            check(count_of(dice, 6) == 2 * count,
                  "Both rolls are of " + std::to_string(count) + "d6");
            return std::tuple{1000 - hit_points(*c, target), hit_points(*c, ally) - 1,
                              sum_of(dice, 6)};
        };
        const auto [harm, healing, rolled] = aid("inept_2");
        check(harm > 0 && healing > 0 && harm + healing == rolled, "Thorns and flowers");
        const auto [half, same_healing, same_dice] = aid("apt_2");
        check(half == harm / 2 && same_healing == healing && same_dice == rolled,
              "A success halves the thorns");
        check(std::get<0>(aid("immune_necrotic")) == 0, "The damage is Necrotic");
    }
}

// Nature's Sanctuary, Druid 14: allies in the 15-foot Cube share the Druid's
// Nature's Ward, Resistance to one damage type its land gives.
void natures_sanctuary()
{
    const auto costs = [](const std::string &spell, bool trees, Cell friend_at)
    {
        const auto c = fight({character(caster, hero('D', 14), {4, 2}),
                              creature(ally, "weak", friend_at, Side::party),
                              creature(target, "rival", {16, 8})});
        if (trees)
        {
            cast_at(*c, "natures_sanctuary", {8, 8});
            check(offered(*c, "move_sanctuary") && !unit(*c, caster).action,
                  "An action; a Bonus Action moves it");
        }
        to_turn(*c, target);
        // The rival's own roll, whatever was rolled before it.
        const auto dice = dice_of(
            [&]
            {
                cast(*c, spell, ally);
            });
        int rolled = 0;
        for (const auto &die : dice)
        {
            rolled += die.sides == 20 ? 0 : die.result;
        }
        return std::pair{1000 - hit_points(*c, ally), rolled};
    };
    unsigned warded = 0;
    for (const std::string spell :
         {"fireball_innate", "lightning_bolt_innate", "cone_of_cold_innate", "cloudkill_innate"})
    {
        const auto [open, open_roll] = costs(spell, false, {8, 8});
        check(open == open_roll, spell + " deals its dice to an ally on its own");
        const auto [outside, outside_roll] = costs(spell, true, {8, 11});
        check(outside == outside_roll, spell + " deals its dice outside the trees");
        const auto [among, among_roll] = costs(spell, true, {8, 8});
        check(among == among_roll || among == among_roll / 2, spell + " is whole or halved");
        warded += among == among_roll / 2 ? 1U : 0U;
    }
    check(warded == 1, "Among the trees one of the four types is halved");
}

// Abjure Foes, Paladin 9: as many foes as the Charisma modifier within 60 feet
// are Frightened on a failed Wisdom save, until they take damage; a Frightened
// one does only one thing on its turn.
void abjure_foes()
{
    const auto sheet = hero('P', 9);
    const auto c = fight({character(caster, sheet, {8, 5}), creature(target, "inept_4", {9, 5}),
                          creature(ally, "apt_4", {10, 5}), creature(other, "inept_4", {21, 5})});
    check(!offered(*c, "abjure_foes", other), "65 feet is too far");
    check(submit(*c, "abjure_foes", target) && submit(*c, "abjure_foes", ally) &&
              (!c->snapshot().spell_targeting || submit(*c, "spell_cast")),
          "Choose two foes");
    check(shows(*c, target, "Frightened") && !shows(*c, ally, "Frightened"),
          "Only a failed save frightens");
    check(!unit(*c, caster).action, "It takes the action");
    to_turn(*c, target);
    check(submit(*c, "dash") && !offered(*c, "move"), "It moves or acts, not both");
    (void)attack(*c, caster, target);
    for (unsigned blows = 0; hit_points(*c, target) == 1000 && blows < 10; ++blows)
    {
        (void)attack(*c, caster, target);
    }
    check(!shows(*c, target, "Frightened"), "Damage ends it");
}

// ---------------------------------------------------------------------------
// Class features that add to one damage roll of a spell.
// ---------------------------------------------------------------------------

struct BoostedSpell
{
    std::string_view id;
    int sides{};
};

// The damage the spell adds to its dice, cast once at a creature that fails
// every save, on the first seed in which it lands `hits` times with no natural
// 20.
int added_to_dice(const CharacterSheet &sheet, const BoostedSpell &spell, std::size_t hits)
{
    for (std::uint64_t seed = 1; seed <= 80; ++seed)
    {
        const auto c =
            fight({character(caster, sheet, {8, 5}), creature(target, "weak", {9, 5})}, seed);
        const std::string id(spell.id);
        const auto dice = dice_of(
            [&]
            {
                cast(*c, offered(*c, id) ? id : id + "_acid", target);
            });
        const auto rolls = results(dice, 20);
        const bool critical = std::find(rolls.begin(), rolls.end(), 20) != rolls.end();
        const bool saved_against = lines_with(*c, " save: ").size() == 1;
        if (!critical && (saved_against || lines_with(*c, " hits for ").size() == hits))
        {
            return 1000 - hit_points(*c, target) - sum_of(dice, spell.sides);
        }
    }
    throw std::runtime_error("No seed hits so often");
}

// Empowered Evocation, Evoker 10 (SRD p. 82): the Intelligence modifier, +5
// here, on one damage roll of an Evocation spell; no cantrip or ray is left out,
// and a spell of several rays gains it once.
void empowered_evocations()
{
    for (const auto &spell : {BoostedSpell{"fire_bolt", 10},
                              {"ray_of_frost", 8},
                              {"shocking_grasp", 8},
                              {"acid_splash", 6},
                              {"chromatic_orb", 8},
                              {"scorching_ray", 6}})
    {
        const std::string id(spell.id);
        const bool cantrip = id != "chromatic_orb" && id != "scorching_ray";
        const std::size_t hits = id == "scorching_ray" ? 3 : 1;
        const auto sheet = [&](unsigned level)
        {
            return cantrip ? hero('W', level, {"human", id, {}}) : preparing('W', level, {id});
        };
        check(added_to_dice(sheet(9), spell, hits) == 0, id + " adds nothing before level 10");
        check(added_to_dice(sheet(10), spell, hits) == 5, id + " adds 5, once");
    }
}

// Elemental Affinity, Draconic Sorcerer 6 (SRD p. 70): the Charisma modifier,
// +5 here, on one damage roll of the chosen type.
void elemental_affinity()
{
    auto sheet = preparing('S', 8, {"scorching_ray"});
    const auto chosen = std::find_if(sheet.grants.begin(), sheet.grants.end(),
                                     [](const auto &grant)
                                     {
                                         return grant.id.starts_with("affinity:");
                                     });
    check(chosen != sheet.grants.end(), "The Sorcerer chose a damage type");
    chosen->id = "affinity:cold";
    check(added_to_dice(sheet, {"scorching_ray", 6}, 3) == 0, "Not on another type");
    chosen->id = "affinity:fire";
    check(added_to_dice(sheet, {"scorching_ray", 6}, 3) == 5, "Once, on one ray");
}

// ---------------------------------------------------------------------------
// The catalog.
// ---------------------------------------------------------------------------

// The cases that failed, named, so that one run shows all of them.
class Report
{
  public:
    // Runs one case of an entry's behavior.
    void behavior(std::string_view id, const std::string &aspect, const std::function<void()> &run)
    {
        covered_.insert(std::string(id));
        attempt(std::string(id) + " (" + aspect + ")", run);
    }

    // Runs a check that proves no behavior of its own.
    void attempt(const std::string &name, const std::function<void()> &run)
    {
        ++ran_;
        try
        {
            run();
        }
        catch (const std::exception &error)
        {
            failures_.push_back(name + ": " + error.what());
        }
    }

    // Every row of the table has a case, and every case a row.
    void check_complete()
    {
        std::set<std::string> rows;
        for (const auto &spell : table::spell_table())
        {
            rows.insert(std::string(spell.id));
            if (!covered_.contains(std::string(spell.id)))
            {
                failures_.push_back(std::string(spell.id) +
                                    ": a row of the spell table without a case here");
            }
        }
        for (const auto &id : covered_)
        {
            if (!rows.contains(id))
            {
                failures_.push_back(id + ": a case without a row in the spell table");
            }
        }
    }

    [[nodiscard]] int finish() const
    {
        for (const auto &failure : failures_)
        {
            std::cerr << "FAILED " << failure << '\n';
        }
        std::cout << table::spell_table().size() << " spell table rows, " << ran_ << " cases, "
                  << failures_.size() << " failures\n";
        return failures_.empty() ? EXIT_SUCCESS : EXIT_FAILURE;
    }

  private:
    std::set<std::string> covered_;
    std::vector<std::string> failures_;
    unsigned ran_{};
};

void check_headings(Report &report)
{
    for (const auto &spell : listed_spells)
    {
        const std::string id(spell.id);
        report.attempt(id + " (class lists)",
                       [&]
                       {
                           check_class_lists(spell);
                       });
        report.attempt(id + " (range)",
                       [&]
                       {
                           check_range(spell);
                       });
        report.attempt(id + " (cost)",
                       [&]
                       {
                           check_cost(spell);
                       });
    }
    report.attempt("class lists", check_nothing_unlisted);
}

void check_damage(Report &report)
{
    for (const auto &spell : save_damage_spells)
    {
        report.behavior(spell.id, "damage against a save",
                        [&]
                        {
                            check_save_damage(spell);
                        });
    }
    for (const auto &spell : attack_spells)
    {
        report.behavior(spell.id, "damage on an attack",
                        [&]
                        {
                            check_attack_damage(spell);
                        });
    }
}

void check_conditions(Report &report)
{
    report.attempt("an unhindered creature",
                   []
                   {
                       const auto c = around("weak");
                       check(hindrances(*c) == 0, "It " + names_of(hindrances(*c)));
                   });
    for (const auto &spell : afflictions)
    {
        report.behavior(spell.id, "condition",
                        [&]
                        {
                            check_affliction(spell);
                        });
    }
}

void check_cantrips_and_healing(Report &report)
{
    for (const auto &spell : save_cantrips)
    {
        report.behavior(spell.id, "damage against a save",
                        [&]
                        {
                            check_save_cantrip(spell);
                        });
    }
    for (const auto &spell : healing_spells)
    {
        report.behavior(spell.id, "healing",
                        [&]
                        {
                            check_healing(spell);
                        });
    }
}

void check_powers(Report &report)
{
    for (const auto &breath : breaths)
    {
        report.behavior(breath.id, "breath",
                        [&]
                        {
                            check_breath(breath);
                        });
    }
}

// The effects no other spell shares: one function each, named for its row.
struct OwnCase
{
    std::string_view id;
    void (*run)();
};

constexpr std::array own_cases{
    OwnCase{"vicious_mockery", &vicious_mockery},
    OwnCase{"eldritch_blast", &eldritch_blast},
    OwnCase{"magic_missile", &magic_missile},
    OwnCase{"scorching_ray", &scorching_ray},
    OwnCase{"sorcerous_burst", &sorcerous_burst},
    OwnCase{"chill_touch", &chill_touch},
    OwnCase{"shocking_grasp", &shocking_grasp},
    OwnCase{"ray_of_frost", &ray_of_frost},
    OwnCase{"starry_wisp", &starry_wisp},
    OwnCase{"spare_the_dying", &spare_the_dying},
    OwnCase{"shillelagh", &shillelagh},
    OwnCase{"produce_flame", &produce_flame},
    OwnCase{"true_strike", &true_strike},
    OwnCase{"resistance", &resistance},
    OwnCase{"guidance", &guidance},
    OwnCase{"mass_healing_word", &mass_healing_word},
    OwnCase{"mass_cure_wounds", &mass_cure_wounds},
    OwnCase{"heal", &heal},
    OwnCase{"shield_of_faith", &shield_of_faith},
    OwnCase{"barkskin", &barkskin},
    OwnCase{"mage_armor", &mage_armor},
    OwnCase{"longstrider", &longstrider},
    OwnCase{"expeditious_retreat", &expeditious_retreat},
    OwnCase{"false_life", &false_life},
    OwnCase{"aid", &aid},
    OwnCase{"blur", &blur},
    OwnCase{"mirror_image", &mirror_image},
    OwnCase{"sanctuary", &sanctuary},
    OwnCase{"warding_bond", &warding_bond},
    OwnCase{"protection_from_poison", &protection_from_poison},
    OwnCase{"protection_from_energy", &protection_from_energy},
    OwnCase{"stoneskin", &stoneskin},
    OwnCase{"silence", &silence},
    OwnCase{"fog_cloud", &fog_cloud},
    OwnCase{"darkness", &darkness},
    OwnCase{"invisibility", &invisibility},
    OwnCase{"greater_invisibility", &greater_invisibility},
    OwnCase{"see_invisibility", &see_invisibility},
    OwnCase{"true_seeing", &true_seeing},
    OwnCase{"magic_weapon", &magic_weapon},
    OwnCase{"divine_favor", &divine_favor},
    OwnCase{"heroism", &heroism},
    OwnCase{"protection_from_evil_and_good", &protection_from_evil_and_good},
    OwnCase{"dispel_evil_and_good", &dispel_evil_and_good},
    OwnCase{"divine_smite", &divine_smite},
    OwnCase{"searing_smite", &searing_smite},
    OwnCase{"shining_smite", &shining_smite},
    OwnCase{"ensnaring_strike", &ensnaring_strike},
    OwnCase{"hex", &hex},
    OwnCase{"hunters_mark", &hunters_mark},
    OwnCase{"bless", &bless},
    OwnCase{"bane", &bane},
    OwnCase{"ice_knife", &ice_knife},
    OwnCase{"flame_blade", &flame_blade},
    OwnCase{"conjure_minor_elementals", &conjure_minor_elementals},
    OwnCase{"enlarge_reduce", &enlarge_reduce},
    OwnCase{"hellish_rebuke", &hellish_rebuke},
    OwnCase{"shield", &shield},
    OwnCase{"counterspell", &counterspell},
    OwnCase{"misty_step", &misty_step},
    OwnCase{"dimension_door", &dimension_door},
    OwnCase{"haste", &haste},
    OwnCase{"potion_of_speed", &potion_of_speed},
    OwnCase{"slow", &slow},
    OwnCase{"blink", &blink},
    OwnCase{"command", &command},
    OwnCase{"compulsion", &compulsion},
    OwnCase{"compulsion_heading", &compulsion_heading},
    OwnCase{"confusion", &confusion},
    OwnCase{"dominate_person", &dominate_person},
    OwnCase{"dominate_monster", &dominate_monster},
    OwnCase{"dominate_beast", &dominate_beast},
    OwnCase{"magic_jar", &magic_jar},
    OwnCase{"polymorph", &polymorph},
    OwnCase{"animal_shapes", &animal_shapes},
    OwnCase{"maze", &maze},
    OwnCase{"power_word_stun", &power_word_stun},
    OwnCase{"resilient_sphere", &resilient_sphere},
    OwnCase{"bestow_curse", &bestow_curse},
    OwnCase{"heat_metal", &heat_metal},
    OwnCase{"spike_growth", &spike_growth},
    OwnCase{"plant_growth", &plant_growth},
    OwnCase{"gust_of_wind", &gust_of_wind},
    OwnCase{"earthquake", &earthquake},
    OwnCase{"reverse_gravity", &reverse_gravity},
    OwnCase{"antilife_shell", &antilife_shell},
    OwnCase{"antimagic_field", &antimagic_field},
    OwnCase{"holy_aura", &holy_aura},
    OwnCase{"magic_circle", &magic_circle},
    OwnCase{"globe_of_invulnerability", &globe_of_invulnerability},
    OwnCase{"wall_of_force", &wall_of_force},
    OwnCase{"wall_of_stone", &wall_of_stone},
    OwnCase{"forcecage", &forcecage},
    OwnCase{"beacon_of_hope", &beacon_of_hope},
    OwnCase{"aura_of_life", &aura_of_life},
    OwnCase{"guardian_of_faith", &guardian_of_faith},
    OwnCase{"regenerate", &regenerate},
    OwnCase{"death_ward", &death_ward},
    OwnCase{"freedom_of_movement", &freedom_of_movement},
    OwnCase{"mind_blank", &mind_blank},
    OwnCase{"fire_shield", &fire_shield},
    OwnCase{"mislead", &mislead},
    OwnCase{"summon_dragon", &summon_dragon},
    OwnCase{"spirit_breath", &spirit_breath},
    OwnCase{"giant_insect", &giant_insect},
    OwnCase{"animate_objects", &animate_objects},
    OwnCase{"arcane_hand", &arcane_hand},
    OwnCase{"delayed_blast_fireball", &delayed_blast_fireball},
    OwnCase{"prismatic_spray", &prismatic_spray},
    OwnCase{"sleep", &sleep},
    OwnCase{"dragons_breath", &dragons_breath},
    OwnCase{"dragons_breath_exhale", &dragons_breath_exhale},
    OwnCase{"divine_word", &divine_word},
    OwnCase{"dispel_magic", &dispel_magic},
    OwnCase{"prayer_of_healing", &prayer_of_healing},
    OwnCase{"goodberry", &goodberry},
    OwnCase{"raise_dead", &raise_dead},
    OwnCase{"resurrection", &resurrection},
    OwnCase{"revivify", &revivify},
    OwnCase{"heroes_feast", &heroes_feast},
    OwnCase{"tiny_hut", &tiny_hut},
    OwnCase{"contingency", &contingency},
    OwnCase{"identify", &identify},
    OwnCase{"detect_magic", &detect_magic},
    OwnCase{"friends", &friends},
    OwnCase{"read_magic", &read_magic},
    OwnCase{"find_traps", &find_traps},
    OwnCase{"knock", &knock},
    OwnCase{"simulacrum", &simulacrum},
    OwnCase{"reincarnate", &reincarnate},
    OwnCase{"word_of_recall", &word_of_recall},
    OwnCase{"teleport", &teleport},
    OwnCase{"lesser_restoration", &lesser_restoration},
    OwnCase{"greater_restoration", &greater_restoration},
    OwnCase{"remove_curse", &remove_curse},
    OwnCase{"animate_dead", &animate_dead},
    OwnCase{"create_undead", &create_undead},
    OwnCase{"snake_charm", &snake_charm},
    OwnCase{"enhance_ability", &enhance_ability},
    OwnCase{"protection_from_normal_missiles", &protection_from_normal_missiles},
    OwnCase{"potion_of_healing", &potion_of_healing},
    OwnCase{"potion_of_greater_healing", &potion_of_greater_healing},
    OwnCase{"potion_of_giant_strength", &potion_of_giant_strength},
    OwnCase{"dust_of_disappearance", &dust_of_disappearance},
    OwnCase{"potion_of_invisibility", &potion_of_invisibility},
    OwnCase{"ring_of_invisibility", &ring_of_invisibility},
    OwnCase{"restorative_ointment", &restorative_ointment},
    OwnCase{"scroll_of_protection_from_dragon_breath", &scroll_of_protection_from_dragon_breath},
    OwnCase{"breath_weapon_cone", &breath_weapon_cone},
    OwnCase{"breath_weapon_line", &breath_weapon_line},
    OwnCase{"petrifying_gaze", &petrifying_gaze},
    OwnCase{"thunderclap", &thunderclap},
    OwnCase{"repulsion_breath", &repulsion_breath},
    OwnCase{"clouds_jaunt", &clouds_jaunt},
    OwnCase{"lands_aid", &lands_aid},
    OwnCase{"natures_sanctuary", &natures_sanctuary},
    OwnCase{"abjure_foes", &abjure_foes},
};

void check_own_effects(Report &report)
{
    for (const auto &own : own_cases)
    {
        report.behavior(own.id, "its own effect", own.run);
    }
}
} // namespace

int main()
{
    try
    {
        Report report;
        check_headings(report);
        check_damage(report);
        check_conditions(report);
        check_cantrips_and_healing(report);
        check_powers(report);
        report.attempt("Empowered Evocation", empowered_evocations);
        report.attempt("Elemental Affinity", elemental_affinity);
        report.attempt("Pushed straight away", pushed_straight_away);
        report.attempt("Fireball at a wall", fireball_stops_at_wall);
        report.attempt("Area spell with a wall aim", area_aims_at_solid_terrain);
        check_own_effects(report);
        report.check_complete();
        return report.finish();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
