// data/monsters as the game reads it (#274): the Combat Sprite Catalog's export
// of each creature's name, gear and new art, and which weapon set shows.
#include "opengold/monster_bundle.h"
#include "opengold/path_text.h"
#include "png_size_only.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <string>

using namespace opengold;
using namespace opengold::por;
using opengold::test::check;
using opengold::test::png_size_only;
using opengold::test::TemporaryDirectory;

namespace
{
const auto root = std::filesystem::path(OPENGOLD_SOURCE_DIR);

const ExportedMonster &slums(const MonsterBundle &bundle, unsigned record)
{
    const auto *found = bundle.creature(2, record);
    check(found != nullptr, "The Slums creature " + std::to_string(record) + " is exported");
    return *found;
}

std::string text(const std::filesystem::path &path)
{
    // Binary: on Windows a text-mode read drops the PNGs' \r bytes.
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

// The shipped export: names, readied weapon sets and the art's scale.
void shipped()
{
    const auto bundle =
        load_monster_bundle(root / "data/monsters", root / "asset-pack/monsters", png_size_only);
    check(bundle.monsters.size() >= 160, "The catalog's creatures are exported");
    const auto &orc = slums(bundle, 4);
    check(orc.name == "ORC" && orc.creature_archive == "MON2CHA.DAX" && orc.creature_record == 4,
          "An exported creature names its original record");
    const auto *armed = readied_variant(orc, false);
    check(armed && armed == &orc.variants.front() && !armed->shield_id.empty() &&
              armed->ready.width == 128 && armed->action.height == 128,
          "The orc shows its readied sword and shield, in both poses");
    const auto &leader = slums(bundle, 5);
    const auto *bow = readied_variant(leader, true);
    check(bow && bow->id == "item_003__ranged" && readied_variant(leader, false)->id == "item_000__one_hand",
          "An orc leader shows its bow only as the archer");
    const auto &kobold = slums(bundle, 0);
    check(readied_variant(kobold, false) == &kobold.variants.front(),
          "With no weapon readied, the first weapon set shows");
    check(slums(bundle, 8).variants.size() == 1 && slums(bundle, 8).variants[0].id == "default",
          "A creature without weapons has one default pair");
    const auto wielded = wielded_items(leader);
    check(wielded.melee && wielded.melee->name == "Battle axe" && wielded.ranged &&
              wielded.ranged->name == "Long bow",
          "An orc leader swings its battle axe and shoots the bow it carries");
    check(wielded_items(kobold).melee == &kobold.equipment.front(),
          "With no weapon readied, a creature fights with its first");
    const auto orc_attacks = attack_variants(orc), leader_attacks = attack_variants(leader);
    check(orc_attacks.melee == armed && orc_attacks.ranged &&
              orc_attacks.ranged->id.ends_with("__ranged") && orc_attacks.ranged->shield_id.empty(),
          "An orc swings its sword behind its shield and shoots its bow");
    check(leader_attacks.melee && leader_attacks.melee->id == "item_000__one_hand" &&
              leader_attacks.ranged == bow,
          "An orc leader swings its axe and shoots its bow, archer or not");
    const auto ogre_attacks = attack_variants(slums(bundle, 8));
    check(!ogre_attacks.melee && !ogre_attacks.ranged,
          "A creature without weapons keeps its one pair");
    check(human_shaped(kobold) && human_shaped(slums(bundle, 8)) &&
              !human_shaped(*bundle.creature(3, 106)),
          "Kobolds and ogres are human-shaped; wolves are not");
    check(art_scale(slums(bundle, 2)) == 1.0 && art_scale(orc) == 1.45,
          "Art scales by humanoid height, as the catalog previews it");
    for (const auto &entry : std::filesystem::directory_iterator(root / "data/monsters"))
    {
        if (entry.is_directory())
        {
            check(text(entry.path() / "monster.json").find("dev_tools") == std::string::npos,
                  "The export names nothing in dev_tools");
        }
    }
    // A weapon a creature fires shows in its art. These await new art: remove
    // each as the catalog exports it, and the check then holds it there.
    const std::set<std::string> art_pending{"MON6CHA.DAX:101"};
    for (const auto &[key, monster] : bundle.monsters)
    {
        if (human_shaped(monster) && wielded_items(monster).ranged)
        {
            check((attack_variants(monster).ranged != nullptr) != art_pending.contains(key),
                  key + " shows its ranged weapon when it fires, unless its art is pending");
        }
    }
    // Its sword alone, once its shield is off, only where the art has that set.
    auto bearer = slums(bundle, 4);
    check(!attack_variants(bearer).melee_without_shield,
          "A shield-bearer without the art keeps showing its shield");
    auto bare = *attack_variants(bearer).melee;
    bare.id = bare.weapon_id + "__one_hand";
    bare.shield_id.clear();
    bearer.variants.push_back(bare);
    const auto bare_attacks = attack_variants(bearer);
    check(bare_attacks.melee_without_shield && bare_attacks.melee_without_shield->id == bare.id &&
              !bare_attacks.melee->shield_id.empty(),
          "With the art it shows the sword alone only after the shield is off");
    check(readied_variant(bearer, false)->shield_id == bare_attacks.melee->shield_id,
          "It still stands in its sword and shield");
    check(load_monster_bundle(root / "no-such-folder", {}, png_size_only).monsters.empty(),
          "No export, no new creatures");
}

const std::string copy_record = R"({"format": "opengold-monster-v1", "key": "CUSTOM:1_0",
    "creature_archive": "MON2CHA.DAX", "creature_record": 4, "copied_from": "MON2CHA.DAX:4",
    "origin_key": "MON2CHA.DAX:4", "name": "ORC CAPTAIN", "sprite_size": null,
    "humanoid_size": "tall", "equipment": [
      {"id": "item_000", "kind": "weapon", "name": "Mace", "readied": true,
       "source_index": 0, "source_type": 32, "weapon_role": "one_hand"},
      {"id": "added_1", "kind": "weapon", "name": "short bow", "readied": false,
       "source_index": -1, "source_type": -1, "weapon_role": "ranged"}],
    "variants": [{"id": "item_000__one_hand", "weapon_id": "item_000", "shield_id": "",
      "ready": "item_000__one_hand/ready.png", "action": "item_000__one_hand/action.png"}]})";

