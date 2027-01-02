// The original rules' character sheet (character_sheet_model.h, issue 862):
// the numbers Pool of Radiance's rules give the issue's illustrated
// character, each section's agreement with what a fight and a hall use, and
// that reading a sheet changes nothing.
#include "character_sheet_model.h"
#include "game_rules.h"
#include "installed_games.h"
#include "opengold/campaign_save.h"
#include "opengold/default_party.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "opengold/sheet_display.h"
#include "sheet_fixture.h"
#include "test_support.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

using namespace opengold;
using namespace presentation::character_sheet;
using opengold::rules::english;
using opengold::test::check;
using opengold::test::SheetCharacter;
using presentation::creation_sheet::Effect;

namespace
{
RulesFiles files_of(GoldBoxGame game)
{
    return {std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/rules/srd-5.2.1/combat.rules",
            test::installed_game_folder(game),
            game,
            {}};
}

const RulesFiles pool_files = files_of(GoldBoxGame::pool_of_radiance);
const GameRules original_rules{GameRules::Set::original, original::default_aging};

std::vector<por::ItemTemplate> pool_items()
{
    std::ifstream file(pool_files.original_game / "ITEMS", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    return *por::decode_item_templates(bytes);
}

// An item of a type that, once readied, stays until Remove Curse.
por::Equipment cursed_item(const std::vector<por::ItemTemplate> &types, std::uint8_t type)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = type;
    raw[54] = 1;
    por::Equipment item;
    item.stored = por::decode_items(raw)->front();
    item.base = types.at(type);
    return item;
}

std::shared_ptr<CampaignParty> pool_party()
{
    return new_campaign_party(original_rules, pool_files);
}

std::string value_of(const std::vector<Fact> &facts, std::string_view label)
{
    for (const auto &fact : facts)
    {
        if (english(fact.label) == label)
        {
            return english(fact.value);
        }
    }
    return {};
}

const AbilityRow &ability(const CharacterSheet &sheet, std::string_view name)
{
    for (const auto &row : sheet.abilities)
    {
        if (english(row.name) == name)
        {
            return row;
        }
    }
    throw std::runtime_error("The sheet has no such ability");
}

int roll_against(const CharacterSheet &sheet, int armor_class)
{
    for (const auto &entry : sheet.attack.chart)
    {
        if (entry.armor_class == armor_class)
        {
            return entry.roll;
        }
    }
    throw std::runtime_error("The chart has no such Armor Class");
}

std::string joined(const std::vector<Message> &messages)
{
    std::string text;
    for (const auto &message : messages)
    {
        text += (text.empty() ? "" : " ") + english(message);
    }
    return text;
}

// The money under a label, each kind held: "5 pp 42 gp Gems 3".
std::string money_of(const CharacterSheet &sheet, std::string_view label)
{
    for (const auto &line : sheet.money)
    {
        if (english(line.label) == label)
        {
            return joined(line.holdings);
        }
    }
    return {};
}

// A count as the sheet writes it: 1,000.
std::string grouped(std::uint32_t count)
{
    auto digits = std::to_string(count);
    for (auto at = static_cast<std::ptrdiff_t>(digits.size()) - 3; at > 0; at -= 3)
    {
        digits.insert(static_cast<std::size_t>(at), ",");
    }
    return digits;
}

std::string weapon_text(const WeaponLine &line)
{
    return joined({line.name, line.status, line.attacks, line.to_hit, line.damage_bonus, line.thac0,
                   line.small_medium, line.large});
}

const rules::SheetDisplayRules &display(const CampaignParty &party)
{
    return *party.rule_module().sheet_display();
}

// A fighter of a race, level and scores, with this much experience.
SheetCharacter fighter(original::Race race, int level, unsigned experience)
{
    SheetCharacter wanted;
    wanted.race = race;
    wanted.levels[static_cast<std::size_t>(original::ClassSlot::fighter)] = level;
    wanted.scores = {16, 12, 12, 10, 10, 10};
    wanted.experience = experience;
    return wanted;
}

// The issue's acceptance numbers for Mira, each against the rules' data.
void the_illustrated_character()
{
    auto party = pool_party();
    const auto types = pool_items();
    const auto id = test::add_mira(*party, types);
    const auto &member = party->member(id);
    const auto sheet = member_sheet(*party, member);

    check(sheet.name == "Mira Nightfall" &&
              joined(sheet.identity) == "Elf Female Age 180 Chaotic Good",
          "The identity is the name, race, sex, age and alignment: " + joined(sheet.identity));

    // Leather armor is Armor Class 8, Dexterity 18 takes 4 off, and the sum
    // is the Armor Class the fight uses.
    const auto parts =
        display(*party).armor_class_parts(member.character.sheet(), party->readied_gear(id));
    check(parts.armor == 8 && parts.dexterity == -4 && parts.shield == 0 && parts.ring == 0 &&
              parts.other_items == 0 && !parts.shield_item && parts.armor_item &&
              parts.armor_class == 4,
          "Leather armor's 8 with Dexterity's -4 is Armor Class 4");
    check(parts.armor_class == party->profile(id).armor_class,
          "The parts sum to the combat profile's Armor Class");
    check(sheet.defense.parts.size() == 2 && english(sheet.defense.parts[0].value) == "8" &&
              english(sheet.defense.parts[1].label) == "Dexterity" &&
              english(sheet.defense.parts[1].value) == "-4" &&
              sheet.defense.parts[1].effect == Effect::helps &&
              english(sheet.defense.armor_class) == "4" &&
              english(sheet.defense.shield_state) == "No shield" &&
              value_of(sheet.glance, "Armor Class") == "4",
          "The sheet explains Armor Class 4 and says no shield is readied");

    // Base THAC0 17 with the elf's +1 and the sword's +1 is 15, each once.
    const auto attack =
        display(*party).attack_display(member.character.sheet(), party->readied_gear(id));
    check(attack.base_thac0 == 17 && attack.thac0 == 15 && attack.hit_bonuses.size() == 2 &&
              attack.hit_bonuses[0].source == rules::AttackBonusSource::race_weapon_skill &&
              attack.hit_bonuses[0].amount == 1 &&
              attack.hit_bonuses[1].source == rules::AttackBonusSource::enchantment &&
              attack.hit_bonuses[1].amount == 1,
          "Base THAC0 17 with two +1 bonuses is 15");
    check(original::Combatant::decode(party->profile(id).data)->thac0 == attack.thac0,
          "The readied THAC0 is the combat profile's");
    check(joined(sheet.attack.thac0_terms) ==
                  "Base 17 - 1 for elven sword skill - 1 for enchantment = 15" &&
              value_of(sheet.glance, "THAC0") == "15",
          "The sheet explains the THAC0: " + joined(sheet.attack.thac0_terms));
    check(sheet.attack.chart.size() == 21 && sheet.attack.chart.front().armor_class == 10 &&
              sheet.attack.chart.back().armor_class == -10 && roll_against(sheet, 10) == 5 &&
              roll_against(sheet, 0) == 15 && roll_against(sheet, -5) == 20 &&
              roll_against(sheet, -10) == 20,
          "The chart needs 5 against AC 10, 15 against AC 0 and 20 against AC -10");
    for (const auto &entry : sheet.attack.chart)
    {
        check(original::attack_hits(entry.roll, attack.thac0, entry.armor_class, 0) &&
                  (entry.roll == 2 ||
                   !original::attack_hits(entry.roll - 1, attack.thac0, entry.armor_class, 0)),
              "Each roll of the chart is the lowest that hits under the game's rule");
    }

    check(english(sheet.advancement.experience) == "11,250 XP per class" &&
              sheet.advancement.lines.size() == 3,
          "The shared experience shows once: " + english(sheet.advancement.experience));
    const std::array<std::array<std::string_view, 4>, 3> expected{
        {{"Fighter", "4", "18,001", "6,751"},
         {"Magic-User", "4", "22,501", "11,251"},
         {"Thief", "5", "20,001", "8,751"}}};
    for (std::size_t at = 0; at < expected.size(); ++at)
    {
        const auto &line = sheet.advancement.lines[at];
        check(english(line.class_name) == expected[at][0] &&
                  english(line.level) == expected[at][1] &&
                  english(line.next_level_experience) == expected[at][2] &&
                  english(line.experience_needed) == expected[at][3] && !line.ready,
              "Fighter 4, magic-user 4 and thief 5 need 6,751, 11,251 and 8,751 more");
    }

    check(value_of(ability(sheet, "Strength").columns, "Melee hit") == "0" &&
              ability(sheet, "Strength").columns[0].effect == Effect::plain &&
              value_of(ability(sheet, "Strength").columns, "Damage") == "+1" &&
              value_of(ability(sheet, "Strength").columns, "Load allowance") == "+35 lb" &&
              value_of(ability(sheet, "Dexterity").columns, "Missile hit") == "+3" &&
              value_of(ability(sheet, "Dexterity").columns, "Initiative") == "+3" &&
              value_of(ability(sheet, "Dexterity").columns, "Armor Class") == "-4" &&
              ability(sheet, "Dexterity").columns[2].effect == Effect::helps &&
              value_of(ability(sheet, "Constitution").columns, "Hit point bonus") == "0" &&
              ability(sheet, "Intelligence").columns.empty() &&
              ability(sheet, "Wisdom").columns.empty() &&
              value_of(ability(sheet, "Charisma").columns, "Parley (leader)") == "+25",
          "Each score carries the effects the game applies, a real zero as 0");

    const std::array<std::array<std::string_view, 4>, 5> saves{
        {{"Paralysis, poison or death", "12", "0", "12"},
         {"Rod, staff or wand", "11", "0", "11"},
         {"Petrification or polymorph", "11", "0", "11"},
         {"Breath weapon", "15", "0", "15"},
         {"Spells", "12", "0", "12"}}};
    for (std::size_t at = 0; at < saves.size(); ++at)
    {
        const auto &line = sheet.saving_throws[at];
        check(english(line.name) == saves[at][0] && english(line.base) == saves[at][1] &&
                  english(line.modifier) == saves[at][2] && english(line.target) == saves[at][3],
              "The saving throws read in the sheet's order");
    }

    check(sheet.weapons.lines.size() == 3 &&
              weapon_text(sheet.weapons.lines[0]) ==
                  "Short sword Readied 1 +2 +2 15 1d6 + 2 1d8 + 2" &&
              weapon_text(sheet.weapons.lines[1]) ==
                  "Long sword Carried 1 +1 +1 16 1d8 + 1 1d12 + 1" &&
              weapon_text(sheet.weapons.lines[2]) == "Dagger Carried 1 0 +1 17 1d4 + 1 1d3 + 1" &&
              sheet.weapons.lines[0].readied && !sheet.weapons.lines[1].readied,
          "The readied sword and the two carried weapons: " + weapon_text(sheet.weapons.lines[0]) +
              "; " + weapon_text(sheet.weapons.lines[1]) + "; " +
              weapon_text(sheet.weapons.lines[2]));
    check(english(sheet.weapons.title) == "Melee weapons" && !sheet.weapons.shows_range &&
              english(sheet.weapons.note) ==
                  "Damage rolls include the weapon bonus and +1 from Strength",
          "The weapons are melee weapons and the note names Strength's damage");

    const std::array<std::string_view, 8> chances{"65%", "52%", "45%", "55%",
                                                  "51%", "25%", "90%", "25%"};
    check(sheet.thief_skills.size() == 8, "A thief shows its eight skills");
    for (std::size_t at = 0; at < chances.size(); ++at)
    {
        check(english(sheet.thief_skills[at].value) == chances[at], "Each thief skill's chance");
    }

    check(sheet.spells.size() == 1 && english(sheet.spells[0].title) == "Magic-user spells" &&
              sheet.spells[0].levels.size() == 2,
          "A magic-user of level 4 casts two spell levels and no others are listed");
    const auto &first = sheet.spells[0].levels[0], &second = sheet.spells[0].levels[1];
    check(english(first.level) == "1st" && english(first.slots) == "3 / 3" &&
              first.spells.size() == 2 && english(first.spells[0].name) == "Magic Missile" &&
              english(first.spells[0].copies) == "2" && english(first.spells[1].name) == "Sleep" &&
              english(first.spells[1].copies) == "1",
          "Two Magic Missiles and a Sleep fill the three first-level slots");
    check(english(second.level) == "2nd" && english(second.slots) == "2 / 2" &&
              second.spells.size() == 2 && english(second.spells[0].name) == "Mirror Image" &&
              english(second.spells[1].name) == "Stinking Cloud",
          "Mirror Image and Stinking Cloud fill the two second-level slots");
    check(sheet.hit_points.current == 24 && sheet.hit_points.maximum == 24 &&
              value_of(sheet.glance, "Movement") == "12" &&
              money_of(sheet, "Party funds") == "0 gp" && sheet.conditions.empty() &&
              sheet.campaign.empty(),
          "Hit Points, movement and the party's funds; no campaign details in Pool of Radiance");
}

// Reading the sheet, with its comparison of the carried weapons, leaves the
// character, its equipment, the party's order and the save as they were.
void reading_a_sheet_changes_nothing()
{
    auto party = pool_party();
    const auto types = pool_items();
    party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto id = test::add_mira(*party, types);
    const auto save = [&]
    {
        return encode_campaign(*party, nullptr, {});
    };
    const auto before = save();
    const auto equipped = party->member(id).equipped;
    const auto items =
        std::vector<InventoryItem>(party->member(id).character.inventory().items().begin(),
                                   party->member(id).character.inventory().items().end());
    const auto slots = party->state().slots;
    const auto leader = party->leader();
    for (int reading = 0; reading < 3; ++reading)
    {
        const auto sheet = member_sheet(*party, party->member(id));
        check(sheet.weapons.lines.size() == 3, "Each reading compares the carried weapons");
    }
    const auto &after_items = party->member(id).character.inventory().items();
    check(party->member(id).equipped == equipped && std::ranges::equal(after_items, items) &&
              party->state().slots == slots && party->leader() == leader,
          "The equipment, the inventory and the party's order are unchanged");
    check(save() == before, "The save is byte for byte what it was");
}

// The inventory lists every item carried with whether it is readied, and
// for each the party's own reason when it would refuse the change, asked
// without making it. A carried weapon may take the readied one's place, as
// a click swaps them (#884); readying what the party allows changes the
// sheet's numbers.
void the_inventory_and_its_refusals()
{
    auto party = pool_party();
    const auto types = pool_items();
    const auto id = test::add_mira(*party, types);
    const auto row = [&](std::string_view name) -> InventoryLine
    {
        const auto sheet = member_sheet(*party, party->member(id));
        for (const auto &line : sheet.inventory.lines)
        {
            if (english(line.name) == name)
            {
                return line;
            }
        }
        throw std::runtime_error("No such item on the sheet: " + std::string(name));
    };
    const auto before = encode_campaign(*party, nullptr, {});
    const auto sheet = member_sheet(*party, party->member(id));
    check(sheet.inventory.changeable && sheet.inventory.lines.size() == 4,
          "A party member's four items are listed and can change");
    check(row("Leather armor").readied && row("Short sword").readied &&
              english(row("Leather armor").refusal).empty() &&
              english(row("Short sword").refusal).empty(),
          "The readied armor and sword may be put away");
    const auto long_sword = row("Long sword");
    check(!long_sword.readied && long_sword.quantity == 1 && english(long_sword.refusal).empty() &&
              english(row("Dagger").refusal).empty(),
          "A carried weapon may take the readied sword's place: " + english(long_sword.refusal));
    check(encode_campaign(*party, nullptr, {}) == before, "Asking why changes nothing");
    try
    {
        party->equip(id, long_sword.item);
        check(false, "Without the swap the party refuses a second weapon");
    }
    catch (const std::runtime_error &refusal)
    {
        check(std::string(refusal.what()) == "Already using another item there",
              "Without the swap the party refuses in the original's words");
    }
    // Putting the armor away worsens the Armor Class; the sword put away
    // frees the hand for the long sword, whose THAC0 the sheet then shows.
    party->unequip(id, row("Leather armor").item);
    check(value_of(member_sheet(*party, party->member(id)).glance, "Armor Class") == "6" &&
              !row("Leather armor").readied,
          "Without the leather armor the Armor Class is 6");
    // The long sword swapped in gives the sheet its THAC0; the short sword
    // may be swapped back.
    party->equip(id, row("Long sword").item, rules::EquipmentOperation::equip, TakenPlace::swap);
    check(value_of(member_sheet(*party, party->member(id)).glance, "THAC0") == "16" &&
              row("Long sword").readied && !row("Short sword").readied &&
              english(row("Short sword").refusal).empty(),
          "The long sword swapped in gives THAC0 16 and the short sword may come back");
    // A cursed sword readied stays: a carried weapon is refused in the
    // original's words, not swapped for it, and the sword's own row says why
    // it stays.
    const auto bound =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto stuck = test::give(*party, bound, cursed_item(types, test::pool_long_sword));
    const auto spare = test::give(*party, bound, test::sheet_item(types, test::pool_short_sword));
    party->equip(bound, stuck);
    const auto line_of = [&](std::uint64_t item)
    {
        for (const auto &line : member_sheet(*party, party->member(bound)).inventory.lines)
        {
            if (line.item == item)
            {
                return line;
            }
        }
        throw std::runtime_error("No such item on the sheet");
    };
    check(english(line_of(spare).refusal) == "It's cursed" &&
              english(line_of(stuck).refusal) == "It's cursed",
          "Beside a cursed sword another is refused: " + english(line_of(spare).refusal) + " / " +
              english(line_of(stuck).refusal));
    // A draft or a pool character has its items listed and nothing to change.
    const auto alone = character_sheet(party->rule_module(), party->member(id).character);
    check(!alone.inventory.changeable && alone.inventory.lines.size() == 4 &&
              std::ranges::none_of(alone.inventory.lines,
                                   [](const InventoryLine &line)
                                   {
                                       return line.readied || !line.refusal.source.empty();
                                   }),
          "A character in no party lists its items read-only");
}

// The five saving throws of a single-class fighter, whose wand and
// petrification numbers differ, each by its meaning and not its stored
// place; Wisdom alone changes none.
void saving_throws_by_meaning()
{
    auto party = pool_party();
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto &sheet = party->member(id).character.sheet();
    const auto &stored = sheet.original->saving_throws;
    using original::Save;
    const auto at = [&](Save save)
    {
        return stored[static_cast<std::size_t>(save)];
    };
    check(at(Save::rod_staff_wand) != at(Save::petrification_polymorph),
          "A fighter's wand and petrification saves differ");
    const auto rows = display(*party).saving_throws(sheet, {}, party->member(id).vitals);
    const std::array expected{at(Save::paralysis_poison_death), at(Save::rod_staff_wand),
                              at(Save::petrification_polymorph), at(Save::breath_weapon),
                              at(Save::spell)};
    for (std::size_t row = 0; row < rows.size(); ++row)
    {
        check(static_cast<std::size_t>(rows[row].kind) == row && rows[row].base == expected[row] &&
                  rows[row].roll_bonus == 0 && rows[row].target == expected[row],
              "Each save is its own number: " + std::to_string(row));
    }
    const auto shown = member_sheet(*party, party->member(id));
    check(english(shown.saving_throws[1].name) == "Rod, staff or wand" &&
              english(shown.saving_throws[1].target) == std::to_string(at(Save::rod_staff_wand)) &&
              english(shown.saving_throws[2].name) == "Petrification or polymorph" &&
              english(shown.saving_throws[2].target) ==
                  std::to_string(at(Save::petrification_polymorph)),
          "The sheet's wand and petrification rows are not transposed");

    auto wise = fighter(original::Race::human, 1, 0);
    wise.scores[4] = 18;
    auto dull = wise;
    dull.scores[4] = 6;
    const auto wise_rows =
        display(*party).saving_throws(test::sheet_character(*party, wise).sheet(), {}, {});
    const auto dull_rows =
        display(*party).saving_throws(test::sheet_character(*party, dull).sheet(), {}, {});
    for (std::size_t row = 0; row < wise_rows.size(); ++row)
    {
        check(wise_rows[row].base == dull_rows[row].base &&
                  wise_rows[row].roll_bonus == dull_rows[row].roll_bonus &&
                  wise_rows[row].target == dull_rows[row].target,
              "Wisdom alone changes no saving throw");
    }
    const auto wise_sheet =
        character_sheet(party->rule_module(), test::sheet_character(*party, wise));
    check(ability(wise_sheet, "Wisdom").columns.empty(),
          "A fighter's Wisdom shows no adjustment at all");
}

// A dwarf's Constitution helps against poison, wands and spells as the
// fight counts it, and against nothing else.
void a_real_saving_throw_modifier()
{
    auto party = pool_party();
    auto wanted = fighter(original::Race::dwarf, 1, 0);
    wanted.scores[2] = 16; // Constitution 14 to 17 adds 4 to the die.
    const auto id = party->add_pc(test::sheet_character(*party, wanted));
    const auto sheet = member_sheet(*party, party->member(id));
    const std::array<bool, 5> helped{true, true, false, false, true};
    for (std::size_t row = 0; row < helped.size(); ++row)
    {
        const auto &line = sheet.saving_throws[row];
        const int base = std::stoi(english(line.base)), target = std::stoi(english(line.target));
        check(helped[row] ? english(line.modifier) == "-4" && target == base - 4 &&
                                line.modifier_effect == Effect::helps
                          : english(line.modifier) == "0" && target == base &&
                                line.modifier_effect == Effect::plain,
              "A dwarf of Constitution 16 saves 4 better against poison, wands and spells: " +
                  english(line.name) + " " + english(line.modifier));
    }
}

// A class at its race's limit, a class with the next level's experience,
// and their agreement with what a hall would train.
void advancement_states()
{
    auto party = pool_party();
    // An elf fighter of Strength 16 stops at level 5 in Pool of Radiance.
    const auto capped =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::elf, 5, 100'000)));
    const auto capped_sheet = member_sheet(*party, party->member(capped));
    check(capped_sheet.advancement.lines.size() == 1 &&
              english(capped_sheet.advancement.lines[0].experience_needed) ==
                  "Race limit reached" &&
              english(capped_sheet.advancement.lines[0].next_level_experience) == "—" &&
              !capped_sheet.advancement.lines[0].ready &&
              english(capped_sheet.advancement.experience) == "100,000 XP",
          "A class at its race's limit says so and names no threshold");
    check(party->rule_module()
              .classes_to_train(party->member(capped).character.sheet(), 100'000)
              .empty(),
          "A hall does not train the capped class either");

    const auto ready =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 2'001)));
    const auto ready_sheet = member_sheet(*party, party->member(ready));
    check(english(ready_sheet.advancement.lines[0].experience_needed) == "Ready to advance" &&
              english(ready_sheet.advancement.lines[0].next_level_experience) == "2,001" &&
              ready_sheet.advancement.lines[0].ready,
          "A class with its next level's experience is ready to advance");
    check(party->rule_module().classes_to_train(party->member(ready).character.sheet(), 2'001) ==
              std::vector<std::string>{"fighter"},
          "A hall trains the ready class");

    const auto short_of =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 2'000)));
    const auto rows = display(*party).advancement(party->member(short_of).character.sheet(), 2'000);
    check(rows.size() == 1 && rows[0].state == rules::AdvancementState::needs_experience &&
              rows[0].experience_needed == 1U,
          "One short of the threshold needs 1 more");
}

// Gateway stops every class at its own level, whatever the race.
void a_game_cap()
{
    const auto files = files_of(GoldBoxGame::gateway_to_the_savage_frontier);
    if (files.original_game.empty())
    {
        std::cout << "Gateway's files are not here; its level cap is not checked.\n";
        return;
    }
    auto party = new_campaign_party(original_rules, files);
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 8, 1'000'000)));
    const auto sheet = member_sheet(*party, party->member(id));
    check(english(sheet.advancement.lines.at(0).experience_needed) == "Level cap reached",
          "Gateway's fighter of level 8 is at the game's cap: " +
              english(sheet.advancement.lines.at(0).experience_needed));
}

// A member with a shield and no weapon, hurt and then dead; exceptional
// Strength; and a character in no party, from its own data only.
void other_states()
{
    auto party = pool_party();
    const auto types = pool_items();
    auto wanted = fighter(original::Race::human, 3, 5'000);
    wanted.scores[0] = 18;
    wanted.hit_points = 30;
    const auto character = test::sheet_character(*party, wanted);
    const auto alone = character_sheet(party->rule_module(), character);
    const auto &own = character.sheet();
    check(alone.hit_points.current == own.hit_points &&
              alone.hit_points.maximum == own.hit_points &&
              money_of(alone, "Money") == std::to_string(own.original->gold) + " gp" &&
              money_of(alone, "Party funds").empty() && alone.conditions.empty(),
          "A character in no party shows its own Hit Points and money, and no party funds");
    check(value_of(alone.glance, "Armor Class") ==
                  std::to_string(party->rule_module().character_profile(own, {}).armor_class) &&
              english(alone.defense.parts[0].label) == "No armor" &&
              english(alone.attack.attack_name) == "Unarmed" && alone.weapons.lines.size() == 1 &&
              english(alone.weapons.lines[0].small_medium).starts_with("1d2"),
          "With nothing readied it has the rules' unarmored Armor Class and bare-handed attack");
    check(english(ability(alone, "Strength").score) ==
              (own.original->exceptional_strength ? "18/" : "18") +
                  (own.original->exceptional_strength
                       ? std::string(own.original->exceptional_strength % 100 < 10 ? "0" : "") +
                             std::to_string(own.original->exceptional_strength % 100)
                       : std::string()),
          "Strength 18 shows its percentile when it has one");
    check(alone.advancement.bonus && english(alone.advancement.bonus->value) == "+10%",
          "A fighter's Strength above 15 earns a tenth more experience");

    const auto id = party->add_pc(character);
    const auto shield = test::give(*party, id, test::sheet_item(types, test::pool_shield));
    party->equip(id, shield, rules::EquipmentOperation::equip);
    party->add_coins(Coin::gold, 42);
    const auto armed = member_sheet(*party, party->member(id));
    const auto parts = display(*party).armor_class_parts(own, party->readied_gear(id));
    check(parts.shield == -1 && parts.shield_item &&
              parts.armor + parts.shield + parts.dexterity + parts.ring + parts.other_items ==
                  parts.armor_class &&
              parts.armor_class == party->profile(id).armor_class,
          "A shield takes 1 off and the parts still sum to the profile's Armor Class");
    check(english(armed.defense.shield_state) == "Shield readied" &&
              english(armed.attack.attack_name) == "Unarmed" &&
              money_of(armed, "Party funds") == "42 gp" && money_of(armed, "Money").empty(),
          "The sheet says the shield is readied, no weapon is, and names the party's funds");

    rules::HazardAttack blow;
    blow.automatic = true;
    blow.damage_bonus = 4;
    (void)party->hazard_attack(id, blow);
    const auto hurt = member_sheet(*party, party->member(id));
    check(hurt.hit_points.current == hurt.hit_points.maximum - 4 && !hurt.hit_points.dead,
          "A hurt member shows its current Hit Points: " + std::to_string(hurt.hit_points.current));
    blow.damage_bonus = 200;
    (void)party->hazard_attack(id, blow);
    const auto dead = member_sheet(*party, party->member(id));
    check(dead.hit_points.dead && dead.readiness == Readiness::dead,
          "A dead member's sheet says so");
}

// For many characters the Armor Class parts sum to the profile's, the
// THAC0's parts to its difference from the base, and a hall trains only
// classes the sheet calls ready.
void the_display_agrees_with_the_engine()
{
    auto party = pool_party();
    using original::Profession;
    using original::Race;
    const std::array professions{Profession::fighter, Profession::thief, Profession::magic_user,
                                 Profession::cleric, Profession::fighter_thief};
    const std::array slots{std::array{2, -1}, std::array{6, -1}, std::array{5, -1},
                           std::array{0, -1}, std::array{2, 6}};
    for (std::size_t at = 0; at < professions.size(); ++at)
    {
        for (const unsigned experience : {0U, 3'000U, 40'000U, 900'000U})
        {
            SheetCharacter wanted;
            wanted.race = Race::dwarf;
            wanted.profession = professions[at];
            wanted.scores = {17, 15, 15, 12, 12, 12};
            wanted.experience = experience;
            for (const int slot : slots[at])
            {
                if (slot >= 0)
                {
                    wanted.levels[static_cast<std::size_t>(slot)] = 2;
                }
            }
            const auto character = test::sheet_character(*party, wanted);
            const auto &sheet = character.sheet();
            const auto &shown = display(*party);
            const auto parts = shown.armor_class_parts(sheet, {});
            check(parts.armor + parts.shield + parts.dexterity + parts.ring + parts.other_items ==
                          parts.armor_class &&
                      parts.armor_class ==
                          party->rule_module().character_profile(sheet, {}).armor_class,
                  "The Armor Class parts sum to the profile's");
            const auto attack = shown.attack_display(sheet, {});
            int bonuses = 0;
            for (const auto &bonus : attack.hit_bonuses)
            {
                bonuses += bonus.amount;
            }
            check(attack.base_thac0 - bonuses == attack.thac0 &&
                      attack.base_thac0 == sheet.original->thac0,
                  "The THAC0's parts sum to its difference from the class's base");
            const auto training = party->rule_module().classes_to_train(sheet, experience);
            const auto rows = shown.advancement(sheet, experience);
            std::vector<std::string> ready;
            for (const auto &row : rows)
            {
                if (row.state == rules::AdvancementState::ready)
                {
                    ready.push_back(row.class_id);
                }
            }
            check(ready == training, "The classes the sheet calls ready are those a hall trains");
        }
    }
}

// A game's party, or none where the game's files are not here.
std::shared_ptr<CampaignParty> party_of(GoldBoxGame game, std::string_view name)
{
    const auto files = files_of(game);
    if (files.original_game.empty())
    {
        std::cout << name << "'s files are not here; its sheet is not checked.\n";
        return nullptr;
    }
    return new_campaign_party(original_rules, files);
}

std::string needed(const CharacterSheet &sheet, std::size_t line = 0)
{
    return english(sheet.advancement.lines.at(line).experience_needed);
}

// Money reads in the campaign's currency, together with gems and jewelry.
void money_in_campaign_currency()
{
    auto pool = pool_party();
    const auto pool_member =
        pool->add_pc(test::sheet_character(*pool, fighter(original::Race::human, 1, 0)));
    pool->add_coins(Coin::gold, 42);
    pool->add_coins(Coin::platinum, 5);
    pool->add_coins(Coin::gems, 3);
    const auto mixed = money_of(member_sheet(*pool, pool->member(pool_member)), "Party funds");
    check(mixed == "67 gp Gems 3", "Mixed coins show as gold, followed by gems: " + mixed);
    // An NPC's sheet shows the part of its share it takes, by the leader's
    // Charisma (npc_takings; the owner, 2026-12-20).
    const auto hireling = pool->recruit(
        "test:hireling", test::sheet_character(*pool, fighter(original::Race::human, 1, 0)));
    const auto share = money_of(member_sheet(*pool, pool->member(hireling)), "Share of won coins");
    check(
        share == "100% of its share, by the leader's Charisma of 10" &&
            money_of(member_sheet(*pool, pool->member(pool_member)), "Share of won coins").empty(),
        "An NPC's sheet shows its share of won coins, a player character's none: " + share);

    if (auto darkness = party_of(GoldBoxGame::pools_of_darkness, "Pools of Darkness"))
    {
        const auto character =
            test::sheet_character(*darkness, fighter(original::Race::human, 1, 0));
        const auto &own = *character.sheet().original;
        const auto alone = money_of(character_sheet(darkness->rule_module(), character), "Money");
        check(own.gold == 0 && own.platinum > 0 && alone == grouped(5 * own.platinum) + " gp",
              "A Pools of Darkness character's platinum is displayed as gold: " + alone);
        const auto id = darkness->add_pc(character);
        const auto banked = darkness->state().wealth;
        const auto funds = money_of(member_sheet(*darkness, darkness->member(id)), "Party funds");
        check(funds == grouped(5 * coins(banked, Coin::platinum)) + " gp",
              "The party's platinum reads as its value in gold: " + funds);
        darkness->add_coins(Coin::jewelry, 2);
        check(money_of(member_sheet(*darkness, darkness->member(id)), "Party funds") ==
                  funds + " Jewelry 2",
              "Jewelry the purse holds is shown");
    }
    if (auto curse = party_of(GoldBoxGame::curse_of_the_azure_bonds, "Curse"))
    {
        const auto character = test::sheet_character(*curse, fighter(original::Race::human, 1, 0));
        const auto &own = *character.sheet().original;
        const auto alone = money_of(character_sheet(curse->rule_module(), character), "Money");
        check(own.gold == 0 && alone == grouped(5 * own.platinum) + " gp",
              "A Curse character's platinum reads as its value in gold: " + alone);
    }
    if (auto knights = party_of(GoldBoxGame::death_knights_of_krynn, "Death Knights"))
    {
        auto wanted = fighter(original::Race::krynn_human, 1, 0);
        const auto character = test::sheet_character(*knights, wanted);
        const auto &own = *character.sheet().original;
        const auto sheet = character_sheet(knights->rule_module(), character);
        const auto alone = money_of(sheet, "Money");
        check(own.gold == 0 && alone == std::to_string(own.platinum) + " steel" &&
                  sheet.money.size() == 1 && sheet.money[0].holdings.size() == 1,
              "Krynn's steel reads as steel, once: " + alone);
        auto empty = party_of(GoldBoxGame::death_knights_of_krynn, "Death Knights");
        const auto id = empty->add_pc(character);
        empty->add_coins(Coin::platinum, 500);
        const auto funds = money_of(member_sheet(*empty, empty->member(id)), "Party funds");
        check(coins(empty->state().wealth, Coin::platinum) >= 500 &&
                  funds == grouped(coins(empty->state().wealth, Coin::platinum)) + " steel",
              "The party's steel: " + funds);
    }
}

// A weapon that is thrown as well as swung attacks at its rate of fire, as
// the fight has it, and shows how far it reaches.
void a_thrown_melee_weapon()
{
    auto party = party_of(GoldBoxGame::curse_of_the_azure_bonds, "Curse");
    if (!party)
    {
        return;
    }
    std::ifstream file(files_of(GoldBoxGame::curse_of_the_azure_bonds).original_game / "ITEMS",
                       std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    const auto types = *por::decode_item_templates(bytes);
    // Curse's fighter of level 7 strikes three times in two rounds.
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 7, 70'000)));
    constexpr std::uint8_t curse_dagger = 7;
    const auto dagger = test::give(*party, id, test::sheet_item(types, curse_dagger));
    const auto &own = party->member(id).character.sheet();
    const auto bare = display(*party).attack_display(own, party->readied_gear(id));
    check(bare.attacks_per_two_rounds == 3 && !bare.range,
          "Bare-handed, the fighter has its class's three attacks in two rounds");
    party->equip(id, dagger, rules::EquipmentOperation::equip);
    const auto fought = original::Combatant::decode(party->profile(id).data);
    check(fought && fought->missile && fought->missile->throwable && fought->missile->loaded,
          "The fight throws the dagger readied");
    const auto attack = display(*party).attack_display(own, party->readied_gear(id));
    check(attack.attacks_per_two_rounds == fought->missile->rate_per_two_rounds &&
              attack.attacks_per_two_rounds != fought->attacks[0].rate_per_two_rounds &&
              !attack.missile_only && attack.range == fought->missile->range,
          "Its attacks are the fight's rate of fire, not the class's melee rate: " +
              std::to_string(attack.attacks_per_two_rounds));
    const auto sheet = member_sheet(*party, party->member(id));
    check(sheet.weapons.shows_range && english(sheet.weapons.title) == "Melee weapons" &&
              english(sheet.weapons.lines.at(0).range) == std::to_string(*attack.range) &&
              english(sheet.weapons.lines.at(0).attacks) == "1",
          "The sheet shows the thrown weapon's range and one attack a round");
}

// Why a class goes no higher names the real cause: the game's cap before a
// race's limit it equals, a knightly order's limit, and the last level.
void advancement_causes()
{
    using original::ClassSlot;
    using original::Race;
    if (auto gateway = party_of(GoldBoxGame::gateway_to_the_savage_frontier, "Gateway"))
    {
        // A half-elf fighter of Strength 18 may reach 8, which is Gateway's cap.
        auto at_both = fighter(Race::half_elf, 8, 1'000'000);
        at_both.scores[0] = 18;
        const auto both = gateway->add_pc(test::sheet_character(*gateway, at_both));
        check(needed(member_sheet(*gateway, gateway->member(both))) == "Level cap reached",
              "At the game's cap and the race's limit alike, the cap is named");
        // An elf fighter of Strength 16 stops at 5, below the cap.
        const auto elf =
            gateway->add_pc(test::sheet_character(*gateway, fighter(Race::elf, 5, 1'000'000)));
        check(needed(member_sheet(*gateway, gateway->member(elf))) == "Race limit reached",
              "Below the cap, the race's limit is named");
    }
    if (auto queen = party_of(GoldBoxGame::dark_queen_of_krynn, "Dark Queen"))
    {
        test::SheetCharacter knight;
        knight.race = Race::krynn_human;
        knight.profession = original::Profession::knight;
        knight.levels[static_cast<std::size_t>(ClassSlot::monk)] = 18;
        knight.scores = {16, 12, 12, 12, 13, 12};
        knight.experience = 100'000'000;
        knight.knight_order = 2;
        const auto sword = queen->add_pc(test::sheet_character(*queen, knight));
        const auto sword_sheet = member_sheet(*queen, queen->member(sword));
        check(needed(sword_sheet) == "Order's limit reached" &&
                  english(sword_sheet.advancement.lines.at(0).class_name) == "Knight",
              "A Sword knight of level 18 is at its order's limit: " + needed(sword_sheet));
        knight.knight_order = 3;
        knight.levels[static_cast<std::size_t>(ClassSlot::monk)] = 40;
        const auto rose = queen->add_pc(test::sheet_character(*queen, knight));
        check(needed(member_sheet(*queen, queen->member(rose))) == "Highest level",
              "Level 40 is the highest level, not a race's limit");
    }
}

// A dual-class human's earlier class is dormant until the new class passes
// it and counts after; an earlier cleric that counts has its Wisdom row.
void a_dual_class_human()
{
    auto party = party_of(GoldBoxGame::curse_of_the_azure_bonds, "Curse");
    if (!party)
    {
        return;
    }
    using original::ClassSlot;
    const auto cleric = static_cast<std::size_t>(ClassSlot::cleric);
    auto wanted = fighter(original::Race::human, 3, 5'000);
    wanted.scores = {17, 12, 12, 10, 17, 10};
    wanted.earlier_levels[cleric] = 5;
    wanted.level_at_class_change = 5;
    const auto dormant =
        character_sheet(party->rule_module(), test::sheet_character(*party, wanted));
    check(dormant.advancement.lines.size() == 2 && needed(dormant, 0) == "Earlier class, dormant" &&
              english(dormant.advancement.lines[0].class_name) == "Cleric" &&
              english(dormant.advancement.experience) == "5,000 XP" &&
              ability(dormant, "Wisdom").columns.empty(),
          "An earlier class the new one has not passed is dormant, its Wisdom idle: " +
              needed(dormant, 0));
    wanted.levels[static_cast<std::size_t>(ClassSlot::fighter)] = 6;
    wanted.experience = 40'000;
    const auto counting =
        character_sheet(party->rule_module(), test::sheet_character(*party, wanted));
    check(needed(counting, 0) == "Earlier class, counting" &&
              value_of(ability(counting, "Wisdom").columns, "Cleric bonus spells") == "+5",
          "Once passed it counts again, and Wisdom 17 gives its five bonus spells: " +
              value_of(ability(counting, "Wisdom").columns, "Cleric bonus spells"));
}

// A Pools of Darkness paladin's Charisma shows its chance to lead NPC allies
// as a fight begins: its level's part and Charisma's. Curse has paladins and
// no leadership, so no row.
void a_paladin_leads()
{
    auto party = party_of(GoldBoxGame::pools_of_darkness, "Pools of Darkness");
    if (!party)
    {
        return;
    }
    using original::ClassSlot;
    test::SheetCharacter paladin;
    paladin.profession = original::Profession::paladin;
    paladin.levels[static_cast<std::size_t>(ClassSlot::paladin)] = 2;
    paladin.scores = {17, 10, 15, 10, 13, 17};
    const auto sheet =
        character_sheet(party->rule_module(), test::sheet_character(*party, paladin));
    check(sheet.advancement.bonus && english(sheet.advancement.bonus->value) == "0%" &&
              value_of(ability(sheet, "Strength").columns, "Experience bonus").empty() &&
              value_of(ability(sheet, "Wisdom").columns, "Experience bonus").empty(),
          "A paladin missing a prime score has one neutral XP bonus under Advancement");
    auto ranger = paladin;
    ranger.profession = original::Profession::ranger;
    ranger.levels = {};
    ranger.levels[static_cast<std::size_t>(ClassSlot::ranger)] = 2;
    ranger.scores = {17, 14, 15, 16, 16, 14};
    const auto ranger_sheet =
        character_sheet(party->rule_module(), test::sheet_character(*party, ranger));
    check(ranger_sheet.advancement.bonus &&
              english(ranger_sheet.advancement.bonus->value) == "+10%",
          "A ranger meeting all three prime scores receives one ten percent bonus");
    const auto &charisma = ability(sheet, "Charisma").columns;
    check(value_of(charisma, "Leads NPC allies") == "40% + 20% from Charisma",
          "A paladin of level 2 with Charisma 17 leads at 40% and 20% more: " +
              value_of(charisma, "Leads NPC allies"));
    const auto fighter_sheet = character_sheet(
        party->rule_module(), test::sheet_character(*party, fighter(original::Race::human, 2, 0)));
    check(value_of(ability(fighter_sheet, "Charisma").columns, "Leads NPC allies").empty(),
          "A fighter leads no one");
    if (auto curse = party_of(GoldBoxGame::curse_of_the_azure_bonds, "Curse"))
    {
        const auto curse_sheet =
            character_sheet(curse->rule_module(), test::sheet_character(*curse, paladin));
        check(value_of(ability(curse_sheet, "Charisma").columns, "Leads NPC allies").empty(),
              "Curse's paladin has no leadership");
    }
}

// Secret of the Silver Blades bars a magic-user's sixth and seventh spell
// levels and a cleric's sixth below a score, which is not a bonus of the
// score that opens them.
void secret_spell_level_gates()
{
    auto party = party_of(GoldBoxGame::secret_of_the_silver_blades, "Secret");
    if (!party)
    {
        return;
    }
    using original::ClassSlot;
    const auto sheet_with =
        [&](ClassSlot slot, original::Profession profession, int intelligence, int wisdom)
    {
        test::SheetCharacter wanted;
        wanted.profession = profession;
        wanted.levels[static_cast<std::size_t>(slot)] = 14;
        wanted.scores = {10, 10, 10, intelligence, wisdom, 10};
        return character_sheet(party->rule_module(), test::sheet_character(*party, wanted));
    };
    using original::Profession;
    const auto slots = [](ClassSlot slot, int wisdom, int intelligence)
    {
        return original::spell_slots(slot, 14, wisdom, intelligence,
                                     GoldBoxGame::secret_of_the_silver_blades);
    };
    check(slots(ClassSlot::magic_user, 10, 11)[5] == 0 &&
              slots(ClassSlot::magic_user, 10, 12)[5] > 0 &&
              slots(ClassSlot::magic_user, 10, 13)[6] == 0 &&
              slots(ClassSlot::magic_user, 10, 14)[6] > 0,
          "The rules give a mage of 14 sixth-level slots from Intelligence 12 and seventh from 14");
    const auto dull = sheet_with(ClassSlot::magic_user, Profession::magic_user, 11, 10);
    const auto fair = sheet_with(ClassSlot::magic_user, Profession::magic_user, 13, 10);
    const auto keen = sheet_with(ClassSlot::magic_user, Profession::magic_user, 14, 10);
    check(value_of(ability(dull, "Intelligence").columns, "Spell levels barred") == "2" &&
              value_of(ability(fair, "Intelligence").columns, "Spell levels barred") == "1" &&
              value_of(ability(keen, "Intelligence").columns, "Spell levels barred").empty(),
          "Intelligence 11 bars two spell levels, 13 one and 14 none");

    const auto bonus = [&](int wisdom)
    {
        return ability(sheet_with(ClassSlot::cleric, Profession::cleric, 10, wisdom), "Wisdom");
    };
    const auto plain = slots(ClassSlot::cleric, 12, 10), wise = slots(ClassSlot::cleric, 18, 10);
    int added = 0;
    for (std::size_t at = 0; at < 5; ++at)
    {
        added += wise[at] - plain[at];
    }
    check(plain[5] == 0 && slots(ClassSlot::cleric, 16, 10)[5] == 0 && wise[5] > 0,
          "The rules give a cleric of 14 sixth-level slots only from Wisdom 17");
    check(value_of(bonus(18).columns, "Cleric bonus spells") == "+" + std::to_string(added) &&
              value_of(bonus(18).columns, "Spell levels barred").empty() &&
              value_of(bonus(16).columns, "Spell levels barred") == "1" &&
              value_of(bonus(17).columns, "Spell levels barred").empty(),
          "Wisdom's bonus spells leave out the levels it opens, which a lower Wisdom bars: " +
              value_of(bonus(18).columns, "Cleric bonus spells"));
}

// Death Knights of Krynn: the knight's row and order, a cleric's deity and
// its gift spells, a mage's robe, the moon's bonus spells and its part in
// the saves, steel, and no moons for a character under no calendar.
void a_krynn_party(GoldBoxGame game, std::string_view title)
{
    auto party = party_of(game, title);
    if (!party)
    {
        return;
    }
    using original::ClassSlot;
    using original::Race;
    test::SheetCharacter knight;
    knight.name = "Sturm";
    knight.race = Race::krynn_human;
    knight.profession = original::Profession::knight;
    knight.levels[static_cast<std::size_t>(ClassSlot::monk)] = 3;
    knight.scores = {16, 12, 12, 12, 13, 12};
    knight.knight_order = 1;
    const auto knight_character = test::sheet_character(*party, knight);
    const auto alone = character_sheet(party->rule_module(), knight_character);
    check(joined(alone.campaign) == "Knight order: Crown",
          "A character under no calendar shows its order and no moons: " + joined(alone.campaign));
    if (game == GoldBoxGame::death_knights_of_krynn)
    {
        check(value_of(ability(alone, "Charisma").columns, "Leads NPC allies") == "20%",
              "A knight of the Crown with Charisma 12 leads NPC allies at its order's 20%: " +
                  value_of(ability(alone, "Charisma").columns, "Leads NPC allies"));
    }
    const auto knight_id = party->add_pc(knight_character);
    const auto knight_sheet = member_sheet(*party, party->member(knight_id));
    check(english(knight_sheet.advancement.lines.at(0).class_name) == "Knight" &&
              joined(knight_sheet.campaign) ==
                  "Solinari: Full moon   Lunitari: Full moon   Nuitari: Full moon "
                  "Knight order: Crown" &&
              knight_sheet.saving_throw_causes.empty(),
          "A knight in a party shows the calendar's moons and its order: " +
              joined(knight_sheet.campaign));

    // Mishakal gives her clerics three gifts, which have slots of their own.
    test::SheetCharacter cleric;
    cleric.race = Race::krynn_human;
    cleric.profession = original::Profession::cleric;
    cleric.levels[static_cast<std::size_t>(ClassSlot::cleric)] = 3;
    cleric.scores = {12, 12, 12, 12, 16, 12};
    cleric.deity = 4;
    const auto cleric_character = test::sheet_character(*party, cleric);
    const auto &cleric_own = cleric_character.sheet();
    const auto gift = original::spell_id(504);
    check(cleric_own.original->deity_spell_slots[0] == 3 && original::spell(504, game)->level == 0,
          "A cleric of Mishakal has three slots for her gifts, spells of level 0");
    const std::vector<std::string> memorized{gift};
    const auto lists = display(*party).spell_lists(cleric_own, {}, memorized);
    check(!lists.empty() && lists[0].class_id == "cleric" && lists[0].levels.at(0).level == 0 &&
              lists[0].levels[0].capacity == 3 && lists[0].levels[0].used == 1 &&
              lists[0].levels[0].spells.size() == 1 && lists[0].bonus_spells == 0,
          "The gift memorized is listed in the gifts' own slots");
    const auto cleric_sheet = character_sheet(party->rule_module(), cleric_character);
    check(!cleric_sheet.spells.empty() &&
              english(cleric_sheet.spells[0].levels.at(0).level) == "Deity's gifts" &&
              english(cleric_sheet.spells[0].levels[0].slots) == "0 / 3" &&
              english(cleric_sheet.spells[0].levels.at(1).level) == "1st" &&
              joined(cleric_sheet.campaign) == "Deity: Mishakal",
          "The sheet lists the deity's gifts before the first level and names the deity");

    // A White mage under a full Solinari: two bonus spells and saves 1 better.
    test::SheetCharacter mage;
    mage.race = Race::krynn_human;
    mage.profession = original::Profession::magic_user;
    mage.levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 3;
    mage.scores = {10, 12, 12, 16, 12, 12};
    mage.robe_order = 1;
    const auto mage_character = test::sheet_character(*party, mage);
    const auto lone_mage = character_sheet(party->rule_module(), mage_character);
    check(joined(lone_mage.campaign) == "Robe order: White" &&
              english(lone_mage.spells.at(0).levels.back().slots) == "+2",
          "A lone mage receives the stored moon's spell allowance without a party calendar");
    // Champions reads a different byte in RollSavingThrow. Only the later
    // two Krynn games give this mage a saving-throw bonus for its robe moon.
    const bool moon_helps_saves = game != GoldBoxGame::champions_of_krynn;
    const std::string expected_cause =
        moon_helps_saves ? "Modifiers include -1 for the moon of the robe" : "";
    check(joined(lone_mage.saving_throw_causes) == expected_cause,
          "The lone mage explains the save adjustment its own game applies");
    const auto mage_id = party->add_pc(mage_character);
    const auto &mage_member = party->member(mage_id);
    const auto &mage_own = mage_member.character.sheet();
    const auto mage_lists = display(*party).spell_lists(mage_own, {}, {});
    check(mage_own.original->krynn_moon_phases[0] == 2 && mage_lists.size() == 1 &&
              mage_lists[0].bonus_spells == 2,
          "The rules allow the mage two more spells under its full moon");
    const auto saves = display(*party).saving_throws(mage_own, {}, mage_member.vitals);
    for (const auto &row : saves)
    {
        if (moon_helps_saves)
        {
            check(row.roll_bonus == 1 && row.sources.size() == 1 &&
                      row.sources[0].source == rules::SaveBonusSource::moon &&
                      row.sources[0].amount == 1 && row.target == row.base - 1,
                  "The moon improves each save by one in Death Knights and Dark Queen");
        }
        else
        {
            check(row.roll_bonus == 0 && row.sources.empty() && row.target == row.base,
                  "Champions gives this mage no moon adjustment on any save");
        }
    }
    const auto mage_sheet = member_sheet(*party, mage_member);
    check(joined(mage_sheet.saving_throw_causes) == expected_cause,
          "The party mage explains the save adjustment its own game applies");
    check(mage_sheet.spells.size() == 1 &&
              english(mage_sheet.spells[0].title) == "Magic-user spells" &&
              english(mage_sheet.spells[0].levels.back().level) == "Moon bonus" &&
              english(mage_sheet.spells[0].levels.back().slots) == "+2" &&
              english(mage_sheet.spells[0].levels.front().level) == "1st" &&
              english(mage_sheet.advancement.lines.at(0).class_name) == "Magic-User",
          "The moon's two bonus spells show beside the slots, not in a level's capacity");
    check(joined(mage_sheet.campaign).ends_with("Robe order: White") &&
              !money_of(mage_sheet, "Party funds").empty() &&
              money_of(mage_sheet, "Party funds").ends_with(" steel"),
          "The mage's robe and the party's steel: " + money_of(mage_sheet, "Party funds"));
}

// A member's state with these lasting conditions and nothing else.
rules::VitalState with_conditions(std::initializer_list<original::Effect> conditions)
{
    rules::VitalState state;
    state.hit_points = 10;
    state.resources = original::rested_state(std::vector<original::Effect>(conditions));
    return state;
}

// Shield's 1 on every save is named as a condition's; Barkskin's, which
// helps only against what is not magic, is in no general modifier.
void save_modifiers_from_conditions()
{
    auto party = party_of(GoldBoxGame::pools_of_darkness, "Pools of Darkness");
    if (!party)
    {
        return;
    }
    const auto game = GoldBoxGame::pools_of_darkness;
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 3, 5'000)));
    const auto &own = party->member(id).character.sheet();
    const int barkskin = original::barkskin_spell_effect(game);
    constexpr int shield = 17, lasting = 255;
    check(barkskin != 0 && original::lasting_condition({barkskin, 60, lasting, false}, game),
          "Pools of Darkness's Barkskin is a condition that outlasts a fight");
    const auto barked =
        display(*party).saving_throws(own, {}, with_conditions({{barkskin, 60, lasting, false}}));
    for (const auto &row : barked)
    {
        check(row.roll_bonus == 0 && row.sources.empty(),
              "Barkskin alone changes no general saving throw modifier");
    }
    const auto shielded = display(*party).saving_throws(
        own, {}, with_conditions({{shield, 60, lasting, false}, {barkskin, 60, lasting, false}}));
    for (const auto &row : shielded)
    {
        check(row.roll_bonus == 1 && row.sources.size() == 1 &&
                  row.sources[0].source == rules::SaveBonusSource::conditions &&
                  row.target == row.base - 1,
              "Shield's 1 is a lasting condition's");
    }
}

// The movement is the fight's: Haste doubles it, and Secret's boots of
// speed, whose effect means nothing in Pool of Radiance.
void movement_as_the_fight_has_it()
{
    constexpr int hasted = 39, boots_of_speed = 474, lasting = 255;
    auto pool = pool_party();
    const auto walker = test::sheet_character(*pool, fighter(original::Race::human, 1, 0));
    const auto &own = walker.sheet();
    check(display(*pool).movement(own, {}, {}) == 12 &&
              display(*pool).movement(own, {}, with_conditions({{hasted, 30, 12, false}})) == 24 &&
              display(*pool).movement(own, {},
                                      with_conditions({{boots_of_speed, 0, lasting, false}})) == 12,
          "Unburdened it moves 12, and 24 hasted");
    // Readied armor sets the movement as the fight does (charhlp.pas,
    // ArmorMoveAdjust): chain mail of 300 coins 9, plate mail of 450 coins 6
    // and plate mail +1 9, before Haste doubles it.
    constexpr std::uint8_t chain_mail = 55, plate_mail = 58;
    const auto types = pool_items();
    const auto id =
        pool->add_pc(test::sheet_character(*pool, fighter(original::Race::human, 1, 0)));
    const auto armored =
        [&](std::uint8_t type, std::uint16_t weight, int plus, const rules::VitalState &state)
    {
        auto armor = test::sheet_item(types, type, plus);
        armor.stored.weight = weight;
        armor.stored.write_item_fields();
        const auto worn = test::give(*pool, id, armor);
        pool->equip(id, worn, rules::EquipmentOperation::equip);
        const auto &member = pool->member(id);
        const int squares =
            display(*pool).movement(member.character.sheet(), pool->readied_gear(id), state);
        const auto fought = original::Combatant::decode(pool->profile(id).data);
        pool->unequip(id, worn);
        return std::pair{squares, fought ? fought->movement : -1};
    };
    check(armored(chain_mail, 300, 0, {}) == std::pair{9, 9},
          "Chain mail moves 9 on the sheet and in a fight");
    check(armored(plate_mail, 450, 0, {}) == std::pair{6, 6} &&
              armored(plate_mail, 450, 1, {}) == std::pair{9, 9},
          "Plate mail moves 6, plate mail +1 9");
    check(armored(chain_mail, 300, 0, with_conditions({{hasted, 30, 12, false}})).first == 18,
          "Hasted in chain mail it moves 18");
    if (auto secret = party_of(GoldBoxGame::secret_of_the_silver_blades, "Secret"))
    {
        const auto runner = test::sheet_character(*secret, fighter(original::Race::human, 1, 0));
        const auto &sheet = runner.sheet();
        check(display(*secret).movement(sheet, {}, {}) == 12 &&
                  display(*secret).movement(
                      sheet, {}, with_conditions({{boots_of_speed, 0, lasting, false}})) == 24,
              "Secret's boots of speed double the movement");
    }
}

// The weapon line named `name` on the sheet.
const WeaponLine &weapon_named(const CharacterSheet &sheet, std::string_view name)
{
    for (const auto &line : sheet.weapons.lines)
    {
        if (english(line.name) == name)
        {
            return line;
        }
    }
    std::string names;
    for (const auto &line : sheet.weapons.lines)
    {
        names += " [" + english(line.name) + "]";
    }
    throw std::runtime_error("The sheet has no weapon named " + std::string(name) + ":" + names);
}

// A bow carried with its arrows is compared as the member would shoot it,
// the arrows readied: at the bow's rate of fire, which the game's ITEMS give
// every long and short bow as 4 in two rounds, two attacks a round, in every
// game (cbtacts.pas, RecalcAttacksLeft). Each default party's archer shows it.
void bows_show_their_available_shots()
{
    for (const auto game :
         {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
          GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier,
          GoldBoxGame::treasures_of_the_savage_frontier, GoldBoxGame::pools_of_darkness,
          GoldBoxGame::champions_of_krynn, GoldBoxGame::death_knights_of_krynn,
          GoldBoxGame::dark_queen_of_krynn})
    {
        auto party = party_of(game, game_title(game));
        if (!party)
        {
            continue;
        }
        add_default_party(*party, load_default_party(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                                     "data/default_parties" /
                                                     (std::string(game_folder(game)) + ".json")));
        // These games' creation gives each member its equipment, as a new
        // game's does (default_party_tests.cpp).
        const bool outfitted = game == GoldBoxGame::pools_of_darkness || krynn_game(game);
        const auto definitions = outfitted
                                     ? load_item_definitions(files_of(game).original_game, game)
                                     : std::map<unsigned, por::Equipment>{};
        int bows = 0;
        for (const auto id : party->state().slots)
        {
            if (!id)
            {
                continue;
            }
            if (outfitted)
            {
                outfit_original_character(*party, id, definitions);
            }
            const auto sheet = member_sheet(*party, party->member(id));
            for (const auto &line : sheet.weapons.lines)
            {
                auto name = english(line.name);
                std::ranges::transform(name, name.begin(),
                                       [](unsigned char letter)
                                       {
                                           return static_cast<char>(std::tolower(letter));
                                       });
                if (name.find("bow") == std::string::npos ||
                    name.find("crossbow") != std::string::npos)
                {
                    continue;
                }
                ++bows;
                check(english(line.attacks) == "2" && english(line.range) != "—" &&
                          (english(line.status) == "Readied" || english(line.status) == "Carried"),
                      std::string(game_title(game)) +
                          ": a bow with its arrows shoots twice a round: " + weapon_text(line) +
                          " " + english(line.range));
            }
        }
        std::cout << game_title(game) << ": " << bows << " bows on the default party's sheets\n";
    }
    // Give a Champions fighter its native long bow (type 24).
    if (auto champions = party_of(GoldBoxGame::champions_of_krynn, "Champions"))
    {
        std::ifstream file(files_of(GoldBoxGame::champions_of_krynn).original_game / "ITEMS",
                           std::ios::binary);
        const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
        const auto types = *por::decode_item_templates(bytes, GoldBoxGame::champions_of_krynn);
        auto archer = fighter(original::Race::krynn_human, 1, 0);
        const auto id = champions->add_pc(test::sheet_character(*champions, archer));
        test::give(*champions, id, test::sheet_item(types, 24));
        const auto line = member_sheet(*champions, champions->member(id)).weapons.lines.at(1);
        check(english(line.attacks) == "2" && english(line.status) == "Carried",
              "Champions: a long bow without arrows shoots twice a round: " + weapon_text(line));
    }

    // The sheet forecasts an unlimited Pool of Radiance bow both carried
    // and readied, even when the character has no arrow stack.
    auto party = pool_party();
    const auto types = pool_items();
    constexpr std::uint8_t pool_long_bow = 43;
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto bow = test::give(*party, id, test::sheet_item(types, pool_long_bow));
    const auto empty = weapon_named(member_sheet(*party, party->member(id)), "Long bow");
    check(english(empty.status) == "Carried" && english(empty.attacks) == "2" &&
              english(empty.range) == "21",
          "An unlimited bow shows a firing rate and range with no arrows: " + weapon_text(empty) +
              " " + english(empty.range));
    party->equip(id, bow, rules::EquipmentOperation::equip);
    const auto readied = member_sheet(*party, party->member(id)).weapons.lines.at(0);
    check(english(readied.status) == "Readied" && english(readied.attacks) == "2" &&
              english(readied.range) == "21",
          "A bow readied without arrows shows its full attack: " + weapon_text(readied));
    check(party->member(id).equipped.size() == 1, "Comparing the bow readied nothing");
}

// Strength's damage is the character's, with every weapon whose type takes
// it; a bow takes none (its ITEMS properties have no Strength bit), and the
// note names it.
void strength_only_where_the_weapon_takes_it()
{
    auto party = pool_party();
    const auto types = pool_items();
    constexpr std::uint8_t pool_long_bow = 43;
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto sword = test::give(*party, id, test::sheet_item(types, test::pool_long_sword));
    party->equip(id, sword, rules::EquipmentOperation::equip);
    test::give(*party, id, test::sheet_item(types, pool_long_bow));
    const auto sheet = member_sheet(*party, party->member(id));
    check(english(sheet.weapons.note) ==
                  "Damage rolls include the weapon bonus and +1 from Strength" &&
              sheet.weapons.note_details.size() == 1 &&
              english(sheet.weapons.note_details[0]) == "No Strength bonus with Long bow" &&
              english(weapon_named(sheet, "Long bow").damage_bonus) == "0" &&
              english(weapon_named(sheet, "Long sword").damage_bonus) == "+1",
          "The note names the bow, which takes no Strength: " + english(sheet.weapons.note) +
              " / " + joined(sheet.weapons.note_details));
    // With only Strength's weapons, no weapon is named.
    const auto plain = member_sheet(*party, party->member(party->add_pc(test::sheet_character(
                                                *party, fighter(original::Race::human, 1, 0)))));
    check(plain.weapons.note_details.empty() &&
              english(plain.weapons.note) ==
                  "Damage rolls include the weapon bonus and +1 from Strength",
          "Bare hands take Strength and name no exception");
}

// A Krynn cleric's god may favor its attacks: Kiri-Jolith's 1 off the THAC0
// is its own term, named, not part of the classes' base (champions_rules.cpp,
// favor_thac0_by_deity).
void a_deity_in_the_thac0()
{
    auto party = party_of(GoldBoxGame::champions_of_krynn, "Champions");
    if (!party)
    {
        return;
    }
    test::SheetCharacter cleric;
    cleric.race = original::Race::krynn_human;
    cleric.profession = original::Profession::cleric;
    cleric.levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 1;
    cleric.scores = {12, 12, 12, 12, 16, 12};
    cleric.deity = 3;
    const auto id = party->add_pc(test::sheet_character(*party, cleric));
    const auto sheet = member_sheet(*party, party->member(id));
    const auto thac0 = original::Combatant::decode(party->profile(id).data)->thac0;
    check(joined(sheet.attack.thac0_terms) ==
                  "Base 20 - 1 for Kiri-Jolith = " + std::to_string(thac0) &&
              thac0 == 19 && value_of(sheet.glance, "THAC0") == "19",
          "Kiri-Jolith's favor is a term of its own: " + joined(sheet.attack.thac0_terms));
    // Without the god's favor the base is the same 20, with no such term.
    cleric.deity = 1;
    const auto other = party->add_pc(test::sheet_character(*party, cleric));
    check(joined(member_sheet(*party, party->member(other)).attack.thac0_terms) == "Base 20 = 20",
          "Paladine's cleric has no god's term");
}

// A member in bracers and no body armor: the sheet's defense and the party
// list's tooltip (armor_name) name the bracers, not "No armor".
void bracers_as_armor()
{
    auto party = pool_party();
    const auto types = pool_items();
    constexpr std::uint8_t pool_bracers = 77;
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 1, 0)));
    const auto bracers = test::give(*party, id, test::sheet_item(types, pool_bracers, 4));
    check(!armor_name(*party, party->member(id)), "Nothing readied names no armor");
    party->equip(id, bracers, rules::EquipmentOperation::equip);
    const auto named = armor_name(*party, party->member(id));
    const auto sheet = member_sheet(*party, party->member(id));
    check(named && english(*named) == english(sheet.defense.parts.at(0).label) &&
              english(*named) != "No armor",
          "The tooltip names the armor the sheet does: " +
              (named ? english(*named) : std::string("none")) + " / " +
              english(sheet.defense.parts.at(0).label));
}

// The effects a sheet lists are the fight's while one is on and the party's
// after it, each once, with the time left; a member with none lists none.
void status_effects_in_and_after_a_fight()
{
    constexpr int bless = 1, blinded = 33;
    auto party = pool_party();
    const auto id =
        party->add_pc(test::sheet_character(*party, fighter(original::Race::human, 3, 4'001)));
    const auto rested = member_sheet(*party, party->member(id));
    check(rested.effects.empty() && rested.conditions.empty() &&
              rested.readiness == Readiness::able,
          "A member with nothing at work on it lists nothing");

    rules::CombatantView struck;
    struck.hit_points = 3;
    struck.max_hit_points = 10;
    struck.status_effects = {{.name = {.source = "Bless"},
                              .source = "Ilsa",
                              .end = rules::EffectEnd::timed,
                              .remaining = std::chrono::minutes{3},
                              .nature = rules::EffectNature::helps}};
    const auto fighting = member_sheet(*party, party->member(id), &struck);
    check(fighting.effects.size() == 1 && fighting.effects[0].source == "Ilsa" &&
              fighting.hit_points.current == 3 && fighting.readiness == Readiness::able,
          "In a fight the sheet has the fight's Hit Points and effects");
    struck.hit_points = 0;
    struck.persistent.description = original::dying_description;
    const auto dying = member_sheet(*party, party->member(id), &struck);
    check(dying.readiness == Readiness::unconscious && dying.conditions.size() == 1 &&
              english(dying.conditions[0]) == "Dying",
          "The dying are unconscious");
    struck.dead = true;
    struck.persistent.description.clear();
    check(member_sheet(*party, party->member(id), &struck).readiness == Readiness::dead,
          "The dead are dead");

    auto state = party->checkpoint();
    state.roster.at(0).vitals = with_conditions({{bless, 6, 0, false}, {blinded, 0, 0, false}});
    party->restore(std::move(state));
    const auto after = member_sheet(*party, party->member(id));
    check(after.effects.size() == 2 && after.effects[0].name.source == "Bless" &&
              after.effects[0].nature == rules::EffectNature::helps &&
              after.effects[0].remaining == std::chrono::minutes{6} &&
              after.effects[1].name.source == "Blinded" &&
              after.effects[1].nature == rules::EffectNature::harms,
          "What outlasts the fight is still listed, a help and a harm");
}

// A save for the view checks and captures (OPENGOLD_SHEET_FIXTURES names
// the folder): Mira, hurt for 4, leading a human fighter with a shield, a
// long bow and a long name, with 42 gold in the party's purse.
void compact_roster_armor_names()
{
    check(compact_armor_name("Studded Leather Armor") == "Studded Leather",
          "An exploration card omits Armor from Studded Leather Armor");
    check(compact_armor_name("Elfin Chain Mail +2") == "Elfin Chain +2",
          "An exploration card omits Mail and keeps the variant and bonus");
    check(compact_armor_name("Plate armor +1") == "Plate +1", "Lowercase armor is omitted");
    check(compact_armor_name("Breastplate") == "Breastplate", "The rest of the name stays intact");
}

void write_view_fixture(const std::filesystem::path &folder)
{
    auto party = pool_party();
    const auto types = pool_items();
    const auto mira = test::add_mira(*party, types);
    rules::HazardAttack blow;
    blow.automatic = true;
    blow.damage_bonus = 4;
    (void)party->hazard_attack(mira, blow);
    auto wanted = fighter(original::Race::human, 3, 4'001);
    wanted.name = "Bartholomew Ironhand of Phlan";
    wanted.gender = "Male";
    wanted.scores = {18, 12, 15, 10, 9, 11};
    wanted.hit_points = 27;
    const auto second = party->add_pc(test::sheet_character(*party, wanted));
    const auto shield = test::give(*party, second, test::sheet_item(types, test::pool_shield));
    const auto sword = test::give(*party, second, test::sheet_item(types, test::pool_long_sword));
    party->equip(second, shield, rules::EquipmentOperation::equip);
    party->equip(second, sword, rules::EquipmentOperation::equip);
    // A two-handed sword carried, which a click readies for the sword and the
    // shield, and a cursed short sword, which a click swaps in for good (#884).
    constexpr std::uint8_t pool_two_handed_sword = 38;
    (void)test::give(*party, second, test::sheet_item(types, pool_two_handed_sword));
    (void)test::give(*party, second, cursed_item(types, test::pool_short_sword));
    // A carried long bow so the weapons table also shows its range.
    constexpr std::uint8_t pool_long_bow = 43;
    (void)test::give(*party, second, test::sheet_item(types, pool_long_bow));
    party->add_coins(Coin::gold, 42);
    std::filesystem::create_directories(folder);
    write_campaign_file(
        folder / "sheet.ogs",
        encode_campaign(*party, nullptr, campaign_asset_identity(pool_files.original_game)));
}

// An existing half-elf with a saved DOS portrait and another character whose
// saved parts are missing from the installed game.
void write_portrait_fixture(const std::filesystem::path &folder)
{
    auto party = pool_party();
    auto first = fighter(original::Race::half_elf, 1, 0);
    first.name = "Rowan";
    auto half_elf = test::sheet_character(*party, first);
    auto art = por::CharacterArt::load(pool_files.original_game);
    auto appearance = half_elf.appearance();
    por::choose_original_portrait(appearance, art, "half-elf", first.gender, 0);
    half_elf.appearance(appearance);
    party->add_pc(std::move(half_elf));

    auto second = fighter(original::Race::human, 1, 0);
    second.name = "Morgan";
    auto human = test::sheet_character(*party, second);
    appearance.portrait_head = 255;
    appearance.portrait_body = 255;
    human.appearance(appearance);
    party->add_pc(std::move(human));

    write_campaign_file(
        folder / "portrait.ogs",
        encode_campaign(*party, nullptr, campaign_asset_identity(pool_files.original_game)));
}

// A save for the status line's and the sheet's checks: Mira under six
// effects, a downed member who is also blinded, a dead one, and one with
// nothing on him. The last two have a level's experience, which only the
// living can use.
void write_effects_fixture(const std::filesystem::path &folder)
{
    constexpr int bless = 1, protection_from_evil = 8, resist_fire = 20, invisible = 25,
                  mirror_image = 28, blinded = 33;
    auto party = pool_party();
    const auto types = pool_items();
    (void)test::add_mira(*party, types);
    for (const auto *name : {"Downed Dora", "Dead Dan", "Plain Pete"})
    {
        auto wanted = fighter(original::Race::human, 3, 4'001);
        wanted.name = name;
        (void)party->add_pc(test::sheet_character(*party, wanted));
    }
    auto state = party->checkpoint();
    state.roster.at(0).vitals.resources =
        original::rested_state(std::vector<original::Effect>{{bless, 6, 0, false},
                                                             {protection_from_evil, 30, 0, false},
                                                             {resist_fire, 90, 0, false},
                                                             {invisible, 0, 0, false},
                                                             {mirror_image, 1, 0, false},
                                                             {blinded, 0, 0, false}});
    state.roster.at(1).vitals = with_conditions({{blinded, 0, 0, false}});
    state.roster.at(1).vitals.hit_points = 0;
    state.roster.at(2).vitals = {.hit_points = 0, .dead = true, .resources = {}, .description = {}};
    state.roster.at(2).experience = state.roster.at(3).experience = 8'001;
    party->restore(std::move(state));
    write_campaign_file(
        folder / "effects.ogs",
        encode_campaign(*party, nullptr, campaign_asset_identity(pool_files.original_game)));
}
} // namespace

int main()
{
    if (pool_files.original_game.empty())
    {
        std::cout << "Skipped: Pool of Radiance's files are not here\n";
        return 0;
    }
    try
    {
        if (const char *fixtures = std::getenv("OPENGOLD_SHEET_FIXTURES"))
        {
            write_view_fixture(fixtures);
            write_portrait_fixture(fixtures);
            write_effects_fixture(fixtures);
            std::cout << "Character sheet fixtures written\n";
            return 0;
        }
        the_illustrated_character();
        reading_a_sheet_changes_nothing();
        the_inventory_and_its_refusals();
        saving_throws_by_meaning();
        a_real_saving_throw_modifier();
        advancement_states();
        a_game_cap();
        other_states();
        the_display_agrees_with_the_engine();
        money_in_campaign_currency();
        a_thrown_melee_weapon();
        advancement_causes();
        a_dual_class_human();
        a_paladin_leads();
        secret_spell_level_gates();
        a_krynn_party(GoldBoxGame::champions_of_krynn, "Champions");
        a_krynn_party(GoldBoxGame::death_knights_of_krynn, "Death Knights");
        a_krynn_party(GoldBoxGame::dark_queen_of_krynn, "Dark Queen");
        save_modifiers_from_conditions();
        movement_as_the_fight_has_it();
        bows_show_their_available_shots();
        strength_only_where_the_weapon_takes_it();
        a_deity_in_the_thac0();
        bracers_as_armor();
        status_effects_in_and_after_a_fight();
        compact_roster_armor_names();
    }
    catch (const std::exception &error)
    {
        std::cerr << "FAILED: " << error.what() << "\n";
        return 1;
    }
    std::cout << "Character sheet tests passed\n";
    return 0;
}
