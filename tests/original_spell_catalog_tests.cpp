// Every spell and item power of the original rules, in every game that has it.
//
// The entries are taken from the rules themselves: whatever a game's stored
// number stands for, what its classes may learn, and the Krynn games' deity
// gifts. Each is held to the row of that game's own table (original_spell_tables.h,
// read from the originals' sources) and then cast, in a fight or in camp, and
// what it does is measured. An entry with no row or no case fails, by name.
//
// The cases follow the procedures of each game: magic.pas in the Pascal games,
// spellfx.c in Dark Queen of Krynn and Unlimited Adventures.
#include "opengold/character_rules.h"
#include "opengold/dice.h"
#include "opengold/gold_box_game.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "opengold/pool_radiance.h"
#include "opengold/random_state.h"
#include "opengold/rules.h"
#include "original_fight_support.h"
#include "original_spell_tables.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

using namespace opengold;
using opengold::test::check;
using opengold::test::OriginalSpellRow;
using opengold::test::view_of;
using original::ClassSlot;
using original::Combatant;
using original::Effect;
using rules::Side;

// The games as bits, as the tables' rows have them.
constexpr unsigned bit(GoldBoxGame game) noexcept
{
    return 1U << static_cast<unsigned>(game);
}

constexpr unsigned pool = bit(GoldBoxGame::pool_of_radiance);
constexpr unsigned curse = bit(GoldBoxGame::curse_of_the_azure_bonds);
constexpr unsigned secret = bit(GoldBoxGame::secret_of_the_silver_blades);
constexpr unsigned gateway = bit(GoldBoxGame::gateway_to_the_savage_frontier);
constexpr unsigned darkness = bit(GoldBoxGame::pools_of_darkness);
constexpr unsigned treasures = bit(GoldBoxGame::treasures_of_the_savage_frontier);
constexpr unsigned kit = bit(GoldBoxGame::unlimited_adventures);
constexpr unsigned champions = bit(GoldBoxGame::champions_of_krynn);
constexpr unsigned death_knights = bit(GoldBoxGame::death_knights_of_krynn);
constexpr unsigned dark_queen = bit(GoldBoxGame::dark_queen_of_krynn);
constexpr unsigned later_engine = darkness | treasures | kit | dark_queen;
constexpr unsigned every_game = pool | curse | secret | gateway | darkness | treasures | kit |
                                champions | death_knights | dark_queen;

std::string game_name(GoldBoxGame game)
{
    static constexpr std::array<std::string_view, 12> names{
        "Pool of Radiance",  "Curse",      "Secret",    "Gateway",
        "Pools of Darkness", "Treasures",  "the kit",   "Champions",
        "Death Knights",     "Dark Queen", "Countdown", "Matrix Cubed"};
    return std::string(names[static_cast<std::size_t>(game)]);
}

// The fields of a table's row, in its order (OriginalSpellRow::facts).
enum Field : std::size_t
{
    caster_class,
    spell_level,
    range,
    range_per_level,
    minutes,
    minutes_per_level,
    area,
    camp_target,
    save_result,
    save_type,
    laid_effect,
    when_cast,
    casting_time,
    ai_priority,
    offensive,
    ai_radius,
    field_count
};

constexpr std::array<std::string_view, field_count> field_names{
    "class",        "level",       "range",       "range a level", "minutes", "minutes a level",
    "area",         "camp target", "save result", "save",          "effect",  "when",
    "casting time", "priority",    "offensive",   "AI radius"};

// The table's codes: the class no one may learn from, what a save does, and
// when the spell may be cast.
constexpr int unlearnable = 255;
constexpr int save_negates = 1, save_halves = 2;
constexpr int in_camp_only = 0, in_fights_only = 1;
constexpr int camp_caster_only = 1, camp_party = 4;
constexpr int touch_range = 255;

// One entry of the catalog: a game's spell or item power.
struct Entry
{
    GoldBoxGame game{};
    // The rules' number, and the row of the game's own table.
    int number{};
    const OriginalSpellRow *row{};
    const original::Spell *known{};
    // The level the harness casts it at.
    int level{};
    std::string what;

    [[nodiscard]] int fact(Field field) const
    {
        return row->facts[field];
    }

    [[nodiscard]] bool in(unsigned games) const
    {
        return (games & bit(game)) != 0;
    }

    [[nodiscard]] bool from_item() const
    {
        return known->caster_class == original::SpellClass::item;
    }

    [[nodiscard]] int lasting() const
    {
        return fact(minutes) + fact(minutes_per_level) * level;
    }

    // The effect the rules must lay for the table's, by the rules' number.
    [[nodiscard]] int effect() const;
};

// The spells whose effect the rules number otherwise than the game's table, by
// spell: each game reuses the numbers past Pool of Radiance's, so the rules
// give each effect one of its own. What the effects then do is in
// original_effect_efficacy_tests.cpp. The first row that fits counts.
struct RenumberedEffect
{
    unsigned games{};
    int number{}, effect{};
};

constexpr std::array<RenumberedEffect, 32> renumbered_effects{{
    {every_game, 13, 13},       // Reduce, which takes Enlarge's 12 away
    {every_game, 59, 38},       // Potion of Giant Strength
    {every_game, 170, 203},     // Sticks to Snakes
    {every_game, 173, 345},     // Dispel Evil's touch
    {every_game, 178, 336},     // Entangle
    {every_game, 179, 207},     // Faerie Fire
    {death_knights, 180, 1469}, // its 69 is a paralyzing touch
    {every_game, 180, 269},     // Invisibility to Animals
    {every_game, 182, 235},     // Confusion
    {every_game, 184, 342},     // Fear
    {every_game, 186, 31},      // Fumble
    {every_game, 188, 263},     // Minor Globe of Invulnerability
    {every_game, 193, 268},     // Feeblemind
    {every_game, 195, 273},     // Protection from Dragon Breath
    {champions, 196, 109},      // Resist Paralysis
    {every_game, 200, 36},      // Bestow Curse
    {kit, 290, 613},            // Barkskin
    {every_game, 290, 413},     // Barkskin
    {every_game, 309, 519},     // Protection from Fire, on a ranger
    {every_game, 312, 457},     // Globe of Invulnerability
    {every_game, 314, 465},     // Flesh to Stone
    {every_game, 317, 506},     // Power Word Stun
    {every_game, 318, 521},     // Fire Touch
    {every_game, 319, 522},     // Iron Skin
    {every_game, 320, 11},      // Mass Charm
    {every_game, 321, 518},     // Otto's Irresistible Dance
    {every_game, 322, 523},     // Mind Blank
    // Fields no procedure reads.
    {curse | gateway, 36, 32},
    {every_game & ~(pool | curse | gateway | champions), 62, 39},
    {death_knights, 263, 0},
    {kit | death_knights | dark_queen, 504, 2},
    {dark_queen, 509, 0},
}};

int Entry::effect() const
{
    const auto found = std::ranges::find_if(renumbered_effects,
                                            [this](const RenumberedEffect &one)
                                            {
                                                return in(one.games) && one.number == number;
                                            });
    return found == renumbered_effects.end() ? fact(laid_effect) : found->effect;
}

void expect(const Entry &entry, bool ok, const std::string &claim)
{
    check(ok, entry.what + ": " + claim);
}

void expect_equal(const Entry &entry, int actual, int expected, const std::string &what)
{
    expect(entry, actual == expected,
           what + ": expected " + std::to_string(expected) + ", got " + std::to_string(actual));
}

// ---------------------------------------------------------------------------
// The fights
// ---------------------------------------------------------------------------

constexpr std::string_view caster_name = "Caster", friend_name = "Friend", foe_name = "Foe",
                           watcher_name = "Watcher";
constexpr rules::Cell caster_cell{3, 3}, friend_cell{3, 4}, foe_cell{4, 3}, far_cell{7, 3},
    watcher_cell{0, 7}, landing_cell{5, 5};
constexpr int cast_level = 12, druid_level = cast_level - 7;
constexpr int fails_saves = 21, makes_saves = -20;
constexpr int sure_to_hit = -20, sure_to_miss = 60;
constexpr int foe_hit_points = 300, friend_hit_points = 60, caster_hit_points = 40,
              most_hit_points = 100;

// A creature of hand-made numbers with one attack a round for 1d2.
Combatant creature(int hit_points, int saving_throw)
{
    Combatant c;
    c.hit_points = c.max_hit_points = hit_points;
    c.attacks[0] = {2, 1, 2, 0};
    c.level = 1;
    c.saving_throws.fill(saving_throw);
    // No modifier may take a roll below 0, which fails whatever it needs.
    c.save_bonus = saving_throw == makes_saves ? 10 : 0;
    // Every kind the originals' charms and holds are choosy about.
    c.race = 1;
    c.traits = original::trait::person | original::trait::mammal | original::trait::hold_animal |
               original::trait::mind_spell_target;
    return c;
}

// Who stands where as the entry is cast: the caster, a friend at its side
// and a foe next to it, with one more foe out of every reach.
struct Scene
{
    Combatant caster, companion, foe;
    rules::Cell foe_at{foe_cell};
    bool outdoors{};
};

// The saving throws of the foe and the friend, and the caster's THAC0.
enum class Saves : std::uint8_t
{
    failed,
    made
};

Scene scene_of(const Entry &entry, Saves saves)
{
    const int throws = saves == Saves::made ? makes_saves : fails_saves;
    Scene scene{creature(caster_hit_points, throws), creature(friend_hit_points, throws),
                creature(foe_hit_points, throws)};
    auto &caster = scene.caster;
    caster.max_hit_points = scene.companion.max_hit_points = most_hit_points;
    // It acts first in each round, so that a fresh duration can be read
    // before the round's end takes a minute off it.
    caster.initiative_bonus = 10;
    caster.thac0 = sure_to_hit;
    caster.level = cast_level;
    if (entry.from_item())
    {
        original::UsableItem item;
        item.readied = item.identified = true;
        item.spells = {entry.number, 0, 0};
        item.charges = 1;
        caster.items.assign(1, item);
        return scene;
    }
    const auto slot = entry.known->caster_class == original::SpellClass::cleric ? ClassSlot::cleric
                      : entry.known->caster_class == original::SpellClass::druid
                          ? ClassSlot::ranger
                          : ClassSlot::magic_user;
    caster.class_levels[static_cast<std::size_t>(slot)] = cast_level;
    caster.spells.assign(1, entry.number);
    return scene;
}

struct Fight
{
    std::unique_ptr<rules::RulesModule> module;
    std::unique_ptr<rules::CombatSession> session;
    std::vector<RolledDie> rolled;
    // The rounds that ended as the spell went off, each of which takes a
    // minute off what it laid.
    int rounds_ended{};
};

Fight fight_of(GoldBoxGame game, const Scene &scene,
               const std::function<void(rules::Encounter &)> &adjust = nullptr)
{
    struct Placed
    {
        std::string_view name;
        Side side;
        rules::Cell cell;
        const Combatant &numbers;
    };

    const auto watcher = creature(foe_hit_points, makes_saves);
    const std::array<Placed, 4> placed{{{caster_name, Side::party, caster_cell, scene.caster},
                                        {friend_name, Side::party, friend_cell, scene.companion},
                                        {foe_name, Side::opposition, scene.foe_at, scene.foe},
                                        {watcher_name, Side::opposition, watcher_cell, watcher}}};
    original::Content content;
    content.game = game;
    Fight fight{original::rules_module(std::move(content)), nullptr, {}, 0};
    rules::Encounter encounter;
    encounter.outdoors = scene.outdoors;
    encounter.battlefield.width = encounter.battlefield.height = 8;
    encounter.battlefield.terrain.assign(64, rules::Terrain::open);
    rules::EntityId id = 1;
    for (const auto &one : placed)
    {
        rules::Participant participant;
        participant.id = id++;
        participant.name = one.name;
        participant.definition = one.side == Side::party ? "member" : "monster";
        participant.side = one.side;
        participant.cell = one.cell;
        auto numbers = one.numbers;
        // The kit's own numbers for its spells are the ones encoded for it.
        numbers.kit_spell_table = game == GoldBoxGame::unlimited_adventures;
        participant.character_profile = numbers.encode();
        encounter.participants.push_back(participant);
    }
    if (adjust)
    {
        adjust(encounter);
    }
    constexpr std::uint64_t seed = 77;
    fight.session = fight.module->create(std::move(encounter), seed);
    return fight;
}