// A copy the catalog made, and records the game refuses. Each folder holds
// the creature's data in data/ and its art in art/, as the game keeps them.
void handmade()
{
    const auto png = text(root / "asset-pack/monsters/mon2cha_dax_2/item_000__item_001/ready.png");
    const auto write =
        [&](const std::filesystem::path &folder, const std::string &name, const std::string &record)
    {
        std::filesystem::create_directories(folder / "data" / name);
        std::filesystem::create_directories(folder / "art" / name / "item_000__one_hand");
        std::ofstream(folder / "data" / name / "monster.json") << record;
        std::ofstream(folder / "art" / name / "item_000__one_hand/ready.png", std::ios::binary)
            << png;
        std::ofstream(folder / "art" / name / "item_000__one_hand/action.png", std::ios::binary)
            << png;
    };
    const auto load = [&](const std::filesystem::path &folder, bool with_art = true)
    {
        return load_monster_bundle(
            folder / "data", with_art ? folder / "art" : std::filesystem::path{}, png_size_only);
    };
    {
        const TemporaryDirectory folder("opengold-monsters");
        write(folder.path(), "custom_1_0", copy_record);
        const auto bundle = load(folder.path());
        const auto &copy = bundle.monsters.at("CUSTOM:1_0");
        check(copy.origin_key == "MON2CHA.DAX:4" && copy.name == "ORC CAPTAIN" &&
                  copy.equipment[1].source_index == -1 && art_scale(copy) == 2.1 &&
                  !bundle.creature(2, 4) && copy.variants.size() == 1,
              "A copy keeps its own name and gear, apart from its source");
        const auto artless = load(folder.path(), false);
        check(artless.monsters.at("CUSTOM:1_0").name == "ORC CAPTAIN" &&
                  artless.monsters.at("CUSTOM:1_0").variants.empty() && artless.problems.empty(),
              "Without new art a creature keeps its name and gear, and no weapon sets");
    }
    // A creature whose data the game cannot use is left out, and one whose art
    // it cannot use fights without it; either names its file, so the original
    // art shows.
    const auto left_out = [&](const std::filesystem::path &folder,
                              const std::filesystem::path &file, bool keeps_creature,
                              const std::string &message)
    {
        // Windows writes the joined path with backslashes; the test's has slashes.
        const auto forward_slashes = [](std::string text)
        {
            std::ranges::replace(text, '\\', '/');
            return text;
        };
        const auto bundle = load(folder);
        const bool kept =
            bundle.monsters.size() == 1 && bundle.monsters.begin()->second.variants.empty();
        check((keeps_creature ? kept : bundle.monsters.empty()) && bundle.problems.size() == 1 &&
                  forward_slashes(bundle.problems[0]).find(forward_slashes(path_text(file))) !=
                      std::string::npos,
              message);
    };
    const auto refused = [&](std::string record, std::string_view from, std::string_view to,
                             const std::filesystem::path &file, bool keeps_creature,
                             const std::string &message)
    {
        const TemporaryDirectory folder("opengold-monsters");
        record.replace(record.find(from), from.size(), to);
        write(folder.path(), "custom_1_0", record);
        left_out(folder.path(), folder.path() / file, keeps_creature, message);
    };
    refused(copy_record, "item_000__one_hand/ready.png", "../ready.png",
            "art/custom_1_0/../ready.png", true,
            "Art outside the creature's folder is left out, and the creature kept");
    refused(copy_record, "opengold-monster-v1", "opengold-monster-v9",
            "data/custom_1_0/monster.json", false, "An unknown format is left out");
    refused(copy_record, "\"kind\": \"weapon\"", "\"kind\": \"wand\"",
            "data/custom_1_0/monster.json", false, "An unknown kind of item is left out");
    const TemporaryDirectory small("opengold-monsters");
    write(small.path(), "custom_1_0", copy_record);
    const auto wrong_size = small.path() / "art/custom_1_0/item_000__one_hand/ready.png";
    std::ofstream(wrong_size, std::ios::binary)
        << text(root / "asset-pack/walls/WALLDEF1_DAX_1_1/far_front.png");
    left_out(small.path(), wrong_size, true,
             "Art that is not 128 x 128 is left out, and the creature kept");
    const TemporaryDirectory backup("opengold-monsters");
    write(backup.path(), "custom_1_0", copy_record);
    const std::array roots{small.path() / "art", backup.path() / "art"};
    const auto layered = load_monster_packs(small.path() / "data", roots, png_size_only);
    check(layered.monsters.at("CUSTOM:1_0").variants.size() == 1 && layered.problems.size() == 1,
          "A bad first pose falls back to the next pack's complete pair");
    const std::array reversed{roots[1], roots[0]};
    const auto preferred = load_monster_packs(small.path() / "data", reversed, png_size_only);
    check(preferred.monsters.at("CUSTOM:1_0").variants.size() == 1 && preferred.problems.empty(),
          "The first usable pair wins without reading lower priority art");
    const TemporaryDirectory twice("opengold-monsters");
    write(twice.path(), "custom_1_0", copy_record);
    write(twice.path(), "custom_1_1", copy_record);
    const auto bundle = load(twice.path());
    check(bundle.monsters.size() == 1 && bundle.problems.size() == 1 &&
              bundle.problems[0].find("monster.json") != std::string::npos,
          "Of two folders exporting one creature, one loads and the other is named");
}

