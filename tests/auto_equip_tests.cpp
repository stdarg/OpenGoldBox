// Auto-equip (EQUIP-1 in docs/SRD-CONTENT-REFERENCE.md): a weapon, armor, shield or
// worn item a member gains goes on when the gear it makes is better, by the
// member's preference for defense or damage, and a worn item in a free place
// unless it is worse; untrained or too heavy armor, ranged weapons, known
// cursed items and, when asked, unidentified magic stay packed.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character_pool.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;

// Original item types (the original's item list).
constexpr std::uint8_t dagger = 8, long_sword = 36, short_sword = 37, two_handed_sword = 38,
                       long_bow = 43, leather = 50, ring_mail = 53, scale_mail = 54,
                       chain_mail = 55, shield = 59, gauntlets = 63, ring = 69, necklace = 76,
                       bracers = 77, feather_falling = 90, protection = 93;

std::unique_ptr<RulesModule> module()
{
    std::ifstream in(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                     "data/rules/srd-5.2.1/combat.rules");
    check(bool(in), "Read the rules");
    const std::string content{std::istreambuf_iterator<char>(in), {}};
    return srd5::parse_content(content);
}

// A human Fighter whose ability rolls are each `die` three times.
Character fighter(int die = 5)
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "fighter";
    d.background = "soldier";
    d.alignment = "neutral_good";
    d.name = "Fighter";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{die, die, die, 1}, 3};
    }
    return Character(*srd5::character_rules(), d, {});
}

// A Bard: trained in Light armor only, and no shields.
Character bard()
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "bard";
    d.background = "sage";
    d.alignment = "neutral_good";
    d.name = "Bard";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    d.training = {{"class:bard", {"performance", "persuasion", "insight"}}};
    d.cantrips = {"vicious_mockery", "starry_wisp"};
    d.spells = SpellChoices{
        {},
        std::vector<std::string>{"identify", "detect_magic", "healing_word", "dissonant_whispers"},
        {},
        {}};
    return Character(*srd5::character_rules(), d, {});
}

por::Equipment item(std::uint8_t type, int bonus = 0)
{
    por::Equipment equipment;
    equipment.stored.type = type;
    equipment.stored.magic_bonus = bonus;
    equipment.stored.stack_size = 1;
    return equipment;
}

// A Long Sword +2 whose bonus the party has not identified.
por::Equipment unidentified_sword()
{
    auto sword = item(long_sword, 2);
    sword.stored.name_components = {0, 163, long_sword};
    sword.bonuses.weapon_to_hit = 2;
    sword.stored.hidden_name_words = 6;
    return sword;
}

// The member gains the item (a free purchase); its inventory id is returned.
std::uint64_t gain(CampaignParty &party, MemberId id, const por::Equipment &gained)
{
    std::vector<std::uint64_t> before;
    for (const auto &carried : party.member(id).character.inventory().items())
    {
        before.push_back(carried.id);
    }
    party.purchase(id, gained);
    for (const auto &carried : party.member(id).character.inventory().items())
    {
        if (std::find(before.begin(), before.end(), carried.id) == before.end())
        {
            return carried.id;
        }
    }
    throw std::runtime_error("Nothing gained");
}

std::optional<GearChange> take(CampaignParty &party, MemberId id, const por::Equipment &gained,
                               UnidentifiedMagic unidentified = UnidentifiedMagic::skip)
{
    return party.auto_equip(id, gain(party, id, gained), unidentified);
}

void wield(CampaignParty &party, MemberId id, const por::Equipment &gained,
           EquipmentOperation operation = EquipmentOperation::equip)
{
    (void)party.equip(id, gain(party, id, gained), operation);
}

std::vector<std::string> worn(const CampaignParty &party, MemberId id)
{
    std::vector<std::string> names;
    for (const auto equipped : party.member(id).equipped)
    {
        names.push_back(party.member(id).character.inventory().find(equipped)->get().name);
    }
    std::sort(names.begin(), names.end());
    return names;
}

bool changed(const std::optional<GearChange> &change, std::vector<std::string> equipped,
             std::vector<std::string> unequipped)
{
    if (!change)
    {
        return false;
    }
    auto off = change->unequipped;
    std::sort(off.begin(), off.end());
    std::sort(unequipped.begin(), unequipped.end());
    return change->equipped == equipped && off == unequipped && change->burned_by.empty();
}

