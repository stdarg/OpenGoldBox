// data/companions, which the game builds the original's NPCs who join the
// party from
// (dev_tools/combat_sprite_catalog/README.md).
#include "opengold/companions.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace opengold;
using opengold::test::check;
using opengold::test::rejects;

namespace
{
const auto root = std::filesystem::path(OPENGOLD_SOURCE_DIR);

// What a built companion is: who, its level, Hit Points, scores, spells and
// items.
std::string sheet_of(const Character &companion)
{
    const auto &sheet = companion.sheet();
    std::ostringstream out;
    out << sheet.name << ' ' << sheet.race << ' ' << sheet.gender << ' ' << sheet.character_class
        << ' ' << sheet.alignment << ' ' << sheet.background << " L" << sheet.level << " HP"
        << sheet.hit_points << " scores";
    for (const auto ability : rules::all_abilities)
    {
        out << ' ' << sheet.scores[ability];
    }
    out << " grants " << sheet.grants.size() << " spells";
    for (const auto &spell : sheet.prepared_spells)
    {
        out << ' ' << spell;
    }
    out << " items";
    for (const auto &item : companion.inventory().items())
    {
        out << " [" << item.definition_id << '|' << item.name << '|' << item.quantity << '|'
            << item.original_type << ']';
    }
    return out.str();
}

// Each companion as the code built them before their definitions moved to
// data/companions (2026-11-03), and the eight hirelings of New Phlan's
// training hall (#1465) with their records' class, level and scores.
void shipped_companions()
{
    const auto rules = srd5::load(root / "data/rules/srd-5.2.1/combat.rules");
    const auto creation = srd5::character_rules();
    const auto companions = load_companions(root / "data/companions");
    const auto races = creation->choices(rules::CreationField::race);
    const auto human = std::ranges::find(races, "human", &rules::CreationChoice::id);
    check(human != races.end(), "The SRD offers the snapshot's Human identity");

    const auto choose_human = [&](unsigned count)
    {
        check(count == races.size(), "The open identity offers every compatible race");
        return static_cast<unsigned>(human - races.begin());
    };

    const std::vector<std::tuple<unsigned, unsigned, std::string>> expected{
        {4, 27,
         "Skullcrusher Human Male Fighter Neutral Soldier L4 HP44 scores 18 16 18 10 8 12 grants "
         "21 spells items"},
        {2, 25,
         "Mad Man Human Male Fighter Neutral Soldier L1 HP10 scores 17 10 10 10 10 10 grants 14 "
         "spells items"},
        {3, 107,
         "Dirten Human Male Cleric Lawful Good Acolyte L5 HP23 scores 10 10 9 15 16 15 grants 20 "
         "spells inflict_wounds healing_word shield_of_faith blindness "
         "protection_from_evil_and_good command guiding_bolt bane hold_person items "
         "[mace|Mace|1|23] [chain_shirt|Chain Shirt|1|-1]"},
        {8, 104,
         "Princess Fatima Human Female Fighter Lawful Good Soldier L4 HP40 scores 18 18 16 14 10 "
         "15 grants 21 spells items [shortsword|Shortsword|1|37] [leather|Leather Armor|1|50] "
         "[shield|Shield|1|59]"},
        {4, 24,
         "Mystic Human Male Wizard Neutral Good Sage L6 HP26 scores 10 10 10 15 10 10 grants 29 "
         "spells magic_missile protection_from_evil_and_good longstrider scorching_ray blindness "
         "fog_cloud hold_person burning_hands thunderwave shatter items "
         "[ring_of_protection+2|Ring of Protection +2|1|93]"},
        {5, 88,
         "Genheeris Human Male Wizard Neutral Evil Sage L6 HP26 scores 10 10 10 18 10 10 grants 29 "
         "spells magic_missile protection_from_evil_and_good longstrider scorching_ray blindness "
         "fog_cloud hold_person burning_hands thunderwave shatter items"},
        {3, 108,
         "Acolyte Human Male Cleric Neutral Good Acolyte L1 HP8 scores 10 10 10 10 14 10 grants "
         "16 spells bless cure_wounds detect_magic shield_of_faith items [mace|Mace|1|23] "
         "[shield|Shield|1|59] [chain_shirt|Chain Shirt|1|-1]"},
        {3, 103,
         "Warrior Human Male Fighter Lawful Evil Soldier L2 HP20 scores 16 14 14 14 14 10 grants "
         "16 spells items [longbow|Longbow|1|43] [battleaxe|Battleaxe|1|1] [shield|Shield|1|59] "
         "[splint|Splint Armor|1|57]"},
        {3, 122,
         "Evoker Human Male Wizard Neutral Sage L2 HP8 scores 10 10 9 15 10 15 grants 15 spells "
         "magic_missile protection_from_evil_and_good longstrider items [dart|Dart|6|9] "
         "[dagger|Dagger|1|8]"},
        {3, 36,
         "Swordsman Human Male Fighter Lawful Evil Soldier L3 HP28 scores 16 14 14 14 14 10 "
         "grants 19 spells items [longbow|Longbow|1|43] [longsword|Longsword|1|36] "
         "[chain_mail|Chain Mail|1|55]"},
        {3, 111,
         "Robber Human Male Rogue Chaotic Neutral Criminal L4 HP23 scores 10 18 10 10 10 10 "
         "grants 20 spells items [shortsword+1|Shortsword +1|1|37] "
         "[leather+1|Leather Armor +1|1|50]"},
        {3, 112,
         "Curate Human Male Cleric Lawful Good Acolyte L4 HP19 scores 10 10 9 15 16 15 grants 19 "
         "spells inflict_wounds healing_word shield_of_faith blindness "
         "protection_from_evil_and_good command guiding_bolt items [mace|Mace|1|23] "
         "[half_plate|Half Plate Armor|1|-1]"},
        {3, 109,
         "Hero Human Male Fighter Lawful Evil Soldier L4 HP40 scores 17 17 17 14 14 10 grants 21 "
         "spells items [longbow|Longbow|1|43] [greatsword+1|Greatsword +1|1|38] "
         "[plate+1|Plate Armor +1|1|58]"},
        {3, 110,
         "Theurgist Human Female Wizard Neutral Sage L4 HP18 scores 10 10 10 15 10 10 grants 23 "
         "spells magic_missile protection_from_evil_and_good longstrider scorching_ray blindness "
         "fog_cloud hold_person items [dart|Dart|6|9] [dagger|Dagger|1|8] "
         "[ring_of_protection+1|Ring of Protection +1|1|93]"}};
    check(companions.size() == expected.size(), "Every companion in the file is expected here");

    for (const auto &[bank, record, sheet] : expected)
    {
        const auto companion =
            original_companion(bank, record, companions, *creation, *rules, choose_human);
        check(companion && sheet_of(*companion) == sheet,
              "MON" + std::to_string(bank) + "CHA " + std::to_string(record) +
                  " is built as before: " + (companion ? sheet_of(*companion) : "none"));
    }
    check(!original_companion(3, 24, companions, *creation, *rules),
          "A record with no definition has no companion");
}

// A folder holding one companions.json, removed afterwards.
struct Folder
{
    opengold::test::TemporaryDirectory directory{"opengold-companion-data"};

