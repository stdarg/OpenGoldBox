// What magic and cursed items do under the original rules: each test readies
// or uses an item through the rules and checks the number it changes (THAC0,
// damage, Armor Class, a saving throw, Hit Points, an effect and what the
// effect then does), not the item's name or its table row.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character_creator.h"
#include "opengold/dice.h"
#include "opengold/formats.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "original_creation_support.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

using namespace opengold;
using opengold::test::check;
using rules::Ability;

constexpr auto pool = GoldBoxGame::pool_of_radiance;

// The item types the tests' hand-made items are of. The numbers are the
// original's where the rules read them (arrows are Pool of Radiance's type
// 73); the rest only index the table.
constexpr std::uint8_t long_sword_type = 36, blade_type = 37, long_bow_type = 40,
                       plate_mail_type = 52, shield_type = 59, ring_type = 62, bracers_type = 63,
                       cloak_type = 64, necklace_type = 65, girdle_type = 66, potion_type = 47,
                       arrow_type = 73, fighters_sword_type = 38, fighters_shield_type = 60;

// Where each is worn (charhlp.pas, the equip slots): a weapon in hand, a
// shield, body armor, and a ring; the others' places only need to differ.
constexpr std::uint8_t weapon_place = 0, shield_place = 1, armor_place = 2, bracers_place = 4,
                       cloak_place = 5, necklace_place = 6, girdle_place = 7, ring_place = 9,
                       arrow_place = 10, held_place = 14;

// An item type that every class may use.
por::ItemTemplate item_type(std::uint8_t worn_location, std::uint8_t protection = 0)
{
    por::ItemTemplate type;
    type.worn_location = worn_location;
    type.hands = worn_location == weapon_place || worn_location == shield_place ? 1 : 0;
    type.class_restrictions = 0xFF;
    // Bit 80h marks a type that changes Armor Class; the rest is by how much.
    type.protection_raw = static_cast<std::uint8_t>(0x80 | protection);
    return type;
}

std::vector<por::ItemTemplate> item_types()
{
    std::vector<por::ItemTemplate> types(256);
    types[long_sword_type] = item_type(weapon_place);
    types[long_sword_type].protection_raw = 0;
    types[long_sword_type].small_medium_damage = types[long_sword_type].large_damage = {1, 8, 0};
    types[long_sword_type].properties = por::item_property::strength_bonus;
    // A blade whose every blow is 10, so what an item does to a blow shows.
    types[blade_type] = item_type(weapon_place);
    types[blade_type].protection_raw = 0;
    types[blade_type].small_medium_damage = types[blade_type].large_damage = {1, 1, 9};
    types[long_bow_type] = item_type(weapon_place);
    types[long_bow_type].protection_raw = 0;
    types[long_bow_type].hands = 2;
    types[long_bow_type].range = 7;
    types[long_bow_type].rate_of_fire = 4;
    types[long_bow_type].small_medium_damage = types[long_bow_type].large_damage = {1, 6, 0};
    types[long_bow_type].properties =
        por::item_property::fires_arrows | por::item_property::fires_ammunition;
    types[arrow_type] = item_type(arrow_place);
    types[arrow_type].protection_raw = 0;
    // Body armor holds its Armor Class as 60 less it: plate mail's 3 is 57.
    types[plate_mail_type] = item_type(armor_place, 57);
    types[shield_type] = item_type(shield_place, 1);
    // Class bit 8 is the fighter's (gdconsts.pas, usabilityBit).
    types[fighters_sword_type] = types[long_sword_type];
    types[fighters_shield_type] = types[shield_type];
    types[fighters_sword_type].class_restrictions = 0x08;
    types[fighters_shield_type].class_restrictions = 0x08;
    for (const auto &[type, place] : {std::pair{ring_type, ring_place},
                                      {potion_type, held_place},
                                      {bracers_type, bracers_place},
                                      {cloak_type, cloak_place},
                                      {necklace_type, necklace_place},
                                      {girdle_type, girdle_place}})
    {
        types[type] = item_type(place);
    }
    return types;
}

// An item as its 63-byte record holds it (byte 46 its type, 50 its plus, 51
// its saving-throw bonus, 54 whether it is cursed, 60 to 62 its charges,
// effect and special byte).
struct ItemBytes
{
    std::uint8_t type{};
    int plus{};
    int save_bonus{};
    bool cursed{};
    std::array<std::uint8_t, 3> effect_codes{};
    std::array<std::uint8_t, 3> name_words{};
};

por::ItemRecord item_record(const ItemBytes &bytes)
{
    por::ItemRecord item;
    item.type = bytes.type;
    item.name_components = bytes.name_words;
    item.magic_bonus = bytes.plus;
    item.save_bonus = bytes.save_bonus;
    item.cursed_raw = bytes.cursed ? 1 : 0;
    item.stack_size = 1;
    item.effect_codes = bytes.effect_codes;
    item.write_item_fields();
    return item;
}

std::string item_key(const ItemBytes &bytes)
{
    return por::original_item_key(item_record(bytes));
}

// A level 1 human fighter of average scores: nothing but its gear moves its
// numbers.
rules::CharacterSheet fighter_sheet(GoldBoxGame game = pool, int constitution = 10)
{
    rules::CharacterSheet sheet;
    sheet.identity = original::identity(game);
    sheet.name = "Fighter";
    sheet.scores = {};
    for (const auto ability : rules::all_abilities)
    {
        sheet.scores[ability] = 10;
    }
    sheet.scores[Ability::constitution] = constitution;
    sheet.hit_points = 10;
    rules::CharacterSheet::Original numbers;
    // A human: no race's own saving throws or effects.
    numbers.race = static_cast<int>(original::Race::human);
    numbers.class_levels[static_cast<std::size_t>(original::ClassSlot::fighter)] = 1;
    numbers.thac0 = original::thac0(numbers.class_levels, game);
    numbers.saving_throws = original::saving_throws(numbers.class_levels, game);
    sheet.original = numbers;
    return sheet;
}

std::unique_ptr<rules::RulesModule> module_for(GoldBoxGame game = pool)
{
    original::Content content;
    content.game = game;
    content.item_types = item_types();
    return original::rules_module(std::move(content));
}

// The fighter's numbers in a fight with these items readied.
original::Combatant geared(const std::vector<std::string> &gear, GoldBoxGame game = pool)
{
    const auto numbers = original::Combatant::decode(
        module_for(game)->character_profile(fighter_sheet(game), gear).data);
    check(numbers.has_value(), "The fighter's profile holds its fight numbers");
    return *numbers;
}

// A cursed sword's minus is a plus below 0: it worsens the THAC0 and the
// damage by as much (charhlp.pas, RecalcStats), and the attack a sheet
// previews needs as much more on the die.
void a_cursed_swords_minus_worsens_thac0_and_damage()
{
    const auto plain = geared({item_key({.type = long_sword_type})});
    const auto cursed = geared({item_key({.type = long_sword_type, .plus = -2, .cursed = true})});
    check(plain.attacks[0].dice == 1 && plain.attacks[0].sides == 8 &&
              plain.attacks[0].modifier == 0,
          "A plain long sword strikes for 1d8");
    check(cursed.thac0 == plain.thac0 + 2, "A sword -2 makes the THAC0 2 worse");
    check(cursed.attacks[0].dice == 1 && cursed.attacks[0].sides == 8 &&
              cursed.attacks[0].modifier == -2,
          "A sword -2 strikes for 1d8 - 2");

    const auto module = module_for();
    const std::array plain_sword{item_key({.type = long_sword_type})};
    const std::array cursed_sword{item_key({.type = long_sword_type, .plus = -2, .cursed = true})};
    const auto plain_attack = module->weapon_attack(fighter_sheet(), plain_sword, 15);
    const auto cursed_attack = module->weapon_attack(fighter_sheet(), cursed_sword, 15);
    check(plain_attack && cursed_attack &&
              cursed_attack->minimum_roll == plain_attack->minimum_roll + 2,
          "The cursed sword needs 2 more on the die to hit the same Armor Class");
}

// Magic arrows add their plus to the bow's, on the attack roll and the damage
// (charhlp.pas, RecalcStats: the readied ammunition's plus joins the launcher's).
void magic_arrows_add_their_plus_to_the_bows()
{
    const auto bow = item_key({.type = long_bow_type, .plus = 1});
    const auto plain = geared({bow, item_key({.type = arrow_type})});
    const auto magic = geared({bow, item_key({.type = arrow_type, .plus = 2})});
    check(plain.attacks[0].modifier == 1 && magic.attacks[0].modifier == 1 + 2,
          "Arrows +2 from a bow +1 strike for 1d6 + 3");
    check(magic.thac0 == plain.thac0 - 2, "Arrows +2 make the THAC0 2 better");
    check(magic.striker && magic.striker->plus == 2,
          "The arrow is what strikes: a creature only a +2 weapon harms is harmed");
}

// Armor's plus is added to what its type protects by (charhlp.pas,
// AddItemArmorAdjust), and a cursed armor's minus taken off.
void armor_and_shields_count_their_plus()
{
    const int bare = geared({}).armor_class;
    check(bare == 10, "The fighter's own Armor Class is 10");
    const auto plate = [](int plus)
    {
        return item_key({.type = plate_mail_type, .plus = plus, .cursed = plus < 0});
    };
    const auto shield = [](int plus)
    {
        return item_key({.type = shield_type, .plus = plus, .cursed = plus < 0});
    };
    check(geared({plate(0)}).armor_class == 3, "Plate mail is Armor Class 3");
    check(geared({plate(3)}).armor_class == 0, "Plate mail +3 is Armor Class 0");
    check(geared({plate(-2)}).armor_class == 5, "Cursed plate mail -2 is Armor Class 5");

    const auto shielded = geared({plate(0), shield(2)});
    check(shielded.armor_class == 0, "A shield +2 beside plate mail: Armor Class 3 - 1 - 2");
    check(shielded.rear_armor_class == geared({plate(0)}).rear_armor_class,
          "From behind the shield and its plus do nothing");
    check(geared({shield(-1)}).armor_class == 10, "A cursed shield -1 gives back its own 1");
}

// Only the better of two rings of protection changes the Armor Class, but
// each adds its own bonus to every saving throw (charhlp.pas,
// AddItemArmorAdjust).
void the_better_ring_of_protection_guards()
{
    const auto ring = [](int plus)
    {
        return item_key({.type = ring_type, .plus = plus, .save_bonus = plus});
    };
    const auto one = geared({ring(1)});
    check(one.armor_class == 9 && one.rear_armor_class == geared({}).rear_armor_class - 1,
          "A ring +1 is 1 better from the front and from behind");
    const auto two = geared({ring(1), ring(3)});
    check(two.armor_class == 7, "Of a ring +1 and a ring +3 only the +3 counts");
    check(two.save_bonus == 4, "Both rings' saving-throw bonuses count");
}

// Bracers and a cloak have no armor of their own: their pluses are summed
// into the Armor Class, beside the best ring (charhlp.pas, AddItemArmorAdjust).
void bracers_and_cloaks_add_their_plus()
{
    const auto bracers = item_key({.type = bracers_type, .plus = 4});
    const auto cloak = item_key({.type = cloak_type, .plus = 2, .save_bonus = 2});
    check(geared({bracers}).armor_class == 6, "Bracers of 4 are Armor Class 6");
    check(geared({item_key({.type = bracers_type, .plus = 6})}).armor_class == 4,
          "Bracers of 6 are Armor Class 4");
    const auto both = geared({bracers, cloak, item_key({.type = ring_type, .plus = 1})});
    check(both.armor_class == 10 - 4 - 2 - 1,
          "Bracers, a cloak +2 and a ring +1 all count: Armor Class 3");
    check(both.rear_armor_class == geared({}).rear_armor_class - 7, "They count from behind too");
    check(both.save_bonus == 2, "The cloak +2 saves 2 better");
}

// Pool of Radiance's Cursed Necklace is a necklace of -5: Armor Class 5 worse
// and every saving throw 5 worse.
void a_cursed_necklace_worsens_armor_class_and_saves()
{
    const auto necklace =
        item_key({.type = necklace_type, .plus = -5, .save_bonus = -5, .cursed = true});
    const auto cursed = geared({necklace});
    check(cursed.armor_class == 15 && cursed.rear_armor_class == geared({}).rear_armor_class + 5,
          "A necklace -5 makes the Armor Class 5 worse, in front and behind");
    check(cursed.save_bonus == -5, "A necklace -5 saves 5 worse");
}

// A trap's dart of 1 damage that always hits and that a saving throw of this
// category avoids (eclvm.pas, EclDamage), thrown at the fighter with and
// without the items, with the same dice.
struct DartSaves
{
    // By how much the items changed the saving throw's total, when every
    // throw changed alike.
    std::optional<int> total_change;
    // Throws the items turned from failed to made, and from made to failed.
    int rescued{}, doomed{};
    // Whether a made throw took no damage and a failed one the dart's 1.
    bool damage_follows_the_save{true};
};

DartSaves dart_saves(const std::vector<std::string> &gear, int save_category,
                     GoldBoxGame game = pool, int constitution = 10)
{
    const auto module = module_for(game);
    const auto sheet = fighter_sheet(game, constitution);
    rules::HazardAttack dart{0, 1, 1, 0, "piercing"};
    dart.automatic = true;
    dart.original_save = save_category;
    DartSaves saves;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        rules::VitalState bare_state{sheet.hit_points, false, {}, {}};
        auto worn_state = bare_state;
        RandomState bare_dice{seed}, worn_dice{seed};
        const auto bare = module->hazard_attack(bare_state, sheet, {}, dart, bare_dice);
        const auto worn = module->hazard_attack(worn_state, sheet, gear, dart, worn_dice);
        const int change = worn.save_total - bare.save_total;
        if (seed == 1)
        {
            saves.total_change = change;
        }
        else if (saves.total_change != change)
        {
            saves.total_change.reset();
        }
        saves.rescued += !bare.saved && worn.saved ? 1 : 0;
        saves.doomed += bare.saved && !worn.saved ? 1 : 0;
        saves.damage_follows_the_save &= bare.damage == (bare.saved ? 0 : 1) &&
                                         worn.damage == (worn.saved ? 0 : 1) &&
                                         worn_state.hit_points == sheet.hit_points - worn.damage;
    }
    return saves;
}

constexpr int poison_save = 0, breath_save = 3;

// A Ring of Protection's saving-throw bonus is added to the die of every
// saving throw (fxengine.pas, RollSavingThrow): throws that failed without it
// are made, and none that was made fails.
void a_ring_of_protection_makes_saving_throws()
{
    const auto ring = item_key({.type = ring_type, .plus = 3, .save_bonus = 3});
    for (const int category : {poison_save, breath_save})
    {
        const auto saves = dart_saves({ring}, category);
        check(saves.total_change == 3, "A ring +3 adds 3 to the saving throw");
        check(saves.rescued > 0 && saves.doomed == 0 && saves.damage_follows_the_save,
              "Throws the ring turns from failed to made avoid the dart");
    }
}