Combatant numbers_of(const rules::CombatSession &session, std::string_view name)
{
    const auto numbers = Combatant::decode(view_of(session, name).persistent.resources);
    check(numbers.has_value(), std::string(name) + "'s numbers can be read");
    return *numbers;
}

std::optional<Effect> effect_on(const rules::CombatSession &session, std::string_view name,
                                int code)
{
    const auto numbers = numbers_of(session, name);
    const auto found = std::ranges::find(numbers.effects, code, &Effect::code);
    return found == numbers.effects.end() ? std::nullopt : std::optional{*found};
}

bool has_effect(const rules::CombatSession &session, std::string_view name, int code)
{
    return effect_on(session, name, code).has_value();
}

int hit_points_of(const rules::CombatSession &session, std::string_view name)
{
    return view_of(session, name).hit_points;
}

std::string actor_of(const rules::CombatSession &session)
{
    const auto state = session.snapshot();
    const auto found = std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
    return found == state.combatants.end() ? std::string{} : found->name;
}

using Wanted = std::function<bool(const rules::Command &)>;

std::optional<rules::Command> offered(const rules::CombatSession &session, const Wanted &wanted)
{
    const auto commands = session.legal_commands();
    const auto found = std::ranges::find_if(commands, wanted);
    return found == commands.end() ? std::nullopt : std::optional{*found};
}

std::optional<rules::Command> offered(const rules::CombatSession &session, std::string_view verb)
{
    return offered(session,
                   [verb](const rules::Command &command)
                   {
                       return command.verb == verb;
                   });
}

void end_turn(rules::CombatSession &session)
{
    const auto end = offered(session, "end");
    check(end && session.submit(*end), "A turn can be ended");
}

void until_turn_of(rules::CombatSession &session, std::string_view name)
{
    for (unsigned step = 0; step < 100 && actor_of(session) != name; ++step)
    {
        end_turn(session);
    }
    check(actor_of(session) == name, std::string(name) + "'s turn comes");
}

// The command that casts the entry, or uses the item that holds it.
std::optional<rules::Command> cast_command(const rules::CombatSession &session, const Entry &entry)
{
    return offered(
        session,
        [&entry](const rules::Command &command)
        {
            if (entry.from_item())
            {
                return command.verb == "use" && original::decode_item_use(command.item).power ==
                                                    static_cast<unsigned>(entry.number);
            }
            return command.verb == "cast" && command.item == static_cast<unsigned>(entry.number);
        });
}

// The aim that takes this creature, or the square it stands on.
std::optional<rules::Command> aim_at(const rules::CombatSession &session, std::string_view name)
{
    const auto view = view_of(session, name);
    auto aim = offered(session,
                       [&view](const rules::Command &command)
                       {
                           return command.verb == "aim" && command.target == view.id;
                       });
    if (aim)
    {
        return aim;
    }
    return offered(session,
                   [&view](const rules::Command &command)
                   {
                       return command.verb == "aim" && command.destination == view.cell;
                   });
}

// Who the harness aims the entry at: a foe for one the table's computer aims
// at an enemy, else the friend.
std::string_view aimed_at(const Entry &entry)
{
    return entry.fact(offensive) != 0 ? foe_name : friend_name;
}

// Its caster casts the entry, aims it when it asks for an aim, and has spent it.
void cast(Fight &fight, const Entry &entry, std::string_view target)
{
    auto &session = *fight.session;
    until_turn_of(session, caster_name);
    const DiceTally tally{fight.rolled};
    const auto start = cast_command(session, entry);
    expect(entry, start.has_value(), "may be cast in a fight");
    check(session.submit(*start), "The spell is cast");
    const auto spent = [&session, &entry]
    {
        const auto numbers = numbers_of(session, caster_name);
        return std::ranges::find(numbers.spells, entry.number) == numbers.spells.end() &&
               numbers.items.empty();
    };
    // One with a casting time goes off later in the round.
    for (unsigned step = 0; step < 12 && !offered(session, "abort") && !spent(); ++step)
    {
        end_turn(session);
    }
    for (unsigned step = 0; step < 12 && offered(session, "abort"); ++step)
    {
        auto choice = offered(session, "aim_done");
        if (step == 0 || !choice)
        {
            choice = aim_at(session, target);
        }
        for (const std::string_view verb : {"flames", "blast_delay"})
        {
            choice = choice ? choice : offered(session, verb);
        }
        expect(entry, choice.has_value(), "can be aimed at " + std::string(target));
        const auto round = session.snapshot().round;
        check(session.submit(*choice), "The aim is taken");
        fight.rounds_ended = static_cast<int>(session.snapshot().round - round);
    }
    expect(entry, spent(), "is spent once cast");
}

Fight cast_in(const Scene &scene, const Entry &entry, std::string_view target)
{
    auto fight = fight_of(entry.game, scene);
    cast(fight, entry, target);
    return fight;
}

// The sum of the first `count` dice of this many sides that were rolled,
// `skipped` of them left out.
int sum_of(const std::vector<RolledDie> &rolled, int count, int sides, int skipped = 0)
{
    int sum = 0, seen = 0;
    for (const auto &die : rolled)
    {
        if (die.sides != sides)
        {
            continue;
        }
        ++seen;
        if (seen > skipped && seen <= skipped + count)
        {
            sum += die.result;
        }
    }
    check(seen >= skipped + count, "The spell rolls " + std::to_string(skipped + count) + "d" +
                                       std::to_string(sides) + ", not " + std::to_string(seen));
    return sum;
}

// One out of a fight: the sheet, and the state the last fight left it in.
struct Camper
{
    rules::CharacterSheet sheet;
    rules::VitalState state;
};

std::vector<Effect> conditions_of(const Camper &camper, GoldBoxGame game)
{
    return original::carried_state(camper.state.resources, game).conditions;
}

std::optional<Effect> condition_of(const Camper &camper, GoldBoxGame game, int code)
{
    const auto conditions = conditions_of(camper, game);
    const auto found = std::ranges::find(conditions, code, &Effect::code);
    return found == conditions.end() ? std::nullopt : std::optional{*found};
}

// A character of the entry's game who has it prepared, at half its Hit Points
// and with these conditions.
Camper camper_of(const Entry &entry, std::vector<Effect> conditions = {})
{
    const auto creation = original::character_rules(original::default_aging, entry.game);
    const bool krynn = entry.in(champions | death_knights | dark_queen);
    const auto [profession, slot] = entry.known->caster_class == original::SpellClass::cleric
                                        ? std::pair{"cleric", ClassSlot::cleric}
                                    : entry.known->caster_class == original::SpellClass::druid
                                        ? std::pair{"ranger", ClassSlot::ranger}
                                        : std::pair{"magic_user", ClassSlot::magic_user};
    rules::CharacterDraft draft;
    draft.name = "Aldo";
    draft.race = krynn ? "krynn_human" : "human";
    draft.gender = "male";
    draft.character_class = profession;
    // A god whose clerics roll no healing die of their own.
    draft.background = krynn ? "paladine" : "";
    draft.alignment = "lawful_good";
    constexpr std::uint64_t seed = 23;
    RandomState random{seed};
    creation->roll_in_place(draft, random);
    Camper camper{creation->evaluate(draft, rules::NameRequirement::required), {}};
    camper.sheet.original->class_levels[static_cast<std::size_t>(slot)] = cast_level;
    camper.sheet.hit_points = most_hit_points;
    camper.sheet.original->saving_throws.fill(fails_saves);
    // Weak enough for every Strength spell to make stronger.
    camper.sheet.scores[rules::Ability::strength] = 10;
    camper.sheet.original->exceptional_strength = 0;
    camper.sheet.prepared_spells.assign(1, original::spell_id(entry.number));
    camper.state.hit_points = most_hit_points / 2;
    if (!conditions.empty())
    {
        Combatant numbers;
        numbers.effects = std::move(conditions);
        camper.state.resources = numbers.encode();
    }
    return camper;
}

// ---------------------------------------------------------------------------
// The checks of each kind, in a fight
// ---------------------------------------------------------------------------

using Check = std::function<void(const Entry &)>;
using Prepare = void (*)(Scene &);
// What a casting comes to, from its level and the dice it rolled.
using Amount = int (*)(const Entry &, const std::vector<RolledDie> &);

// How an effect is laid, where that is not as the table has it.
struct Laying
{
    int effect{};
    Amount lasts{};
    Prepare prepare{};
    // Who gets it, when not the one aimed at.
    std::string_view bearer;
};

// Lays the table's effect for the table's minutes on the one it is cast on,
// unless a save the table says negates it is made.
Check lays(const Laying &laying = {})
{
    return [laying](const Entry &entry)
    {
        const auto target = aimed_at(entry);
        const auto bearer = !laying.bearer.empty()         ? laying.bearer
                            : (entry.fact(area) & 15) == 0 ? caster_name
                                                           : target;
        const int code = laying.effect != 0 ? laying.effect : entry.effect();
        expect(entry, code != 0, "names the effect it lays");
        for (const auto saves : {Saves::failed, Saves::made})
        {
            auto scene = scene_of(entry, saves);
            if (laying.prepare)
            {
                laying.prepare(scene);
            }
            const auto fight = cast_in(scene, entry, target);
            const auto laid = effect_on(*fight.session, bearer, code);
            const bool negated = saves == Saves::made && entry.fact(save_result) == save_negates;
            expect(entry, laid.has_value() != negated,
                   negated
                       ? "a save negates effect " + std::to_string(code)
                       : "lays effect " + std::to_string(code) + " on the " + std::string(bearer));
            if (laid)
            {
                expect_equal(entry, laid->minutes + fight.rounds_ended,
                             laying.lasts ? laying.lasts(entry, fight.rolled) : entry.lasting(),
                             "the effect's minutes");
            }
        }
    };
}

// Takes this many Hit Points from the foe, and what the table says of them
// with a save; one that must touch does nothing when it misses.
Check harms(Amount amount)
{
    return [amount](const Entry &entry)
    {
        for (const auto saves : {Saves::failed, Saves::made})
        {
            const auto fight = cast_in(scene_of(entry, saves), entry, foe_name);
            int harm = amount(entry, fight.rolled);
            if (saves == Saves::made && entry.fact(save_result) == save_halves)
            {
                harm /= 2;
            }
            if (saves == Saves::made && entry.fact(save_result) == save_negates)
            {
                harm = 0;
            }
            expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name), harm,
                         saves == Saves::made ? "harm to one that saves" : "harm to the foe");
        }
        if (entry.fact(range) == touch_range)
        {
            auto scene = scene_of(entry, Saves::failed);
            scene.caster.thac0 = sure_to_miss;
            const auto fight = cast_in(scene, entry, foe_name);
            expect_equal(entry, hit_points_of(*fight.session, foe_name), foe_hit_points,
                         "Hit Points of one its touch misses");
        }
    };
}