    explicit Folder(const std::string &text)
    {
        std::ofstream(directory.path() / "companions.json") << text;
    }
};

const std::string one_companion = R"({
  "format": "opengold-companions-v1",
  "companions": [
    {"bank": 5, "record": 88, "name": "Genheeris", "race": "human", "gender": "male",
     "class": "wizard", "alignment": "neutral_evil", "background": "sage",
     "rolled": [10, 10, 9, 14, 10, 10],
     "background_increase": {"plus_two": "intelligence", "plus_one": "constitution"},
     "level": 8, "items": [{"key": "dagger", "name": "Dagger", "original_type": 12}]}
  ]
})";

std::vector<CompanionDefinition> load(const std::string &text)
{
    const Folder folder(text);
    return load_companions(folder.directory.path());
}

void rejected(const std::string &from, const std::string &to, const std::string &message)
{
    auto text = one_companion;
    text.replace(text.find(from), from.size(), to);
    rejects(
        [&]
        {
            (void)load(text);
        },
        message);
}

void edited_companion()
{
    const auto companions = load(one_companion);
    check(companions.size() == 1 && companions[0].level == 8 &&
              companions[0].plus_two == rules::Ability::intelligence &&
              companions[0].items.size() == 1 && companions[0].items[0].quantity == 1 &&
              companions[0].items[0].original_type == 12,
          "An edited level and item are read; an item's quantity defaults to 1");
    const auto rules = srd5::load(root / "data/rules/srd-5.2.1/combat.rules");
    const auto creation = srd5::character_rules();
    const auto built = build_companion(companions[0], *creation, *rules);
    check(built.sheet().level == 8 && built.inventory().items().size() == 1 &&
              built.inventory().items()[0].definition_id == "dagger",
          "A companion is built at the edited level with the edited gear");
    auto unknown_class = companions[0];
    unknown_class.character_class = "jester";
    rejects(
        [&]
        {
            (void)build_companion(unknown_class, *creation, *rules);
        },
        "The rules refuse an unknown class");
}