// The Cursed Necklace's -5 comes off every saving throw: throws made without
// it fail, and the dart then harms.
void a_cursed_necklace_fails_saving_throws()
{
    const auto necklace =
        item_key({.type = necklace_type, .plus = -5, .save_bonus = -5, .cursed = true});
    const auto saves = dart_saves({necklace}, breath_save);
    check(saves.total_change == -5, "A necklace -5 takes 5 off the saving throw");
    check(saves.doomed > 0 && saves.rescued == 0 && saves.damage_follows_the_save,
          "Throws the necklace turns from made to failed take the dart");
}

// A Girdle of the Dwarves (special byte 86h) saves against poison as a dwarf
// does, by its wearer's Constitution: 4 better at 14 or 15, whether or not the
// girdle's own point of Constitution is counted. Other saving throws are
// unchanged. Pool of Radiance has no such girdle.
void a_girdle_of_the_dwarves_saves_against_poison()
{
    constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto girdle = item_key({.type = girdle_type, .effect_codes = {0, 0, 0x86}});
    const auto against_poison = dart_saves({girdle}, poison_save, curse, 14);
    check(against_poison.total_change == 4,
          "At Constitution 14 the girdle saves 4 better against poison");
    check(against_poison.rescued > 0 && against_poison.doomed == 0 &&
              against_poison.damage_follows_the_save,
          "Poison throws the girdle turns from failed to made avoid the dart");
    const auto against_breath = dart_saves({girdle}, breath_save, curse, 14);
    check(against_breath.total_change == 0 && against_breath.rescued == 0,
          "The girdle does nothing for a saving throw against breath");
}

// A fight on an open 8 by 8 field under one game's rules.
struct Fight
{
    std::unique_ptr<rules::RulesModule> module;
    std::unique_ptr<rules::CombatSession> session;
};

// An item a party member brings to a fight, readied or in its pack.
struct Carried
{
    std::string key;
    bool readied{true};
};

// A creature placed on the field. A party member that carries items also
// brings its record and its inventory, as the campaign's party does
// (CampaignParty::participants), so the fight knows each item.
struct Placed
{
    std::string name;
    rules::Side side{rules::Side::party};
    rules::Cell cell;
    original::Combatant numbers;
    std::string record;
    std::vector<rules::CarriedEquipment> inventory;
};

// A creature of hand-made numbers: one blow of 1d2 a round.
original::Combatant creature(int hit_points, int level = 1)
{
    original::Combatant c;
    c.hit_points = c.max_hit_points = hit_points;
    c.attacks[0] = {2, 1, 2, 0};
    c.level = level;
    return c;
}

// A creature that fails every saving throw but on a natural 20.
original::Combatant victim(int hit_points = 500)
{
    auto c = creature(hit_points);
    c.saving_throws = {21, 21, 21, 21, 21};
    return c;
}

// A monster whose one blow a round always hits, for exactly `damage`.
original::Combatant striking_monster(int damage)
{
    auto c = creature(1000);
    c.thac0 = -20;
    c.attacks[0] = {2, 1, 1, damage - 1};
    return c;
}

// The fighter as a party member with these items, placed on the field. Its
// numbers are the rules' own for the sheet and the readied items; a test may
// then change those the item does not (its THAC0, to always hit).
Placed member(std::string name, rules::Cell cell, const std::vector<Carried> &items,
              const rules::CharacterSheet &sheet = fighter_sheet())
{
    const auto module = module_for(original::game_of(sheet.identity));
    std::vector<std::string> readied;
    Placed placed{std::move(name), rules::Side::party, cell, {}, {}, {}};
    int readied_order = 0;
    for (const auto &item : items)
    {
        const auto inventory_id = static_cast<std::uint64_t>(placed.inventory.size() + 1);
        // The inventory counts an item's charges as its quantity.
        const unsigned quantity =
            std::max<unsigned>(por::item_of_original_key(item.key)->effect_codes[0], 1);
        placed.inventory.push_back({inventory_id,
                                    item.key,
                                    quantity,
                                    item.readied ? readied_order++ : -1,
                                    "Item " + std::to_string(inventory_id),
                                    {}});
        if (item.readied)
        {
            readied.push_back(item.key);
        }
    }
    const auto profile = module->character_profile(sheet, readied);
    const auto numbers = original::Combatant::decode(profile.data);
    check(numbers.has_value(), "The member's profile holds its fight numbers");
    placed.numbers = *numbers;
    placed.record = profile.record;
    return placed;
}

Fight arrange(const std::vector<Placed> &placed, std::uint64_t seed, GoldBoxGame game = pool,
              const std::function<void(rules::Encounter &)> &adjust = nullptr)
{
    Fight fight{module_for(game), nullptr};
    rules::Encounter encounter;
    encounter.morale = 100;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    rules::EntityId id = 1;
    for (const auto &p : placed)
    {
        rules::Participant participant;
        participant.id = id++;
        participant.name = p.name;
        participant.definition = p.side == rules::Side::party ? "member" : "monster";
        participant.side = p.side;
        participant.cell = p.cell;
        participant.character_profile = p.numbers.encode();
        participant.character_record = p.record;
        participant.inventory = p.inventory;
        encounter.participants.push_back(std::move(participant));
    }
    if (adjust)
    {
        adjust(encounter);
    }
    fight.session = fight.module->create(std::move(encounter), seed);
    return fight;
}

const rules::CombatantView &view_of(const rules::Snapshot &state, std::string_view name)
{
    const auto found = std::ranges::find(state.combatants, name, &rules::CombatantView::name);
    check(found != state.combatants.end(), std::string(name) + " is in the fight");
    return *found;
}

int hit_points_of(const rules::CombatSession &session, std::string_view name)
{
    const auto state = session.snapshot();
    return view_of(state, name).hit_points;
}

std::string actor_name(const rules::CombatSession &session)
{
    const auto state = session.snapshot();
    const auto found = std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
    return found != state.combatants.end() ? found->name : std::string{};
}

// The legal command of this verb, at this target or square when given.
std::optional<rules::Command> offered(const rules::CombatSession &session, std::string_view verb,
                                      std::string_view target = {},
                                      std::optional<rules::Cell> destination = {})
{
    const auto state = session.snapshot();
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb &&
            (target.empty() || command.target == view_of(state, target).id) &&
            (!destination || command.destination == *destination))
        {
            return command;
        }
    }
    return std::nullopt;
}

rules::Command order(const rules::CombatSession &session, std::string_view verb,
                     std::string_view target = {})
{
    const auto command = offered(session, verb, target);
    check(command.has_value(), actor_name(session) + " is offered " + std::string(verb));
    return *command;
}

// How many log entries have this template.
int logged(const rules::CombatSession &session, std::string_view source)
{
    const auto state = session.snapshot();
    return static_cast<int>(std::ranges::count_if(state.log_entries,
                                                  [source](const rules::LogEntry &entry)
                                                  {
                                                      return entry.message.source == source;
                                                  }));
}

// Each creature does what the policy gives it until the condition holds.
void play_until(rules::CombatSession &session,
                const std::function<rules::Command(const std::string &actor)> &policy,
                const std::function<bool()> &done, unsigned steps = 400)
{
    for (unsigned step = 0;
         step < steps && !done() && session.snapshot().outcome == rules::Outcome::ongoing; ++step)
    {
        check(session.submit(policy(actor_name(session))), "Every chosen command is legal");
    }
}

// The named creature's turn, the others ending theirs until it comes.
void until_turn_of(rules::CombatSession &session, std::string_view name)
{
    play_until(
        session,
        [&](const std::string &)
        {
            return order(session, "end");
        },
        [&]
        {
            return actor_name(session) == name;
        });
    check(actor_name(session) == name, std::string(name) + " gets a turn");
}

constexpr std::string_view hit_message = "{attacker} hits {name} for {damage}.";

// The attacker strikes the target at each of its turns, the others ending
// theirs, until its first blow lands or `rounds` pass. The Hit Points the
// target lost.
int first_blow(rules::CombatSession &session, std::string_view attacker, std::string_view target,
               unsigned rounds = 20)
{
    const int before = hit_points_of(session, target);
    play_until(
        session,
        [&](const std::string &actor)
        {
            if (actor == attacker)
            {
                if (const auto melee = offered(session, "melee", target))
                {
                    return *melee;
                }
            }
            return order(session, "end");
        },
        [&]
        {
            return logged(session, hit_message) > 0 || session.snapshot().round > rounds;
        });
    return before - hit_points_of(session, target);
}

// A creature's numbers as the fight leaves them (CombatantView::persistent).
original::Combatant left_by_fight(const rules::CombatSession &session, std::string_view name)
{
    const auto state = session.snapshot();
    const auto numbers = original::Combatant::decode(view_of(state, name).persistent.resources);
    check(numbers.has_value(), std::string(name) + "'s numbers outlast the fight");
    return *numbers;
}

bool has_effect(const original::Combatant &numbers, int code)
{
    return std::ranges::find(numbers.effects, code, &original::Effect::code) !=
           numbers.effects.end();
}

// The blow a member holding the blade lands on a monster: 10 but for what the
// blade's name or effect and the monster's own effects make of it.
int blade_blow(const ItemBytes &blade, const original::Combatant &target, GoldBoxGame game)
{
    auto wielder = member("Wielder", {3, 3}, {{item_key(blade)}}, fighter_sheet(game));
    wielder.numbers.thac0 = -20;
    auto fight =
        arrange({wielder, {"Target", rules::Side::opposition, {4, 3}, target, {}, {}}}, 53, game);
    return first_blow(*fight.session, "Wielder", "Target");
}

// The blow of 10 a monster lands on a member wearing the armor.
int blow_through_armor(const ItemBytes &armor, const original::Combatant &attacker,
                       GoldBoxGame game)
{
    const auto wearer = member("Wearer", {3, 3}, {{item_key(armor)}}, fighter_sheet(game));
    auto fight =
        arrange({wearer, {"Monster", rules::Side::opposition, {4, 3}, attacker, {}, {}}}, 53, game);
    return first_blow(*fight.session, "Monster", "Wearer");
}

constexpr auto gateway = GoldBoxGame::gateway_to_the_savage_frontier;
constexpr auto treasures = GoldBoxGame::treasures_of_the_savage_frontier;

// A monster with one of its own game's effects, by the game's number for it.
original::Combatant marked(original::Combatant monster, int code, GoldBoxGame game)
{
    monster.effects.push_back({original::canonical_effect(code, game), 0, 255, false});
    return monster;
}

// Gateway's and Treasures' weapons "of Icewind Dale" (name word 144, and 127
// in Treasures) do double harm to the creatures of fire their games mark
// (effect 151, and 136): EffVulnerableToIcewindDale.
void a_weapon_of_icewind_dale_doubles_its_harm()
{
    struct Words
    {
        GoldBoxGame game;
        std::uint8_t name_word;
        int vulnerable;
    };

    for (const auto &[game, word, vulnerable] : {Words{gateway, 144, 151}, {treasures, 127, 136}})
    {
        const ItemBytes plain{.type = blade_type};
        const ItemBytes icewind{.type = blade_type, .name_words = {0, word, 0}};
        const auto salamander = marked(victim(), vulnerable, game);
        check(blade_blow(plain, salamander, game) == 10, "A plain blade strikes it for 10");
        check(blade_blow(icewind, salamander, game) == 20,
              "A blade of Icewind Dale strikes it for 20");
        check(blade_blow(icewind, victim(), game) == 10,
              "A blade of Icewind Dale strikes another creature for 10");
    }
}

// Their weapons of stonecutting (name word 250, and 129 in Treasures) do
// double harm to creatures of stone (effect 153, and 139):
// EffVulnerableToStonecutting.
void a_weapon_of_stonecutting_doubles_its_harm()
{
    struct Words
    {
        GoldBoxGame game;
        std::uint8_t name_word;
        int vulnerable;
    };

    for (const auto &[game, word, vulnerable] : {Words{gateway, 250, 153}, {treasures, 129, 139}})
    {
        const ItemBytes plain{.type = blade_type};
        const ItemBytes stonecutter{.type = blade_type, .name_words = {word, 0, 0}};
        const auto golem = marked(victim(), vulnerable, game);
        check(blade_blow(plain, golem, game) == 10, "A plain blade strikes it for 10");
        check(blade_blow(stonecutter, golem, game) == 20,
              "A blade of stonecutting strikes it for 20");
        check(blade_blow(stonecutter, victim(), game) == 10,
              "A blade of stonecutting strikes another creature for 10");
    }
}

// Their glacier armor (name word 137, and 128 in Treasures) turns half the
// blow of a creature of fire (effect 152, and 135): EffGlacierArmor.
void glacier_armor_halves_a_fire_creatures_blow()
{
    struct Words
    {
        GoldBoxGame game;
        std::uint8_t name_word;
        int fiery;
    };

    for (const auto &[game, word, fiery] : {Words{gateway, 137, 152}, {treasures, 128, 135}})
    {
        const ItemBytes plain{.type = plate_mail_type};
        const ItemBytes glacier{.type = plate_mail_type, .name_words = {0, 0, word}};
        const auto fire_giant = marked(striking_monster(10), fiery, game);
        check(blow_through_armor(plain, fire_giant, game) == 10,
              "A fire creature strikes plain armor's wearer for 10");
        check(blow_through_armor(glacier, fire_giant, game) == 5,
              "It strikes glacier armor's wearer for 5");
        check(blow_through_armor(glacier, striking_monster(10), game) == 10,
              "Another creature strikes glacier armor's wearer for 10");
    }
}

// The least, the greatest and the average of what `roll` gives for the seeds
// 1 to `rolls`.
struct Rolled
{
    int least{std::numeric_limits<int>::max()}, greatest{}, rolls{200};
    double average{};
};

Rolled rolled(const std::function<int(std::uint64_t seed)> &roll)
{
    Rolled result;
    for (int seed = 1; seed <= result.rolls; ++seed)
    {
        const int value = roll(static_cast<std::uint64_t>(seed));
        result.least = std::min(result.least, value);
        result.greatest = std::max(result.greatest, value);
        result.average += static_cast<double>(value) / result.rolls;
    }
    return result;
}

// Whether the values are those of `count` dice of `sides` and `plus`: none
// outside their range, and their average within 4 standard errors, which is
// less than one die's worth away.
bool are_dice(const Rolled &values, int count, int sides, int plus)
{
    const double average = count * (sides + 1) / 2.0 + plus;
    const double error = std::sqrt(count * (sides * sides - 1) / 12.0 / values.rolls);
    return values.least >= count + plus && values.greatest <= count * sides + plus &&
           std::abs(values.average - average) < 4 * error;
}

constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
constexpr auto champions = GoldBoxGame::champions_of_krynn;
constexpr auto dark_queen = GoldBoxGame::dark_queen_of_krynn;

Placed foe(std::string name, rules::Cell cell, original::Combatant numbers)
{
    return {std::move(name), rules::Side::opposition, cell, std::move(numbers), {}, {}};
}

Placed friendly(std::string name, rules::Cell cell, original::Combatant numbers)
{
    return {std::move(name), rules::Side::party, cell, std::move(numbers), {}, {}};
}