// Gives this many Hit Points back to the one it is cast on.
Check heals(Amount amount)
{
    return [amount](const Entry &entry)
    {
        const bool own = (entry.fact(area) & 15) == 0;
        const auto fight = cast_in(scene_of(entry, Saves::failed), entry, friend_name);
        expect_equal(entry, hit_points_of(*fight.session, own ? caster_name : friend_name),
                     (own ? caster_hit_points : friend_hit_points) + amount(entry, fight.rolled),
                     "Hit Points once healed");
    };
}

// The effects some spells are cast against, by the rules' numbers.
constexpr int blessed = 1, detecting = 5, enlarged = 12, helpless = 31, blind = 33, diseased = 34,
              cursed = 36, stronger = 38, hastened = 39, slowed = 42, poisoned = 55;

// Takes the condition from the one it is cast on; where the table rolls a save
// against it, only when that is failed.
Check lifts(int condition)
{
    return [condition](const Entry &entry)
    {
        const auto target = aimed_at(entry);
        for (const auto saves : {Saves::failed, Saves::made})
        {
            auto scene = scene_of(entry, saves);
            // Of the first level, so that a caster of the twelfth is sure
            // to dispel it.
            auto &bearer = target == foe_name ? scene.foe : scene.companion;
            bearer.effects.assign(1, {condition, 200, 1, false});
            const auto fight = cast_in(scene, entry, target);
            const bool kept = saves == Saves::made && entry.fact(save_result) == save_negates;
            expect(entry, has_effect(*fight.session, target, condition) == kept,
                   (kept ? "a save keeps condition " : "takes condition ") +
                       std::to_string(condition));
        }
    };
}

// One whose failed save takes it out of the fight, told by the words its
// state keeps, and who a save leaves alone.
Check slays(std::string_view description, Amount saved_harm = nullptr)
{
    return [description, saved_harm](const Entry &entry)
    {
        const auto fallen = cast_in(scene_of(entry, Saves::failed), entry, foe_name);
        const auto view = view_of(*fallen.session, foe_name);
        expect(entry, view.hit_points == 0 && (view.dead || !description.empty()),
               "takes its victim out of the fight");
        expect(entry, view.persistent.description == description,
               "leaves its victim \"" + view.persistent.description + "\"");
        const auto standing = cast_in(scene_of(entry, Saves::made), entry, foe_name);
        const bool rolls_a_save = entry.fact(save_result) != 0 || saved_harm;
        if (rolls_a_save)
        {
            expect_equal(entry, hit_points_of(*standing.session, foe_name),
                         foe_hit_points - (saved_harm ? saved_harm(entry, standing.rolled) : 0),
                         "Hit Points of one that saves");
        }
    };
}

// What the entry can be seen to change: everyone's numbers and places.
std::vector<std::string> all_there_is(const rules::CombatSession &session)
{
    std::vector<std::string> state;
    for (const auto name : {caster_name, friend_name, foe_name, watcher_name})
    {
        const auto view = view_of(session, name);
        auto numbers = numbers_of(session, name);
        numbers.spells.clear();
        numbers.items.clear();
        state.push_back(std::to_string(view.hit_points) + " at " + std::to_string(view.cell.x) +
                        "," + std::to_string(view.cell.y) + ": " + numbers.encode());
    }
    return state;
}

// Its procedure is empty in this game: it is spent and nothing changes.
void does_nothing(const Entry &entry)
{
    expect(entry, original::empty_spell(entry.number, entry.game),
           "is known to do nothing in this game");
    for (const bool outdoors : {false, true})
    {
        auto scene = scene_of(entry, Saves::failed);
        scene.outdoors = outdoors;
        auto fight = fight_of(entry.game, scene);
        until_turn_of(*fight.session, caster_name);
        if (!cast_command(*fight.session, entry))
        {
            expect(entry, entry.known->when == in_camp_only, "is refused in a fight");
            return;
        }
        const auto before = all_there_is(*fight.session);
        cast(fight, entry, aimed_at(entry));
        expect(entry, all_there_is(*fight.session) == before, "changes nothing");
    }
}

// A spell or power for the camp alone, whose case is with the camp's: a fight
// does not offer it.
void waits_for_the_camp(const Entry &entry)
{
    expect(entry, entry.fact(when_cast) == in_camp_only, "is for the camp by its table");
}

// ---------------------------------------------------------------------------
// The spells and powers with a check of their own, in a fight
// ---------------------------------------------------------------------------

void foe_far_away(Scene &scene)
{
    scene.foe_at = far_cell;
}

// Magic in its foe, for Secret's Feeblemind takes no one else.
void foe_a_mage(Scene &scene)
{
    scene.foe.class_levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 5;
}

void foe_a_snake(Scene &scene)
{
    scene.foe.creature_type = 14;
    scene.foe.traits = original::trait::snake;
    scene.foe.hit_points = scene.foe.max_hit_points = 10;
}

// Ice, blades and the like at the level cast.
int level_in_d6(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    return sum_of(rolled, entry.level, 6);
}

template <int Count, int Sides, int Plus>
int dice_plus(const Entry &, const std::vector<RolledDie> &rolled)
{
    return sum_of(rolled, Count, Sides) + Plus;
}

template <int Count, int Sides, int Plus>
int dice_plus_level(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    return sum_of(rolled, Count, Sides) + Plus + entry.level;
}

int the_level(const Entry &entry, const std::vector<RolledDie> &)
{
    return entry.level;
}

template <int Minutes> int fixed_minutes(const Entry &, const std::vector<RolledDie> &)
{
    return Minutes;
}

// Pool of Radiance halves the level before it counts the missiles; the later
// games give the next at each odd level (magic.pas, SpellMagicMissile).
int magic_missiles(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    const int missiles = entry.in(pool) ? entry.level / 2 : (entry.level + 1) / 2;
    return sum_of(rolled, missiles, 4) + missiles;
}

// 2d3+1 missiles, of a d6 each (SpellNecklaceOfMissiles).
int necklace_of_missiles(const Entry &, const std::vector<RolledDie> &rolled)
{
    const auto d3 = std::ranges::find(rolled, 3, &RolledDie::sides);
    check(d3 != rolled.end(), "The necklace rolls a d3");
    return sum_of(rolled, 2 * d3->result + 1, 6);
}

int cone_of_cold(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    return sum_of(rolled, entry.level, 4) + entry.level;
}

int delayed_blast(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    return sum_of(rolled, entry.level, 6) + entry.level;
}

int all_but_1d4_of_the_friend(const Entry &, const std::vector<RolledDie> &rolled)
{
    return most_hit_points - friend_hit_points - sum_of(rolled, 1, 4);
}

// Secret's Barkskin runs its Heal, on the druid itself (its magic.pas).
int all_but_1d4_of_the_caster(const Entry &, const std::vector<RolledDie> &rolled)
{
    return most_hit_points - caster_hit_points - sum_of(rolled, 1, 4);
}

// Harm leaves its target 1d4 Hit Points, with no save, and a disease outside
// Death Knights (SpellHarm).
void harm(const Entry &entry)
{
    const auto fight = cast_in(scene_of(entry, Saves::made), entry, foe_name);
    expect_equal(entry, hit_points_of(*fight.session, foe_name), sum_of(fight.rolled, 1, 4),
                 "Hit Points left");
    expect(entry, has_effect(*fight.session, foe_name, diseased) == !entry.in(death_knights),
           "the disease it brings, or in Death Knights none");
}

// Enlarge by the caster's level (SpellEnlarge): 18/00 in Pool of Radiance, 22
// after it and 23 in Secret at the twelfth, and nothing for one as strong.
void enlarge(const Entry &entry)
{
    const int strength = entry.in(pool) ? 18 : entry.in(secret) ? 23 : 22;
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, friend_name);
    const auto friend_now = numbers_of(*fight.session, friend_name);
    expect_equal(entry, friend_now.strength, strength, "Strength once enlarged");
    expect_equal(entry, friend_now.exceptional_strength, entry.in(pool) ? 100 : 0,
                 "exceptional Strength");
    const auto laid = effect_on(*fight.session, friend_name, enlarged);
    expect(entry, laid && laid->minutes == entry.lasting(), "lasts its table's minutes");
    if (entry.in(pool))
    {
        return;
    }
    auto mighty = scene_of(entry, Saves::failed);
    mighty.companion.strength = mighty.companion.natural_strength = 24;
    const auto unmoved = cast_in(mighty, entry, friend_name);
    expect(entry, !has_effect(*unmoved.session, friend_name, enlarged),
           "leaves one it cannot make stronger alone");
}

// A cloud on its square, marked on its caster for the table's minutes. The
// stinking one costs those that fail their save 1d4+1 rounds, and its save
// leaves them coughing (SpellStinkingCloud); the deadly one kills the weak
// with no save (SpellCloudkill).
void cloud(const Entry &entry)
{
    constexpr int stinking_cloud = 34, laid_stinking = 40, laid_deadly = 291, coughing = 30;
    const bool stinking = entry.number == stinking_cloud;
    for (const auto saves : {Saves::failed, Saves::made})
    {
        const auto fight = cast_in(scene_of(entry, saves), entry, foe_name);
        const auto &session = *fight.session;
        const auto laid = effect_on(session, caster_name, stinking ? laid_stinking : laid_deadly);
        expect(entry, laid && laid->minutes == entry.lasting(), "lies its table's minutes");
        if (stinking)
        {
            const int code = saves == Saves::failed ? helpless : coughing;
            expect(entry, has_effect(session, foe_name, code),
                   "leaves the foe with effect " + std::to_string(code));
        }
        else
        {
            expect(entry, view_of(session, foe_name).dead, "kills one of the first level");
        }
    }
}

// Images of the caster, 1d4 of them (SpellMirrorImage): Pool of Radiance's
// strength is their number, and the later games pack it above the level.
void mirror_image(const Entry &entry)
{
    constexpr int mirrored = 28;
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, caster_name);
    const auto laid = effect_on(*fight.session, caster_name, mirrored);
    expect(entry, laid && laid->minutes == entry.lasting(), "lasts its table's minutes");
    const int images = sum_of(fight.rolled, 1, 4);
    const int packing = entry.in(later_engine) ? 32 : 16;
    expect_equal(entry, laid->strength, entry.in(pool) ? images : images * packing + entry.level,
                 "the images it packs");
}

// Raises the slain for the caster (SpellAnimateDead).
void animate_dead(const Entry &entry)
{
    auto scene = scene_of(entry, Saves::failed);
    scene.caster.initiative_bonus = 0;
    scene.companion.initiative_bonus = 10;
    scene.companion.thac0 = sure_to_hit;
    scene.companion.attacks[0] = {2, 1, 1, 50};
    scene.foe = creature(10, fails_saves);
    scene.foe.level = 0;
    scene.foe_at = {4, 4};
    auto fight = fight_of(entry.game, scene);
    auto &session = *fight.session;
    until_turn_of(session, friend_name);
    const auto foe = view_of(session, foe_name).id;
    const auto blow = offered(session,
                              [foe](const rules::Command &command)
                              {
                                  return command.verb == "melee" && command.target == foe;
                              });
    check(blow && session.submit(*blow), "The friend strikes");
    check(view_of(session, foe_name).dead, "The foe is slain");
    cast(fight, entry, foe_name);
    const auto risen = view_of(session, foe_name);
    expect(entry, !risen.dead && risen.side == Side::party && risen.hit_points == 10,
           "raises the slain whole, for the caster's side");
}