// A caster who joins at level 1 names the cantrips and spells it has then
// (New Phlan's Acolyte, #1465): no later level chooses any for it.
void first_level_spells()
{
    const std::string level = "\"level\": 8", wizard = "wizard";
    auto text = one_companion;
    text.replace(text.find(level), level.size(),
                 "\"level\": 1, \"spells\": [\"guidance\", \"bless\", \"cure_wounds\"]");
    text.replace(text.find(wizard), wizard.size(), "cleric");
    const auto companions = load(text);
    check(companions[0].spells == std::vector<std::string>{"guidance", "bless", "cure_wounds"} &&
              load(one_companion)[0].spells.empty(),
          "A companion's level-1 spells are read, and may be left out");
    const auto rules = srd5::load(root / "data/rules/srd-5.2.1/combat.rules");
    const auto creation = srd5::character_rules();

    const auto knows = [](const Character &companion, const std::string &spell)
    {
        return std::ranges::any_of(companion.sheet().grants,
                                   [&](const auto &grant)
                                   {
                                       return grant.id == "spell:" + spell;
                                   });
    };

    const auto named = build_companion(companions[0], *creation, *rules);
    const auto &prepared = named.sheet().prepared_spells;
    check(knows(named, "guidance") && prepared.size() == 4 && prepared[0] == "bless" &&
              prepared[1] == "cure_wounds",
          "A level-1 companion has the cantrip it names and prepares its spells first, filled "
          "up with the rules' own");
    auto unnamed = companions[0];
    unnamed.spells.clear();
    check(build_companion(unnamed, *creation, *rules).sheet().prepared_spells.empty(),
          "A level-1 Cleric that names no spells prepares none");
    rejected(level, "\"level\": 1, \"spells\": [21]", "A spell is named by its key");
    rejected(level, "\"level\": 1, \"spells\": [\"\"]", "A spell has a key");
    rejected(level, "\"level\": 1, \"spells\": \"sleep\"", "The spells are a list");
}

// Missing values are selected once from legal campaign choices; explicit
// identities never invoke randomness. Every species/gender combination builds.
void generated_identity()
{
    auto text = one_companion;
    const std::string race_field = "\"race\": \"human\", ";
    const std::string gender_field = "\"gender\": \"male\",";
    text.erase(text.find(race_field), race_field.size());
    text.erase(text.find(gender_field), gender_field.size());
    const auto definitions = load(text);
    check(definitions[0].race.empty() && definitions[0].gender.empty(),
          "A companion may leave both identity fields unspecified");
    const auto creation = srd5::character_rules();
    const auto rules = srd5::load(root / "data/rules/srd-5.2.1/combat.rules");
    const auto races = creation->choices(rules::CreationField::race);
    const auto genders = creation->choices(rules::CreationField::gender);

    for (unsigned race = 0; race < races.size(); ++race)
    {
        for (unsigned gender = 0; gender < genders.size(); ++gender)
        {
            unsigned calls = 0;

            const auto pick = [&](unsigned count)
            {
                check(count == (calls == 0 ? races.size() : genders.size()),
                      "Only compatible identity candidates are passed to the picker");
                return calls++ == 0 ? race : gender;
            };

            const auto companion = build_companion(definitions[0], *creation, *rules, pick);
            const auto &draft = companion.creation_data();
            check(calls == 2 && draft.race == races[race].id &&
                      draft.gender == genders[gender].id && draft.character_class == "wizard" &&
                      companion.sheet().level == 8,
                  "Every chosen identity builds the requested class and level");
        }
    }

    const auto preview = build_companion(definitions[0], *creation, *rules);
    check(preview.creation_data().race == races.front().id &&
              preview.creation_data().gender == genders.front().id,
          "Tools preview the first compatible identity without a random source");

    const auto preset =
        build_companion(load(one_companion)[0], *creation, *rules,
                        [](unsigned) -> unsigned
                        {
                            throw std::runtime_error("Preset identity was rerolled");
                        });

    check(preset.creation_data().race == "human" && preset.creation_data().gender == "male",
          "A recorded identity is never randomized");
}

void broken_companions()
{
    rejected("companions-v1", "companions-v2", "An unknown format is refused");
    rejected("\"level\": 8", "\"level\": 16", "A level beyond the classes' highest is refused");
    rejected("\"level\": 8", "\"level\": 0", "A companion has a level");
    rejected("[10, 10, 9, 14, 10, 10]", "[10, 10, 9, 14, 10]", "Six scores are rolled");
    rejected("[10, 10, 9, 14, 10, 10]", "[10, 10, 2, 14, 10, 10]", "A score is rolled from 3");
    rejected("[10, 10, 9, 14, 10, 10]", "[10, 10, 19, 14, 10, 10]", "A score is rolled up to 18");
    rejected("\"plus_one\": \"constitution\"", "\"plus_one\": \"intelligence\"",
             "The background raises two abilities");
    rejected("\"plus_one\": \"constitution\"", "\"plus_one\": \"luck\"",
             "An unknown ability is refused");
    rejected("\"class\": \"wizard\"", "\"class\": \"\"", "A companion has a class");
    rejected("\"key\": \"dagger\"", "\"key\": \"\"", "An item has a key");
    rejected("\"original_type\": 12", "\"original_type\": 256", "An original item type is a byte");
    rejected("\"items\": [",
             "\"items\": [{\"key\": \"dagger\", \"name\": \"Dagger\", \"quantity\": 0}, ",
             "An item has a quantity");
    auto twice = one_companion;
    const auto entry_start = twice.find("{\"bank\"");
    const auto entry_end = twice.find("]}", entry_start) + 2;
    twice.insert(entry_end, ",\n    " + twice.substr(entry_start, entry_end - entry_start));
    rejects(
        [&]
        {
            (void)load(twice);
        },
        "A record with two companions is refused");
}
} // namespace

int main()
{
    try
    {
        shipped_companions();
        edited_companion();
        first_level_spells();
        generated_identity();
        broken_companions();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Companion data tests passed\n";
}