// An item of one use whose power is `stored`: the number its game's records
// hold (Pool of Radiance's are 23 more than its spell table's).
ItemBytes power_item(int stored, int charges = 1)
{
    return {
        .type = potion_type,
        .effect_codes = {static_cast<std::uint8_t>(charges), static_cast<std::uint8_t>(stored), 0}};
}

// The member uses its first item at its next turn, on the target or square
// when the item asks for one.
void use_item(rules::CombatSession &session, std::string_view user, std::string_view target = {},
              std::optional<rules::Cell> square = {})
{
    until_turn_of(session, user);
    check(session.submit(order(session, "use")), "The item is used");
    if (!target.empty() || square)
    {
        const auto aim = offered(session, "aim", target, square);
        check(aim && session.submit(*aim), "The item is aimed");
    }
    if (const auto done = offered(session, "aim_done"))
    {
        check(session.submit(*done), "The item takes that target alone");
    }
}

// The caster casts its one spell on the target, the others ending their turns.
void cast_at(rules::CombatSession &session, std::string_view caster, std::string_view target)
{
    until_turn_of(session, caster);
    const auto cast_before = logged(session, "{name} casts {spell}.");
    check(session.submit(order(session, "cast")), "The spell is begun");
    play_until(
        session,
        [&](const std::string &actor)
        {
            if (actor == caster)
            {
                if (const auto done = offered(session, "aim_done"))
                {
                    return *done;
                }
                if (const auto aim = offered(session, "aim", target))
                {
                    return *aim;
                }
                // A spell on an area asks for a square.
                const auto square = view_of(session.snapshot(), target).cell;
                if (const auto aim = offered(session, "aim", {}, square))
                {
                    return *aim;
                }
            }
            return order(session, "end");
        },
        [&]
        {
            return logged(session, "{name} casts {spell}.") > cast_before;
        });
    check(logged(session, "{name} casts {spell}.") > cast_before, "The spell is cast");
}

const original::Effect *effect_of(const original::Combatant &numbers, int code)
{
    const auto found = std::ranges::find(numbers.effects, code, &original::Effect::code);
    return found == numbers.effects.end() ? nullptr : &*found;
}

// How many rounds pass, every creature ending its turns, while the condition
// holds; `limit` when it still does then.
int rounds_while(rules::CombatSession &session, const std::function<bool()> &condition,
                 int limit = 60)
{
    const auto start = session.snapshot().round;
    const auto passed = [&]
    {
        return static_cast<int>(session.snapshot().round - start);
    };
    play_until(
        session,
        [&](const std::string &)
        {
            return order(session, "end");
        },
        [&]
        {
            return !condition() || passed() >= limit;
        },
        10000);
    return passed();
}

// The effects' numbers as the fights hold them (magic.pas and effhndlr.pas,
// Pool of Radiance's).
constexpr int strength_effect = 38, slow_poison_effect = 22, see_invisible_effect = 24,
              invisible_effect = 25, disease_effect = 34, bestow_curse_effect = 36,
              haste_effect = 39, slow_effect = 42, paralysis_effect = 52, poison_effect = 55,
              renew_invisibility_effect = 56, dust_effect = 71;

// A Potion of Speed (57; magic.pas, SpellPotionOfSpeed) hastes its drinker for
// 5d4 rounds: it moves twice as far until they have passed.
void a_potion_of_speed_hastes_for_its_rounds()
{
    struct Power
    {
        GoldBoxGame game;
        int stored;
    };

    for (const auto &[game, stored] : {Power{pool, 80}, {curse, 57}})
    {
        const auto drunk = [&](std::uint64_t seed)
        {
            auto fight = arrange(
                {member("User", {1, 3}, {{item_key(power_item(stored))}}, fighter_sheet(game)),
                 foe("Monster", {6, 3}, creature(30))},
                seed, game);
            use_item(*fight.session, "User");
            return fight;
        };
        const auto lasting = rolled(
            [&](std::uint64_t seed)
            {
                const auto fight = drunk(seed);
                const auto hasted = left_by_fight(*fight.session, "User");
                const auto *haste = effect_of(hasted, haste_effect);
                check(haste != nullptr, "The potion hastes its drinker");
                // The round it was drunk in is over when the drinker was last.
                return haste->minutes + static_cast<int>(fight.session->snapshot().round) - 1;
            });
        check(are_dice(lasting, 5, 4, 0), "The potion lasts 5d4 rounds");

        const auto fight = drunk(31);
        auto &session = *fight.session;
        const auto feet_at_its_turn = [&]
        {
            until_turn_of(session, "User");
            return view_of(session.snapshot(), "User").movement_feet;
        };
        check(feet_at_its_turn() == 120, "Hasted, a fighter of 60 feet moves 120");
        const auto haste = [&]
        {
            const auto numbers = left_by_fight(session, "User");
            const auto *effect = effect_of(numbers, haste_effect);
            return effect ? effect->minutes : 0;
        };
        const int minutes = haste();
        const int hasted_rounds = rounds_while(session,
                                               [&]
                                               {
                                                   return haste() > 0;
                                               });
        check(hasted_rounds == minutes, "The haste ends with its last round");
        check(feet_at_its_turn() == 60, "Then it moves 60 feet again");
    }
}

// On one that is slowed the potion only ends the Slow.
void a_potion_of_speed_cures_slow()
{
    auto user = member("User", {1, 3}, {{item_key(power_item(80))}});
    user.numbers.effects.push_back({slow_effect, 30, 5, false});
    auto fight = arrange({user, foe("Monster", {6, 3}, creature(30))}, 31);
    auto &session = *fight.session;
    until_turn_of(session, "User");
    check(view_of(session.snapshot(), "User").movement_feet == 30, "Slowed, it moves 30 feet");
    use_item(session, "User");
    const auto after = left_by_fight(session, "User");
    check(!has_effect(after, slow_effect) && !has_effect(after, haste_effect),
          "The potion ends the Slow and does not haste");
    until_turn_of(session, "User");
    check(view_of(session.snapshot(), "User").movement_feet == 60, "It moves 60 feet again");
}

// A Potion of Giant Strength (59; magic.pas, SpellGiantStrength) gives
// Strength 21: 4 better to hit and 9 more damage. It lasts at least 50 rounds
// (CalcSpellDuration: 1d4 x 10 + 40).
void a_potion_of_giant_strength_strikes_harder()
{
    struct Power
    {
        GoldBoxGame game;
        int stored;
    };

    for (const auto &[game, stored] : {Power{pool, 82}, {curse, 59}, {champions, 59}})
    {
        auto user = member("User", {3, 3},
                           {{item_key(power_item(stored))}, {item_key({.type = long_sword_type})}},
                           fighter_sheet(game));
        const int thac0 = user.numbers.thac0;
        const auto blow = [&](std::uint64_t seed)
        {
            auto target = creature(500);
            target.armor_class = 30;
            auto fight = arrange({user, foe("Target", {4, 3}, target)}, seed, game);
            use_item(*fight.session, "User");
            check(left_by_fight(*fight.session, "User").thac0 == thac0 - 4,
                  "Strength 21 hits 4 better");
            return first_blow(*fight.session, "User", "Target");
        };
        check(are_dice(rolled(blow), 1, 8, 9), "Strength 21 makes a long sword's blow 1d8 + 9");

        if (game != pool)
        {
            continue; // The later games end a fight in which no one attacks.
        }
        auto fight = arrange({user, foe("Target", {4, 3}, creature(500))}, 31);
        use_item(*fight.session, "User");
        const int strong_rounds = rounds_while(
            *fight.session,
            [&]
            {
                return left_by_fight(*fight.session, "User").thac0 == thac0 - 4;
            },
            49);
        check(strong_rounds == 49, "The potion's shortest time is 50 rounds");
    }
}

constexpr int ointment_stored = 81;

// Keoghtum's Ointment (58; magic.pas, SpellKeoghtomsOintment) heals one
// touched 1d4 + 8.
void keoghtums_ointment_heals_in_a_fight()
{
    const auto user = member("User", {1, 3}, {{item_key(power_item(ointment_stored))}});
    auto wounded = creature(50);
    wounded.hit_points = 5;
    const auto healed = rolled(
        [&](std::uint64_t seed)
        {
            auto fight = arrange(
                {user, friendly("Friend", {1, 4}, wounded), foe("Monster", {6, 3}, creature(30))},
                seed);
            use_item(*fight.session, "User", "Friend");
            return hit_points_of(*fight.session, "Friend") - 5;
        });
    check(are_dice(healed, 1, 4, 8), "The ointment heals 1d4 + 8");

    auto scratched = wounded;
    scratched.hit_points = 48;
    auto fight = arrange(
        {user, friendly("Friend", {1, 4}, scratched), foe("Monster", {6, 3}, creature(30))}, 31);
    use_item(*fight.session, "User", "Friend");
    check(hit_points_of(*fight.session, "Friend") == 50, "It heals no more than was lost");
}

// On the poisoned the ointment takes the poison out instead, and on the
// diseased the disease: one of the three, in that order, a use.
void keoghtums_ointment_cures_before_it_heals()
{
    auto patient = creature(50);
    patient.hit_points = 5;
    patient.effects = {{poison_effect, 0, 0, false},
                       {slow_poison_effect, 100, 0, false},
                       {disease_effect, 100, 4, false}};
    const auto user = member("User", {1, 3}, {{item_key(power_item(ointment_stored, 2))}});
    auto fight = arrange(
        {user, friendly("Friend", {1, 4}, patient), foe("Monster", {6, 3}, creature(30))}, 31);
    auto &session = *fight.session;
    use_item(session, "User", "Friend");
    auto after = left_by_fight(session, "Friend");
    check(!has_effect(after, poison_effect) && !has_effect(after, slow_poison_effect) &&
              has_effect(after, disease_effect) && hit_points_of(session, "Friend") == 5,
          "The first use takes the poison out and nothing else");
    use_item(session, "User", "Friend");
    after = left_by_fight(session, "Friend");
    check(!has_effect(after, disease_effect) && hit_points_of(session, "Friend") == 5,
          "The second use cures the disease and heals nothing");
}

// A member's state as a fight left it, with these effects.
rules::VitalState left_with(int hit_points, std::vector<original::Effect> effects)
{
    original::Combatant numbers;
    numbers.effects = std::move(effects);
    return {hit_points, false, numbers.encode(), {}};
}

bool carries(const rules::CharacterSheet &sheet, const rules::VitalState &state, int code)
{
    const auto carried =
        original::carried_state(state.resources, original::game_of(sheet.identity));
    return std::ranges::find(carried.conditions, code, &original::Effect::code) !=
           carried.conditions.end();
}

// Out of a fight the ointment does the same: with the poison out, the end of
// a Slow Poison no longer kills.
void keoghtums_ointment_works_in_camp()
{
    const auto module = module_for();
    auto sheet = fighter_sheet();
    sheet.hit_points = 50;
    const auto ointment = item_key(power_item(ointment_stored));
    check(module->usable_outside_combat(ointment), "The ointment is used in camp");
    const auto healed = rolled(
        [&](std::uint64_t seed)
        {
            RandomState random{seed};
            rules::VitalState wounded{5, false, {}, {}};
            module->drink_potion(sheet, wounded, ointment, random);
            return wounded.hit_points - 5;
        });
    check(are_dice(healed, 1, 4, 8), "In camp the ointment heals 1d4 + 8");

    RandomState random{31};
    const std::vector<original::Effect> slowed_poison{{poison_effect, 0, 0, false},
                                                      {slow_poison_effect, 60, 0, false},
                                                      {disease_effect, 6000, 4, false}};
    auto treated = left_with(5, slowed_poison);
    auto untreated = treated;
    module->drink_potion(sheet, treated, ointment, random);
    check(carries(sheet, treated, disease_effect) && treated.hit_points == 5,
          "It takes the poison out and nothing else");
    module->pass_time(untreated, sheet, 0, 60);
    module->pass_time(treated, sheet, 0, 60);
    check(untreated.dead && !treated.dead,
          "The poison kills as Slow Poison ends, but not one the ointment treated");
    module->drink_potion(sheet, treated, ointment, random);
    check(!carries(sheet, treated, disease_effect) && treated.hit_points == 5,
          "The next use cures the disease and heals nothing");
}

// Its time over, a Potion of Giant Strength leaves its drinker as it was,
// drunk in a fight or in camp (magic.pas, SpellGiantStrength: 1d4 x 10 + 40
// minutes in every game).
void a_potion_of_giant_strength_wears_off()
{
    struct Power
    {
        GoldBoxGame game;
        int stored;
    };

    for (const auto &[game, stored] : {Power{pool, 82},
                                       {curse, 59},
                                       {GoldBoxGame::secret_of_the_silver_blades, 59},
                                       {gateway, 59},
                                       {champions, 59},
                                       {GoldBoxGame::death_knights_of_krynn, 59},
                                       {GoldBoxGame::pools_of_darkness, 59},
                                       {treasures, 59}})
    {
        const auto module = module_for(game);
        const auto sheet = fighter_sheet(game);
        const auto potion = item_key(power_item(stored));
        auto fight = arrange(
            {member("User", {3, 3}, {{potion}}, sheet), foe("Monster", {6, 3}, creature(30))}, 31,
            game);
        use_item(*fight.session, "User");
        const auto fought = view_of(fight.session->snapshot(), "User").persistent;

        check(module->usable_outside_combat(potion), "The potion may be drunk in camp");
        rules::VitalState rested{10, false, {}, {}};
        RandomState random{31};
        module->drink_potion(sheet, rested, potion, random);

        for (auto state : {fought, rested})
        {
            module->pass_time(state, sheet, 0, 40);
            check(carries(sheet, state, strength_effect), "Its Strength lasts 40 minutes");
            module->pass_time(state, sheet, 40, 81);
            check(!carries(sheet, state, strength_effect), "It is gone after 81");
        }
    }
}

// The strength and minutes of an effect the member carries.
std::optional<original::Effect> carried_effect(const rules::CharacterSheet &sheet,
                                               const rules::VitalState &state, int code)
{
    const auto carried =
        original::carried_state(state.resources, original::game_of(sheet.identity));
    const auto found = std::ranges::find(carried.conditions, code, &original::Effect::code);
    return found == carried.conditions.end() ? std::nullopt : std::optional(*found);
}

// Pool of Radiance's Manual of Bodily Health, read by a fighter of these
// scores, through its day and month (effhndlr.pas, EffTrainStart and
// EffTrainManual).
struct Reader
{
    rules::CharacterSheet sheet;
    rules::VitalState state;
};