// The potion of speed hastens for 5d4 rounds, or only ends a Slow
// (SpellPotionOfSpeed).
void potion_of_speed(const Entry &entry)
{
    lays({.effect = hastened, .lasts = dice_plus<5, 4, 0>})(entry);
    auto scene = scene_of(entry, Saves::failed);
    scene.caster.effects.assign(1, {slowed, 100, 5, false});
    const auto fight = cast_in(scene, entry, caster_name);
    expect(entry,
           !has_effect(*fight.session, caster_name, slowed) &&
               !has_effect(*fight.session, caster_name, hastened),
           "only cures one that is slowed");
}

// Strength 21 for 1d4 x 10 + 40 minutes (SpellPotionOfGiantStrength); Dark
// Queen's gives a frost giant's (its effect 113).
void potion_of_giant_strength(const Entry &entry)
{
    constexpr int frost_strength = 113;
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, caster_name);
    const auto laid =
        effect_on(*fight.session, caster_name, entry.in(dark_queen) ? frost_strength : stronger);
    expect(entry, laid && laid->minutes == 10 * sum_of(fight.rolled, 1, 4) + 40,
           "lasts 1d4 x 10 + 40 minutes");
    expect_equal(entry, numbers_of(*fight.session, caster_name).strength, 21, "Strength");
}

int ten_times_2d10(const Entry &, const std::vector<RolledDie> &rolled)
{
    return 10 * sum_of(rolled, 2, 10);
}

// The mark of the javelin takes 1d6+20 and what stands beyond it 20; from
// Pools of Darkness on, 20 alike (SpellJavelinOfLightning).
int javelin_of_lightning(const Entry &entry, const std::vector<RolledDie> &rolled)
{
    return entry.in(later_engine) ? 20 : sum_of(rolled, 1, 6) + 20;
}

// Mishakal's clerics harm for 2 more in Champions (its magic.pas,
// SpellCauseSeriousWounds), and nobody's do in the other games.
void cause_serious_wounds(const Entry &entry)
{
    harms(dice_plus<2, 8, 1>)(entry);
    if (!entry.in(champions | death_knights | dark_queen))
    {
        return;
    }
    constexpr int majere = 2, mishakal = 4;
    for (const int deity : {majere, mishakal})
    {
        auto cleric = camper_of(entry);
        cleric.sheet.original->deity = deity;
        const auto module = original::rules_module({{}, {}, entry.game});
        const auto record = module->character_profile(cleric.sheet, {}).record;
        auto fight = fight_of(entry.game, scene_of(entry, Saves::failed),
                              [&record](rules::Encounter &encounter)
                              {
                                  encounter.participants.front().character_record = record;
                              });
        cast(fight, entry, foe_name);
        expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name),
                     sum_of(fight.rolled, 2, 8) + 1 +
                         (entry.in(champions) && deity == mishakal ? 2 : 0),
                     "harm by a cleric of god " + std::to_string(deity));
    }
}

// Poison kills one that fails its save, and leaves it poisoned (SpellPoison).
void poison(const Entry &entry)
{
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, foe_name);
    expect(entry,
           view_of(*fight.session, foe_name).dead && has_effect(*fight.session, foe_name, poisoned),
           "kills by poison");
    const auto saved = cast_in(scene_of(entry, Saves::made), entry, foe_name);
    expect_equal(entry, hit_points_of(*saved.session, foe_name), foe_hit_points,
                 "Hit Points of one that saves");
}

// Dispel Evil wards its caster twice over (SpellDispelEvil).
void dispel_evil(const Entry &entry)
{
    constexpr int wards = 204, sends_away = 345;
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, caster_name);
    for (const int code : {wards, sends_away})
    {
        const auto laid = effect_on(*fight.session, caster_name, code);
        expect(entry, laid && laid->minutes == entry.lasting(),
               "lays effect " + std::to_string(code) + " for its table's minutes");
    }
}

// Entangle holds only out of doors (SpellEntangle).
void entangle(const Entry &entry)
{
    constexpr int entangled = 336;
    for (const bool outdoors : {false, true})
    {
        auto scene = scene_of(entry, Saves::failed);
        scene.outdoors = outdoors;
        const auto fight = cast_in(scene, entry, foe_name);
        expect(entry, has_effect(*fight.session, foe_name, entangled) == outdoors,
               outdoors ? "holds out of doors" : "does nothing in a dungeon");
    }
    auto wary = scene_of(entry, Saves::made);
    wary.outdoors = true;
    const auto fight = cast_in(wary, entry, foe_name);
    expect(entry, !has_effect(*fight.session, foe_name, entangled), "a save escapes it");
}

// Dimension Door takes its caster to the square aimed at (SpellDimensionDoor).
void dimension_door(const Entry &entry)
{
    auto fight = fight_of(entry.game, scene_of(entry, Saves::failed));
    auto &session = *fight.session;
    until_turn_of(session, caster_name);
    check(session.submit(cast_command(session, entry).value()), "The spell is cast");
    std::optional<rules::Command> aim;
    for (unsigned step = 0; step < 12 && !aim; ++step)
    {
        aim = offered(session,
                      [](const rules::Command &command)
                      {
                          return command.verb == "aim" && command.destination == landing_cell;
                      });
        if (!aim)
        {
            end_turn(session);
        }
    }
    check(aim && session.submit(*aim), "The spell is aimed at a square");
    expect(entry, view_of(session, caster_name).cell == landing_cell,
           "puts its caster on the square aimed at");
}

// Fire Shield is hot or cold, its caster's choice: two effects each
// (SpellFireShield).
void fire_shield(const Entry &entry)
{
    static constexpr std::array<std::array<int, 2>, 2> shields{{{250, 343}, {254, 343}}};
    for (std::size_t choice = 0; choice < shields.size(); ++choice)
    {
        auto fight = fight_of(entry.game, scene_of(entry, Saves::failed));
        auto &session = *fight.session;
        until_turn_of(session, caster_name);
        check(session.submit(cast_command(session, entry).value()), "The spell is cast");
        std::vector<rules::Command> flames;
        for (unsigned step = 0; step < 12 && flames.empty(); ++step)
        {
            for (const auto &command : session.legal_commands())
            {
                if (command.verb == "flames")
                {
                    flames.push_back(command);
                }
            }
            if (flames.empty())
            {
                end_turn(session);
            }
        }
        check(flames.size() == shields.size() && session.submit(flames[choice]),
              "The flames are chosen");
        for (const int code : shields[choice])
        {
            const auto laid = effect_on(session, caster_name, code);
            expect(entry, laid && laid->minutes == entry.lasting(),
                   "lays effect " + std::to_string(code) + " for its table's minutes");
        }
    }
}

// Fumble costs one that fails its save its turns, and slows one that makes it
// (SpellFumble).
void fumble(const Entry &entry)
{
    constexpr int fumbling = 506;
    const int failed = entry.in(dark_queen) ? fumbling : helpless;
    for (const auto saves : {Saves::failed, Saves::made})
    {
        const auto fight = cast_in(scene_of(entry, saves), entry, foe_name);
        const auto laid =
            effect_on(*fight.session, foe_name, saves == Saves::failed ? failed : slowed);
        expect(entry, laid && laid->minutes == entry.lasting(),
               saves == Saves::failed ? "costs the turns of one that fails its save"
                                      : "slows one that makes it");
    }
}

// Youth takes 1d4+1 years from its user, never below 18 (SpellYouth).
void youth(const Entry &entry)
{
    for (const int years : {40, 18})
    {
        auto scene = scene_of(entry, Saves::failed);
        scene.caster.effects.assign(1, {original::age_in_years, 0, years, false});
        const auto fight = cast_in(scene, entry, caster_name);
        const int now =
            effect_on(*fight.session, caster_name, original::age_in_years).value().strength;
        expect_equal(entry, now, std::max(years - sum_of(fight.rolled, 1, 4) - 1, 18),
                     "its user's age");
    }
}

// Blades about the square, each entrance 8d8 for one that fails its save
// (SpellBladeBarrier).
void blade_barrier(const Entry &entry)
{
    constexpr int laid_blades = 604;
    for (const auto saves : {Saves::failed, Saves::made})
    {
        const auto fight = cast_in(scene_of(entry, saves), entry, foe_name);
        const auto laid = effect_on(*fight.session, caster_name, laid_blades);
        expect(entry, laid && laid->minutes == entry.lasting(), "whirls its table's minutes");
        expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name),
                     saves == Saves::failed ? sum_of(fight.rolled, 8, 8) : 0, "harm to the foe");
    }
}

// Energy Drain takes a level and its share of the Hit Points, with no save;
// one of a single level dies (SpellEnergyDrain).
void energy_drain(const Entry &entry)
{
    auto scene = scene_of(entry, Saves::made);
    const auto weak = cast_in(scene, entry, foe_name);
    expect(entry, hit_points_of(*weak.session, foe_name) == 0, "takes the last level");
    scene.foe.level = 3;
    const auto strong = cast_in(scene, entry, foe_name);
    expect_equal(entry, numbers_of(*strong.session, foe_name).level, 2, "levels left");
    expect(entry, hit_points_of(*strong.session, foe_name) < foe_hit_points,
           "takes Hit Points with the level");
}

// Protection from Fire is the druid's own on a ranger, and Resist Fire without
// end on anyone else (SpellProtectionFromFire).
void protection_from_fire(const Entry &entry)
{
    constexpr int resist_fire = 20, druids_ward = 519;
    for (const bool ranger : {false, true})
    {
        auto scene = scene_of(entry, Saves::failed);
        scene.companion.class_levels[static_cast<std::size_t>(ClassSlot::ranger)] = ranger ? 5 : 0;
        const auto fight = cast_in(scene, entry, friend_name);
        const auto laid =
            effect_on(*fight.session, friend_name, ranger ? druids_ward : resist_fire);
        expect(entry, laid && laid->minutes == 0, "protects without end");
    }
}

// The death spell kills the weak with no save, and never the unliving
// (SpellDeathSpell).
void death_spell(const Entry &entry)
{
    auto scene = scene_of(entry, Saves::made);
    const auto living = cast_in(scene, entry, foe_name);
    expect(entry, view_of(*living.session, foe_name).dead, "kills one of the first level");
    scene.foe.traits |= original::trait::unliving | original::trait::immune_to_death_magic;
    const auto unliving = cast_in(scene, entry, foe_name);
    expect_equal(entry, hit_points_of(*unliving.session, foe_name), foe_hit_points,
                 "Hit Points of the unliving");
}

// A friend turned to stone in the fight stands again with 1 Hit Point
// (SpellStoneToFlesh).
void stone_to_flesh(const Entry &entry)
{
    constexpr int flesh_to_stone = 314;
    auto scene = scene_of(entry, Saves::failed);
    scene.caster.spells.push_back(flesh_to_stone);
    auto fight = fight_of(entry.game, scene);
    auto stoning = entry;
    stoning.number = flesh_to_stone;
    cast(fight, stoning, friend_name);
    check(view_of(*fight.session, friend_name).persistent.description ==
              original::stoned_description,
          "The friend is turned to stone");
    cast(fight, entry, friend_name);
    expect_equal(entry, hit_points_of(*fight.session, friend_name), 1,
                 "Hit Points of a statue made flesh");
}