// Each Wild Shape and summoned form wears the new art of the creature drawn
// with its original icon.
void forms()
{
    const auto bundle =
        load_monster_bundle(root / "data/monsters", root / "asset-pack/monsters", png_size_only);
    for (const auto &entry : form_icons)
    {
        const auto *creature = bundle.creature(entry.bank, entry.icon);
        check(creature && readied_variant(*creature, false),
              "The " + std::string(entry.form) + " form has new art");
    }
    const auto wearer = [&](std::string_view form)
    {
        const auto found = std::find_if(form_icons.begin(), form_icons.end(),
                                        [&](const auto &entry)
                                        {
                                            return entry.form == form;
                                        });
        return bundle.creature(found->bank, found->icon)->name;
    };
    check(wearer("wolf") == "WOLF" && wearer("giant_insect") == "LARGE SCORPION" &&
              wearer("draconic_spirit") == "Tyranthraxus" &&
              wearer("animated_object") == "SKELETON",
          "Forms wear the wolf's, the scorpion's, Tyranthraxus's and the skeleton's art");
}

// Feet stand on the row below the lowest opaque pixel.
void planted()
{
    Image pose;
    pose.width = pose.height = 128;
    std::vector<std::uint8_t> pixels(128 * 128 * 4, 0);
    pixels[(100 * 128 + 64) * 4 + 3] = 255;
    pose.rgba = std::move(pixels);
    check(planted_ground(pose) == 101, "The feet stand below the lowest opaque pixel");
}
} // namespace

int main()
{
    try
    {
        shipped();
        handmade();
        planted();
        forms();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Monster bundle tests passed\n";
}