Reader trained_by_the_manual(int constitution, int level, int hit_points, int rolled)
{
    constexpr int manual_stored = 90, studying = 4, training = 7;
    const auto module = module_for();
    Reader reader{fighter_sheet(pool, constitution), {hit_points, false, {}, {}}};
    reader.sheet.base[Ability::constitution] = constitution;
    reader.sheet.original->class_levels[static_cast<std::size_t>(original::ClassSlot::fighter)] =
        level;
    reader.sheet.hit_points = hit_points;
    reader.sheet.original->rolled_hit_points = rolled;
    const auto manual = item_key(power_item(manual_stored));
    check(module->usable_outside_combat(manual), "The Manual is read in camp");
    RandomState random{31};
    module->drink_potion(reader.sheet, reader.state, manual, random);
    // Past the day's end by an hour, which counts toward the month.
    const auto studies = carried_effect(reader.sheet, reader.state, studying);
    check(studies && studies->minutes == 1440, "A day of study comes first");
    module->pass_time(reader.state, reader.sheet, 0, 1500);
    const auto trains = carried_effect(reader.sheet, reader.state, training);
    check(trains && trains->minutes == 43200 - 60, "Then 30 days of training");
    check(module->clock_changes(reader.sheet, reader.state, 0, 1500).empty(),
          "Nothing is gained before the month is over");
    module->pass_time(reader.state, reader.sheet, 1500, 1440 + 43200);
    const auto changes = module->clock_changes(reader.sheet, reader.state, 1500, 1440 + 43200);
    check(changes.size() == 1, "The month's end is one entry in the level history");
    check(module->advance_character(reader.sheet, reader.state, changes.front()),
          "The gain is kept");
    check(reader.sheet.scores[Ability::constitution] == constitution + 1 &&
              reader.sheet.base[Ability::constitution] == constitution + 1,
          "The reader is hardier by a point of Constitution");
    check(module->clock_changes(reader.sheet, reader.state, 1440 + 43200, 1440 + 43201).empty(),
          "The gain comes once");
    return reader;
}

void the_manual_trains_for_a_month()
{
    // A fighter of level 4 at Constitution 16 has 8 Hit Points from it, shared
    // by (17 - 15) x 4: one more.
    const auto fighter = trained_by_the_manual(16, 4, 38, 30);
    check(fighter.sheet.hit_points == 39 && fighter.state.hit_points == 39,
          "At 17 the fighter gains a Hit Point");
    const auto frail = trained_by_the_manual(10, 4, 30, 30);
    check(frail.sheet.hit_points == 30, "Below 15 no Hit Points come");
    auto hardy = trained_by_the_manual(19, 4, 50, 30);
    check(hardy.sheet.hit_points == 50, "At 20 no Hit Points come");
    hardy.state.hit_points = 5;
    module_for()->pass_time(hardy.state, hardy.sheet, 0, 180);
    check(hardy.state.hit_points == 8, "At 20 Constitution heals a Hit Point an hour");
}

// A fight that ends the month, or fells the reader, ends the training as the
// clock does (fxengine.pas, RemoveEffect).
void a_fight_can_end_the_manuals_month()
{
    constexpr int training = 7;
    const auto sheet = fighter_sheet();
    auto numbers = creature(30);
    numbers.class_levels = sheet.original->class_levels;
    numbers.effects = {{training, 1, 255, true}};
    auto fight = arrange({{.name = "Reader", .cell = {3, 3}, .numbers = numbers},
                          foe("Monster", {6, 3}, creature(30))},
                         31, pool);
    play_until(
        *fight.session,
        [&](const std::string &)
        {
            return order(*fight.session, "end");
        },
        [&]
        {
            return fight.session->snapshot().round > 2;
        });
    const auto after = view_of(fight.session->snapshot(), "Reader").persistent;
    check(!carries(sheet, after, training) &&
              module_for()->lasting_changes(sheet, after).size() == 1,
          "A month that ends in a fight makes the reader hardier after it");
}

// The other charged items work in camp as their tables say (viewchar.pas,
// UseItem; magic.pas, CastSpell): the dust on the whole party, each for a time
// of its own; the protections on their user, in Curse and Gateway with no end.
void protections_and_dust_work_in_camp()
{
    constexpr int dust = 71, paralysis = 109, breath = 273;
    for (const auto game : {pool, curse, gateway, champions})
    {
        const auto module = module_for(game);
        const auto sheet = fighter_sheet(game);
        const auto item = item_key(power_item(game == pool ? 86 : 63));
        rules::VitalState user{10, false, {}, {}}, friendly = user;
        const auto actions = module->scroll_actions(sheet, user, item);
        check(actions.size() == 1 && actions.front().whole_party, "The dust is for the party");
        std::vector<rules::CampTarget> party{{sheet, user}, {sheet, friendly}};
        RandomState random{31};
        check(
            module->use_original_party_scroll(sheet, user, party, item, actions.front().id, random),
            "The dust never fails");
        for (const auto *state : {&user, &friendly})
        {
            const auto hidden = carried_effect(sheet, *state, dust);
            check(hidden && hidden->minutes >= 110 && hidden->minutes <= 200 &&
                      hidden->minutes % 10 == 0,
                  "The dust hides each member for (1d10 + 10) x 10 minutes");
        }
        if (game == pool)
        {
            continue;
        }
        for (const auto &[stored, code] : {std::pair{95, breath}, {96, paralysis}})
        {
            rules::VitalState guarded{10, false, {}, {}};
            module->drink_potion(sheet, guarded, item_key(power_item(stored)), random);
            check(carries(sheet, guarded, code), "The protection lies on its user");
            module->pass_time(guarded, sheet, 0, 10000);
            check(carries(sheet, guarded, code) == (game != champions),
                  "Curse's and Gateway's protections have no end");
        }
    }
}

// The other potions a member drinks in camp work there as in a fight.
void potions_of_speed_and_invisibility_work_in_camp()
{
    for (const auto game : {pool, curse, champions})
    {
        const auto module = module_for(game);
        const auto sheet = fighter_sheet(game);
        const auto speed = item_key(power_item(game == pool ? 80 : 57));
        check(module->usable_outside_combat(speed), "A Potion of Speed may be drunk in camp");
        RandomState random{31};
        rules::VitalState hasted{10, false, {}, {}};
        module->drink_potion(sheet, hasted, speed, random);
        module->pass_time(hasted, sheet, 0, 4);
        check(carries(sheet, hasted, haste_effect), "It hastes for 5 minutes or more");
        module->pass_time(hasted, sheet, 4, 20);
        check(!carries(sheet, hasted, haste_effect), "It hastes for 20 minutes at most");

        auto slowed = left_with(10, {{slow_effect, 30, 5, false}});
        module->drink_potion(sheet, slowed, speed, random);
        check(!carries(sheet, slowed, slow_effect) && !carries(sheet, slowed, haste_effect),
              "On one slowed it only ends the Slow");
    }

    const auto module = module_for(curse);
    const auto sheet = fighter_sheet(curse);
    RandomState random{31};
    rules::VitalState hidden{10, false, {}, {}};
    module->drink_potion(sheet, hidden, item_key(power_item(97)), random);
    check(carries(sheet, hidden, invisible_effect), "A Potion of Invisibility hides its drinker");
}

// Death Knights' charged items (magic.pas: the handlers of spells 57, 59, 61,
// 62, 64, 65, 95 to 97 and 99).
void death_knights_items_have_their_powers()
{
    constexpr auto death_knights = GoldBoxGame::death_knights_of_krynn;
    constexpr int breath_protection_effect = 273;
    const auto fight_after_using = [&](int stored)
    {
        auto user =
            member("User", {3, 3}, {{item_key(power_item(stored))}}, fighter_sheet(death_knights));
        user.numbers.max_hit_points = 100;
        user.numbers.hit_points = 10;
        auto fight = arrange({user, foe("Monster", {6, 3}, creature(30))}, 31, death_knights);
        use_item(*fight.session, "User");
        return fight;
    };
    const auto user_after = [&](int stored)
    {
        return left_by_fight(*fight_after_using(stored).session, "User");
    };
    check(has_effect(user_after(57), haste_effect), "57 hastes");
    check(has_effect(user_after(59), strength_effect), "59 gives giant strength");
    for (const int healing : {62, 99})
    {
        const int healed = hit_points_of(*fight_after_using(healing).session, "User") - 10;
        check(healed >= 4 && healed <= 10, "62 and 99 heal 2d4 + 2: " + std::to_string(healed));
    }
    check(has_effect(user_after(95), breath_protection_effect), "95 protects from dragon breath");
    const auto unseen = user_after(97);
    const auto *invisible = effect_of(unseen, invisible_effect);
    check(invisible && invisible->minutes > 0 && invisible->minutes <= 6,
          "97 hides its user for 6 rounds");

    const auto fight_after_aiming = [&](int stored)
    {
        auto fight = arrange(
            {member("User", {0, 3}, {{item_key(power_item(stored))}}, fighter_sheet(death_knights)),
             foe("Target", {5, 3}, victim())},
            31, death_knights);
        use_item(*fight.session, "User", stored == 64 ? "" : "Target",
                 stored == 64 ? std::optional{rules::Cell{5, 3}} : std::nullopt);
        return fight;
    };
    check(has_effect(left_by_fight(*fight_after_aiming(61).session, "Target"), paralysis_effect),
          "61 paralyzes");
    const int fire = 500 - hit_points_of(*fight_after_aiming(64).session, "Target");
    check(fire >= 3 && fire <= 42, "64 is a fireball of 3, 5 or 7 dice: " + std::to_string(fire));
    const int missiles = 500 - hit_points_of(*fight_after_aiming(65).session, "Target");
    check(missiles >= 4 && missiles <= 10,
          "65 is magic missiles of 2d4 + 2: " + std::to_string(missiles));

    const auto module = module_for(death_knights);
    const auto sheet = fighter_sheet(death_knights);
    RandomState random{31};
    rules::VitalState aged{10, false, {}, {}};
    const auto youth = item_key(power_item(96));
    check(module->usable_outside_combat(youth), "96 may be used in camp");
    auto old_sheet = sheet;
    old_sheet.original->age = 40;
    module->drink_potion(old_sheet, aged, youth, random);
    const auto carried = original::carried_state(aged.resources, death_knights);
    const auto age =
        std::ranges::find(carried.conditions, original::age_in_years, &original::Effect::code);
    check(age != carried.conditions.end() && age->strength >= 35 && age->strength <= 38,
          "96 makes its user 1d4 + 1 years younger");
}

// A creature that makes every saving throw but on a natural 1.
original::Combatant resolute()
{
    auto c = creature(500);
    c.saving_throws = {1, 1, 1, 1, 1};
    return c;
}

// A Javelin of Lightning (60; magic.pas, SpellJavelinOfLightning) strikes its
// mark for 1d6 + 20 and runs on 3 squares for 20; a saving throw takes half.
void a_javelin_of_lightning_strikes_and_runs_on()
{
    struct Power
    {
        GoldBoxGame game;
        int stored;
    };

    for (const auto &[game, stored] : {Power{pool, 83}, {champions, 60}})
    {
        const auto thrown = [&](std::uint64_t seed, const original::Combatant &target)
        {
            auto fight = arrange(
                {member("User", {0, 3}, {{item_key(power_item(stored))}}, fighter_sheet(game)),
                 foe("Mark", {2, 3}, target), foe("Third", {5, 3}, target),
                 foe("Fourth", {6, 3}, target), foe("Aside", {5, 5}, target)},
                seed, game);
            use_item(*fight.session, "User", "Mark");
            return std::array{500 - hit_points_of(*fight.session, "Mark"),
                              500 - hit_points_of(*fight.session, "Third"),
                              500 - hit_points_of(*fight.session, "Fourth"),
                              500 - hit_points_of(*fight.session, "Aside")};
        };
        // Of the seeds only those whose saving throw is no natural 20.
        const auto struck = rolled(
            [&](std::uint64_t seed)
            {
                const int harm = thrown(seed, victim())[0];
                return harm > 20 ? harm : 2 * harm;
            });
        check(struck.greatest == 26 && struck.least >= 20, "The mark takes 1d6 + 20");
        const auto failed = thrown(31, victim()), saved = thrown(31, resolute());
        check(failed[0] >= 21 && failed[0] <= 26 && failed[1] == 20,
              "The mark takes 1d6 + 20 and one 3 squares beyond it 20");
        check(failed[2] == 0 && failed[3] == 0, "The bolt ends there and strikes none aside");
        check(saved[0] == failed[0] / 2 && saved[1] == 10, "A saving throw halves the harm");
    }
}

// A Wand of Paralyzation (61) holds its target for 5d4 rounds unless it saves.
void a_wand_of_paralyzation_holds_for_its_rounds()
{
    const auto zapped = [](std::uint64_t seed, const original::Combatant &target)
    {
        auto fight = arrange(
            {member("User", {1, 3}, {{item_key(power_item(84))}}), foe("Target", {4, 3}, target)},
            seed);
        use_item(*fight.session, "User", "Target");
        return fight;
    };
    int held = 0;
    double total = 0;
    for (std::uint64_t seed = 1; seed <= 200; ++seed)
    {
        const auto fight = zapped(seed, victim());
        const auto after = left_by_fight(*fight.session, "Target");
        if (const auto *hold = effect_of(after, paralysis_effect))
        {
            const int rounds =
                hold->minutes + static_cast<int>(fight.session->snapshot().round) - 1;
            check(rounds >= 5 && rounds <= 20, "The hold lasts 5d4 rounds");
            total += rounds;
            ++held;
        }
    }
    check(held > 180 && held < 200, "Only a natural 20 saves this target");
    check(std::abs(total / held - 12.5) < 0.75, "The hold lasts 12.5 rounds on average");

    const auto fight = zapped(31, victim());
    auto &session = *fight.session;
    const auto helpless = [&]
    {
        return view_of(session.snapshot(), "Target").status == "helpless";
    };
    check(helpless(), "One that fails its saving throw is helpless");
    const int minutes = effect_of(left_by_fight(session, "Target"), paralysis_effect)->minutes;
    const int held_rounds = rounds_while(session,
                                         [&]
                                         {
                                             check(!helpless() || actor_name(session) != "Target",
                                                   "The helpless take no turn");
                                             return helpless();
                                         });
    check(held_rounds == minutes, "The hold ends with its last round");
    until_turn_of(session, "Target");

    const auto resisted = zapped(31, resolute());
    check(view_of(resisted.session->snapshot(), "Target").status.empty(),
          "One that saves is not held");
}

// In a fight as well a Ring of Protection's bonus and the Cursed Necklace's
// minus go into the saving throw: with the same dice a Wand of Paralyzation
// fails to hold the ring's wearer 3 times in 20 more, and holds the
// necklace's 5 in 20 more.
void worn_save_bonuses_count_in_a_fight()
{
    const auto held = [](std::uint64_t seed, const std::vector<Carried> &items)
    {
        auto fight =
            arrange({member("User", {1, 3}, {{item_key(power_item(84))}}),
                     member("Wearer", {3, 3}, items), foe("Monster", {7, 7}, creature(30))},
                    seed);
        use_item(*fight.session, "User", "Wearer");
        return view_of(fight.session->snapshot(), "Wearer").status == "helpless";
    };
    const std::vector<Carried> ring{{item_key({.type = ring_type, .plus = 3, .save_bonus = 3})}};
    const std::vector<Carried> necklace{
        {item_key({.type = necklace_type, .plus = -5, .save_bonus = -5, .cursed = true})}};
    constexpr int throws = 400;
    int rescued = 0, doomed = 0;
    for (std::uint64_t seed = 1; seed <= throws; ++seed)
    {
        const bool bare = held(seed, {}), ringed = held(seed, ring), choked = held(seed, necklace);
        check(bare || !ringed, "The ring turns no saving throw into a failure");
        check(choked || !bare, "The necklace turns none into a success");
        rescued += bare && !ringed ? 1 : 0;
        doomed += !bare && choked ? 1 : 0;
    }
    check(std::abs(rescued - throws * 3 / 20) < 25, "The ring saves its wearer 3 times in 20");
    check(std::abs(doomed - throws * 5 / 20) < 25, "The necklace dooms its wearer 5 times in 20");
}