// Power Word Stun lasts by the Hit Points of its victim, with no save: 4d4
// rounds to 30, 2d4 to 60, 1d4 to 90 and none above (SpellPowerWordStun).
void power_word_stun(const Entry &entry)
{
    struct Stun
    {
        int hit_points, dice;
    };

    static constexpr std::array<Stun, 7> stuns{
        {{30, 4}, {31, 2}, {60, 2}, {61, 1}, {90, 1}, {91, 0}, {foe_hit_points, 0}}};
    for (const auto &stun : stuns)
    {
        auto scene = scene_of(entry, Saves::made);
        scene.foe.hit_points = stun.hit_points;
        const auto fight = cast_in(scene, entry, foe_name);
        const auto laid = effect_on(*fight.session, foe_name, entry.effect());
        const auto to = " one of " + std::to_string(stun.hit_points) + " Hit Points";
        expect(entry, laid.has_value() == (stun.dice > 0), "stuns" + to + ", or not");
        if (laid)
        {
            expect_equal(entry, laid->minutes, sum_of(fight.rolled, stun.dice, 4),
                         "the rounds it stuns" + to);
        }
    }
}

// Power Word Blind blinds up to 100 Hit Points' worth with no save
// (SpellPowerWordBlind).
void power_word_blind(const Entry &entry)
{
    for (const int hit_points : {50, foe_hit_points})
    {
        auto scene = scene_of(entry, Saves::made);
        scene.foe_at = far_cell;
        scene.foe.hit_points = scene.foe.max_hit_points = hit_points;
        const auto fight = cast_in(scene, entry, foe_name);
        expect(entry, has_effect(*fight.session, foe_name, blind) == (hit_points != foe_hit_points),
               "blinds one of 50 Hit Points and none of 300");
    }
}

// Power Word Kill slays one of up to 60 Hit Points with no save
// (SpellPowerWordKill).
void power_word_kill(const Entry &entry)
{
    for (const int hit_points : {60, 61})
    {
        auto scene = scene_of(entry, Saves::made);
        scene.foe.hit_points = scene.foe.max_hit_points = hit_points;
        const auto fight = cast_in(scene, entry, foe_name);
        expect(entry, view_of(*fight.session, foe_name).dead == (hit_points == 60),
               "slays one of 60 Hit Points and none of 61");
    }
}

// Four meteors burst for 10d4 each, a save halving each (SpellMeteorSwarm).
void meteor_swarm(const Entry &entry)
{
    constexpr int meteors = 4, dice = 10;
    for (const auto saves : {Saves::failed, Saves::made})
    {
        auto scene = scene_of(entry, saves);
        scene.foe_at = {6, 3};
        const auto fight = cast_in(scene, entry, foe_name);
        int harm = 0;
        for (int meteor = 0; meteor < meteors; ++meteor)
        {
            const int burst = sum_of(fight.rolled, dice, 4, meteor * dice);
            // A natural 1 fails whatever the save needs.
            const bool saved = saves == Saves::made && sum_of(fight.rolled, 1, 20, meteor) != 1;
            harm += saved ? burst / 2 : burst;
        }
        expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name), harm,
                     "harm of the four bursts");
    }
}

// Monster Summoning brings a waiting creature in on its caster's side
// (SpellMonsterSummoning).
void monster_summoning(const Entry &entry)
{
    auto fight =
        fight_of(entry.game, scene_of(entry, Saves::failed),
                 [](rules::Encounter &encounter)
                 {
                     auto reserve = encounter.participants.back();
                     reserve.id = 9;
                     reserve.name = "Reserve";
                     reserve.summoning_reserve = true;
                     encounter.participants.push_back(reserve);
                     encounter.summoning_ground.assign(encounter.battlefield.terrain.size(), true);
                 });
    check(view_of(*fight.session, "Reserve").status == "waiting", "The reserve waits");
    cast(fight, entry, caster_name);
    const auto summoned = view_of(*fight.session, "Reserve");
    expect(entry, summoned.status != "waiting" && summoned.side == Side::party,
           "brings the reserve in on its caster's side");
}

// Snake Charm holds snakes of no more Hit Points than its caster's
// (SpellSnakeCharm).
void snake_charm(const Entry &entry)
{
    constexpr int snake_charmed = 51;
    for (const bool snake : {false, true})
    {
        auto scene = scene_of(entry, Saves::made);
        if (snake)
        {
            foe_a_snake(scene);
        }
        const auto fight = cast_in(scene, entry, foe_name);
        const auto laid = effect_on(*fight.session, foe_name, snake_charmed);
        expect(entry, laid.has_value() == snake, "charms a snake and nothing else");
        expect(entry, !laid || laid->minutes == entry.lasting(), "lasts its table's minutes");
    }
}

// Blast is Defoliation's: 6d6 to a plant whatever its saves, and nothing to
// anything else (magic.pas, SpellConeBlast).
void blast(const Entry &entry)
{
    for (const auto saves : {Saves::failed, Saves::made})
    {
        auto scene = scene_of(entry, saves);
        scene.foe.creature_type = 18;
        const auto fight = cast_in(scene, entry, foe_name);
        expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name),
                     sum_of(fight.rolled, 6, 6), "harm to a plant");
    }
    const auto fight = cast_in(scene_of(entry, Saves::failed), entry, foe_name);
    expect_equal(entry, hit_points_of(*fight.session, foe_name), foe_hit_points,
                 "Hit Points of one that is no plant");
}

// The ointment cures poison, else disease, else heals 1d4+8
// (SpellKeoghtumsOintment).
void keoghtums_ointment(const Entry &entry)
{
    heals(dice_plus<1, 4, 8>)(entry);
    for (const int condition : {poisoned, diseased})
    {
        auto scene = scene_of(entry, Saves::failed);
        scene.companion.effects.assign(1, {condition, 0, 5, false});
        const auto fight = cast_in(scene, entry, friend_name);
        expect(entry,
               !has_effect(*fight.session, friend_name, condition) &&
                   hit_points_of(*fight.session, friend_name) == friend_hit_points,
               "cures condition " + std::to_string(condition) + " and heals nothing");
    }
}

// Slow Poison holds poison back for an hour a level (SpellSlowPoison).
void slow_poison(const Entry &entry)
{
    constexpr int slow_poison_tick = 15, slow_poison_end = 22;
    auto scene = scene_of(entry, Saves::failed);
    scene.companion.effects.assign(1, {poisoned, 0, 5, false});
    const auto fight = cast_in(scene, entry, friend_name);
    const auto laid = effect_on(*fight.session, friend_name, slow_poison_end);
    const auto tick = effect_on(*fight.session, friend_name, slow_poison_tick);
    expect(entry,
           (laid && laid->minutes == 60 * entry.level) ||
               (tick && tick->minutes == 60 * entry.level),
           "holds the poison back for an hour a level");
}

// One whose levels are all its own gains nothing; the drained are restored in
// original_spell_efficacy_tests.cpp (restoration_in_a_fight_gives_a_level_back)
// and, from the camp, below.
void restoration_in_a_fight(const Entry &entry)
{
    auto fight = fight_of(entry.game, scene_of(entry, Saves::failed));
    until_turn_of(*fight.session, caster_name);
    const auto before = all_there_is(*fight.session);
    cast(fight, entry, friend_name);
    expect(entry, all_there_is(*fight.session) == before, "gives nothing to one never drained");
}

// Pool of Radiance's last two powers do nothing in a fight: one is unused and
// the other is a book, read at leisure.
void has_no_use_in_a_fight(const Entry &entry)
{
    auto fight = fight_of(entry.game, scene_of(entry, Saves::failed));
    until_turn_of(*fight.session, caster_name);
    expect(entry, !cast_command(*fight.session, entry), "is not offered in a fight");
}

// The strike takes 1d6+9 with no attack roll and no save (power_strike).
void power_strike(const Entry &entry)
{
    for (const auto saves : {Saves::failed, Saves::made})
    {
        auto scene = scene_of(entry, saves);
        scene.caster.thac0 = sure_to_miss;
        const auto fight = cast_in(scene, entry, foe_name);
        expect_equal(entry, foe_hit_points - hit_points_of(*fight.session, foe_name),
                     sum_of(fight.rolled, 1, 6) + 9, "harm of the strike");
    }
}

// The gaze turns one that fails its save to stone, one that reflects it its
// user, and never one proof against gazes (power_stone_gaze).
void stone_gaze(const Entry &entry)
{
    constexpr int reflects = 72, gaze_proof = 126, iron_golem = 79;
    const auto stoned = [&entry](const Scene &scene, std::string_view name)
    {
        const auto fight = cast_in(scene, entry, foe_name);
        return view_of(*fight.session, name).persistent.description == original::stoned_description;
    };
    expect(entry, stoned(scene_of(entry, Saves::failed), foe_name), "turns its target to stone");
    expect(entry, !stoned(scene_of(entry, Saves::made), foe_name), "a save avoids it");
    auto mirrored = scene_of(entry, Saves::failed);
    mirrored.foe.effects.assign(1, {original::canonical_effect(reflects, entry.game), 0, 0, false});
    expect(entry, stoned(mirrored, caster_name) && !stoned(mirrored, foe_name),
           "turns on its user when reflected");
    for (const int code : {gaze_proof, iron_golem})
    {
        auto proof = scene_of(entry, Saves::failed);
        proof.foe.effects.assign(1, {original::canonical_effect(code, entry.game), 0, 0, false});
        expect(entry, !stoned(proof, foe_name), "spares one with effect " + std::to_string(code));
    }
}

struct Case
{
    // The rules' numbers it covers, in these games.
    std::vector<int> numbers;
    unsigned games{};
    Check check;
};