// A Long Sword does more than a Short Sword and takes its place; another
// Short Sword then stays in the pack.
void better_weapon()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    wield(party, id, item(short_sword));
    check(changed(take(party, id, item(long_sword)), {"Long sword"}, {"Short sword"}) &&
              worn(party, id) == std::vector<std::string>{"Long sword"},
          "A Long Sword replaces a held Short Sword");
    check(!take(party, id, item(short_sword)) &&
              worn(party, id) == std::vector<std::string>{"Long sword"},
          "A weaker Short Sword stays in the pack");
    check(!take(party, id, item(long_bow)), "A bow stays in the pack: a fight draws it");
}

// With a shield, Maximize defense keeps it over a two-handed sword, and
// Maximize damage takes the sword, the shield going to the pack; back on
// defense, a shield goes on with the Long Sword from the pack.
void shield_or_both_hands()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    wield(party, id, item(long_sword));
    wield(party, id, item(shield));
    check(party.member(id).gear_preference == GearPreference::defense &&
              !take(party, id, item(two_handed_sword)),
          "Maximize defense keeps the shield");
    party.set_gear_preference(id, GearPreference::damage);
    check(changed(take(party, id, item(two_handed_sword)), {"Two-handed sword"},
                  {"Long sword", "Shield"}),
          "Maximize damage takes the two-handed sword");
    party.set_gear_preference(id, GearPreference::defense);
    const auto change = take(party, id, item(shield));
    check(change && change->equipped.front() == "Shield" &&
              worn(party, id) == std::vector<std::string>{"Long sword", "Shield"},
          "On defense, a shield goes on with a one-handed weapon from the pack");
}

// Better armor goes on; a Bard's untrained armor and shield, and armor a weak
// Fighter lacks the Strength for, stay in the pack.
void armor()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    check(changed(take(party, id, item(leather)), {"Leather armor"}, {}),
          "Armor goes on when none is worn");
    check(changed(take(party, id, item(chain_mail)), {"Chain armor"}, {"Leather armor"}),
          "Chain Mail replaces Leather Armor");
    check(!take(party, id, item(leather)), "Worse armor stays in the pack");

    const auto bard_id = party.add_pc(bard());
    check(!take(party, bard_id, item(chain_mail)) && !take(party, bard_id, item(shield)),
          "A Bard's untrained armor and shield stay in the pack");
    check(changed(take(party, bard_id, item(leather)), {"Leather armor"}, {}),
          "A Bard puts on Leather Armor");

    const auto weak = party.add_pc(fighter(2));
    check(party.member(weak).character.sheet().scores[Ability::strength] < 13 &&
              !take(party, weak, item(chain_mail)),
          "Chain Mail asks Strength 13");
    check(changed(take(party, weak, item(ring_mail)), {"Ring armor"}, {}),
          "Ring Mail asks for no Strength");
}

// The Character Pool's character of that name, as a player adds one.
Character pool_character(std::string_view name)
{
    por::CharacterArt art;
    Image head;
    head.width = 88;
    head.height = 40;
    head.rgba = std::vector<std::uint8_t>(88 * 40 * 4, 128);
    Image body;
    body.width = 88;
    body.height = 48;
    body.rgba = std::vector<std::uint8_t>(88 * 48 * 4, 128);
    art.set_original_head(1, por::PortraitPart{"fixture", head});
    art.set_original_body(1, por::PortraitPart{"fixture", body});
    for (const auto &preset : character_pool(*srd5::character_rules(), art))
    {
        if (preset.creation_data().name == name)
        {
            return preset;
        }
    }
    throw std::runtime_error("No pool character of that name");
}