// Whether the monster, at its turn, may strike the member beside it.
bool may_strike(rules::CombatSession &session, std::string_view monster, std::string_view target)
{
    until_turn_of(session, monster);
    return offered(session, "melee", target).has_value();
}

// Dust of Disappearance (63, effect 71; effhndlr.pas, EffDustDisappear): no
// one can single out its user, not even one that sees the invisible, for
// 2d10 x 10 rounds.
void dust_of_disappearance_hides_from_those_who_see_the_invisible()
{
    auto seer = creature(50);
    seer.effects.assign(1, {see_invisible_effect, 0, 0, false});
    const auto dusted = [&](std::uint64_t seed)
    {
        auto fight = arrange(
            {member("User", {3, 3}, {{item_key(power_item(86))}}), foe("Seer", {4, 3}, seer)},
            seed);
        use_item(*fight.session, "User", "User");
        return fight;
    };
    {
        auto invisible = member("User", {3, 3}, {});
        invisible.numbers.effects.push_back({invisible_effect, 0, 12, false});
        auto fight = arrange({invisible, foe("Seer", {4, 3}, seer)}, 31);
        check(may_strike(*fight.session, "Seer", "User"), "It sees one that is only invisible");
    }
    const auto fight = dusted(31);
    check(!may_strike(*fight.session, "Seer", "User"), "It cannot single out one under the dust");

    const auto tens = rolled(
        [&](std::uint64_t seed)
        {
            const auto after = dusted(seed);
            const auto hidden = left_by_fight(*after.session, "User");
            const auto *dust = effect_of(hidden, dust_effect);
            check(dust != nullptr, "The dust hides its user");
            const int rounds =
                dust->minutes + static_cast<int>(after.session->snapshot().round) - 1;
            check(rounds % 10 == 0, "The dust lasts tens of rounds");
            return rounds / 10;
        });
    check(are_dice(tens, 2, 10, 0), "The dust lasts 2d10 x 10 rounds");
}

// A Necklace of Missiles (64; magic.pas, SpellFireball) throws a fireball of
// 3, 5 or 7 dice: all within its reach take the same harm, half on a save. It
// reaches 3 squares indoors and 2 in the open, as a Fireball does.
void a_necklace_of_missiles_throws_a_fireball()
{
    const auto thrown = [](std::uint64_t seed, const original::Combatant &target, bool outdoors)
    {
        auto fight = arrange({member("User", {0, 0}, {{item_key(power_item(87))}}),
                              foe("Center", {3, 4}, target), foe("Second", {5, 4}, target),
                              foe("Third", {6, 4}, target), foe("Fourth", {7, 4}, target)},
                             seed, pool,
                             [outdoors](rules::Encounter &encounter)
                             {
                                 encounter.outdoors = outdoors;
                             });
        use_item(*fight.session, "User", {}, rules::Cell{3, 4});
        std::array<int, 4> harm{};
        std::ranges::transform(std::array{"Center", "Second", "Third", "Fourth"}, harm.begin(),
                               [&](const char *name)
                               {
                                   return 500 - hit_points_of(*fight.session, name);
                               });
        return harm;
    };
    const auto harm = rolled(
        [&](std::uint64_t seed)
        {
            const auto taken = thrown(seed, victim(), false);
            return std::ranges::max(taken);
        });
    check(harm.least >= 3 && harm.least < 7 && harm.greatest > 30 && harm.greatest <= 42,
          "The missiles run from 3 dice, below 7's least, to 7 dice, above 5's most");
    check(std::abs(harm.average - 17.5) < 2.5, "They average 5 dice, 17.5");

    const auto failed = thrown(31, victim(), false), saved = thrown(31, resolute(), false),
               open_air = thrown(31, victim(), true);
    const int full = failed[0];
    check(full > 0 && failed == std::array{full, full, full, 0},
          "Indoors one roll harms all within 3 squares");
    check(saved == std::array{full / 2, full / 2, full / 2, 0}, "A saving throw halves the harm");
    check(open_air == std::array{full, full, 0, 0}, "In the open it reaches 2 squares");
}

// Under Gateway's water the missile fizzles, though it is spent.
void a_necklace_of_missiles_fizzles_under_water()
{
    const auto harm = [](bool underwater)
    {
        auto fight =
            arrange({member("User", {0, 0}, {{item_key(power_item(64))}}, fighter_sheet(gateway)),
                     foe("Center", {4, 4}, victim())},
                    31, gateway,
                    [underwater](rules::Encounter &encounter)
                    {
                        encounter.underwater = underwater;
                    });
        use_item(*fight.session, "User", {}, rules::Cell{4, 4});
        check(left_by_fight(*fight.session, "User").items.empty(), "The missile is spent");
        return 500 - hit_points_of(*fight.session, "Center");
    };
    check(harm(false) > 0 && harm(true) == 0, "The missile burns only out of the water");
}

// A spell cast from an item is cast at level 6 (charhlp.pas, GetCasterLevel),
// whatever its user's own: a Wand of Fireballs and one of Lightning Bolts
// strike for 6d6.
void a_wands_spells_are_cast_at_level_6()
{
    constexpr int fireball = 47, lightning_bolt = 51;
    for (const int spell : {fireball, lightning_bolt})
    {
        const auto harm = rolled(
            [&](std::uint64_t seed)
            {
                auto fight =
                    arrange({member("User", {0, 3}, {{item_key(power_item(spell))}}),
                             foe("First", {4, 3}, victim()), foe("Second", {5, 3}, victim()),
                             foe("Third", {6, 3}, victim())},
                            seed);
                auto &session = *fight.session;
                use_item(session, "User", {}, rules::Cell{4, 3});
                // Those that fail their saving throw take the whole roll.
                int most = 0;
                for (const auto name : {"First", "Second", "Third"})
                {
                    most = std::max(most, 500 - hit_points_of(session, name));
                }
                return most;
            });
        check(are_dice(harm, 6, 6, 0), "A wand's spell strikes for 6d6");
    }
}

// Curse's Potion of Extra Healing holds three Cure Light Wounds: 1d8 a draught.
void a_potion_of_extra_healing_cures_three_times()
{
    constexpr int cure_light_wounds = 3;
    auto user = member("User", {1, 3}, {{item_key(power_item(cure_light_wounds, 3))}},
                       fighter_sheet(curse));
    user.numbers.max_hit_points = 100;
    user.numbers.hit_points = 10;
    std::array<int, 3> least{8, 8, 8}, greatest{};
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        auto fight = arrange({user, foe("Monster", {6, 3}, creature(30))}, seed, curse);
        auto &session = *fight.session;
        for (std::size_t draught = 0; draught < 3; ++draught)
        {
            const int before = hit_points_of(session, "User");
            use_item(session, "User", "User");
            const int healed = hit_points_of(session, "User") - before;
            least[draught] = std::min(least[draught], healed);
            greatest[draught] = std::max(greatest[draught], healed);
        }
        until_turn_of(session, "User");
        check(!offered(session, "use"), "The third draught empties it");
    }
    check(least == std::array{1, 1, 1} && greatest == std::array{8, 8, 8},
          "Each draught heals 1d8");
}

// Curse's Resist Paralysis (its power 96, effect 109; effhndlr.pas,
// EffImmuneParalysis): its user cannot be held.
void a_scroll_of_resist_paralysis_stops_a_hold()
{
    constexpr int hold_person = 23;
    auto priest = creature(50, 6);
    priest.class_levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 6;
    priest.spells.assign(1, hold_person);
    const auto held = [&](bool uses_it)
    {
        auto user = member("User", {1, 3}, {{item_key(power_item(96))}}, fighter_sheet(curse));
        user.numbers.saving_throws = victim().saving_throws;
        auto fight = arrange({user, foe("Priest", {4, 3}, priest)}, 31, curse);
        auto &session = *fight.session;
        if (uses_it)
        {
            use_item(session, "User");
        }
        cast_at(session, "Priest", "User");
        return view_of(session.snapshot(), "User").status == "helpless";
    };
    check(held(false), "Hold Person holds one that fails its saving throw");
    check(!held(true), "It cannot hold one the power protects");
}

// A Ring of Invisibility (56; effhndlr.pas, EffRenewInvisibility) hides its
// wearer again each round after it has shown itself by attacking. Gateway's
// ring first hides it as the first round ends.
void a_ring_of_invisibility_hides_its_wearer_each_round()
{
    struct Ring
    {
        GoldBoxGame game;
        std::uint8_t special;
        bool hides_from_the_start;
    };

    constexpr auto secret = GoldBoxGame::secret_of_the_silver_blades;
    for (const auto &[game, special, hides_from_the_start] :
         {Ring{pool, 128, true}, {secret, 0x80, true}, {gateway, 0x80, false}})
    {
        const ItemBytes ring{.type = ring_type,
                             .effect_codes = {0, renew_invisibility_effect, special}};
        auto wearer = member("Wearer", {3, 3}, {{item_key(ring)}}, fighter_sheet(game));
        // It acts before the monster every round.
        wearer.numbers.initiative_bonus = 20;
        auto fight = arrange({wearer, foe("Monster", {4, 3}, creature(500))}, 31, game);
        auto &session = *fight.session;
        const auto monster_may_strike = [&]
        {
            until_turn_of(session, "Monster");
            const bool may = offered(session, "melee", "Wearer").has_value();
            check(session.submit(order(session, "end")), "The monster's turn ends");
            return may;
        };
        check(monster_may_strike() != hides_from_the_start,
              "Only Gateway's wearer starts the fight in sight");
        for (int attack = 0; attack < 2; ++attack)
        {
            until_turn_of(session, "Wearer");
            check(session.submit(order(session, "melee", "Monster")), "The wearer attacks");
            check(monster_may_strike(), "Its attack shows it for the round");
            check(!monster_may_strike(), "The next round the ring hides it again");
        }
    }
}

// Unlimited Adventures' disease-proof item (its effect 76; effects.c,
// fx_disease_immune): Cause Disease does nothing to its wearer.
void a_disease_proof_item_keeps_disease_off()
{
    constexpr auto kit = GoldBoxGame::unlimited_adventures;
    constexpr int cause_disease = 40;
    auto priest = creature(50, 6);
    priest.thac0 = -20;
    priest.class_levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 6;
    priest.spells.assign(1, cause_disease);
    const auto diseased = [&](const std::vector<Carried> &items)
    {
        auto wearer = member("Wearer", {3, 3}, items, fighter_sheet(kit));
        wearer.numbers.saving_throws = victim().saving_throws;
        auto fight = arrange({wearer, foe("Priest", {4, 3}, priest)}, 31, kit);
        auto &session = *fight.session;
        cast_at(session, "Priest", "Wearer");
        return has_effect(left_by_fight(session, "Wearer"), disease_effect);
    };
    check(diseased({}), "Cause Disease takes hold of one without the item");
    check(!diseased({{item_key({.type = ring_type, .effect_codes = {0, 76, 0x80}})}}),
          "It does not on the item's wearer");
}

// The kit's cursed item that lays Bestow Curse (its item 224, effect 36;
// effects.c, fx_accursed): while it stays on, its wearer's attacks and saving
// throws are 4 worse.
void a_curse_laying_item_worsens_attacks_and_saves()
{
    constexpr auto kit = GoldBoxGame::unlimited_adventures;
    const auto cursed_ring = item_key(
        {.type = ring_type, .cursed = true, .effect_codes = {0, bestow_curse_effect, 0x80}});
    const auto saves = dart_saves({cursed_ring}, breath_save, kit);
    check(saves.total_change == -4 && saves.doomed > 0 && saves.rescued == 0 &&
              saves.damage_follows_the_save,
          "Its wearer's saving throws are 4 worse");

    // Against Armor Class 10 the fighter hits on a 10, the cursed one on a 14.
    const auto hits = [&](const std::vector<Carried> &items)
    {
        const auto attacker = member("Wearer", {3, 3}, items, fighter_sheet(kit));
        int landed = 0;
        for (std::uint64_t seed = 1; seed <= 200; ++seed)
        {
            auto fight = arrange({attacker, foe("Target", {4, 3}, creature(500))}, seed, kit);
            auto &session = *fight.session;
            until_turn_of(session, "Wearer");
            check(session.submit(order(session, "melee", "Target")), "The wearer strikes");
            landed += logged(session, hit_message);
        }
        return landed;
    };
    const int bare = hits({}), cursed = hits({{cursed_ring}});
    check(bare > cursed && std::abs((bare - cursed) - 200 * 4 / 20) < 20,
          "It hits about 4 in 20 less often");
}

// A Fireball of 6 dice, on a wearer who fails its saving throw, bare of any
// protection and with `item` readied.
std::pair<int, int> fireball_bare_and_warded(const ItemBytes &item, GoldBoxGame game)
{
    constexpr int fireball = 47;
    const auto harm = [&](const std::vector<Carried> &items)
    {
        auto mage = creature(50, 6);
        mage.class_levels[static_cast<std::size_t>(original::ClassSlot::magic_user)] = 6;
        mage.spells.assign(1, fireball);
        auto wearer = member("Wearer", {1, 3}, items, fighter_sheet(game));
        wearer.numbers.hit_points = wearer.numbers.max_hit_points = 500;
        wearer.numbers.saving_throws = victim().saving_throws;
        auto fight = arrange({wearer, foe("Mage", {7, 3}, mage)}, 31, game);
        auto &session = *fight.session;
        until_turn_of(session, "Mage");
        check(session.submit(order(session, "cast")), "The fireball is begun");
        until_turn_of(session, "Mage");
        const auto aim = offered(session, "aim", {}, rules::Cell{1, 3});
        check(aim && session.submit(*aim), "The fireball is aimed");
        return 500 - hit_points_of(session, "Wearer");
    };
    return {harm({}), harm({{item_key(item)}})};
}

// A Ring of Fire Resistance (61; effhndlr.pas: EffRingFireRes in Pool and
// Champions, EffNormalFireImmunity in Curse) takes 2 off each die of magical
// fire, but leaves 1 a die.
void a_ring_of_fire_resistance_takes_2_off_each_die()
{
    struct Ring
    {
        GoldBoxGame game;
        std::uint8_t special;
    };

    for (const auto &[game, special] : {Ring{pool, 129}, {curse, 0x80}, {champions, 0x80}})
    {
        const auto [bare, warded] =
            fireball_bare_and_warded({.type = ring_type, .effect_codes = {0, 61, special}}, game);
        check(bare >= 6 && warded == std::max(bare - 12, 6),
              "The ring takes 12 off a fireball of 6 dice: " + std::to_string(bare) + " and " +
                  std::to_string(warded));
    }
}