// The first case that covers an entry is the one it gets: a game's own way
// with a spell stands before the others'.
const std::vector<Case> &fight_cases()
{
    static const std::vector<Case> cases{
        // Empty procedures (empty_spell). Champions' camp spells among them are
        // refused in fights.
        {{36, 56, 171, 172, 173, 174, 175, 176, 178, 179, 180, 190, 191, 192, 193, 198},
         champions,
         does_nothing},
        {{178, 301, 302, 303, 304, 305, 306, 307, 308, 309}, secret, does_nothing},
        {{27}, death_knights, does_nothing},
        // For the camp alone.
        {{26}, every_game & ~(pool | curse | gateway), waits_for_the_camp},
        {{35}, every_game & ~gateway, waits_for_the_camp},
        {{14, 18, 22, 31, 39, 167, 175, 302, 305, 306, 307}, every_game, waits_for_the_camp},
        // Harm.
        {{4}, every_game, harms(dice_plus<1, 8, 0>)},
        {{9, 507}, every_game, harms(the_level)},
        {{15}, every_game, harms(magic_missiles)},
        {{20}, every_game, harms(dice_plus_level<1, 8, 0>)},
        {{47, 51}, every_game, harms(level_in_d6)},
        {{60}, every_game, harms(javelin_of_lightning)},
        {{64}, every_game, harms(necklace_of_missiles)},
        {{65}, every_game, harms(dice_plus<2, 4, 2>)},
        {{166}, every_game, cause_serious_wounds},
        {{172}, every_game, harms(dice_plus<3, 8, 3>)},
        {{174}, every_game, harms(dice_plus<6, 8, 0>)},
        {{187}, every_game, harms(dice_plus<3, 10, 0>)},
        {{192}, every_game, harms(cone_of_cold)},
        {{198}, every_game, blast},
        {{315}, every_game, harms(delayed_blast)},
        {{256}, every_game, harm},
        {{301}, every_game, blade_barrier},
        {{324}, every_game, meteor_swarm},
        {{508}, every_game, power_strike},
        // Death, stone and levels lost.
        {{168}, every_game, poison},
        {{176}, every_game, slays("", dice_plus<2, 8, 1>)},
        {{303}, every_game, energy_drain},
        {{304}, every_game, slays(original::gone_description)},
        {{310}, every_game, death_spell},
        {{311}, every_game, slays("")},
        {{314}, every_game, slays(original::stoned_description)},
        {{325}, every_game, power_word_kill},
        {{509}, every_game, stone_gaze},
        // Healing.
        {{3, 298}, every_game, heals(dice_plus<1, 8, 0>)},
        {{158}, every_game, heals(dice_plus<2, 8, 1>)},
        {{171}, every_game, heals(dice_plus<3, 8, 3>)},
        {{62, 199}, every_game, heals(dice_plus<2, 4, 2>)},
        {{58}, every_game, keoghtums_ointment},
        {{236}, every_game, heals(all_but_1d4_of_the_friend)},
        {{290}, secret, heals(all_but_1d4_of_the_caster)},
        // Conditions lifted.
        {{13}, every_game, lifts(enlarged)},
        {{26}, every_game, slow_poison},
        {{37}, every_game, lifts(blind)},
        {{41, 46}, every_game, lifts(blessed)},
        {{43, 189, 504}, every_game, lifts(cursed)},
        {{56}, every_game, restoration_in_a_fight},
        {{313}, every_game, stone_to_flesh},
        // Effects with a way of their own.
        {{1, 505, 316}, every_game, lays({.prepare = foe_far_away})},
        {{12}, every_game, enlarge},
        {{27}, every_game, snake_charm},
        {{32}, every_game, mirror_image},
        {{34, 191}, every_game, cloud},
        {{36, 190}, every_game, animate_dead},
        {{40},
         every_game,
         lays({.lasts =
                   [](const Entry &, const std::vector<RolledDie> &rolled)
               {
                   return 10 * sum_of(rolled, 1, 6);
               }})},
        {{57}, every_game, potion_of_speed},
        {{59}, every_game, potion_of_giant_strength},
        {{61}, every_game, lays({.lasts = dice_plus<5, 4, 0>})},
        {{63}, every_game, lays({.lasts = ten_times_2d10})},
        {{66, 67}, pool, has_no_use_in_a_fight},
        {{173}, every_game, dispel_evil},
        {{178}, every_game, entangle},
        {{183}, every_game, dimension_door},
        {{185}, every_game, fire_shield},
        {{186}, every_game, fumble},
        {{193}, every_game, lays({.effect = 268, .prepare = foe_a_mage})},
        {{201, 263}, every_game, youth},
        {{309}, every_game, protection_from_fire},
        {{317}, every_game, power_word_stun},
        {{321}, every_game, lays({.lasts = dice_plus<1, 4, 1>})},
        {{322}, every_game, lays({.lasts = fixed_minutes<1440>})},
        {{323}, every_game, power_word_blind},
        {{326}, every_game, monster_summoning},
        // The table's effect for the table's minutes, with the table's save.
        {{2,   5,   6,   7,   8,   10,  11,  16,  17,  19,  21,  23,  24,  25,
          28,  29,  30,  33,  35,  38,  42,  44,  45,  48,  49,  50,  52,  53,
          54,  55,  169, 170, 177, 179, 180, 181, 182, 184, 188, 194, 195, 196,
          197, 200, 290, 296, 308, 312, 318, 319, 320, 501, 502, 503, 506},
         every_game,
         lays()},
    };
    return cases;
}

const Case *case_of(const std::vector<Case> &cases, const Entry &entry)
{
    const auto found = std::ranges::find_if(
        cases,
        [&entry](const Case &one)
        {
            return entry.in(one.games) &&
                   std::ranges::find(one.numbers, entry.number) != one.numbers.end();
        });
    return found == cases.end() ? nullptr : &*found;
}

// ---------------------------------------------------------------------------
// The camps
// ---------------------------------------------------------------------------

// A fighter at half its Hit Points, to use items out of a fight.
Camper camper_of_a_fighter(GoldBoxGame game)
{
    Camper camper;
    camper.sheet.identity = original::identity(game);
    camper.sheet.name = "Aldo";
    for (const auto ability : rules::all_abilities)
    {
        camper.sheet.scores[ability] = 10;
    }
    camper.sheet.hit_points = most_hit_points;
    camper.state.hit_points = most_hit_points / 2;
    rules::CharacterSheet::Original numbers;
    numbers.race = static_cast<int>(original::Race::human);
    numbers.class_levels[static_cast<std::size_t>(ClassSlot::fighter)] = 1;
    numbers.thac0 = original::thac0(numbers.class_levels, game);
    numbers.saving_throws.fill(fails_saves);
    camper.sheet.original = numbers;
    return camper;
}

// The camp's actions that cast the entry: none, one, or Fire Shield's two.
std::vector<rules::CampAction> camp_actions_of(const Entry &entry, const Camper &user)
{
    const auto module = original::rules_module({{}, {}, entry.game});
    auto actions = module->camp_actions(user.sheet, user.state);
    const auto casts_it = "cast:" + original::spell_id(entry.number);
    std::erase_if(actions,
                  [&casts_it](const rules::CampAction &action)
                  {
                      return !action.id.starts_with(casts_it);
                  });
    return actions;
}

// Casts the entry in camp on the member, or on the party of its user and the
// member, and has spent it. Returns the dice rolled.
std::vector<RolledDie> cast_in_camp(const Entry &entry, Camper &user, Camper &member,
                                    std::size_t choice = 0)
{
    const auto module = original::rules_module({{}, {}, entry.game});
    const auto actions = camp_actions_of(entry, user);
    expect(entry, choice < actions.size(), "is offered in camp");
    constexpr std::uint64_t seed = 29;
    RandomState random{seed};
    std::vector<RolledDie> rolled;
    const DiceTally tally{rolled};
    if (actions[choice].whole_party)
    {
        std::vector<rules::CampTarget> party{{user.sheet, user.state},
                                             {member.sheet, member.state}};
        module->use_party_camp_action(user.sheet, user.state, party, actions[choice].id, random);
    }
    else
    {
        module->use_camp_action(user.sheet, user.state, member.sheet, member.state,
                                actions[choice].id, random);
    }
    expect(entry, camp_actions_of(entry, user).empty(), "is spent once cast in camp");
    return rolled;
}

// A mage of Krynn casts at a level more while the moon of its robe is full, as
// it is here (Champions' charhlp.pas, GetCasterLevel; the later games' too).
int camp_level(const Entry &entry)
{
    const bool moonlit = entry.in(champions | death_knights | dark_queen) &&
                         entry.known->caster_class == original::SpellClass::magic_user;
    return entry.level + (moonlit ? 1 : 0);
}

// Lays the table's effect for the table's minutes on its caster, the member or
// the whole party, by the table's camp target.
Check camp_lays(int effect = 0, int lasts = -1)
{
    return [effect, lasts](const Entry &entry)
    {
        auto user = camper_of(entry), member = camper_of(entry);
        cast_in_camp(entry, user, member);
        const int code = effect != 0 ? effect : entry.effect();
        const int expected =
            lasts >= 0 ? lasts
                       : entry.fact(minutes) + entry.fact(minutes_per_level) * camp_level(entry);
        const int target = entry.fact(camp_target);
        for (const auto &[camper, takes_it] :
             {std::pair{&user, target == camp_caster_only || target == camp_party},
              std::pair{&member, target != camp_caster_only}})
        {
            const auto laid = condition_of(*camper, entry.game, code);
            expect(entry, laid.has_value() == takes_it,
                   "lays effect " + std::to_string(code) + " in camp on whom its table says");
            expect(entry, !laid || laid->minutes == expected,
                   "the effect lasts its table's minutes from a camp");
        }
    };
}

// Takes the condition from the member it is cast on.
Check camp_lifts(int condition)
{
    return [condition](const Entry &entry)
    {
        auto user = camper_of(entry), member = camper_of(entry, {{condition, 200, 1, false}});
        cast_in_camp(entry, user, member);
        expect(entry, !condition_of(member, entry.game, condition),
               "takes condition " + std::to_string(condition) + " in camp");
    };
}

Check camp_heals(Amount amount)
{
    return [amount](const Entry &entry)
    {
        auto user = camper_of(entry), member = camper_of(entry);
        const auto rolled = cast_in_camp(entry, user, member);
        expect_equal(entry, member.state.hit_points, most_hit_points / 2 + amount(entry, rolled),
                     "Hit Points healed in camp");
    };
}

int all_but_1d4_of_half(const Entry &, const std::vector<RolledDie> &rolled)
{
    return most_hit_points / 2 - sum_of(rolled, 1, 4);
}

// Raises the dead with these Hit Points; one poison killed, when it is poison
// the spell takes away.
Check raises(int hit_points, int killed_by = 0)
{
    return [hit_points, killed_by](const Entry &entry)
    {
        auto user = camper_of(entry), member = camper_of(entry);
        if (killed_by != 0)
        {
            member = camper_of(entry, {{killed_by, 0, 0, false}});
        }
        member.state.dead = true;
        member.state.hit_points = 0;
        cast_in_camp(entry, user, member);
        expect(entry, !member.state.dead, "raises the dead");
        expect_equal(entry, member.state.hit_points, hit_points, "Hit Points of one raised");
        expect(entry, killed_by == 0 || !condition_of(member, entry.game, killed_by),
               "takes the poison away");
    };
}

// Marks a member whose levels were drained for the one it gives back; the
// campaign makes the level of it (original_creation_tests.cpp,
// restoration_gives_a_level_back). One never drained gets nothing.
void camp_restoration(const Entry &entry)
{
    constexpr auto cleric = static_cast<std::size_t>(ClassSlot::cleric);
    for (const bool drained : {false, true})
    {
        auto user = camper_of(entry), member = camper_of(entry);
        member.sheet.original->peak_class_levels[cleric] = cast_level + (drained ? 1 : 0);
        cast_in_camp(entry, user, member);
        expect(entry, condition_of(member, entry.game, original::restoring).has_value() == drained,
               "gives a level back to the drained alone");
    }
}

void camp_stone_to_flesh(const Entry &entry)
{
    auto user = camper_of(entry), member = camper_of(entry);
    member.state.hit_points = 0;
    member.state.description = original::stoned_description;
    cast_in_camp(entry, user, member);
    expect(entry, member.state.description.empty() && member.state.hit_points == 1,
           "makes a statue flesh in camp");
}

void camp_fire_shield(const Entry &entry)
{
    static constexpr std::array<int, 2> flames{250, 254};
    for (std::size_t choice = 0; choice < flames.size(); ++choice)
    {
        auto user = camper_of(entry), member = camper_of(entry);
        cast_in_camp(entry, user, member, choice);
        const auto laid = condition_of(user, entry.game, flames[choice]);
        expect(entry,
               laid && laid->minutes ==
                           entry.fact(minutes) + entry.fact(minutes_per_level) * camp_level(entry),
               "lays the flames chosen in camp");
    }
}

// Pool of Radiance's camp animates the party's dead (its magic.pas,
// SpellAnimateDead).
void camp_animate_dead(const Entry &entry)
{
    auto user = camper_of(entry), member = camper_of(entry);
    member.state.dead = true;
    member.state.hit_points = 0;
    cast_in_camp(entry, user, member);
    expect(entry, !member.state.dead && member.state.description == original::animated_description,
           "animates the party's dead");
}

// Detect Magic marks the party's magic items as a camp looks at them, which
// the campaign does (original_spell_efficacy_tests.cpp,
// detect_magic_in_camp_marks_magic_items); only the kit keeps its effect.
void camp_detect_magic(const Entry &entry)
{
    auto user = camper_of(entry), member = camper_of(entry);
    cast_in_camp(entry, user, member);
    const auto laid = condition_of(user, entry.game, detecting);
    expect(entry, laid.has_value() == entry.in(kit), "is kept on its caster in the kit alone");
    expect(entry, !laid || laid->minutes == entry.lasting(), "lasts its table's minutes");
}