// A shop grays out armor or a shield that would not raise the member's Armor
// Class: Scale Mail for the pool's Barbarian, whose Unarmored Defense is as
// good, and armor no better than the armor worn. A shield that raises it, and
// anything that is not armor, are not grayed.
void armor_that_adds_nothing()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto barbarian = party.add_pc(pool_character("Arlen Ashfall"));
    check(!party.adds_no_armor_class(barbarian, item(shield)), "A Shield raises a Barbarian's AC");
    wield(party, barbarian, item(shield));
    check(party.adds_no_armor_class(barbarian, item(scale_mail)),
          "Scale Mail does not raise the Barbarian's AC with Unarmored Defense");
    check(!party.adds_no_armor_class(barbarian, item(long_sword)), "A weapon is not grayed");

    const auto id = party.add_pc(fighter());
    check(!party.adds_no_armor_class(id, item(leather)),
          "Leather Armor raises an unarmored Fighter's AC");
    wield(party, id, item(chain_mail));
    check(party.adds_no_armor_class(id, item(leather)) &&
              party.adds_no_armor_class(id, item(chain_mail)),
          "Armor no better than the Chain Mail worn adds nothing");
    check(!party.adds_no_armor_class(id, item(chain_mail, 1)), "Chain Mail +1 raises it");
    const auto leather_id = gain(party, id, item(leather));
    const auto held_leather = party.member(id).character.inventory().find(leather_id);
    check(held_leather && party.adds_no_armor_class(id, held_leather->get()),
          "Carried leather is styled as a non-improvement while Chain Mail is readied");
    const auto shield_id = gain(party, id, item(shield));
    const auto held_shield = party.member(id).character.inventory().find(shield_id);
    check(held_shield && !party.adds_no_armor_class(id, held_shield->get()),
          "A carried shield that improves AC keeps normal shop styling");

    const auto two_handed = party.add_pc(fighter());
    wield(party, two_handed, item(two_handed_sword));
    check(
        !party.adds_no_armor_class(two_handed, item(shield)),
        "A Shield raises the AC of a Fighter holding a Two-Handed Sword, which it would put away");
}

int modifier(int score)
{
    return score / 2 - 5;
}

// What a shop's hover shows for its buyer: a weapon's attack bonus (training
// and enchantment included, an unidentified one at its plain stats) and damage
// as the member would hold it, armor or a shield's Armor Class in place of
// the member's, and the item's weight.
void shop_previews()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    const auto &scores = party.member(id).character.sheet().scores;
    const int strength = modifier(scores[Ability::strength]);
    const int unarmored = 10 + modifier(scores[Ability::dexterity]);

    const auto sword = party.preview(id, item(long_sword));
    check(sword.attack && sword.attack->trained && sword.attack->attack_bonus == strength + 2 &&
              sword.attack->dice == 1 && sword.attack->sides == 8 &&
              sword.attack->two_handed_sides == 10 && sword.attack->damage_bonus == strength &&
              sword.attack->damage_type == "Slashing" && !sword.armor_class,
          "A Long Sword: d8 + Strength, d10 with both hands, trained");
    check(sword.attack->target_armor_class == 13 &&
              sword.attack->minimum_roll == 13 - sword.attack->attack_bonus,
          "The campaign preview carries the benchmark AC and the rules module's threshold");
    check(srd5::minimum_attack_roll(0, 13, 20) == 13 &&
              srd5::minimum_attack_roll(100, 13, 20) == 2 &&
              srd5::minimum_attack_roll(-100, 13, 20) == 20,
          "SRD benchmark and natural-roll limits");
    check(sword.weight_hundredths == 300, "A Long Sword weighs 3 pounds");
    const auto magic = party.preview(id, item(long_sword, 2));
    check(magic.attack->attack_bonus == strength + 4 && magic.attack->damage_bonus == strength + 2,
          "A Long Sword +2 adds 2 to hit and to damage");
    check(party.preview(id, unidentified_sword()).attack->attack_bonus == strength + 2,
          "An unidentified sword shows its plain stats");

    const auto armor = party.preview(id, item(chain_mail));
    check(!armor.attack && armor.armor_class == 16 && armor.armor_class_now == unarmored &&
              armor.weight_hundredths == 5500,
          "Chain Mail gives AC 16 against the Fighter's unarmored AC");
    wield(party, id, item(chain_mail));
    wield(party, id, item(shield));
    const auto great = party.preview(id, item(two_handed_sword)).attack;
    check(great->dice == 2 && great->sides == 6 && great->two_handed_sides == 0,
          "A Two-Handed Sword, which would put the shield away, deals 2d6");
    check(party.preview(id, item(shield, 1)).armor_class == 19 &&
              party.preview(id, item(shield)).armor_class_now == 18,
          "A Shield +1 in place of the shield worn");

    const auto singer = party.add_pc(bard());
    const auto untrained = party.preview(singer, item(long_sword));
    check(!untrained.attack->trained &&
              untrained.attack->attack_bonus ==
                  modifier(party.member(singer).character.sheet().scores[Ability::strength]),
          "Without training a weapon adds no training bonus");
}