// Pool's and Curse's effect 113 (effhndlr.pas, EffEfreetiFire and
// EffFireDamageReduction) takes 1 off each die of fire, but leaves 1 a die.
void the_efreetis_effect_takes_1_off_each_die_of_fire()
{
    for (const auto game : {pool, curse})
    {
        const auto [bare, warded] = fireball_bare_and_warded(
            {.type = ring_type,
             .effect_codes = {0, 113, static_cast<std::uint8_t>(game == pool ? 129 : 0x80)}},
            game);
        check(bare > 6 && warded == std::max(bare - 6, 6),
              "The effect takes 6 off a fireball of 6 dice: " + std::to_string(bare) + " and " +
                  std::to_string(warded));
    }
}

// A dragon of Dark Queen of Krynn's: its record's immunity byte has bit 80h.
original::Combatant dark_queen_dragon()
{
    por::CharacterRecord record;
    record.game = dark_queen;
    record.race = 7;
    record.target_flags = 0x80;
    auto dragon = victim();
    dragon.traits = original::combatant_from_record(record).traits;
    return dragon;
}

// Dark Queen's weapon of disruption (its effect 147; fxcombat.c,
// fx_disruption_attack) puts an undead creature it hits out of play, and one
// that has the disintegrating ray (its 198) half the time.
void a_weapon_of_disruption_destroys_the_undead()
{
    const auto wielder = [](std::uint8_t code)
    {
        auto placed = member("Wielder", {3, 3},
                             {{item_key({.type = blade_type, .effect_codes = {0, code, 0x80}})}},
                             fighter_sheet(dark_queen));
        placed.numbers.thac0 = -20;
        return placed;
    };
    const auto disrupts = [&](const original::Combatant &target, std::uint64_t seed)
    {
        auto fight = arrange(
            {wielder(147), foe("Target", {4, 3}, target), foe("Bystander", {7, 7}, creature(30))},
            seed, dark_queen);
        auto &session = *fight.session;
        const int harm = first_blow(session, "Wielder", "Target", 3);
        const bool disrupted = logged(session, "{name} is disrupted.") > 0;
        check(disrupted || harm == 10, "One it does not disrupt takes the blade's 10");
        if (disrupted)
        {
            until_turn_of(session, "Wielder");
            check(!offered(session, "melee", "Target"), "The disrupted are out of the fight");
        }
        return disrupted;
    };
    auto skeleton = victim();
    skeleton.undead_level = 1;
    check(disrupts(skeleton, 31), "It disrupts an undead creature of 500 Hit Points");
    check(!disrupts(victim(), 31), "It does not disrupt the living");

    const auto ray_bearer = marked(victim(), 198, dark_queen);
    int disrupted = 0;
    for (std::uint64_t seed = 1; seed <= 100; ++seed)
    {
        disrupted += disrupts(ray_bearer, seed) ? 1 : 0;
    }
    check(disrupted >= 35 && disrupted <= 65, "It disrupts one with the ray half the time");
}

// Dark Queen's dragon slayer (its effect 214; fxcombat.c,
// fx_attack_vs_immunity80) strikes a dragon for 3d12, 6 and the Strength
// bonus whatever the weapon's own dice, or, where the dragon holds its effect
// 84, for the weapon's own and 6.
void a_dark_queen_dragon_slayer_strikes_dragons()
{
    auto wielder = member("Wielder", {3, 3},
                          {{item_key({.type = blade_type, .effect_codes = {0, 214, 0x80}})}},
                          fighter_sheet(dark_queen));
    wielder.numbers.thac0 = -20;
    wielder.numbers.strength = 17;
    const auto blow = [&](const original::Combatant &target, std::uint64_t seed)
    {
        auto fight = arrange({wielder, foe("Target", {4, 3}, target)}, seed, dark_queen);
        return first_blow(*fight.session, "Wielder", "Target");
    };
    const auto dragon = dark_queen_dragon();
    const auto harm = rolled(
        [&](std::uint64_t seed)
        {
            return blow(dragon, seed);
        });
    constexpr int strength_17_damage = 1;
    check(are_dice(harm, 3, 12, 6 + strength_17_damage),
          "It strikes a dragon for 3d12 + 6 and the Strength bonus");
    check(blow(marked(dragon, 84, dark_queen), 31) == 16,
          "It strikes a dragon with effect 84 for the blade's 10 and 6");
    check(blow(victim(), 31) == 10, "It strikes another creature for the blade's 10");
}

// The names of the items the fight's own verb offers the creature whose turn
// it is.
bool offers_item(const rules::CombatSession &session, std::string_view verb, std::string_view name)
{
    return std::ranges::any_of(session.legal_commands(),
                               [&](const rules::Command &command)
                               {
                                   return command.verb == verb && command.label == name;
                               });
}

// The items the member has readied by now, or nothing when it changed none.
std::optional<std::vector<std::uint64_t>> changed_items(const rules::CombatSession &session,
                                                        std::string_view name)
{
    return view_of(session.snapshot(), name).items.readied_items;
}

// In a fight too a cursed weapon cannot be put away (viewchar.pas,
// ToggleReadyItem), so no other can take its place.
void a_cursed_weapon_stays_in_hand_in_a_fight()
{
    for (const bool cursed : {false, true})
    {
        auto fight =
            arrange({member("Wielder", {3, 3},
                            {{item_key({.type = long_sword_type, .plus = -1, .cursed = cursed})},
                             {item_key({.type = blade_type}), false}}),
                     foe("Monster", {6, 3}, creature(30))},
                    31);
        auto &session = *fight.session;
        until_turn_of(session, "Wielder");
        check(offers_item(session, "unready", "Item 1") == !cursed,
              "Only an uncursed sword is offered to be put away");
        check(offers_item(session, "ready", "Item 2") == !cursed,
              "Only an uncursed sword makes way for another");
    }
}

void submit_item(rules::CombatSession &session, std::string_view verb, std::string_view name)
{
    const auto commands = session.legal_commands();
    const auto command =
        std::ranges::find_if(commands,
                             [&](const rules::Command &offered)
                             {
                                 return offered.verb == verb && offered.label == name;
                             });
    check(command != commands.end() && session.submit(*command),
          "The fight lets " + std::string(name) + " be changed");
}

// Readying an item in a fight puts away just what holds its place or the
// hands it needs, in one change that takes no action (#1252).
void readying_in_a_fight_swaps_what_is_in_the_way()
{
    using Ids = std::vector<std::uint64_t>;
    auto fight = arrange({member("Archer", {3, 3},
                                 {{item_key({.type = long_sword_type})},
                                  {item_key({.type = shield_type})},
                                  {item_key({.type = long_bow_type}), false},
                                  {item_key({.type = blade_type}), false},
                                  {item_key({.type = ring_type})}}),
                          foe("Monster", {6, 3}, creature(30))},
                         31);
    auto &session = *fight.session;
    until_turn_of(session, "Archer");
    const auto movement = view_of(session.snapshot(), "Archer").movement_feet;
    const auto readied = [&]
    {
        auto ids = changed_items(session, "Archer").value_or(Ids{});
        std::ranges::sort(ids);
        return ids;
    };

    submit_item(session, "ready", "Item 4");
    check(readied() == Ids{2, 4, 5}, "Another one-handed weapon takes the sword's place alone");
    submit_item(session, "ready", "Item 3");
    check(readied() == Ids{3, 5},
          "A long bow takes both hands: weapon and shield go, the ring stays");
    const auto after = view_of(session.snapshot(), "Archer");
    check(session.snapshot().actor == after.id && after.movement_feet == movement,
          "The swap takes no action and no movement");
    submit_item(session, "ready", "Item 2");
    check(readied() == Ids{2, 5}, "The shield takes a hand from the bow");
}

// A swap that cannot be made whole changes nothing and says what stops it.
void a_blocked_swap_keeps_every_item()
{
    auto fight = arrange({member("Archer", {3, 3},
                                 {{item_key({.type = long_sword_type})},
                                  {item_key({.type = shield_type, .plus = -1, .cursed = true})},
                                  {item_key({.type = long_bow_type}), false}}),
                          foe("Monster", {6, 3}, creature(30))},
                         31);
    auto &session = *fight.session;
    until_turn_of(session, "Archer");
    const auto commands = session.legal_commands();
    check(!offers_item(session, "ready", "Item 3") && offers_item(session, "unready", "Item 1"),
          "A cursed shield keeps the bow out of hand");
    auto forced = *std::ranges::find(commands, "unready", &rules::Command::verb);
    forced.verb = "ready";
    forced.item = 2;
    check(!session.submit(forced) && !changed_items(session, "Archer"),
          "Asked for anyway, it is refused and the sword stays too");
    const auto refusals = session.gear_refusals();
    const auto why = [&](std::uint64_t id)
    {
        const auto refusal = std::ranges::find(refusals, id, &rules::GearRefusal::inventory_id);
        return refusal == refusals.end() ? std::string{} : rules::english(refusal->reason);
    };
    check(why(3) == "Item 2 is cursed and cannot be put away." && why(2) == why(3) &&
              why(1).empty(),
          "The bow and the shield both name the curse: " + why(3));
}

// The computer readies its creatures' best weapon (combatai.pas,
// CalcWeaponPriority and EquipWeaponAndArmor), but never a cursed one, and
// never puts a cursed one away for a better.
void the_computer_neither_readies_nor_swaps_a_cursed_weapon()
{
    const auto readied_after_quick = [](const std::vector<Carried> &items)
    {
        auto fight =
            arrange({member("Wielder", {3, 3}, items), foe("Monster", {4, 3}, creature(500))}, 31);
        auto &session = *fight.session;
        until_turn_of(session, "Wielder");
        check(session.submit(order(session, "quick")), "The computer plays the member's turn");
        return changed_items(session, "Wielder");
    };
    using Items = std::vector<std::uint64_t>;
    const auto sword = item_key({.type = long_sword_type, .plus = 3});
    const auto cursed_sword = item_key({.type = long_sword_type, .plus = 3, .cursed = true});
    check(readied_after_quick({{sword, false}}) == Items{1}, "It readies a packed sword +3");
    check(!readied_after_quick({{cursed_sword, false}}), "It leaves a cursed one packed");

    const auto plain = item_key({.type = long_sword_type});
    const auto cursed_plain = item_key({.type = long_sword_type, .cursed = true});
    check(readied_after_quick({{plain}, {sword, false}}) == Items{2},
          "It puts a plain sword away for the better one");
    check(!readied_after_quick({{cursed_plain}, {sword, false}}),
          "It keeps a cursed sword in hand");
}

// A weapon that sticks in a Baaz's stone body as it dies (Champions' effect
// 67) or that an enchanted Baaz's body tears away (Dark Queen's 187) is lost
// for the fight, but a cursed one stays with its wielder (effhndlr.pas;
// effects.c, fx_disarm_hit). At Dexterity 3 its wielder never holds on.
void a_cursed_weapon_is_not_torn_away()
{
    struct Body
    {
        GoldBoxGame game;
        int effect;
        int hit_points;
        std::string_view message;
    };

    for (const auto &body :
         {Body{champions, 67, 1, "{name} loses a weapon in the Baaz's stone body."},
          Body{dark_queen, 187, 500, "{name} loses a weapon."}})
    {
        for (const bool cursed : {false, true})
        {
            auto sheet = fighter_sheet(body.game);
            sheet.scores[Ability::dexterity] = 3;
            // A blow of 12: Dark Queen's body tears at a multiple of 3.
            auto wielder =
                member("Wielder", {3, 3},
                       {{item_key({.type = blade_type, .plus = 2, .cursed = cursed})}}, sheet);
            wielder.numbers.thac0 = -20;
            auto fight = arrange(
                {wielder,
                 foe("Baaz", {4, 3}, marked(victim(body.hit_points), body.effect, body.game)),
                 foe("Bystander", {7, 7}, creature(30))},
                31, body.game);
            auto &session = *fight.session;
            first_blow(session, "Wielder", "Baaz");
            check(logged(session, body.message) == (cursed ? 0 : 1),
                  "The body takes only an uncursed weapon");
            const auto changed = changed_items(session, "Wielder");
            check(cursed ? !changed : changed && changed->empty(), "The cursed one stays in hand");
        }
    }
}

// A party of one human under a game's rules, whose items are the tests' own.
struct Adventurer
{
    std::shared_ptr<const rules::CharacterRules> creation;
    std::unique_ptr<CampaignParty> party;
    MemberId id{};
};

MemberId add_member(CampaignParty &party, std::string profession, std::string name)
{
    CharacterCreator creator(party.character_rules(), 31);
    const bool krynn = krynn_game(original::game_of(party.character_rules()->identity()));
    creator.select(rules::CreationField::race, krynn ? "krynn_human" : "human");
    creator.select(rules::CreationField::character_class, std::move(profession));
    creator.name(std::move(name));
    test::walk_original_creation(creator);
    const auto id = party.add_pc(creator.create_character());
    test::modify_to_the_highest(party, id);
    return id;
}

Adventurer adventurer(GoldBoxGame game = pool)
{
    Adventurer made;
    made.creation = original::character_rules(original::default_aging, game);
    made.party = std::make_unique<CampaignParty>(module_for(game), made.creation);
    made.id = add_member(*made.party, "fighter", "Brand");
    return made;
}

std::uint64_t given(CampaignParty &party, MemberId id, const ItemBytes &bytes)
{
    por::Equipment item;
    item.stored = item_record(bytes);
    item.base = item_types()[bytes.type];
    party.take_item(id, item);
    return party.member(id).character.inventory().items().back().id;
}

int campaign_thac0(const CampaignParty &party, MemberId id)
{
    const auto participants = party.participants();
    const auto found = std::ranges::find(participants, id, &rules::Participant::id);
    check(found != participants.end(), "The member marches with the party");
    return original::Combatant::decode(found->character_profile)->thac0;
}

constexpr int bestowed_curse_effect = 36;
const ItemBytes cursed_sword{.type = long_sword_type, .plus = -2, .cursed = true};

// Casts Remove Curse on the member: bought at a temple (temple.pas,
// RemoveCurse), cast in camp and read from a scroll there.
void temple_removes_curse(Adventurer &hero)
{
    using rules::TempleService;
    check(hero.party->temple_service_helps(hero.id, TempleService::remove_curse),
          "The temple's Remove Curse helps one with a cursed item");
    hero.party->temple_service(hero.id, TempleService::remove_curse, 0);
}

void cleric_removes_curse_in_camp(Adventurer &hero)
{
    auto &party = *hero.party;
    const auto cleric = add_member(party, "cleric", "Elena");
    party.add_coins(Coin::gold, 100000);
    for (int level = 1; level < 5; ++level)
    {
        party.award_experience(100000, "test:cleric-" + std::to_string(level), cleric);
        party.train_at_hall_level(cleric, 127U, {});
    }
    check(party.rest(), "The party rests");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:remove_curse"}});
    party.use_camp_action(cleric, hero.id, "cast:cleric:remove_curse");
}