// Its procedure is empty in this game: it is spent and the member is as before.
void camp_does_nothing(const Entry &entry)
{
    expect(entry, original::empty_spell(entry.number, entry.game),
           "is known to do nothing in this game");
    auto user = camper_of(entry), member = camper_of(entry);
    member.state.dead = entry.number == 175;
    const auto before = member.state;
    cast_in_camp(entry, user, member);
    expect(entry,
           member.state.dead == before.dead && member.state.hit_points == before.hit_points &&
               conditions_of(member, entry.game).empty() && conditions_of(user, entry.game).empty(),
           "changes nothing in camp");
}

// Slow Poison stands one killed by poison up again for an hour a level, the
// poison still in it (SpellSlowPoison).
void camp_slow_poison(const Entry &entry)
{
    auto user = camper_of(entry), member = camper_of(entry, {{poisoned, 0, 0, false}});
    member.state.dead = true;
    member.state.hit_points = 0;
    cast_in_camp(entry, user, member);
    expect(entry, !member.state.dead && member.state.hit_points == 1,
           "stands the poisoned up with 1 Hit Point");
    const auto conditions = conditions_of(member, entry.game);
    expect(entry,
           std::ranges::any_of(conditions,
                               [&entry](const Effect &effect)
                               {
                                   return effect.minutes == 60 * entry.level;
                               }),
           "holds the poison back for an hour a level");
}

const std::vector<Case> &camp_cases()
{
    static const std::vector<Case> cases{
        {{171, 175, 180}, champions, camp_does_nothing},
        {{5, 11, 177, 503}, every_game, camp_detect_magic},
        {{3, 298}, every_game, camp_heals(dice_plus<1, 8, 0>)},
        {{158}, every_game, camp_heals(dice_plus<2, 8, 1>)},
        {{171}, every_game, camp_heals(dice_plus<3, 8, 3>)},
        {{236}, every_game, camp_heals(all_but_1d4_of_half)},
        {{290}, secret, camp_heals(all_but_1d4_of_half)},
        {{13}, every_game, camp_lifts(enlarged)},
        {{37}, every_game, camp_lifts(blind)},
        {{39, 306}, every_game, camp_lifts(diseased)},
        {{41, 46}, every_game, camp_lifts(blessed)},
        {{43, 189, 504}, every_game, camp_lifts(cursed)},
        {{26}, every_game, camp_slow_poison},
        {{167, 307}, every_game, raises(1, poisoned)},
        {{175}, every_game, raises(1)},
        {{305}, every_game, raises(most_hit_points)},
        {{302}, every_game, camp_restoration},
        {{313}, every_game, camp_stone_to_flesh},
        {{185}, every_game, camp_fire_shield},
        {{36}, pool, camp_animate_dead},
        {{309}, every_game, camp_lays(519)},
        {{322}, every_game, camp_lays(0, 1440)},
        {{1,  6,  7,  8,  12, 14, 16, 17,  18,  19,  22,  24,  28,  29,  30,  32,  35,
          42, 45, 48, 50, 52, 53, 54, 169, 180, 188, 290, 312, 316, 318, 319, 501, 505},
         every_game,
         camp_lays()},
    };
    return cases;
}

// Whether a camp casts the entry, by its table: it must have a camp target and
// not be for fights only, which Pool of Radiance's camp does not ask.
bool belongs_in_camp(const Entry &entry)
{
    // A seventh-level spell that no cleric of these games is high enough to
    // learn; Pool of Radiance's camp reads it from a scroll.
    constexpr int early_restoration = 56;
    if (entry.number == early_restoration)
    {
        return false;
    }
    return entry.fact(camp_target) != 0 &&
           (entry.fact(when_cast) != in_fights_only || entry.in(pool));
}

// ---------------------------------------------------------------------------
// Items used out of a fight
// ---------------------------------------------------------------------------

// The key of an item of one charge that holds the entry's power; none when no
// stored number stands for it.
std::string item_holding(const Entry &entry)
{
    constexpr std::size_t type_at = 46, charges_at = 60, power_at = 61, record_bytes = 63;
    constexpr int plain_type = 47, highest_power = 127;
    for (int stored = 1; stored <= highest_power; ++stored)
    {
        if (original::canonical_item_power(stored, entry.game) != entry.number)
        {
            continue;
        }
        std::vector<std::uint8_t> raw(record_bytes);
        raw[type_at] = plain_type;
        raw[charges_at] = 1;
        raw[power_at] = static_cast<std::uint8_t>(stored);
        return por::original_item_key(por::decode_items(raw).value().front());
    }
    return {};
}

// The powers no camp can want: Pool of Radiance's row 66 is unused, and
// Secret's 301, 303 to 305 and Champions' 36 are empty, and no item of Curse or
// Gateway holds their Animate Dead.
bool does_nothing_in_camp(const Entry &entry)
{
    return original::empty_spell(entry.number, entry.game) ||
           (entry.in(pool) && entry.number == 66) ||
           (entry.in(curse | gateway) && (entry.number == 36 || entry.number == 190));
}

// Uses an item on its user in camp: the action it offers, or drinks it.
void use_in_camp(const rules::RulesModule &module, Camper &user, const std::string &item,
                 RandomState &random)
{
    const auto actions = module.scroll_actions(user.sheet, user.state, item);
    if (actions.empty())
    {
        module.drink_potion(user.sheet, user.state, item, random);
        return;
    }
    if (actions.front().whole_party)
    {
        std::vector<rules::CampTarget> party{{user.sheet, user.state}};
        (void)module.use_original_party_scroll(user.sheet, user.state, party, item,
                                               actions.front().id, random);
        return;
    }
    (void)module.use_original_scroll(user.sheet, user.state, user.sheet, user.state, item,
                                     actions.front().id, random);
}

// What a potion or scroll used in camp comes to: Hit Points, an effect or
// years, with the same dice as in a fight.
void drink_in_camp(const Entry &entry, const std::string &item)
{
    constexpr int start = most_hit_points / 2, years = 40, frost_strength = 113;
    auto user = camper_of_a_fighter(entry.game);
    user.sheet.original->age = years;
    const auto module = original::rules_module({{}, {}, entry.game});
    std::vector<RolledDie> rolled;
    constexpr std::uint64_t seed = 31;
    RandomState random{seed};
    {
        const DiceTally tally{rolled};
        use_in_camp(*module, user, item, random);
    }
    const auto lays_for = [&](int code, int lasts)
    {
        const auto laid = condition_of(user, entry.game, code);
        expect(entry, laid && laid->minutes == lasts,
               "lays effect " + std::to_string(code) + " in camp for " + std::to_string(lasts) +
                   " minutes");
    };
    switch (entry.number)
    {
    case 57:
        lays_for(hastened, sum_of(rolled, 5, 4));
        return;
    case 58:
        expect_equal(entry, user.state.hit_points, start + sum_of(rolled, 1, 4) + 8,
                     "Hit Points healed in camp");
        return;
    case 59:
        lays_for(entry.in(dark_queen) ? frost_strength : stronger, 10 * sum_of(rolled, 1, 4) + 40);
        return;
    case 62:
    case 199:
        expect_equal(entry, user.state.hit_points, start + sum_of(rolled, 2, 4) + 2,
                     "Hit Points healed in camp");
        return;
    case 63:
        lays_for(entry.effect(), 10 * (sum_of(rolled, 1, 10) + 10));
        return;
    case 67:
        lays_for(entry.effect(), 1440);
        return;
    case 195:
    case 196:
    case 197:
        lays_for(entry.effect(), entry.lasting());
        return;
    case 201:
    case 263:
        expect_equal(entry, condition_of(user, entry.game, original::age_in_years).value().strength,
                     years - sum_of(rolled, 1, 4) - 1, "its user's age after a camp");
        return;
    default:
        expect(entry, false, "has no case for its use in camp");
    }
}

// Whether a camp lets an item of the entry's power be used, as its table says,
// and what that does. True when it was used.
bool used_from_an_item_in_camp(const Entry &entry)
{
    const auto item = item_holding(entry);
    if (!entry.from_item() || item.empty())
    {
        return false;
    }
    const bool belongs = entry.fact(camp_target) != 0 && !does_nothing_in_camp(entry);
    const auto module = original::rules_module({{}, {}, entry.game});
    const bool usable = module->usable_outside_combat(item);
    expect(entry, usable == belongs,
           usable ? "is not used from an item in camp" : "is used from an item in camp");
    if (usable)
    {
        drink_in_camp(entry, item);
    }
    return usable;
}

// ---------------------------------------------------------------------------
// The catalog and its tables
// ---------------------------------------------------------------------------

// A field the rules have otherwise than the game's table, and why that changes
// nothing in play.
struct Difference
{
    unsigned games{};
    std::vector<int> numbers;
    std::vector<Field> fields;
    std::string_view why;
};

const std::vector<Difference> &known_differences()
{
    static const std::vector<Difference> differences{
        {champions, {36}, {}, "its procedure is empty"},
        {secret,
         {301, 302, 303, 304, 305, 306, 307, 308, 309},
         {},
         "their procedures are empty, and no list, item or monster holds them"},
        {every_game, {45}, {camp_target}, "Blink with no camp casting has no use for the target"},
        {every_game,
         {201, 263},
         {area, camp_target},
         "the elixir's procedure changes its user, whoever is aimed at"},
        {champions, {180}, {laid_effect}, "its procedure is empty"},
    };
    return differences;
}

bool differs_knowingly(const Entry &entry, Field field)
{
    return std::ranges::any_of(
        known_differences(),
        [&entry, field](const Difference &one)
        {
            return entry.in(one.games) &&
                   std::ranges::find(one.numbers, entry.number) != one.numbers.end() &&
                   (one.fields.empty() || std::ranges::find(one.fields, field) != one.fields.end());
        });
}

// The rules' row of the entry in the table's order.
std::array<int, field_count> facts_of(const original::Spell &known)
{
    return {static_cast<int>(known.caster_class),
            known.level,
            known.range_fixed,
            known.range_per_level,
            known.minutes_fixed,
            known.minutes_per_level,
            known.area,
            known.camp_target,
            known.save_result,
            known.save_type,
            known.effect,
            known.when,
            known.casting_time,
            known.ai_priority,
            known.offensive ? 1 : 0,
            known.ai_radius};
}

void has_its_tables_facts(const Entry &entry)
{
    const auto facts = facts_of(*entry.known);
    std::string wrong;
    for (std::size_t at = 0; at < field_count; ++at)
    {
        const auto field = static_cast<Field>(at);
        int expected = entry.fact(field), actual = facts[at];
        if (field == area)
        {
            // Only the low 4 bits pick targets.
            expected &= 15;
            actual &= 15;
        }
        if (field == laid_effect)
        {
            expected = entry.effect();
        }
        if (field == caster_class && expected == unlearnable)
        {
            // Told by castable_spells instead.
            continue;
        }
        if (expected != actual && !differs_knowingly(entry, field))
        {
            wrong += (wrong.empty() ? "" : ", ") + std::string(field_names[at]) + " " +
                     std::to_string(actual) + " for the table's " + std::to_string(expected);
        }
    }
    expect(entry, wrong.empty(), wrong);
}

const OriginalSpellRow *row_of(GoldBoxGame game, int number)
{
    const auto found =
        std::ranges::find_if(test::original_spell_rows,
                             [game, number](const OriginalSpellRow &row)
                             {
                                 return (row.games & bit(game)) != 0 && row.canonical == number;
                             });
    return found == test::original_spell_rows.end() ? nullptr : &*found;
}