// The keys of the items the member wears, sorted.
std::vector<std::string> worn_keys(const CampaignParty &party, MemberId id)
{
    std::vector<std::string> keys;
    for (const auto equipped : party.member(id).equipped)
    {
        keys.push_back(party.member(id).character.inventory().find(equipped)->get().definition_id);
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

// A ring, bracers or gauntlets go on when they raise Armor Class or damage;
// a ring whose help the rating cannot see goes on in a free place but takes
// no worn ring's place, and a better ring replaces a weaker one. A known
// cursed necklace stays packed.
void worn_items()
{
    using keys = std::vector<std::string>;
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    wield(party, id, item(chain_mail));
    check(take(party, id, item(protection, 1)) &&
              worn_keys(party, id) == keys{"chain_mail", "ring_of_protection+1"},
          "A Ring of Protection goes on");
    // Pool's own record: item power 61, worn (gdconsts.pas, randomItemTemplates).
    // The type alone, 69, is any ring.
    auto fireproof = item(ring);
    fireproof.stored.effect_codes = {0, 61, 0x81};
    check(take(party, id, fireproof) &&
              worn_keys(party, id) ==
                  keys{"chain_mail", "ring_of_fire_resistance", "ring_of_protection+1"},
          "A Ring of Fire Resistance goes on the other hand");
    check(!take(party, id, item(feather_falling)),
          "A third ring that rates no better stays in the pack");
    const auto better = take(party, id, item(protection, 2));
    check(better && better->unequipped.size() == 1 &&
              worn_keys(party, id) ==
                  keys{"chain_mail", "ring_of_fire_resistance", "ring_of_protection+2"},
          "A better Ring of Protection replaces the weaker");

    auto cursed = item(necklace, -2);
    cursed.stored.cursed_raw = 1;
    check(!take(party, id, cursed), "A known cursed necklace stays packed");
    // Worn effect 0x83: the type, 63, is also Gauntlets of Dexterity's.
    auto strong = item(gauntlets);
    strong.stored.effect_codes = {0, 38, 0x83};
    check(take(party, id, strong) &&
              worn_keys(party, id) == keys{"chain_mail", "gauntlets_of_ogre_power",
                                           "ring_of_fire_resistance", "ring_of_protection+2"},
          "Gauntlets of Ogre Power raise the Fighter's damage");

    const auto unarmored = party.add_pc(fighter());
    check(take(party, unarmored, item(bracers, 4)) &&
              worn_keys(party, unarmored) == keys{"bracers+4"},
          "Bracers go on a member without armor");
}

// Holding two daggers, a Short Sword takes the main hand: the dagger it
// replaces goes to the pack and the other stays for the off-hand attack.
void two_weapons()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    wield(party, id, item(dagger));
    wield(party, id, item(dagger), EquipmentOperation::equip_other);
    check(changed(take(party, id, item(short_sword)), {"Short sword"}, {"Dagger"}) &&
              worn(party, id) == std::vector<std::string>{"Dagger", "Short sword"},
          "A Short Sword replaces the weaker of two daggers");
}

// An unidentified magic item says so; it stays packed when asked, and is
// otherwise judged by its plain stats, its hidden bonus unknown. A cursed
// item the party knows is cursed stays packed.
void magic()
{
    check(unidentified_sword().label() == "Long sword (unidentified magic)",
          "An unidentified magic item is named as one");
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    wield(party, id, item(short_sword));
    check(!take(party, id, unidentified_sword(), UnidentifiedMagic::skip),
          "Unidentified magic stays packed when asked");
    const auto change = take(party, id, unidentified_sword(), UnidentifiedMagic::equip);
    check(changed(change, {"Long sword (unidentified magic)"}, {"Short sword"}),
          "Otherwise it goes on");
    check(!take(party, id, item(long_sword)), "As a plain Long Sword: another is no better");

    party.set_gear_preference(id, GearPreference::damage);
    auto cursed = item(two_handed_sword);
    cursed.stored.cursed_raw = 1;
    check(!take(party, id, cursed), "A known cursed sword stays packed");
    check(take(party, id, item(two_handed_sword)).has_value(),
          "The same sword uncursed would go on");
}

// Each member's preference is saved.
void saved_preference()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(fighter());
    party.set_gear_preference(id, GearPreference::damage);
    const auto rules = module();
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(decode_campaign(encode_campaign(party, nullptr, "gear"),
                                     *srd5::character_rules(), *rules, "gear", nullptr)
                         .party);
    check(restored.member(id).gear_preference == GearPreference::damage,
          "A save keeps the member's gear preference");
}
} // namespace

int main()
{
    try
    {
        better_weapon();
        shield_or_both_hands();
        armor();
        armor_that_adds_nothing();
        shop_previews();
        two_weapons();
        worn_items();
        magic();
        saved_preference();
        std::cout << "Auto-equip tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