bool in_pack(const Adventurer &hero, std::uint64_t item)
{
    return hero.party->member(hero.id).character.inventory().find(item).has_value();
}

bool worn(const Adventurer &hero, std::uint64_t item)
{
    const auto &equipped = hero.party->member(hero.id).equipped;
    return std::ranges::find(equipped, item) != equipped.end();
}

bool still_cursed(const Adventurer &hero, std::uint64_t item)
{
    const auto &carried = hero.party->member(hero.id).character.inventory().find(item)->get();
    return hero.party->rule_module().cursed_item(carried.definition_id);
}

// Pool of Radiance's Remove Curse lifts the curse off the first cursed item
// carried (magic.pas, SpellRemoveCurse): it stays in hand, its minus with it,
// and may now be put away.
void pools_remove_curse_lifts_the_curse_off_the_item()
{
    for (const auto remove_curse : {temple_removes_curse, cleric_removes_curse_in_camp})
    {
        auto hero = adventurer();
        auto &party = *hero.party;
        const int bare = campaign_thac0(party, hero.id);
        const auto sword = given(party, hero.id, cursed_sword);
        party.equip(hero.id, sword, rules::EquipmentOperation::equip);
        check(campaign_thac0(party, hero.id) == bare + 2, "The sword -2 makes its THAC0 2 worse");
        remove_curse(hero);
        check(worn(hero, sword) && !still_cursed(hero, sword) &&
                  campaign_thac0(party, hero.id) == bare + 2,
              "The sword stays in hand, no longer cursed");
        check(!party.temple_service_helps(hero.id, rules::TempleService::remove_curse),
              "Freed, its wielder needs no other");
        party.unequip(hero.id, sword);
        check(in_pack(hero, sword) && campaign_thac0(party, hero.id) == bare,
              "Put away, the sword is still its owner's");
        const auto better = given(party, hero.id, {.type = long_sword_type, .plus = 1});
        party.equip(hero.id, better, rules::EquipmentOperation::equip);
        check(campaign_thac0(party, hero.id) == bare - 1, "It readies a sword +1 instead");
    }
}

// The later games' puts one cursed item away, cursed as it was: the first
// carried, worn or not (Curse's magic.pas, SpellRemoveCurse, and those after
// it), or in Dark Queen and the kit the first worn (spellfx.c).
void the_later_games_remove_curse_puts_one_item_away()
{
    struct Row
    {
        GoldBoxGame game;
        bool passes_over_packed;
    };

    for (const auto &[game, passes_over_packed] :
         {Row{curse, false},
          {GoldBoxGame::secret_of_the_silver_blades, false},
          {gateway, false},
          {champions, false},
          {GoldBoxGame::death_knights_of_krynn, false},
          {GoldBoxGame::pools_of_darkness, false},
          {treasures, false},
          {dark_queen, true},
          {GoldBoxGame::unlimited_adventures, true}})
    {
        auto hero = adventurer(game);
        auto &party = *hero.party;
        const auto packed = given(party, hero.id, {.type = cloak_type, .cursed = true});
        const auto sword = given(party, hero.id, cursed_sword);
        party.equip(hero.id, sword, rules::EquipmentOperation::equip);
        temple_removes_curse(hero);
        check(worn(hero, sword) != passes_over_packed && in_pack(hero, packed),
              "A packed cursed item before the sword takes the spell but where it is passed over");
        if (!passes_over_packed)
        {
            party.drop(hero.id, packed);
            temple_removes_curse(hero);
        }
        check(!worn(hero, sword) && in_pack(hero, sword) && still_cursed(hero, sword),
              "The sword is put away, not lost, and still cursed");
        party.drop(hero.id, sword);
        check(!in_pack(hero, sword), "In the pack it may be given up");
    }
}

// One item a spell, and none when there was a Bestow Curse to lift.
void remove_curse_lifts_one_curse_at_a_time()
{
    for (const auto game : {pool, curse})
    {
        auto hero = adventurer(game);
        auto &party = *hero.party;
        const auto sword = given(party, hero.id, cursed_sword);
        const auto necklace = given(party, hero.id, {.type = necklace_type, .cursed = true});
        party.equip(hero.id, sword, rules::EquipmentOperation::equip);
        party.equip(hero.id, necklace, rules::EquipmentOperation::equip);
        auto state = party.checkpoint();
        state.roster.front().vitals = left_with(5, {{bestowed_curse_effect, 50, 5, false}});
        party.restore(std::move(state));

        const auto bound = [&](std::uint64_t item)
        {
            return worn(hero, item) && still_cursed(hero, item);
        };
        temple_removes_curse(hero);
        check(!carries(party.member(hero.id).character.sheet(), party.member(hero.id).vitals,
                       bestowed_curse_effect) &&
                  bound(sword) && bound(necklace),
              "The first lifts the bestowed curse alone");
        temple_removes_curse(hero);
        check(!bound(sword) && bound(necklace), "The second frees the first item alone");
        temple_removes_curse(hero);
        check(!bound(necklace) == (game == pool), "Curse's third finds the packed sword again");
    }
}

constexpr int remove_curse_spell = 43;

// The party's fight against one monster far off, its member a cleric of the
// 6th level with these spells.
std::unique_ptr<rules::CombatSession> clerics_fight(CampaignParty &party, GoldBoxGame game,
                                                    std::vector<int> spells)
{
    rules::Encounter encounter;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    encounter.participants = party.participants();
    auto &fighter = encounter.participants.front();
    fighter.cell = {3, 3};
    auto numbers = *original::Combatant::decode(fighter.character_profile);
    numbers.class_levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 6;
    numbers.spells = std::move(spells);
    fighter.character_profile = numbers.encode();
    rules::Participant monster;
    monster.id = 99;
    monster.name = "Monster";
    monster.definition = "monster";
    monster.side = rules::Side::opposition;
    monster.cell = {7, 7};
    monster.character_profile = creature(30).encode();
    encounter.participants.push_back(monster);
    party.begin_combat();
    return module_for(game)->create(std::move(encounter), 31);
}

// Cast in a fight it does the same, and the campaign keeps what it did.
void remove_curse_in_a_fight_frees_a_cursed_item()
{
    for (const auto game : {pool, curse})
    {
        auto hero = adventurer(game);
        auto &party = *hero.party;
        const auto sword = given(party, hero.id, cursed_sword);
        party.equip(hero.id, sword, rules::EquipmentOperation::equip);

        auto session = clerics_fight(party, game, {remove_curse_spell});
        cast_at(*session, "Brand", "Brand");
        // A fight saved and loaded keeps it too.
        session = module_for(game)->restore(session->save());
        party.apply_combat(session->snapshot());
        check(in_pack(hero, sword) && worn(hero, sword) == (game == pool) &&
                  still_cursed(hero, sword) == (game == curse),
              "Pool's sword is cursed no more, and Curse's is put away");
    }
}

// The mark that carries the lifted curse home is no spell's, so Dispel Magic
// cast later in the fight does not bring the curse back.
void dispel_magic_leaves_an_uncursed_item_uncursed()
{
    constexpr int dispel_magic = 41, dispels = 4;
    auto hero = adventurer(pool);
    auto &party = *hero.party;
    const auto sword = given(party, hero.id, cursed_sword);
    party.equip(hero.id, sword, rules::EquipmentOperation::equip);

    auto spells = std::vector<int>(dispels, dispel_magic);
    spells.insert(spells.begin(), remove_curse_spell);
    auto session = clerics_fight(party, pool, std::move(spells));
    cast_at(*session, "Brand", "Brand");
    check(logged(*session, "{name}'s item is un-cursed.") == 1, "The first spell lifts the curse");
    for (int casting = 0; casting < dispels; ++casting)
    {
        cast_at(*session, "Brand", "Brand");
    }
    party.apply_combat(session->snapshot());
    check(!still_cursed(hero, sword), "The curse stays lifted");
}

// Sold, dropped or traded, a readied item is refused: "Must be unreadied",
// which a cursed one cannot be (viewchar.pas, CheckItemAvail, every game).
void a_readied_cursed_item_cannot_be_dropped()
{
    auto hero = adventurer();
    auto &party = *hero.party;
    const auto sword = given(party, hero.id, cursed_sword);
    party.equip(hero.id, sword, rules::EquipmentOperation::equip);
    test::rejects(
        [&]
        {
            party.drop(hero.id, sword);
        },
        "A cursed sword in hand cannot be dropped");
    check(worn(hero, sword), "It stays in hand");
}

// Auto-equip leaves an item known to be cursed in the pack (EQUIP-1).
void auto_equip_leaves_a_known_cursed_item_packed()
{
    auto hero = adventurer();
    auto &party = *hero.party;
    const auto sword = given(party, hero.id, {.type = long_sword_type, .plus = 1, .cursed = true});
    const auto change = party.auto_equip(hero.id, sword, UnidentifiedMagic::skip);
    check(!change && party.member(hero.id).equipped.empty(),
          "A sword known to be cursed stays in the pack");
}

// A cursed item in the pack binds no one: like any item that is not readied
// it may be dropped (viewchar.pas, CheckItemAvail).
void a_packed_cursed_item_can_be_dropped()
{
    auto hero = adventurer();
    const auto sword = given(*hero.party, hero.id, cursed_sword);
    hero.party->drop(hero.id, sword);
    check(!hero.party->member(hero.id).character.inventory().find(sword),
          "The cursed sword is dropped from the pack");
}

// Changing class puts away what the new class may not use, but not a cursed
// item (Curse's classcal.pas, ChangeClass).
void a_cursed_item_outlasts_a_change_of_class()
{
    auto hero = adventurer(curse);
    auto &party = *hero.party;
    const auto sword = given(party, hero.id, {.type = fighters_sword_type, .cursed = true});
    const auto shield = given(party, hero.id, {.type = fighters_shield_type});
    party.equip(hero.id, sword, rules::EquipmentOperation::equip);
    party.equip(hero.id, shield, rules::EquipmentOperation::equip);
    party.keep_class_change(hero.id, original::class_change(original::ClassSlot::cleric));
    check(party.member(hero.id).equipped == std::vector{sword},
          "The new cleric puts the fighter's shield away but keeps the cursed sword");
}

// A charged item's spell goes on the member chosen and spends a charge; one of
// no charges never runs out (viewchar.pas, UseItem).
void a_party_uses_charged_items_on_a_chosen_member()
{
    constexpr std::uint8_t cure = 3, bless = 1;
    auto made = adventurer(curse);
    auto &party = *made.party;
    const auto user = made.id;
    const auto mark = add_member(party, "fighter", "Mark");
    auto hurt = party.checkpoint();
    std::ranges::find(hurt.roster, mark, &PartyMember::id)->vitals.hit_points = 1;
    party.restore(std::move(hurt));
    const auto use = [&](std::uint64_t item, MemberId target)
    {
        const auto actions = party.scroll_actions(user, item);
        check(actions.size() == 1, "The item offers its spell, readied or not");
        check(party.read_scroll(user, item, target, actions.front().id).worked,
              "An item never fails");
    };
    const auto wand = given(party, user, {.type = potion_type, .effect_codes = {2, cure, 0}});
    const auto uses_left = [&](std::uint64_t item)
    {
        const auto left = party.member(user).character.inventory().find(item);
        return left ? left->get().quantity : 0U;
    };
    use(wand, mark);
    check(party.member(mark).vitals.hit_points > 1, "Its cure goes on the member chosen");
    check(uses_left(wand) == 1, "A use spends a charge");
    use(wand, mark);
    check(uses_left(wand) == 0, "The last charge takes the item");
    const auto endless = given(party, user, {.type = potion_type, .effect_codes = {0, bless, 0}});
    use(endless, user);
    use(endless, user);
    check(uses_left(endless) == 1, "An item of no charges never runs out");
    for (const auto id : {user, mark})
    {
        const auto &member = party.member(id);
        check(carries(member.character.sheet(), member.vitals, bless), "Its Bless is the party's");
    }
}

// A ring of spell failure spoils half of what its bearer uses in camp, too
// (magic.pas, CastSpell, effect 74): Curse's keeps the item's charge, Gateway's
// spends it.
void spell_failure_spoils_camp_magic()
{
    constexpr std::uint8_t cure = 3, failure = 74;
    constexpr int uses = 40;
    for (const auto game : {curse, gateway})
    {
        const auto made = adventurer(game);
        auto &party = *made.party;
        const auto wand =
            given(party, made.id, {.type = potion_type, .effect_codes = {100, cure, 0}});
        const auto charges = [&]
        {
            return party.member(made.id).character.inventory().find(wand)->get().quantity;
        };
        const auto cast = "0:cast:cleric:cure_light_wounds";
        for (int use = 0; use < uses; ++use)
        {
            check(!party.read_scroll(made.id, wand, made.id, cast).miscast,
                  "Without the ring nothing goes astray");
        }
        const auto ring =
            given(party, made.id, {.type = ring_type, .effect_codes = {0, failure, 0x80}});
        party.equip(made.id, ring, rules::EquipmentOperation::equip);
        const auto before = charges();
        unsigned miscast = 0;
        for (int use = 0; use < uses; ++use)
        {
            const auto casting = party.read_scroll(made.id, wand, made.id, cast);
            check(casting.worked != casting.miscast, "A use works or goes astray");
            miscast += casting.miscast ? 1 : 0;
        }
        check(miscast > uses / 5 && miscast < uses * 4 / 5, "About half go astray");
        check(before - charges() == (game == curse ? uses - miscast : unsigned{uses}),
              "Only Curse's miscast keeps the charge");
    }
}

// What a worn item does to its wearer shows among the member's effects while
// it is worn.
void a_worn_items_effect_shows_until_it_comes_off()
{
    constexpr std::uint8_t invisibility = 25, while_worn = 0x80;
    const auto made = adventurer(curse);
    auto &party = *made.party;
    const auto ring =
        given(party, made.id, {.type = ring_type, .effect_codes = {0, invisibility, while_worn}});
    check(party.status_effects(made.id).empty(), "A packed ring does nothing");
    party.equip(made.id, ring, rules::EquipmentOperation::equip);
    const auto effects = party.status_effects(made.id);
    check(effects.size() == 1 && effects.front().name.source == "Invisible" &&
              effects.front().end == rules::EffectEnd::untimed,
          "The worn ring's invisibility shows");
    party.unequip(made.id, ring);
    check(party.status_effects(made.id).empty(), "It ends as the ring comes off");
}