// Every number a game's records, scrolls, items and classes can hold, as the
// rules number them.
std::set<int> reachable_numbers(GoldBoxGame game)
{
    std::set<int> numbers;
    for (int stored = 1; stored <= 255; ++stored)
    {
        numbers.insert(original::canonical_spell(stored, game));
        numbers.insert(original::canonical_item_power(stored, game));
    }
    const auto castable = original::castable_spells(game);
    numbers.insert(castable.begin(), castable.end());
    return numbers;
}

// The rows of the games' tables that no stored number reaches in the rules:
// Dark Queen's and the kit's rows for the numbers their items give another
// row, their last rows and Treasures' (no spell, item or monster has them),
// and Death Knights' 36, which it empties.
struct UnnumberedRow
{
    unsigned games{};
    int native{};
};

constexpr std::array<UnnumberedRow, 9> unnumbered_rows{{
    {death_knights, 36},
    {treasures, 127},
    {dark_queen | kit, 65},
    {dark_queen | kit, 97},
    {dark_queen | kit, 99},
    {kit, 95},
    {kit, 138},
    // Laid by a pair of worn eyes and not cast (dark_queen_tests.cpp).
    {dark_queen, 140},
    {dark_queen, 141},
}};

// Every row of the game's table is an entry, except those above, and every
// number its table holds stands for one of its own rows or for nothing.
void the_table_and_the_rules_hold_the_same(GoldBoxGame game)
{
    const auto reachable = reachable_numbers(game);
    int last = 0;
    for (const auto &row : test::original_spell_rows)
    {
        if ((row.games & bit(game)) == 0)
        {
            continue;
        }
        const auto what = game_name(game) + ", row " + std::to_string(row.native);
        last = std::max(last, row.native);
        const bool unnumbered =
            std::ranges::any_of(unnumbered_rows,
                                [&row, game](const UnnumberedRow &one)
                                {
                                    return (one.games & bit(game)) != 0 && one.native == row.native;
                                });
        check(unnumbered == (row.canonical == 0), what + " has a number in the rules");
        check(unnumbered || (reachable.contains(row.canonical) &&
                             original::spell(row.canonical, game) != nullptr),
              what + " can be reached");
    }
    for (int stored = 1; stored <= last; ++stored)
    {
        const int number = original::canonical_spell(stored, game);
        check(number == 0 || !original::spell(number, game) || row_of(game, number) != nullptr,
              game_name(game) + ": the stored spell " + std::to_string(stored) +
                  " stands for none of its own");
    }
}

// The rules' classes learn the spells their game's table gives a class, except
// Secret's two that its lists leave out and its procedures empty.
void the_classes_learn_their_tables_spells(GoldBoxGame game)
{
    const auto castable = original::castable_spells(game);
    const std::set<int> learned(castable.begin(), castable.end());
    check(learned.size() == castable.size(), game_name(game) + " lists each spell once");
    for (const int number : castable)
    {
        const auto *spell = original::spell(number, game);
        check(spell && !original::spell_effect_description(number, game).empty(),
              game_name(game) + ": a Cast tooltip describes " +
                  (spell ? std::string(spell->name) : std::to_string(number)));
    }
    std::set<int> of_a_class;
    for (const auto &row : test::original_spell_rows)
    {
        constexpr int item_class = static_cast<int>(original::SpellClass::item);
        const int learner = row.facts[caster_class];
        const bool left_out =
            (bit(game) & secret) != 0 && (row.canonical == 308 || row.canonical == 309);
        if ((row.games & bit(game)) != 0 && learner != item_class && learner != unlearnable &&
            row.canonical != 0 && !left_out)
        {
            of_a_class.insert(row.canonical);
        }
    }
    check(learned == of_a_class, game_name(game) + ": its classes learn its table's spells");
}

// Neither Buck Rogers game has a spell: no class learns one and no camp offers
// one. What its weapons, gear, creatures and medics do is in
// buck_rogers_effect_efficacy_tests.cpp, countdown_tests.cpp (ECM and armor
// fields) and buck_rogers_upkeep_tests.cpp (antidotes and treatments). Treat
// Disease only opens Diagnose (charhlp.pas, MeetsSkillPrerequisite).
void buck_rogers_has_no_spells(GoldBoxGame game)
{
    check(original::castable_spells(game).empty(), "Buck Rogers' careers learn no spell");
}

// Each number a case names is an entry of one of its games, so that no case
// outlives its spell.
void no_case_is_stale(const std::vector<Case> &cases, const std::string &kind)
{
    for (const auto &one : cases)
    {
        for (const int number : one.numbers)
        {
            const bool used = std::ranges::any_of(gold_box_games,
                                                  [&](GoldBoxGame game)
                                                  {
                                                      const auto *row = row_of(game, number);
                                                      if (!row || (one.games & bit(game)) == 0)
                                                      {
                                                          return false;
                                                      }
                                                      Entry entry{.game = game, .number = number};
                                                      return case_of(cases, entry) == &one;
                                                  });
            check(used, "The " + kind + " case of " + std::to_string(number) + " covers no entry");
        }
    }
}

// Runs the checks, each on its own so that one failure hides no other.
class Runner
{
  public:
    template <typename Operation> bool attempt(const Operation &operation)
    {
        try
        {
            operation();
            return true;
        }
        catch (const std::exception &error)
        {
            failures_.emplace_back(error.what());
            return false;
        }
    }

    [[nodiscard]] const std::vector<std::string> &failures() const noexcept
    {
        return failures_;
    }

  private:
    std::vector<std::string> failures_;
};

struct Counts
{
    int entries{}, fights{}, camps{}, items{};
};

void run_case(const std::vector<Case> &cases, const Entry &entry)
{
    const auto *one = case_of(cases, entry);
    expect(entry, one != nullptr, "has no case of its own");
    one->check(entry);
}

// Holds one entry to its table and uses it in every way it can be.
void check_entry(const Entry &entry, bool learned, Runner &runner, Counts &counts)
{
    ++counts.entries;
    runner.attempt(
        [&entry]
        {
            has_its_tables_facts(entry);
        });
    counts.fights += runner.attempt(
        [&entry]
        {
            run_case(fight_cases(), entry);
        });
    runner.attempt(
        [&]
        {
            counts.items += used_from_an_item_in_camp(entry);
        });
    if (!learned)
    {
        return;
    }
    runner.attempt(
        [&]
        {
            const bool belongs = belongs_in_camp(entry);
            expect(entry, !camp_actions_of(entry, camper_of(entry)).empty() == belongs,
                   belongs ? "is offered in camp" : "is not offered in camp");
            if (belongs)
            {
                run_case(camp_cases(), entry);
                ++counts.camps;
            }
        });
}

void check_game(GoldBoxGame game, Runner &runner, Counts &counts)
{
    runner.attempt(
        [game]
        {
            the_table_and_the_rules_hold_the_same(game);
        });
    runner.attempt(
        [game]
        {
            the_classes_learn_their_tables_spells(game);
        });
    const auto castable = original::castable_spells(game);
    for (const int number : reachable_numbers(game))
    {
        const auto *known = original::spell(number, game);
        const auto *row = row_of(game, number);
        const bool learned = std::ranges::find(castable, number) != castable.end();
        if (!known || !row)
        {
            // A number past the game's table, which nothing of its own holds.
            runner.attempt(
                [&]
                {
                    check(!learned, game_name(game) + " teaches " + std::to_string(number) +
                                        ", which its table lacks");
                });
            continue;
        }
        const Entry entry{game,
                          number,
                          row,
                          known,
                          known->caster_class == original::SpellClass::druid ? druid_level
                                                                             : cast_level,
                          game_name(game) + ", " + std::string(known->name) + " (" +
                              std::to_string(number) + ")"};
        check_entry(entry, learned, runner, counts);
    }
}

#ifndef PRODUCTION_BUILD
void test_spell_grants_follow_both_casting_classes()
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    rules::CharacterSheet cleric_mage;
    cleric_mage.identity = original::identity(game);
    cleric_mage.hit_points = 7;
    cleric_mage.original.emplace();
    original::level_in(cleric_mage.original->class_levels, ClassSlot::cleric) = 1;
    original::level_in(cleric_mage.original->class_levels, ClassSlot::magic_user) = 1;
    const auto original_levels = cleric_mage.original->class_levels;
    rules::VitalState ready{.hit_points = 7};
    const auto granted = original::enable_all_test_spells(cleric_mage, ready);
    const auto caster = original::Combatant::decode(ready.resources, game);
    const auto catalog = original::castable_spells(game);
    check(granted == catalog.size() && caster && caster->spells == catalog,
          "A first-level cleric/magic-user gets a ready copy of both complete lists");
    check(cleric_mage.level == 1 && cleric_mage.original->class_levels == original_levels &&
              ready.hit_points == 7,
          "The grant keeps the character's original level, classes, and hit points");
}

// Cast in camp, a spell of an ordinary grant is gone and one of a lasting grant
// is not.
void test_a_lasting_spell_grant_outlives_a_cast_in_camp()
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    const auto module = original::rules_module({{}, {}, game});
    auto fighter = camper_of_a_fighter(game);
    check(original::enable_all_test_spells(fighter.sheet, fighter.state) == 0 &&
              module->camp_actions(fighter.sheet, fighter.state).empty(),
          "A class without a spell list gets no spells");

    for (const bool lasting : {false, true})
    {
        auto cleric_mage = camper_of_a_fighter(game);
        cleric_mage.sheet.original->class_levels = {};
        original::level_in(cleric_mage.sheet.original->class_levels, ClassSlot::cleric) = 1;
        original::level_in(cleric_mage.sheet.original->class_levels, ClassSlot::magic_user) = 1;
        check(original::enable_all_test_spells(cleric_mage.sheet, cleric_mage.state) > 0,
              "A cleric/magic-user has two spell lists");
        cleric_mage.state.spells_always_ready = lasting;

        const auto before = module->camp_actions(cleric_mage.sheet, cleric_mage.state);

        const auto cast =
            std::ranges::find_if(before,
                                 [](const rules::CampAction &action)
                                 {
                                     return action.id.starts_with("cast:") && !action.whole_party;
                                 });

        check(cast != before.end(), "The granted spells can be cast in camp");
        RandomState random{29};
        module->use_camp_action(cleric_mage.sheet, cleric_mage.state, fighter.sheet, fighter.state,
                                cast->id, random);

        const auto after = module->camp_actions(cleric_mage.sheet, cleric_mage.state);
        check((std::ranges::find(after, cast->id, &rules::CampAction::id) != after.end()) ==
                  lasting,
              "Only a lasting grant still offers the spell after it is cast");
        check(cleric_mage.state.spells_always_ready == lasting, "The cast keeps the grant's kind");
    }
}
#endif

} // namespace

int main()
{
    Runner runner;
    Counts counts;
#ifndef PRODUCTION_BUILD
    runner.attempt(test_spell_grants_follow_both_casting_classes);
    runner.attempt(test_a_lasting_spell_grant_outlives_a_cast_in_camp);
#endif
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            runner.attempt(
                [game]
                {
                    buck_rogers_has_no_spells(game);
                });
            continue;
        }
        check_game(game, runner, counts);
    }
    runner.attempt(
        []
        {
            no_case_is_stale(fight_cases(), "fight");
        });
    runner.attempt(
        []
        {
            no_case_is_stale(camp_cases(), "camp");
        });
    for (const auto &failure : runner.failures())
    {
        std::cerr << failure << '\n';
    }
    std::cout << counts.entries << " entries, " << counts.fights << " cast in fights, "
              << counts.camps << " in camp and " << counts.items << " used from items in camp\n";
    return runner.failures().empty() ? 0 : 1;
}