// The same for a memorized spell, which its caster keeps.
void a_miscast_camp_spell_stays_memorized()
{
    constexpr std::uint8_t failure = 74;
    auto made = adventurer(curse);
    auto &party = *made.party;
    const auto priest = add_member(party, "cleric", "Priest");
    const auto ring = given(party, priest, {.type = ring_type, .effect_codes = {0, failure, 0x80}});
    party.equip(priest, ring, rules::EquipmentOperation::equip);
    auto prepared = party.checkpoint();
    auto &caster = *std::ranges::find(prepared.roster, priest, &PartyMember::id);
    original::Combatant numbers =
        *original::Combatant::decode(party.participants().back().character_profile);
    numbers.spells.assign(1, 1);
    caster.vitals.resources = numbers.encode();
    party.restore(std::move(prepared));
    const std::string bless = "cast:cleric:bless";
    bool miscast = true;
    for (int tries = 0; miscast && tries < 100; ++tries)
    {
        const auto offered = party.camp_actions(priest);
        check(std::ranges::find(offered, bless, &rules::CampAction::id) != offered.end(),
              "The spell is there until it is cast");
        miscast = party.use_camp_action(priest, priest, bless).miscast;
    }
    const auto offered = party.camp_actions(priest);
    check(!miscast && std::ranges::find(offered, bless, &rules::CampAction::id) == offered.end(),
          "Cast at last, the spell is spent");
}

// The campaign's clock plays the Manual's month, and a save keeps the gain.
void a_party_member_keeps_the_manuals_gain()
{
    constexpr std::uint8_t manual = 90;
    constexpr int days = 31;
    const auto made = adventurer(pool);
    auto &party = *made.party;
    const auto constitution = [&]
    {
        return party.member(made.id).character.sheet().scores[Ability::constitution];
    };
    const int before = constitution();
    party.drink_potion(made.id, given(party, made.id, power_item(manual)));
    party.advance_time(std::chrono::hours{24 * days - 1});
    check(constitution() == before, "The month is not over yet");
    party.advance_time(std::chrono::hours{1});
    check(constitution() == before + 1, "The month's end adds a point of Constitution");
    const auto loaded = decode_campaign(encode_campaign(party, nullptr, "manual"), *made.creation,
                                        *module_for(), "manual", nullptr);
    const auto &kept = loaded.party.roster.front().character.sheet();
    const auto &sheet = party.member(made.id).character.sheet();
    check(kept.scores == sheet.scores && kept.hit_points == sheet.hit_points,
          "A save keeps the hardier member");
}

// Pool's aligned weapons burn the hand of another alignment and stay out of it
// (effhndlr.pas, EffAlignedWeapon), in camp as in a fight.
void an_aligned_weapon_burns_another_alignment()
{
    constexpr std::uint8_t aligned_weapon = 132;
    constexpr int burn = 2;
    const auto blade_for = [](int alignment)
    {
        const auto bound = static_cast<std::uint8_t>(burn * 16 + alignment);
        return ItemBytes{.type = long_sword_type, .effect_codes = {0, bound, aligned_weapon}};
    };
    auto hero = adventurer();
    auto &party = *hero.party;
    const auto &sheet = party.member(hero.id).character.sheet();
    const int own = sheet.original->alignment;
    const auto bound = given(party, hero.id, blade_for((own + 1) % 9));
    const auto before = party.member(hero.id).vitals.hit_points;
    const auto burned = party.equip(hero.id, bound);
    check(burned && burned->damage == burn && !worn(hero, bound) &&
              party.member(hero.id).vitals.hit_points == before - burn,
          "Another alignment's weapon burns the hand and stays packed");

    auto session = clerics_fight(party, pool, {});
    const auto name = party.member(hero.id).character.inventory().find(bound)->get().name;
    until_turn_of(*session, "Brand");
    const auto commands = session->legal_commands();
    const auto ready =
        std::ranges::find_if(commands,
                             [&](const rules::Command &command)
                             {
                                 return command.verb == "ready" && command.label == name;
                             });
    check(ready != commands.end() && session->submit(*ready), "A fight lets it be tried");
    check(view_of(session->snapshot(), "Brand").hit_points == before - 2 * burn &&
              offers_item(*session, "ready", name),
          "It burns there too, and is not in hand");

    auto suited = adventurer();
    const auto blade = given(*suited.party, suited.id, blade_for(own));
    check(!suited.party->equip(suited.id, blade) && worn(suited, blade),
          "Its own alignment wields it");
}

// Pool's boulder is for one of giant strength (EffBoulder), which its potion
// gives.
void a_boulder_needs_giant_strength()
{
    constexpr std::uint8_t boulder = 135, giant_strength = 82;
    auto hero = adventurer();
    auto &party = *hero.party;
    const auto rock =
        given(party, hero.id, {.type = long_sword_type, .effect_codes = {0, 0, boulder}});
    std::string refusal;
    try
    {
        party.equip(hero.id, rock);
    }
    catch (const std::runtime_error &error)
    {
        refusal = error.what();
    }
    check(refusal == "Must have Giant Strength" && !worn(hero, rock), "A man cannot lift it");
    const auto name = party.member(hero.id).character.inventory().find(rock)->get().name;
    {
        auto weak = adventurer();
        given(*weak.party, weak.id, {.type = long_sword_type, .effect_codes = {0, 0, boulder}});
        const auto session = clerics_fight(*weak.party, pool, {});
        until_turn_of(*session, "Brand");
        check(!offers_item(*session, "ready", name), "Nor in a fight");
    }
    const auto potion =
        given(party, hero.id, {.type = potion_type, .effect_codes = {1, giant_strength, 0}});
    check(party.drink_potion(hero.id, potion).worked, "The potion is drunk");
    check(!party.equip(hero.id, rock) && worn(hero, rock), "A giant's strength lifts it");
}

// Dark Queen's item of effect 140 turns whoever readies it to stone
// (charview.c, item_effect), in camp as in a fight.
void a_stoning_item_petrifies_its_bearer()
{
    constexpr std::uint8_t stone_self = 140, grants_effect = 0x80;
    const ItemBytes idol{
        .type = long_sword_type, .cursed = true, .effect_codes = {0, stone_self, grants_effect}};
    auto camped = adventurer(dark_queen);
    const auto taken = given(*camped.party, camped.id, idol);
    check(!camped.party->equip(camped.id, taken) && worn(camped, taken), "The item is readied");
    const auto &vitals = camped.party->member(camped.id).vitals;
    check(vitals.hit_points == 0 && vitals.description == original::stoned_description,
          "Its bearer is a statue");

    auto hero = adventurer(dark_queen);
    const auto carried = given(*hero.party, hero.id, idol);
    const auto name = hero.party->member(hero.id).character.inventory().find(carried)->get().name;
    const auto session = clerics_fight(*hero.party, dark_queen, {});
    until_turn_of(*session, "Brand");
    const auto commands = session->legal_commands();
    const auto ready =
        std::ranges::find_if(commands,
                             [&](const rules::Command &command)
                             {
                                 return command.verb == "ready" && command.label == name;
                             });
    check(ready != commands.end() && session->submit(*ready), "A fight lets it be readied");
    check(logged(*session, "{name} is stoned.") == 1, "And its bearer is stoned there");
}

// Treasures' jumping boots (viewchar.pas, UseJumpItem) carry their wearer to a
// free square within 4, out of whatever holds it, and cost no action.
void jumping_boots_leap_out_of_a_hold()
{
    constexpr std::uint8_t boots_effect = 160, jumps = 0x0F;
    constexpr int cannot_move = 336;
    const auto boots = item_key({.type = ring_type, .effect_codes = {0, boots_effect, jumps}});
    auto user = member("User", {3, 3}, {{boots}}, fighter_sheet(treasures));
    user.numbers.effects.push_back({cannot_move, 0, 0, false});
    auto fight = arrange({user, foe("Foe", {4, 3}, creature(500))}, 31, treasures);
    auto &session = *fight.session;
    until_turn_of(session, "User");
    check(!offered(session, "move"), "Held, it cannot walk");
    check(session.submit(order(session, "use")), "The boots are used");
    check(!offered(session, "aim", {}, rules::Cell{3, 8}), "Four squares are as far as it leaps");
    const auto onto_foe = offered(session, "aim", {}, rules::Cell{4, 3});
    check(onto_foe && session.submit(*onto_foe), "A taken square may be aimed at");
    check(logged(session, "{name} cannot go there.") == 1 &&
              view_of(session.snapshot(), "User").cell == rules::Cell{3, 3},
          "But not jumped to");
    check(session.submit(order(session, "use")), "The boots never run out");
    const auto away = offered(session, "aim", {}, rules::Cell{1, 1});
    check(away && session.submit(*away), "A free square is aimed at");
    check(view_of(session.snapshot(), "User").cell == rules::Cell{1, 1} &&
              logged(session, "{name} is free to move.") == 1 &&
              logged(session, "{name} jumps.") == 1 && actor_name(session) == "User",
          "It jumps there, free, its turn its own still");
}

// Treasures' potion of spell enhancing (UseEffectItem, EffEmpowered) lasts 1d4 x
// 10 + 40 minutes, in camp as in a fight, and does nothing more to one empowered.
void spell_enhancing_empowers_its_drinker()
{
    constexpr std::uint8_t empowerment = 159, lays_effect = 0x11;
    const auto potion =
        item_key({.type = potion_type, .effect_codes = {2, empowerment, lays_effect}});
    auto fight = arrange({member("User", {3, 3}, {{potion}}, fighter_sheet(treasures)),
                          foe("Foe", {6, 6}, creature(500))},
                         31, treasures);
    auto &session = *fight.session;
    until_turn_of(session, "User");
    check(session.submit(order(session, "use")) && session.submit(order(session, "use")),
          "The potion is drunk twice");
    check(logged(session, "{name} is empowered.") == 1 &&
              logged(session, "{name} is already affected.") == 1 && actor_name(session) == "User",
          "The second draught does nothing, and neither takes the turn");

    const auto module = module_for(treasures);
    const auto sheet = fighter_sheet(treasures);
    RandomState random{31};
    rules::VitalState state{10, false, {}, {}};
    check(module->usable_outside_combat(potion), "It may be drunk in camp");
    module->drink_potion(sheet, state, potion, random);
    check(carries(sheet, state, original::empowered), "It empowers there too");
    bool refused = false;
    try
    {
        module->drink_potion(sheet, state, potion, random);
    }
    catch (const std::runtime_error &)
    {
        refused = true;
    }
    check(refused, "Not twice over");
    module->pass_time(state, sheet, 0, 49);
    check(carries(sheet, state, original::empowered), "For 50 minutes at least");
    module->pass_time(state, sheet, 49, 80);
    check(!carries(sheet, state, original::empowered), "And 80 at most");
}

// An empowered cleric casts 3 levels higher (charhlp.pas, GetCasterLevel):
// its Prayer lasts as many minutes longer.
void empowerment_raises_the_caster_level()
{
    static constexpr int prayer = 42, prayer_effect = 49;
    const auto minutes = [](std::vector<original::Effect> effects)
    {
        auto caster = member("Caster", {3, 3}, {}, fighter_sheet(treasures));
        caster.numbers.class_levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 6;
        caster.numbers.spells = {prayer};
        caster.numbers.effects = std::move(effects);
        auto fight = arrange({caster, foe("Foe", {6, 6}, creature(500))}, 31, treasures);
        cast_at(*fight.session, "Caster", "Caster");
        const auto left = original::Combatant::decode(
            view_of(fight.session->snapshot(), "Caster").persistent.resources);
        check(left.has_value(), "The caster's numbers are kept");
        const auto cast = std::ranges::find(left->effects, prayer_effect, &original::Effect::code);
        check(cast != left->effects.end(), "The Prayer lies on its caster");
        return cast->minutes;
    };
    check(minutes({{original::empowered, 60, 255, true}}) == minutes({}) + 3,
          "Empowered, it casts 3 levels higher");
}

} // namespace

int main()
{
    try
    {
        a_cursed_swords_minus_worsens_thac0_and_damage();
        magic_arrows_add_their_plus_to_the_bows();
        armor_and_shields_count_their_plus();
        the_better_ring_of_protection_guards();
        bracers_and_cloaks_add_their_plus();
        a_cursed_necklace_worsens_armor_class_and_saves();
        a_ring_of_protection_makes_saving_throws();
        a_cursed_necklace_fails_saving_throws();
        a_girdle_of_the_dwarves_saves_against_poison();
        a_weapon_of_icewind_dale_doubles_its_harm();
        a_weapon_of_stonecutting_doubles_its_harm();
        glacier_armor_halves_a_fire_creatures_blow();
        a_potion_of_speed_hastes_for_its_rounds();
        a_potion_of_speed_cures_slow();
        a_potion_of_giant_strength_strikes_harder();
        keoghtums_ointment_heals_in_a_fight();
        keoghtums_ointment_cures_before_it_heals();
        keoghtums_ointment_works_in_camp();
        a_potion_of_giant_strength_wears_off();
        potions_of_speed_and_invisibility_work_in_camp();
        the_manual_trains_for_a_month();
        a_fight_can_end_the_manuals_month();
        protections_and_dust_work_in_camp();
        a_party_uses_charged_items_on_a_chosen_member();
        spell_failure_spoils_camp_magic();
        a_miscast_camp_spell_stays_memorized();
        a_party_member_keeps_the_manuals_gain();
        death_knights_items_have_their_powers();
        a_javelin_of_lightning_strikes_and_runs_on();
        a_wand_of_paralyzation_holds_for_its_rounds();
        worn_save_bonuses_count_in_a_fight();
        dust_of_disappearance_hides_from_those_who_see_the_invisible();
        a_necklace_of_missiles_throws_a_fireball();
        a_necklace_of_missiles_fizzles_under_water();
        a_wands_spells_are_cast_at_level_6();
        a_potion_of_extra_healing_cures_three_times();
        a_scroll_of_resist_paralysis_stops_a_hold();
        a_ring_of_invisibility_hides_its_wearer_each_round();
        a_worn_items_effect_shows_until_it_comes_off();
        a_disease_proof_item_keeps_disease_off();
        a_curse_laying_item_worsens_attacks_and_saves();
        a_weapon_of_disruption_destroys_the_undead();
        a_dark_queen_dragon_slayer_strikes_dragons();
        a_ring_of_fire_resistance_takes_2_off_each_die();
        the_efreetis_effect_takes_1_off_each_die_of_fire();
        a_cursed_weapon_stays_in_hand_in_a_fight();
        readying_in_a_fight_swaps_what_is_in_the_way();
        a_blocked_swap_keeps_every_item();
        the_computer_neither_readies_nor_swaps_a_cursed_weapon();
        a_cursed_weapon_is_not_torn_away();
        pools_remove_curse_lifts_the_curse_off_the_item();
        the_later_games_remove_curse_puts_one_item_away();
        remove_curse_lifts_one_curse_at_a_time();
        remove_curse_in_a_fight_frees_a_cursed_item();
        dispel_magic_leaves_an_uncursed_item_uncursed();
        a_readied_cursed_item_cannot_be_dropped();
        auto_equip_leaves_a_known_cursed_item_packed();
        a_packed_cursed_item_can_be_dropped();
        a_cursed_item_outlasts_a_change_of_class();
        an_aligned_weapon_burns_another_alignment();
        a_boulder_needs_giant_strength();
        a_stoning_item_petrifies_its_bearer();
        jumping_boots_leap_out_of_a_hold();
        spell_enhancing_empowers_its_drinker();
        empowerment_raises_the_caster_level();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Original item efficacy tests passed.\n";
    return 0;
}
