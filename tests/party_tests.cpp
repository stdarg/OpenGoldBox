#include "combat_fixture.h"
#include "failing_allocation.h"
#include "forwarding_module.h"
#include "opengold/campaign_party.h"
#include "opengold/ecl_party_host.h"
#include "opengold/character_creator.h"
#include "opengold/character_pool.h"
#include "opengold/combat_demo.h"
#include "opengold/combat_body_catalog.h"
#include "opengold/campaign_save.h"
#include "opengold/monster_bundle.h"
#include "opengold/npc_shares.h"
#include "opengold/original_rules.h"
#include "opengold/rolf_tour.h"
#include "opengold/srd5.h"
#include "png_size_only.h"
#include "installed_games.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <string>
#include <algorithm>
#include <array>
#include <fstream>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;
using opengold::test::rejects;

// A slot and a member ID are both small numbers, and the member in a slot changes
// as the party changes, so selection must not take a MemberId (Effective C++ Item 18).
template <class Slot>
concept SelectsBy = requires (CampaignParty &party, Slot slot) { party.select(slot); };
static_assert(SelectsBy<PartySlot>);
static_assert(!SelectsBy<MemberId>);

// A holder may read a loaded catalog but not change what load() checked: it
// has no public fields, and its accessors return const (Effective C++ Item 22).
template <class Catalog>
concept WritableCatalogData = requires (Catalog &catalog) { catalog.bodies[0].clear(); } ||
                              requires (Catalog &catalog) { catalog.deleted.clear(); } ||
                              requires (Catalog &catalog) { catalog.options.clear(); } ||
                              requires (Catalog &catalog) { catalog.bodies()[0].clear(); } ||
                              requires (Catalog &catalog) { catalog.deleted().clear(); } ||
                              requires (Catalog &catalog) { catalog.options().clear(); };
static_assert(!WritableCatalogData<por::CombatBodyCatalog>);
static_assert(!std::is_aggregate_v<por::CombatBodyCatalog>);

void combat_body_assignments()
{
    const auto folder = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art";
    const auto saved = por::CombatBodyCatalog::load(folder / "combat-body-looks.tsv",
                                                    folder / "combat-weapon-options.tsv");
    check(saved.options().size() == 48, "Options contain ordinary shop weapons, wand and unarmed");
    // These body IDs were checked against the ready and action poses in CBODY.
    // A saved wrong body must not win merely because it used to be an alias.
    const std::vector<por::CombatEquipment> long_sword{{36, "Long Sword", "longsword"}},
        long_sword_shield{{36, "Long Sword", "longsword"}, {59, "Shield", "shield"}},
        mace_only{{23, "Mace", "mace"}},
        mace_and_shield{{23, "Mace", "mace"}, {59, "Shield", "shield"}}, hammer{{20, "Hammer", {}}},
        flail_and_shield{{12, "Flail", {}}, {59, "Shield", "shield"}};
    check(saved.choose(long_sword, 2).body == 7 && saved.choose(long_sword_shield, 20).body == 24,
          "A long sword uses sword poses with and without a shield, even with a saved hammer");
    check(saved.choose(mace_only, 7).body == 12 && saved.choose(mace_and_shield, 4).body == 23,
          "A mace uses mace poses, even with a saved sword or flail");
    check(saved.choose(hammer, 7).body == 2 && saved.choose(flail_and_shield, 4).body == 4,
          "A hammer and a flail keep their own poses");
    for (const auto &option : saved.options())
    {
        for (const bool shield : {false, true})
        {
            const auto combination = option.id + (shield ? "_shield" : "");
            std::vector<por::CombatEquipment> gear;
            if (option.original_type)
            {
                gear.push_back({option.original_type, option.label, {}});
            }
            if (shield)
            {
                gear.push_back({59, "Shield", "shield"});
            }
            const auto selected = saved.choose(gear, 10);
            check(selected.combination == combination,
                  "Every catalog option resolves its exact equipment key");
            const auto assigned = std::find_if(saved.bodies().begin(), saved.bodies().end(),
                                               [&](const auto &body)
                                               {
                                                   return body.contains(combination);
                                               });
            const bool has_art =
                !saved.deleted().contains(combination) && assigned != saved.bodies().end();
            check(selected.matched == has_art,
                  "Only assigned, non-deleted combinations have artwork");
            check(
                selected.body ==
                    (has_art ? (saved.bodies()[10].contains(combination)
                                    ? 10u
                                    : static_cast<unsigned>(assigned - saved.bodies().begin()))
                             : 10u),
                "Catalog selection prefers the saved body, then first assignment, otherwise fallback");
        }
    }
    const std::vector<por::CombatEquipment> shield_only{{59, "Shield", "shield"}};
    por::CombatBodyCatalog catalog = saved;
    catalog.clear_assignments();
    catalog.assign_body(32, {"type_0_shield"});
    check(catalog.choose(shield_only, 21).matched && catalog.choose(shield_only, 21).body == 32,
          "Unarmed with shield selects the assigned derived wand-free body");
    catalog.assign_body(1, {"type_43", "type_44"});
    catalog.assign_body(4, {"type_23_shield"});
    catalog.assign_body(7, {"type_23"});
    catalog.assign_body(9, {"type_43"});
    const std::vector<por::CombatEquipment> mace_shield{{23, "Mace", "mace"},
                                                        {59, "Shield", "shield"}},
        mace{{23, "Mace", "mace"}}, bow{{43, "Long Bow", "longbow"}},
        shortbow{{44, "Short Bow", "shortbow"}}, silver_mace{{23, "Silver Mace", "mace"}};
    check(catalog.choose(mace_shield, 31).body == 4, "Exact shield match");
    check(catalog.choose(mace, 31).body == 7, "Exact unshielded match");
    check(catalog.choose(bow, 31).body == 1 && catalog.choose(shortbow, 31).body == 1,
          "Bows share one body");
    check(catalog.choose(bow, 9).body == 9, "Prefer saved matching body");
    check(catalog.choose(bow, 31).body == 1, "Otherwise choose lowest body ID");
    check(catalog.choose(silver_mace, 31).body == 7, "Silver uses ordinary associations");
    catalog.assign_body(1, {"type_43"});
    check(catalog.choose(bow, 31).matched && !catalog.choose(shortbow, 31).matched,
          "Unchecking one association preserves the other");
    catalog.assign_body(4, {});
    const auto missing = catalog.choose(mace_shield, 31);
    check(!missing.matched && missing.body == 31 && missing.combination == "type_23_shield",
          "No opposite shield substitution; saved appearance fallback is explicit");
    check(!catalog.choose({}, 30).matched && catalog.choose({}, 30).body == 30,
          "Unmapped unarmed also retains appearance");
    rejects(
        [&]
        {
            catalog.assign_body(7, {"type_23", "not_an_option"});
        });
    rejects(
        [&]
        {
            catalog.assign_body(35, {"type_23"});
        });
    check(catalog.bodies()[7] == std::set<std::string>{"type_23"},
          "A rejected assignment leaves the body unchanged");
    catalog.delete_combination("type_23");
    check(catalog.deleted().contains("type_23") && catalog.bodies()[7].empty(),
          "Deleting a combination takes it from every body");
    rejects(
        [&]
        {
            catalog.assign_body(7, {"type_23"});
        });

    const opengold::test::TemporaryDirectory scratch("opengold-catalog");
    const auto path = scratch.path() / "catalog.tsv";
    {
        std::ofstream out(path, std::ios::binary);
        for (unsigned id = 0; id < 33; ++id)
        {
            out << id << '\t'
                << (id == 1   ? "type_43,type_44"
                    : id == 4 ? "silver_23_shield,type_23_shield"
                    : id == 7 ? "silver_23"
                              : "unreviewed")
                << '\n';
        }
    }
    const auto migrated = por::CombatBodyCatalog::load(path, folder / "combat-weapon-options.tsv");
    check(migrated.bodies()[1].size() == 2 &&
              migrated.bodies()[4] == std::set<std::string>{"type_23_shield"} &&
              migrated.bodies()[7].contains("type_23"),
          "Load multiple, singleton and silver assignments without duplicates");
    {
        std::ofstream out(path, std::ios::app | std::ios::binary);
        out << "deleted\ttype_43\n";
    }
    const auto deleted = por::CombatBodyCatalog::load(path, folder / "combat-weapon-options.tsv");
    check(deleted.deleted().contains("type_43") && !deleted.bodies()[1].contains("type_43"),
          "Deleted combination is removed from native associations");
    check(!deleted.choose(bow, 31).matched && deleted.choose(bow, 31).body == 31,
          "Deleted combination retains saved appearance");
    check(deleted.choose(shortbow, 31).matched && deleted.choose(shortbow, 31).body == 1,
          "Deleting one combination preserves other associations");
}

std::unique_ptr<RulesModule> module()
{
    return srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                      "data/rules/srd-5.2.1/combat.rules");
}

Character character(std::string klass = "fighter", std::string name = "Ada")
{
    CharacterCreator creator(srd5::character_rules(), 42);
    creator.select(CreationField::race, "human");
    creator.select(CreationField::character_class, klass);
    creator.roll();
    creator.name(name);
    for (unsigned i = 0; i < 6; ++i)
    {
        creator.assign_roll(i, static_cast<Ability>(i));
    }
    // Authored fixtures may have scores below the creator's optional starting-class minimums.
    return Character(creator.rules(), creator.draft(), creator.appearance());
}

por::Equipment item(unsigned type, unsigned price = 10)
{
    por::Equipment e;
    e.stored.type = static_cast<std::uint8_t>(type);
    e.stored.value = static_cast<std::uint16_t>(price);
    e.stored.stack_size = 1;
    return e;
}

// An intentionally different equipment policy proves Core applies rules-owned
// choices, rather than retaining the SRD single-weapon replacement decision.
class AlternateEquipmentRules final : public test::ForwardingModule
{
  public:
    AlternateEquipmentRules() : ForwardingModule(module())
    {
    }

    Identity identity() const override
    {
        return {"equipment-test", "1", "owned-plans"};
    }

    EquipmentInfo equipment_info(std::string_view) const override
    {
        return {EquipmentSlot::weapon, 1};
    }

    CharacterProfile character_profile(const CharacterSheet &sheet,
                                       std::span<const std::string> gear) const override
    {
        CharacterProfile result;
        result.hit_points = sheet.hit_points;
        result.armor_class = 10 + int(gear.size());
        return result;
    }

    EquipmentChange equipment_change(const CharacterSheet &, std::span<const std::string> gear,
                                     unsigned selected, EquipmentOperation operation) const override
    {
        if (gear[selected] == "bad_index")
        {
            return {{unsigned(gear.size())}};
        }
        if (gear[selected] == "duplicate_index")
        {
            return {{selected, selected}};
        }
        if (gear[selected] == "rejected")
        {
            throw std::runtime_error("Alternate rules reject this equipment");
        }
        EquipmentChange result;
        for (auto n = static_cast<unsigned>(gear.size()); n > 0; --n)
        {
            if (operation != EquipmentOperation::unequip || n - 1 != selected)
            {
                result.indices.push_back(n - 1);
            }
        }
        return result;
    }
};

void equipment_rule_boundary()
{
    CampaignParty party(std::make_unique<AlternateEquipmentRules>());
    auto person = character();
    const auto sword = person.add_item({.definition_id = "longsword", .name = "Sword"});
    const auto dagger = person.add_item({.definition_id = "dagger", .name = "Dagger"});
    std::vector<std::uint64_t> invalid;
    for (const char *key : {"bad_index", "duplicate_index", "rejected"})
    {
        invalid.push_back(person.add_item({.definition_id = key, .name = key}));
    }
    const auto id = party.add_pc(std::move(person));
    const auto vitals = party.member(id).vitals;
    party.equip(id, sword);
    party.equip(id, dagger);
    check(party.member(id).equipped == std::vector<std::uint64_t>{dagger, sword},
          "Core applies the module's two-weapon order");
    check(party.profile(id).armor_class == 12,
          "Profile query receives the module-selected loadout");
    const auto before = party.member(id).equipped;
    for (auto item : invalid)
    {
        rejects(
            [&]
            {
                party.equip(id, item);
            });
        check(party.member(id).equipped == before && party.member(id).vitals == vitals &&
                  party.member(id).character.inventory().items().size() == 5,
              "Invalid rules results and rejections preserve owned items, loadout and vitals");
    }
    party.unequip(id, sword);
    check(party.member(id).equipped == std::vector<std::uint64_t>{dagger},
          "Unequip uses the module's equipment continuation");
    party.equip(id, dagger);
    party.unequip(id, sword);
    check(party.member(id).equipped == std::vector<std::uint64_t>{dagger} &&
              party.member(id).vitals == vitals,
          "Existing equip/unequip no-ops preserve state");
}

void weapon_comparison_previews_the_loadout()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    auto fighter = character();
    const auto sword = fighter.add_item({.definition_id = "longsword", .name = "Longsword"});
    const auto dagger = fighter.add_item({.definition_id = "dagger", .name = "Dagger"});
    const auto greatsword = fighter.add_item({.definition_id = "greatsword", .name = "Greatsword"});
    const auto shield = fighter.add_item({.definition_id = "shield", .name = "Shield"});
    const auto id = party.add_pc(std::move(fighter));
    party.equip(id, sword);
    party.equip(id, shield);
    const auto before = encode_campaign(party, nullptr, "weapon comparison");
    check(party.gear_with_weapon(id, dagger) == std::vector<std::string>{"shield", "dagger"},
          "A one-handed replacement keeps the shield and drops the old weapon");
    check(party.gear_with_weapon(id, greatsword) == std::vector<std::string>{"greatsword"},
          "A two-handed replacement drops both the old weapon and shield");
    check(party.gear_with_weapon(id, shield).empty(), "A shield is not a weapon choice");
    rejects(
        [&]
        {
            (void)party.gear_with_weapon(id, 0);
        },
        "A missing weapon is rejected");
    check(encode_campaign(party, nullptr, "weapon comparison") == before,
          "Comparing weapons preserves equipment, inventory and vitals");
}

void two_weapon_equipment()
{
    for (bool recruited : {false, true})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        auto c = character("fighter", "Hands");
        const auto sword = c.add_item({.definition_id = "longsword", .name = "Longsword"}),
                   daggers = c.add_item({.definition_id = "dagger",
                                         .name = "Dagger",
                                         .quantity = 3,
                                         .original_type = 8});
        const auto shield = c.add_item({.definition_id = "shield", .name = "Shield"}),
                   great = c.add_item({.definition_id = "greatsword", .name = "Greatsword"});
        const auto id = recruited ? party.recruit("hands:npc", c) : party.add_pc(c);
        const auto vitals = party.member(id).vitals;
        auto sourced = party.checkpoint();
        auto provenance = item(8);
        provenance.stored.stack_size = 3;
        sourced.roster.front().item_sources.emplace(daggers, provenance);
        party.restore(std::move(sourced));
        party.equip(id, sword);
        const auto unchanged = encode_campaign(party, nullptr, "hands");
        const auto choices = party.equipment_choices(id, daggers);
        check(choices.size() == 2 && choices[0].available && choices[1].available,
              "Both hand choices are rules-provided");
        check(unchanged == encode_campaign(party, nullptr, "hands"),
              "Querying hand choices has no effects");
        party.equip(id, daggers, EquipmentOperation::equip_other);
        const auto held = party.member(id).equipped;
        const auto unit = held.size() == 2 ? held[1] : daggers;
        check(held.size() == 2 && held[0] == sword && unit != daggers &&
                  party.member(id).character.inventory().find(unit)->get().quantity == 1 &&
                  party.member(id).character.inventory().find(daggers)->get().quantity == 2,
              "Second hand separates one actual stack unit");
        check(party.member(id).item_sources.contains(unit) &&
                  party.member(id).item_sources.at(unit).stored.type == 8,
              "A split equipped unit retains the original item provenance");
        const auto profile = party.profile(id);
        check(profile.data.starts_with("PC44 ") && profile.weapon_hands == 1 &&
                  profile.equipment_positions[0].source == "Main hand" &&
                  profile.equipment_positions[1].source == "Other hand",
              "Dual weapons use one hand each and report both positions");
        rejects(
            [&]
            {
                party.equip(id, shield);
            });
        check(party.member(id).equipped == held && party.member(id).vitals == vitals,
              "Illegal shield preserves loadout and resources");
        const auto saved = encode_campaign(party, nullptr, "hands");
        CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
        loaded.restore(
            decode_campaign(saved, *srd5::character_rules(), *module(), "hands", nullptr).party);
        check(encode_campaign(loaded, nullptr, "hands") == saved,
              "PC/NPC dual-hand campaign save roundtrips exactly");
        party.equip(id, daggers, EquipmentOperation::equip_main);
        check(party.member(id).equipped[0] != unit && party.member(id).equipped[1] == unit &&
                  party.member(id).character.inventory().find(daggers)->get().quantity == 1,
              "Identical weapons in separate hands remain distinct physical units");
        party.equip(id, great);
        const auto blocked = party.equipment_choices(id, daggers);
        check(blocked[0].available && !blocked[1].available,
              "Other hand is disabled for a two-handed main weapon");
        const auto before = encode_campaign(party, nullptr, "hands");
        rejects(
            [&]
            {
                party.equip(id, daggers, EquipmentOperation::equip_other);
            });
        check(encode_campaign(party, nullptr, "hands") == before,
              "Failed hand operation does not split or consume inventory");
        party.equip(id, daggers);
        party.equip(id, shield);
        const auto another = party.member(id).character.inventory().items().front().id;
        check(!party.equipment_choices(id, another)[1].available,
              "Shield blocks the additional weapon");
    }
}

void party_combat_appearance()
{
    const auto folder = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art";
    auto catalog = por::CombatBodyCatalog::load(folder / "combat-body-looks.tsv",
                                                folder / "combat-weapon-options.tsv");
    // Exercise equipment resolution against authored assignments, independently
    // of ongoing art review and intentionally unassigned production combinations.
    catalog.clear_assignments();
    catalog.assign_body(0, {"type_0"});
    catalog.assign_body(2, {"type_36"});
    catalog.assign_body(33, {"type_8"});
    catalog.assign_body(20, {"type_36_shield"});
    catalog.assign_body(34, {"type_8_shield"});
    catalog.assign_body(24, {"type_36_shield"});
    catalog.assign_body(32, {"type_0_shield"});
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    auto pc = character(), npc = character("fighter", "Guard");
    auto appearance = pc.appearance();
    appearance.combat_body = 24;
    appearance.combat_head = 2;
    appearance.colors[0][0] = 3;
    appearance.portrait = "human-male-fighter-01.png";
    pc.appearance(appearance);
    appearance.icon_size = por::IconSize::small;
    npc.appearance(appearance);
    const auto pc_id = party.add_pc(pc), npc_id = party.recruit("test:guard", npc);
    for (const auto id : {pc_id, npc_id})
    {
        const auto original = party.member(id).character.appearance();
        const auto expect = [&](unsigned body, std::string_view key)
        {
            const auto &member = party.member(id);
            const auto resolved = por::resolve_combat_appearance(member, catalog);
            check(resolved.appearance == original && resolved.selection.body == body &&
                      resolved.selection.matched && resolved.selection.combination == key,
                  "PC and recruited NPC resolve only their equipped weapon and shield");
            check(member.character.appearance() == original,
                  "Resolution never overwrites saved appearance");
        };
        for (const auto type : {36u, 8u, 59u, 55u})
        {
            party.purchase(id, item(type, 0));
        }
        // A copy: equipping may replace the inventory the items live in.
        const auto items = party.member(id).character.inventory().items();
        const std::vector<InventoryItem> gear(items.begin(), items.end());
        expect(0, "type_0"); // Carried weapons and shield have no visual effect.
        party.equip(id, gear[3].id);
        expect(0, "type_0");
        party.equip(id, gear[0].id);
        expect(2, "type_36");
        party.equip(id, gear[2].id);
        expect(24, "type_36_shield"); // Saved matching body wins over 20.
        party.unequip(id, gear[3].id);
        expect(24, "type_36_shield");
        party.unequip(id, gear[0].id);
        expect(32, "type_0_shield");
        party.equip(id, gear[1].id);
        expect(34, "type_8_shield");
        party.unequip(id, gear[2].id);
        expect(33, "type_8");
        party.unequip(id, gear[1].id);
        expect(0, "type_0");
        party.equip(id, gear[0].id);
        party.equip(id, gear[2].id);
        auto missing = catalog;
        for (unsigned body = 0; body < missing.bodies().size(); ++body)
        {
            auto combinations = missing.bodies()[body];
            combinations.erase("type_36_shield");
            missing.assign_body(body, std::move(combinations));
        }
        const auto fallback = por::resolve_combat_appearance(party.member(id), missing);
        check(!fallback.selection.matched && fallback.appearance == original &&
                  fallback.selection.label == "Long Sword & Shield",
              "An unmapped combination preserves the complete saved appearance and diagnostic");
        auto deleted = catalog;
        deleted.delete_combination("type_36_shield");
        check(!por::resolve_combat_appearance(party.member(id), deleted).selection.matched,
              "Deleted combinations cannot select assigned artwork");
        auto invalid = party.member(id);
        invalid.equipped.push_back(999999);
        rejects(
            [&]
            {
                (void)por::resolve_combat_appearance(invalid, catalog);
            });
    }
    const auto saved = encode_campaign(party, nullptr, "equipment-art-fixture");
    const auto decoded = decode_campaign(saved, *srd5::character_rules(), *module(),
                                         "equipment-art-fixture", nullptr);
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(decoded.party);
    for (const auto id : {pc_id, npc_id})
    {
        const auto before = por::resolve_combat_appearance(party.member(id), catalog);
        const auto after = por::resolve_combat_appearance(restored.member(id), catalog);
        check(after.appearance == before.appearance &&
                  after.selection.combination == before.selection.combination,
              "Campaign save/load reconstructs identical PC and NPC equipment artwork");
        check(restored.member(id).character.appearance() == party.member(id).character.appearance(),
              "Saved base appearance survives the campaign codec");
    }
    // Native definitions without original provenance still use the same mapping.
    auto native = party.member(pc_id);
    native.equipped.clear();
    native.equipped.push_back(native.character.add_item(
        {.definition_id = "mace", .name = "Authored mace", .quantity = 1}));
    check(por::resolve_combat_appearance(native, catalog).selection.combination == "type_23",
          "Native weapon definition resolves without original item type");
}

void all_weapon_equipment()
{
    const auto folder = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art";
    const auto catalog = por::CombatBodyCatalog::load(folder / "combat-body-looks.tsv",
                                                      folder / "combat-weapon-options.tsv");
    auto hero = character();
    for (const auto &option : catalog.options())
    {
        if (option.original_type)
        {
            hero.add_item({.definition_id = equipment_conversion(item(option.original_type),
                                                                 GoldBoxGame::pool_of_radiance),
                           .name = option.label,
                           .quantity = 1,
                           .original_type = option.original_type});
        }
    }
    const auto shield = hero.add_item(
        {.definition_id = "shield", .name = "Shield", .quantity = 1, .original_type = 59});
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(std::move(hero));
    // A copy: equipping may replace the inventory the items live in.
    const auto items = party.member(id).character.inventory().items();
    const std::vector<InventoryItem> inventory(items.begin(), items.end());
    check(inventory.size() == 48,
          "Every reviewer weapon plus shield uses a real campaign inventory");
    const auto original = party.member(id).character.appearance();
    for (const auto &weapon : inventory)
    {
        if (weapon.id != shield)
        {
            party.equip(id, weapon.id);
            check(party.member(id).equipped == std::vector<std::uint64_t>{weapon.id},
                  "Every weapon replaces the previous weapon through CampaignParty");
            const auto info = party.equipment_info(id, weapon.id);
            check(info.slot == EquipmentSlot::weapon && info.hands >= 1 && info.hands <= 2,
                  "Every reviewer weapon has shared rules metadata");
            if (weapon.original_type == 1 || weapon.original_type == 31 ||
                weapon.original_type == 6 || weapon.original_type == 22 ||
                weapon.original_type == 33 || weapon.original_type == 39)
            {
                check(info.hands == 1, "Versatile conversions permit one hand and a shield");
            }
            check(party.profile(id).hit_points > 0,
                  "Every weapon produces an actual rules profile");
            check(por::resolve_combat_appearance(party.member(id), catalog).appearance == original,
                  "Every weapon retains saved anatomy");
            if (info.hands == 2)
            {
                rejects(
                    [&]
                    {
                        party.equip(id, shield);
                    });
                check(party.member(id).equipped == std::vector<std::uint64_t>{weapon.id},
                      "Rejected shield is atomic");
                party.unequip(id, weapon.id);
                party.equip(id, shield);
                rejects(
                    [&]
                    {
                        party.equip(id, weapon.id);
                    });
                check(party.member(id).equipped == std::vector<std::uint64_t>{shield},
                      "Rejected two-handed weapon preserves the shield");
                party.unequip(id, shield);
                party.equip(id, weapon.id);
            }
            else
            {
                party.equip(id, shield);
                const auto equipped = party.member(id).equipped;
                const auto two = std::find_if(inventory.begin(), inventory.end(),
                                              [&](const auto &i)
                                              {
                                                  return party.equipment_info(id, i.id).hands == 2;
                                              });
                rejects(
                    [&]
                    {
                        party.equip(id, two->id);
                    });
                check(party.member(id).equipped == equipped,
                      "Rejected two-handed replacement preserves weapon and shield");
                party.unequip(id, shield);
            }
            auto participants = party.participants();
            participants[0].cell = {1, 1};
            participants.push_back({1000, "bandit", "Target", Side::opposition, {3, 1}});
            auto rules = module();
            std::unique_ptr<CombatSession> combat;
            for (unsigned seed = 0; seed < 100; ++seed)
            {
                auto attempt =
                    rules->create({{8, 5, std::vector<Terrain>(40)}, participants}, seed);
                if (attempt->snapshot().actor == id)
                {
                    combat = std::move(attempt);
                    break;
                }
            }
            check(bool(combat), "Find player initiative for each equipped weapon");
            const auto commands = combat->legal_commands();
            const auto type = weapon.original_type;
            const bool ranged = type == 2 || type == 8 || type == 9 || type == 21 || type == 31 ||
                                type == 39 || (type >= 41 && type <= 47);
            check(std::any_of(commands.begin(), commands.end(),
                              [](const auto &c)
                              {
                                  return c.verb == "ranged";
                              }) == ranged,
                  "Thrown and ranged weapons offer real ranged attacks");
            // MELEE-1: as in the original game, melee reaches adjacent squares
            // only, so polearms cannot strike the enemy two squares away.
            check(std::none_of(commands.begin(), commands.end(),
                               [](const auto &c)
                               {
                                   return c.verb == "melee";
                               }),
                  "Polearms strike adjacent squares only");
            check(rules->restore(combat->save())->save() == combat->save(),
                  "Every equipped weapon survives a combat checkpoint");
            const auto saved = encode_campaign(party, nullptr, "all-weapons");
            const auto decoded =
                decode_campaign(saved, *srd5::character_rules(), *module(), "all-weapons", nullptr);
            check(decoded.party.roster[0].equipped == party.member(id).equipped,
                  "Every equipped weapon survives campaign save/load");
        }
    }
}

void goliath_occupancy()
{
    const auto human = character();
    auto draft = human.creation_data();
    draft.race = "goliath";
    // The Human's own choices (size, Skillful) do not carry over.
    std::erase_if(draft.training,
                  [](const auto &entry)
                  {
                      return entry.first.starts_with("species:");
                  });
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(Character(*srd5::character_rules(), draft, human.appearance()));
    auto participants = party.participants();
    participants[0].cell = {2, 2};
    participants.push_back({1000, "bandit", "Above the Goliath", Side::opposition, {2, 0}});
    auto rules = module();
    std::unique_ptr<CombatSession> combat;
    for (unsigned seed = 0; seed < 100; ++seed)
    {
        auto candidate = rules->create({{6, 6, std::vector<Terrain>(36)}, participants}, seed);
        if (candidate->snapshot().actor == 1000)
        {
            combat = std::move(candidate);
            break;
        }
    }
    check(bool(combat), "Find deterministic monster turn");
    const auto moves = combat->legal_commands();
    const auto above = std::find_if(moves.begin(), moves.end(),
                                    [](const auto &c)
                                    {
                                        return c.verb == "move" && c.destination == Cell{2, 1};
                                    });
    check(above != moves.end(), "Monster can enter the square above a Goliath");
    check(std::none_of(moves.begin(), moves.end(),
                       [](const auto &c)
                       {
                           return c.verb == "move" && c.destination == Cell{2, 2};
                       }),
          "Only the Goliath's lower square is occupied");
    check(combat->submit(*above), "Move into the Goliath's visual overhang");
    const auto snapshot = rules->restore(combat->save())->snapshot();
    for (const auto &actor : snapshot.combatants)
    {
        if (actor.id == id)
        {
            check(actor.cell == Cell{2, 2}, "Goliath remains in the lower square");
        }
        if (actor.id == 1000)
        {
            check(actor.cell == Cell{2, 1},
                  "Monster independently occupies the upper square after save/restore");
        }
    }
}

// The Party tester's party of eight: player characters take the NPC positions
// only when a tool opens them, and the game's own check refuses that party.
void eight_player_characters()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    party.open_npc_positions_to_player_characters();
    for (unsigned i = 0; i < 8; ++i)
    {
        party.add_pc(character());
    }
    check(party.state().slots[7] && party.member(party.state().slots[7]).npc_source.empty(),
          "A tool's party seats eight player characters");
    rejects(
        [&]
        {
            party.add_pc(character());
        });
    party.restore(party.checkpoint());
    rejects(
        [&]
        {
            CampaignParty::validate(party.checkpoint());
        });
    CampaignParty game(module(), GoldBoxGame::pool_of_radiance);
    rejects(
        [&]
        {
            game.restore(party.checkpoint());
        });
}

void roster_and_equipment()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    auto original = character();
    const auto pc = party.add_pc(original);
    original.add_item({.definition_id = "other", .name = "External item"});
    check(party.member(pc).character.inventory().empty(), "Party owns character independently");
    for (unsigned i = 1; i < 6; ++i)
    {
        party.add_pc(character());
    }
    rejects(
        [&]
        {
            party.add_pc(character());
        });
    const auto npc = party.recruit("MON:explicit-profile", character());
    party.recruit("MON:second-profile", character());
    rejects(
        [&]
        {
            party.recruit("MON:third-profile", character());
        });
    party.set_wealth({0, 0, 0, 123, 0, 0, 0});
    party.remove(npc);
    check(party.state().wealth[3] == 123, "A member leaving takes none of the party's money");
    check(party.recruit("MON:explicit-profile", character()) == npc &&
              party.state().roster.size() == 8 && party.state().wealth[3] == 123,
          "Re-recruit preserves original NPC instance");
    party.remove(pc);
    party.rejoin(pc);
    check(party.state().slots[0] == pc, "Rejoin restores PC position");
    party.set_wealth({0, 0, 0, 100, 0, 0, 0});
    party.purchase(pc, item(36));
    party.purchase(pc, item(59));
    const auto items = party.member(pc).character.inventory().items();
    const auto sword = items[0].id, shield = items[1].id;
    const auto ac = party.profile(pc).armor_class;
    party.equip(pc, sword);
    party.equip(pc, shield);
    check(party.profile(pc).armor_class == ac + 2 && party.state().wealth[3] == 80,
          "Purchased shield changes actual rules AC");
    check(por::party_has_item(party, 59) && !por::party_has_item(party, 55),
          "Party item query uses original types");
    party.purchase(pc, item(55));
    party.equip(pc, party.member(pc).character.inventory().items()[2].id);
    check(party.profile(pc).armor_class == 18, "Armor and shield combine in rules module");
    check(party.profile(pc).item_modifiers.find("Shield: +2 AC") != std::string::npos &&
              party.profile(pc).item_modifiers.find("Chain mail") != std::string::npos,
          "Modifier report includes every equipped effect");
    rejects(
        [&]
        {
            party.purchase(pc, item(50, 500));
        });
    check(party.state().wealth[3] == 70, "Unaffordable buy is atomic");
    party.purchase(pc, item(49));
    rejects(
        [&]
        {
            party.equip(pc, party.member(pc).character.inventory().items().back().id);
        });
    check(party.member(pc).equipped.size() == 3, "Unsupported item does not change equipment");
    party.unequip(pc, shield);
    check(party.profile(pc).armor_class == 16, "Unequipping updates AC");
    party.begin_combat();
    rejects(
        [&]
        {
            party.remove(pc);
        });
    rejects(
        [&]
        {
            party.purchase(pc, item(8));
        });
    party.end_combat();
    CampaignParty wizard(module(), GoldBoxGame::pool_of_radiance);
    auto mage = wizard.add_pc(character("wizard"));
    wizard.set_wealth({0, 0, 0, 50, 0, 0, 0});
    wizard.purchase(mage, item(59));
    const int naked_ac = wizard.profile(mage).armor_class;
    wizard.equip(mage, 1);
    check(wizard.profile(mage).armor_class == naked_ac,
          "Untrained shield is allowed but adds no AC");
    auto bard = wizard.add_pc(character("bard"));
    check(wizard.profile(bard).armor_class > 0,
          "All classes can display an equipment profile outside combat");
}

// The leader speaks for the party: the first member until another is made
// leader, the next conscious member while the leader is down, and saved.
void party_leader()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto first = party.add_pc(character("fighter", "Ada"));
    const auto second = party.add_pc(character("fighter", "Bea"));
    check(party.leader() == first && party.spokesman() == first, "The first member leads at first");
    party.make_leader(second);
    check(party.leader() == second && party.spokesman() == second,
          "Another member can be made leader");
    auto down = party.checkpoint();
    for (auto &member : down.roster)
    {
        if (member.id == second)
        {
            member.vitals.hit_points = 0;
        }
    }
    party.restore(down);
    check(party.leader() == second && party.spokesman() == first,
          "The next conscious member speaks while the leader is down");
    const auto saved = encode_campaign(party, nullptr, "leader");
    CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
    loaded.restore(
        decode_campaign(saved, *srd5::character_rules(), *module(), "leader", nullptr).party);
    check(loaded.leader() == second, "The leader is saved");
    party.remove(second);
    check(party.leader() == first && encode_campaign(party, nullptr, "leader") != saved,
          "A leader who leaves the party hands the lead back to the first member");
    rejects(
        [&]
        {
            party.make_leader(second);
        });
    // Losing someone outside the party is refused and changes nothing.
    const auto before = encode_campaign(party, nullptr, "leader");
    rejects(
        [&]
        {
            party.lose(second);
        });
    check(!party.member(second).vitals.dead && encode_campaign(party, nullptr, "leader") == before,
          "A refused loss leaves the member alive and the party unchanged");
}

// The roster's drag moves a character in the party's order, which a fight
// stands in: the first half in the front rank.
void party_order()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    std::vector<MemberId> ids;
    for (const auto *name : {"Ada", "Bea", "Cy", "Dot"})
    {
        ids.push_back(party.add_pc(character("fighter", name)));
    }
    party.remove(ids[1]);
    party.select(PartySlot{3});
    party.move_member(ids[3], 0);
    const auto &slots = party.state().slots;
    check(slots[0] == ids[3] && slots[1] == 0 && slots[2] == ids[0] && slots[3] == ids[2],
          "A moved character takes the place; the others keep their order and gaps stay");
    check(party.selected() == ids[3], "The selected character stays selected");
    party.move_member(ids[3], 2);
    check(slots[0] == ids[0] && slots[2] == ids[2] && slots[3] == ids[3],
          "A character can move to the end");
    const auto saved = encode_campaign(party, nullptr, "order");
    CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
    loaded.restore(
        decode_campaign(saved, *srd5::character_rules(), *module(), "order", nullptr).party);
    check(loaded.state().slots == slots, "The order is saved");
    rejects(
        [&]
        {
            party.move_member(ids[1], 0);
        });
    rejects(
        [&]
        {
            party.move_member(ids[0], 3);
        });
    check(party.state().slots == loaded.state().slots, "A refused move changes nothing");

    party.begin_combat();
    rejects(
        [&]
        {
            party.move_member(ids[3], 0);
        });
    const auto active = party.participants();
    check(active.front().id == ids[0] && active.back().id == ids[3],
          "Combat holds the active roster order when a move is attempted");
    party.end_combat();

    party.move_member(ids[3], 0);
    const auto next = party.participants();
    check(next.front().id == ids[3] && next[1].id == ids[0] && next.back().id == ids[2],
          "The next formation receives the reordered participants from front to back");
}

// A hireling moves in the party's order as a player character does (#1461).
// Six fighters hire two, who join in the last two places of the rear rank.
// One moves to a taken place in the front rank, and the character who stood
// there and those behind each stand one place back; the other moves within
// the rear rank. A save keeps the order, and a fight stands the party in it.
void hirelings_in_party_order()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    std::vector<MemberId> ids;

    for (const auto *name : {"Ada", "Bea", "Cy", "Dot", "Eve", "Fay"})
    {
        ids.push_back(party.add_pc(character("fighter", name)));
    }

    const auto first = party.recruit("check:first-hireling", character("fighter", "Gus"), 50);
    const auto second = party.recruit("check:second-hireling", character("fighter", "Hal"), 50);
    const auto &slots = party.state().slots;
    using Order = std::array<MemberId, 8>;
    check(slots == Order{ids[0], ids[1], ids[2], ids[3], ids[4], ids[5], first, second},
          "Two hirelings join in the last two places of the rear rank");
    party.select(PartySlot{6});

    party.move_member(first, 1);
    check(slots == Order{ids[0], first, ids[1], ids[2], ids[3], ids[4], ids[5], second},
          "A hireling takes a place in the front rank, and the characters from there on "
          "each stand one place back");
    check(party.selected() == first, "The selected hireling stays selected");

    party.move_member(second, 5);
    check(slots == Order{ids[0], first, ids[1], ids[2], ids[3], second, ids[4], ids[5]},
          "A hireling moves to another place in the rear rank");
    party.move_member(second, 4);
    party.move_member(first, 7);
    check(slots == Order{ids[0], ids[1], ids[2], second, ids[3], ids[4], ids[5], first},
          "Each hireling moves between the ranks, and a player character moves past one");
    party.move_member(ids[5], 0);
    party.move_member(first, 2);
    const Order chosen{ids[5], ids[0], first, ids[1], ids[2], second, ids[3], ids[4]};
    check(slots == chosen, "Player characters and hirelings share one order");

    const auto saved = encode_campaign(party, nullptr, "hirelings");
    CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
    loaded.restore(
        decode_campaign(saved, *srd5::character_rules(), *module(), "hirelings", nullptr).party);
    check(loaded.state().slots == chosen &&
              loaded.member(first).npc_source == "check:first-hireling" &&
              loaded.member(second).npc_source == "check:second-hireling",
          "The save keeps each hireling in its chosen place, still a hireling");

    rejects(
        [&]
        {
            party.move_member(first, 8);
        });

    check(slots == chosen, "A place past the party moves no one");

    std::vector<MemberId> standing;

    for (const auto &participant : party.participants())
    {
        standing.push_back(participant.id);
    }

    check(std::ranges::equal(standing, chosen),
          "A fight stands the party in that order, hirelings among the player characters");
}

void class_weapon_proficiency()
{
    auto rules = module();
    const auto make_character = [](std::string klass)
    {
        CharacterDraft draft;
        draft.race = "human";
        draft.gender = "female";
        draft.character_class = klass;
        draft.alignment = "neutral_good";
        draft.background = "soldier";
        draft.name = klass;
        draft.rolled = true;
        for (auto &roll : draft.rolls)
        {
            roll = {{6, 5, 4, 1}, 3};
        }
        draft.rolls[0] = {{4, 4, 4, 1}, 3}; // Soldier produces STR 14, DEX 16.
        return Character(*srd5::character_rules(), draft, {});
    };

    // Independent expectations from SRD 5.2.1's starting-class traits.
    struct Training
    {
        const char *klass;
        bool light_martial, other_martial;
    };

    const std::array expectations{
        Training{"barbarian", true, true}, Training{"bard", false, false},
        Training{"cleric", false, false},  Training{"druid", false, false},
        Training{"fighter", true, true},   Training{"monk", true, false},
        Training{"paladin", true, true},   Training{"ranger", true, true},
        Training{"rogue", true, false},    Training{"sorcerer", false, false},
        Training{"warlock", false, false}, Training{"wizard", false, false}};
    for (const auto &expected : expectations)
    {
        const auto pc = make_character(expected.klass);
        check(pc.sheet().scores[Ability::strength] == 14 &&
                  pc.sheet().scores[Ability::dexterity] == 16,
              "Weapon fixture has independent Strength and Dexterity modifiers");
        for (const std::string weapon : {"shortsword", "scimitar"})
        {
            const std::array gear{weapon};
            const auto profile = rules->character_profile(pc.sheet(), gear);
            check(profile.melee_attack_bonus == (expected.light_martial ? 5 : 3),
                  "Light Finesse martial weapons apply the starting class proficiency");
            check(profile.item_modifiers.find(expected.light_martial
                                                  ? "+2 class proficiency"
                                                  : "without proficiency") != std::string::npos,
                  "Equipment explanation agrees with the attack bonus");
            check(
                srd5::equipment_note(pc.sheet(), weapon)
                    .starts_with(expected.light_martial ? "Class training:" : "Untrained weapon:"),
                "Equipment notes agree with class weapon training");
        }
        const std::array<std::string, 1> longsword{"longsword"}, mace{"mace"};
        check(rules->character_profile(pc.sheet(), longsword).melee_attack_bonus ==
                  (expected.other_martial ? 4 : 2),
              "Rogue and Monk do not gain all martial weapons");
        // Martial Arts: a Monk swings the mace, a Monk weapon, with Dexterity.
        check(rules->character_profile(pc.sheet(), mace).melee_attack_bonus ==
                  (std::string_view{expected.klass} == "monk" ? 5 : 4),
              "Every starting class retains simple weapon proficiency");
    }
    for (const std::string klass : {"rogue", "monk"})
    {
        for (const std::string weapon : {"shortsword", "scimitar"})
        {
            auto pc = make_character(klass);
            const auto item_id = pc.add_item({.definition_id = weapon, .name = weapon});
            CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
            const auto id = party.add_pc(std::move(pc));
            party.equip(id, item_id);
            auto wounded = party.checkpoint();
            wounded.roster[0].vitals.hit_points = 3;
            party.restore(std::move(wounded));
            const auto saved = encode_campaign(party, nullptr, "weapon-proficiency");
            auto decoded = decode_campaign(saved, *srd5::character_rules(), *rules,
                                           "weapon-proficiency", nullptr);
            CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
            loaded.restore(std::move(decoded.party));
            check(loaded.profile(id).melee_attack_bonus == 5,
                  "Campaign reload recomputes the correct Rogue/Monk attack bonus");
            check(loaded.member(id).vitals == party.member(id).vitals &&
                      loaded.member(id).equipped == party.member(id).equipped,
                  "Campaign reload preserves wounds, resources and equipment");
            check(encode_campaign(loaded, nullptr, "weapon-proficiency") == saved,
                  "Proficient equipment round trips canonically");
            auto participants = loaded.participants();
            participants[0].cell = {1, 1};
            participants.push_back({1000, "bandit", "Target", Side::opposition, {2, 1}});
            std::unique_ptr<CombatSession> combat;
            for (unsigned seed = 0; seed < 100; ++seed)
            {
                auto attempt =
                    rules->create({{4, 4, std::vector<Terrain>(16)}, participants}, seed);
                if (attempt->snapshot().actor == id)
                {
                    combat = std::move(attempt);
                    break;
                }
            }
            check(bool(combat), "Find player initiative for proficiency regression");
            auto restored = rules->restore(combat->save());
            const auto commands = combat->legal_commands();
            const auto attack = std::find_if(commands.begin(), commands.end(),
                                             [](const auto &c)
                                             {
                                                 return c.verb == "melee";
                                             });
            check(attack != commands.end() && combat->submit(*attack) && restored->submit(*attack),
                  "Original and restored actors can attack");
            check(combat->save() == restored->save(),
                  "Proficient attacks resume deterministically from checkpoints");
            const auto messages = combat->snapshot().log_messages();
            check(std::any_of(messages.begin(), messages.end(),
                              [](const auto &message)
                              {
                                  return message.source.starts_with("{actor} -> {target}: d20") &&
                                         std::any_of(
                                             message.arguments.begin(), message.arguments.end(),
                                             [](const auto &arg)
                                             {
                                                 return arg.name == "bonus" && arg.value == "5";
                                             });
                              }),
                  "Actual combat uses +5 for the Dexterity-16 Rogue/Monk weapon attack");
        }
    }
}

void stabilization_handoff()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto hero = party.add_pc(character());
    party.add_pc(character("fighter", "Conscious ally"));
    auto state = party.checkpoint();
    state.roster[0].vitals = {
        0, false, "SRD13 1 0 0 0 0 0 0 0 0 0 2 1 0 1 6000 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
    party.restore(std::move(state));
    auto participants = party.participants();
    participants[0].cell = {1, 1};
    participants[1].cell = {1, 3};
    participants.push_back({1000, "bandit", "Enemy", Side::opposition, {5, 3}});
    auto rules = module();
    std::unique_ptr<CombatSession> stable;
    for (unsigned seed = 0; seed < 200 && !stable; ++seed)
    {
        auto candidate = rules->create({{8, 5, std::vector<Terrain>(40)}, participants}, seed);
        for (unsigned turns = 0; turns < 4; ++turns)
        {
            const auto snapshot = candidate->snapshot();
            const auto actor = std::find_if(snapshot.combatants.begin(), snapshot.combatants.end(),
                                            [&](const auto &a)
                                            {
                                                return a.id == hero;
                                            });
            check(actor != snapshot.combatants.end(), "Campaign actor remains in combat");
            if (actor->hit_points > 0 || actor->dead)
            {
                break;
            }
            if (actor->persistent.resources.starts_with("SRD13 1 0 0 0 0 0 0 0 0 0 0 0 1 1 0 "))
            {
                stable = std::move(candidate);
                break;
            }
            const auto commands = candidate->legal_commands();
            const auto end = std::find_if(commands.begin(), commands.end(),
                                          [](const auto &c)
                                          {
                                              return c.verb == "end";
                                          });
            check(end != commands.end() && candidate->submit(*end),
                  "Advance a conscious actor while waiting for stabilization");
        }
    }
    check(bool(stable), "Third death-save success stabilizes the campaign character");
    party.begin_combat();
    party.apply_combat(stable->snapshot());
    party.end_combat();
    check(party.member(hero).vitals.resources.starts_with("SRD13 1 0 0 0 0 0 0 0 0 0 0 0 1 1 0 "),
          "Combat handoff preserves Stable with zero counters and one spent Second Wind");
    const auto saved = encode_campaign(party, nullptr, "stabilization");
    auto loaded =
        decode_campaign(saved, *srd5::character_rules(), *rules, "stabilization", nullptr);
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(std::move(loaded.party));
    check(restored.member(hero).vitals == party.member(hero).vitals,
          "Stable state and cleared counters survive campaign save/reload");
}

void remaining_turn_handoff()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto hero = party.add_pc(character());
    auto state = party.checkpoint();
    state.roster[0].vitals = {
        3, false, "SRD13 1 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
    party.restore(std::move(state));
    auto participants = party.participants();
    participants[0].cell = {1, 1};
    participants.push_back({1000, "vanguard", "Enemy", Side::opposition, {2, 1}});
    auto rules = module();
    std::unique_ptr<CombatSession> combat;
    for (unsigned seed = 0; seed < 100 && !combat; ++seed)
    {
        auto candidate = rules->create({{8, 5, std::vector<Terrain>(40)}, participants}, seed);
        if (candidate->snapshot().actor == hero)
        {
            combat = std::move(candidate);
        }
    }
    check(bool(combat), "Find a campaign character's initial turn");
    party.begin_combat();
    party.apply_combat(combat->snapshot());
    const auto use = [&](std::string_view verb)
    {
        const auto commands = combat->legal_commands();
        const auto found = std::find_if(commands.begin(), commands.end(),
                                        [&](const auto &c)
                                        {
                                            return c.verb == verb;
                                        });
        check(found != commands.end() && combat->submit(*found),
              "Use remaining campaign turn resource");
        party.apply_combat(combat->snapshot());
    };
    use("melee");
    check(combat->snapshot().actor == hero && party.state().time_minutes == 0 &&
              party.state().subminute_milliseconds == 0,
          "An attack keeps the campaign turn and clock at the same initiative slot");
    use("second_wind");
    check(party.member(hero).vitals.hit_points > 3 &&
              party.member(hero).vitals.resources ==
                  "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0",
          "Post-attack Second Wind updates campaign HP and spends its last use");
    use("end");
    check(party.state().subminute_milliseconds == 3000,
          "Explicit End Turn advances the campaign clock once");
    for (unsigned commands = 0; commands < 300 && combat->snapshot().outcome == Outcome::ongoing;
         ++commands)
    {
        check(combat->submit(choose_demo_command(*combat)),
              "Complete campaign combat with explicit AI turn endings");
        party.apply_combat(combat->snapshot());
    }
    check(combat->snapshot().outcome != Outcome::ongoing,
          "Campaign combat finishes after attacks retain remaining turns");
    party.end_combat();
    const auto saved = encode_campaign(party, nullptr, "remaining-turn");
    auto loaded =
        decode_campaign(saved, *srd5::character_rules(), *rules, "remaining-turn", nullptr);
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(std::move(loaded.party));
    check(encode_campaign(restored, nullptr, "remaining-turn") == saved,
          "Campaign reload preserves post-combat HP, spent recovery and exact clock");
}

// What a fight's report leaves of a member's items, worked out without a fight.
void fight_reports_change_the_members_items()
{
    const auto rules = module();

    const auto kept = [&](const PartyMember &member, const FightItems &items)
    {
        return member_after_fight(member, items, *rules, GoldBoxGame::pool_of_radiance);
    };

    const auto carried = [](const PartyMember &member, std::uint64_t id)
    {
        const auto item = member.character.inventory().find(id);
        return item ? item->get().quantity : 0U;
    };

    auto person = character();
    const auto oil = person.add_item({.definition_id = "oil", .name = "Oil", .quantity = 3});
    const auto sword = person.add_item({.definition_id = "longsword", .name = "Sword"});
    const auto dagger = person.add_item({.definition_id = "dagger", .name = "Dagger"});
    const auto cursed =
        person.add_item({.definition_id = "longsword-2:cursed", .name = "Cursed Sword"});
    por::Equipment record;
    record.stored.type = 36;
    record.stored.magic_bonus = 2;
    record.stored.cursed_raw = 1;
    record.stored.effect_codes = {5, 7, 0};
    const auto scroll =
        person.add_item({.definition_id = por::original_item_key(record.stored), .name = "Record"});
    PartyMember member{.id = 1, .character = std::move(person)};
    member.equipped = {sword, cursed};
    member.item_sources.emplace(scroll, record);

    // Each report is named first: GCC 16 misreports vectors built inside a
    // temporary aggregate.
    const FightItems nothing{};
    const auto same = kept(member, nothing);
    check(same.equipped == member.equipped && same.character.inventory().items().size() == 5,
          "An empty report changes nothing");
    const FightItems one_oil_left{.thrown_gear_left = {{"oil", 1}}};
    check(carried(kept(member, one_oil_left), oil) == 1, "Thrown gear is trimmed to what is left");
    const FightItems two_uses_left{.item_uses_left = {{oil, 2}}};
    check(carried(kept(member, two_uses_left), oil) == 2, "An item is trimmed to its uses left");

    const FightItems too_much_oil{.thrown_gear_left = {{"oil", 4}}};

    rejects(
        [&]
        {
            (void)kept(member, too_much_oil);
        },
        "More thrown gear than was carried is refused");

    rejects(
        [&]
        {
            (void)member_after_fight(member, two_uses_left, *rules, std::nullopt);
        },
        "Item uses with no game to read them by are refused");

    const std::vector<std::uint64_t> left_readied{dagger, sword};
    const FightItems rearmed{.readied_items = left_readied};
    const auto readied = kept(member, rearmed);
    check(readied.equipped == std::vector{sword, dagger},
          "The readied items are the ones the fight left readied");

    const FightItems destroyed{.equipment_destroyed = true};
    check(kept(member, destroyed).character.inventory().empty(),
          "Destroyed equipment leaves nothing");
    const GainedItem new_dagger{.definition = "dagger", .name = "New", .readied = true};
    const FightItems conjured{.items_gained = {new_dagger}};
    const auto waiting = kept(member, conjured);
    check(waiting.character.inventory().items().size() == 5 && waiting.equipped == member.equipped,
          "An item the fight made waits for the fight's end");

    const FightItems curse_lifted{.curse_lifted = true};
    const auto lifted = kept(member, curse_lifted);
    check(!carried(lifted, cursed) && lifted.equipped == std::vector{sword},
          "A lifted curse puts the cursed weapon down for good");

    const FightItems eaten{.item_pluses = {{scroll, 1}}};
    const auto plus = kept(member, eaten);
    check(plus.item_sources.at(scroll).stored.magic_bonus == 1, "An eaten plus is kept");
    const FightItems freed{.uncursed_items = {scroll}};
    const auto uncursed = kept(member, freed);
    check(uncursed.item_sources.at(scroll).stored.cursed_raw == 0, "A lifted item curse is kept");
    const BundleSpellUses one_spell_read{.inventory_id = scroll, .remaining = 1, .read = {5}};
    const FightItems read_from{.bundle_uses = {one_spell_read}};
    const auto read = kept(member, read_from);
    check(read.item_sources.at(scroll).stored.effect_codes != record.stored.effect_codes,
          "A spell read from a scroll is erased");
}

// A fight repeats its report after every command, and the party may skip one
// it has kept: it must end as if only the last report had arrived.
void repeated_fight_reports_end_as_the_last_one()
{
    const auto fight = [](const std::vector<unsigned> &oil_left)
    {
        auto person = character();
        const auto oil = person.add_item({.definition_id = "oil", .name = "Oil", .quantity = 3});
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto hero = party.add_pc(std::move(person));
        auto participants = party.participants();
        participants.push_back({1000, "vanguard", "Enemy", Side::opposition, {2, 1}});
        Battlefield ground{.width = 8, .height = 5};
        ground.terrain.resize(40);
        Encounter encounter{.battlefield = ground, .participants = participants};
        auto combat = module()->create(std::move(encounter), 1);
        party.begin_combat();

        for (const auto left : oil_left)
        {
            auto snapshot = combat->snapshot();

            for (auto &unit : snapshot.combatants)
            {
                if (unit.id == hero)
                {
                    // The fight counts its oil as thrown gear too.
                    unit.thrown_gear_left.assign(1, {"oil", left});
                    unit.item_uses_left.assign(1, {oil, left});
                }
            }

            party.apply_combat(snapshot);
        }

        party.end_combat();
        return encode_campaign(party, nullptr, "repeated-report");
    };

    check(fight({2}) == fight({2, 2, 2}), "A report repeated changes nothing");
    check(fight({1}) == fight({3, 2, 2, 1, 1}), "A report that differs from the last is kept");
    check(fight({1}) != fight({2}), "Different reports leave different inventories");
}

// A kept report belongs to its fight. A member who restocks between two fights
// that report the same must lose the same oil in the second.
void a_kept_fight_report_ends_with_its_fight()
{
    auto person = character();
    const auto oil = person.add_item({.definition_id = "oil", .name = "Oil", .quantity = 3});
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto hero = party.add_pc(std::move(person));
    const auto stocked = party.state();

    const auto oil_carried = [&]
    {
        return party.member(hero).character.inventory().find(oil)->get().quantity;
    };

    const auto fight_leaving_two = [&]
    {
        auto participants = party.participants();
        participants.push_back({1000, "vanguard", "Enemy", Side::opposition, {2, 1}});
        Battlefield ground{.width = 8, .height = 5};
        ground.terrain.resize(40);
        Encounter encounter{.battlefield = ground, .participants = participants};
        const auto combat = module()->create(std::move(encounter), 1);
        auto snapshot = combat->snapshot();
        const unsigned left = 2;

        for (auto &unit : snapshot.combatants)
        {
            if (unit.id == hero)
            {
                unit.thrown_gear_left.assign(1, {"oil", left});
                unit.item_uses_left.assign(1, {oil, left});
            }
        }

        party.begin_combat();
        party.apply_combat(snapshot);
        party.end_combat();
    };

    fight_leaving_two();
    check(oil_carried() == 2, "A fight leaves two of the three flasks");
    party.restore(stocked);
    check(oil_carried() == 3, "The member carries three again");
    fight_leaving_two();
    check(oil_carried() == 2, "The next fight's same report is kept again");
}

struct OneHeroFight
{
    MemberId hero{};
    std::unique_ptr<CombatSession> combat;
};

// A fight of one hero against one enemy, which the party has begun.
[[nodiscard]] OneHeroFight begin_one_hero_fight(CampaignParty &party)
{
    const auto hero = party.add_pc(character());
    auto participants = party.participants();
    participants.push_back({1000, "vanguard", "Enemy", Side::opposition, {2, 1}});
    Battlefield ground{.width = 8, .height = 5};
    ground.terrain.resize(40);
    Encounter encounter{.battlefield = ground, .participants = participants};
    auto combat = module()->create(std::move(encounter), 1);
    party.begin_combat();

    return {hero, std::move(combat)};
}

// The fight's report, in which it has made these items for the hero.
[[nodiscard]] Snapshot report_of_items_made(const OneHeroFight &fight,
                                            const std::vector<GainedItem> &items)
{
    auto snapshot = fight.combat->snapshot();

    for (auto &unit : snapshot.combatants)
    {
        if (unit.id == fight.hero)
        {
            unit.items_gained = items;
        }
    }

    return snapshot;
}

// A fight reports what it made after every command, and may yet take it back:
// the party adds it once, when the fight is over, as the last report has it.
void fight_made_items_are_kept_once_when_the_fight_ends()
{
    const auto hammers_after = [](const std::vector<bool> &reported)
    {
        CampaignParty party(module());
        const auto fight = begin_one_hero_fight(party);
        // These rules have no hammer of the spell's; a dagger stands in.
        const GainedItem hammer{.definition = "dagger", .name = "Hammer"};
        const std::vector<GainedItem> one_hammer(1, hammer);
        const std::vector<GainedItem> nothing;

        const auto carried = [&]
        {
            return party.member(fight.hero).character.inventory().items().size();
        };

        for (const bool made : reported)
        {
            party.apply_combat(report_of_items_made(fight, made ? one_hammer : nothing));
            check(carried() == 0, "Nothing is added while the fight goes on");
        }

        party.finish_combat();
        // The fight is over, and a second end has nothing left to add.
        party.finish_combat();
        return carried();
    };

    const std::vector<bool> throughout(3, true);
    std::vector<bool> taken_back(1, true);
    taken_back.push_back(false);
    check(hammers_after(throughout) == 1, "Reported again and again, it is added once");
    check(hammers_after(taken_back) == 0, "An item the fight took back is not added");
}

// Ending a fight without finishing it drops what the fight reported making.
void an_abandoned_fight_keeps_nothing_it_made()
{
    CampaignParty party(module());
    const auto fight = begin_one_hero_fight(party);
    const GainedItem hammer{.definition = "dagger", .name = "Hammer"};
    const std::vector<GainedItem> one_hammer(1, hammer);
    party.apply_combat(report_of_items_made(fight, one_hammer));
    const auto in_the_fight = party.state();
    party.end_combat();
    party.restore(in_the_fight);
    party.finish_combat();
    check(party.member(fight.hero).character.inventory().items().empty(),
          "An abandoned fight's item is not added later");
}

// An inventory takes no item without a name. The report that makes one is
// refused as it arrives, like any other the party cannot keep, so that the
// end of the fight has nothing left to refuse.
void a_fight_made_item_that_cannot_be_kept_is_refused()
{
    CampaignParty party(module());
    const auto fight = begin_one_hero_fight(party);
    const GainedItem nameless{.definition = "dagger", .name = " "};
    const std::vector<GainedItem> one_nameless(1, nameless);
    const auto refused = report_of_items_made(fight, one_nameless);

    const auto carried = [&]
    {
        return party.member(fight.hero).character.inventory().items().size();
    };

    rejects(
        [&]
        {
            party.apply_combat(refused);
        },
        "A report of an item that cannot be kept is refused");

    check(party.in_combat() && carried() == 0, "The refused report changes nothing");
    const GainedItem hammer{.definition = "dagger", .name = "Hammer"};
    const std::vector<GainedItem> one_hammer(1, hammer);
    party.apply_combat(report_of_items_made(fight, one_hammer));
    party.finish_combat();
    check(!party.in_combat() && carried() == 1,
          "The fight goes on, and keeps what its last report made");
}

void untrained_equipment()
{
    auto rules = module();
    const auto mage = character("wizard");
    const auto &s = mage.sheet();
    const std::array<std::string, 1> sword{"longsword"}, mace{"mace"}, armor{"leather"},
        shield{"shield"};
    check(rules->character_profile(s, sword).melee_attack_bonus == s.modifiers[Ability::strength],
          "Untrained longsword omits proficiency");
    check(rules->character_profile(s, mace).melee_attack_bonus ==
              s.modifiers[Ability::strength] + 2,
          "SRD wizard is proficient in simple weapons including mace");
    const auto p = rules->character_profile(s, armor);
    check(p.strength_dexterity_disadvantage &&
              p.armor_class == 11 + s.modifiers[Ability::dexterity],
          "Untrained armor keeps AC with disadvantage");
    check(p.item_modifiers.find("cannot cast spells") != std::string::npos,
          "Untrained penalty has an equipment source");
    check(!rules->character_profile(s, {}).strength_dexterity_disadvantage,
          "Removing armor clears disadvantage");
    for (const auto &c : srd5::character_rules()->choices(CreationField::character_class))
    {
        const auto pc = character(c.id);
        const bool no_light = c.id == "monk" || c.id == "sorcerer" || c.id == "wizard";
        check(rules->character_profile(pc.sheet(), armor).strength_dexterity_disadvantage ==
                  no_light,
              "Light armor training matches all SRD classes");
        const bool shield_training = c.id == "barbarian" || c.id == "cleric" || c.id == "druid" ||
                                     c.id == "fighter" || c.id == "paladin" || c.id == "ranger";
        const auto guarded = rules->character_profile(pc.sheet(), shield);
        const int base =
            10 + pc.sheet().modifiers[Ability::dexterity] +
            (c.id == "barbarian" ? std::max(0, pc.sheet().modifiers[Ability::constitution]) : 0);
        check(guarded.armor_class == base + (shield_training ? 2 : 0),
              "Shield training and Monk unarmored restriction match SRD");
    }
    Encounter e{{4, 4, std::vector<Terrain>(16)},
                {{1, "campaign-character", "Mage", Side::party, {1, 1}, p.data},
                 {2, "bandit", "Bandit", Side::opposition, {2, 1}}}};
    bool tested = false;
    for (unsigned seed = 0; seed < 100 && !tested; ++seed)
    {
        auto combat = rules->create(e, seed);
        if (combat->snapshot().actor != 1)
        {
            continue;
        }
        const auto commands = combat->legal_commands();
        check(std::none_of(commands.begin(), commands.end(),
                           [](const auto &c)
                           {
                               return c.verb == "fire_bolt" || c.verb == "magic_missile";
                           }),
              "Untrained armor prevents spellcasting");
        const auto hit = std::find_if(commands.begin(), commands.end(),
                                      [](const auto &c)
                                      {
                                          return c.verb == "melee";
                                      });
        check(hit != commands.end() && combat->submit(*hit), "Untrained armored attack is allowed");
        const auto log = combat->snapshot().log();
        check(std::any_of(log.begin(), log.end(),
                          [](const auto &line)
                          {
                              return line.find("disadvantage") != std::string::npos;
                          }),
              "Armor penalty applies to actual attack rolls");
        auto restored = rules->restore(combat->save());
        check(restored->save() == combat->save(),
              "Untrained equipment penalties survive combat restore");
        tested = true;
    }
    check(tested, "Exercised armored wizard combat");
}

// One Bandit on an open field, begun as exploration begins a campaign fight.
CampaignEncounter bandit_encounter()
{
    CampaignEncounter encounter;
    encounter.field.geometry = {12, 9, std::vector<Terrain>(108)};
    encounter.enemies = {{1000, "bandit", "Bandit", Side::opposition, {9, 4}}};
    return encounter;
}

void combat_start_facing()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter", "Front"));
    party->add_pc(character("cleric", "Rear"));
    const auto original = party->participants();
    // The nearby outlier pulls the mean to the wrong side as well.
    const std::array<Cell, 3> left{{{4, 1}, {5, 2}, {10, 6}}};
    const std::array<Cell, 3> right{{{8, 1}, {7, 2}, {2, 6}}};
    const std::array<Cell, 3> aligned{{{3, 6}, {6, 1}, {10, 2}}};
    const auto check_formation = [&](const auto &enemies, std::optional<bool> facing_left)
    {
        auto encounter = bandit_encounter();
        encounter.enemies.push_back({1001, "bandit", "Second", Side::opposition, {}});
        encounter.enemies.push_back({1002, "bandit", "Third", Side::opposition, {}});
        encounter.positions = {{5, 7}, {7, 7}};
        encounter.positions.insert(encounter.positions.end(), enemies.begin(), enemies.end());
        CombatDemo fight(module());
        fight.campaign_party(party);
        fight.encounter(std::move(encounter), 42);
        const auto state = fight.combat().snapshot();
        for (const auto &member : original)
        {
            const auto actor = std::ranges::find(state.combatants, member.id, &CombatantView::id);
            check(actor != state.combatants.end(), "Party member appears at combat start");
            check(actor->facing_left == facing_left.value_or(member.facing_left),
                  "Initial party facing follows the enemy median even with a nearer outlier");
        }
    };
    check_formation(left, true);
    check_formation(right, false);
    check_formation(aligned, std::nullopt);
}

void finish(CombatDemo &fight)
{
    for (unsigned n = 0; n < 2000 && fight.combat().snapshot().outcome == Outcome::ongoing; ++n)
    {
        check(fight.submit(choose_demo_command(fight.combat(), Searching::party)),
              "Accepted combat command");
    }
    check(fight.combat().snapshot().outcome != Outcome::ongoing, "Fight terminates");
}

void combat_handoff()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    auto pc = party->add_pc(character("wizard", "Mage"));
    const auto guard = party->recruit("guard", character());
    party->set_wealth({0, 0, 0, 50, 0, 0, 0});
    party->purchase(pc, item(8));
    party->equip(pc, 1);
    auto start = party->checkpoint();
    start.roster[0].vitals.hit_points -= 2;
    party->restore(std::move(start));
    const auto hp = party->member(pc).vitals.hit_points;
    CombatDemo fight(module());
    fight.campaign_party(party);
    fight.encounter(bandit_encounter(), 42);
    const auto before = fight.combat().snapshot();
    const auto mage = std::find_if(before.combatants.begin(), before.combatants.end(),
                                   [&](const auto &a)
                                   {
                                       return a.id == pc;
                                   });
    check(mage != before.combatants.end() && mage->hit_points == hp && mage->name == "Mage",
          "Combat starts with created identity and live HP");
    const auto initial = party->member(pc).vitals.resources;
    finish(fight);
    check(!party->in_combat(), "Combat releases party edits on finish");
    for (const auto &actor : fight.combat().snapshot().combatants)
    {
        if (actor.side == Side::party)
        {
            const auto &member = party->member(actor.id);
            const auto growth = member.character.sheet().hit_points - actor.max_hit_points;
            check(
                member.vitals.hit_points ==
                        actor.hit_points + (actor.hit_points > 0 ? growth : 0) &&
                    member.vitals.dead == actor.dead,
                "Victory applies combat HP followed by rules advancement without reviving anyone");
        }
    }
    const auto finished = fight.combat().snapshot();
    check(std::find_if(
              finished.combatants.begin(), finished.combatants.end(),
              [&](const auto &a)
              {
                  return a.id == pc;
              })->persistent.resources != initial,
          "Mage spent spell resources before advancement");
    check(party->member(pc).character.inventory().items().size() == 1 &&
              party->member(pc).equipped.size() == 1,
          "Inventory survives combat");
    const auto guard_state = party->member(guard).vitals;
    party->remove(guard);
    party->rejoin(guard);
    check(party->member(guard).vitals == guard_state,
          "Recruitment preserves combat HP and resources");
    if (!party->member(pc).vitals.dead && party->member(pc).vitals.hit_points > 0)
    {
        const auto retained = party->member(pc).vitals;
        CombatDemo next_fight(module());
        next_fight.campaign_party(party);
        next_fight.encounter(bandit_encounter(), 80);
        check(party->member(pc).vitals == retained, "Next encounter does not refill resources");
        finish(next_fight);
    }
}

struct EncounterObservation
{
    Encounter encounter;
    std::uint64_t seed{};
};

// Observe the adapter boundary while retaining real rules validation and combat.
class ObservedModule final : public test::ForwardingModule
{
  public:
    explicit ObservedModule(std::shared_ptr<EncounterObservation> observation)
        : ForwardingModule(module()), observation_(std::move(observation))
    {
    }

    std::unique_ptr<CombatSession> create(Encounter encounter, std::uint64_t seed) const override
    {
        observation_->encounter = encounter;
        observation_->seed = seed;
        return ForwardingModule::create(std::move(encounter), seed);
    }

  private:
    std::shared_ptr<EncounterObservation> observation_;
};

// Surprise sits among other small numbers filled by position, so a bare number
// must not stand in for it. Its values are the original script's surprise bits.
template <class Encounter>
concept takes_bare_surprise =
    requires (Encounter &encounter, unsigned bits) { encounter.surprise = bits; };

static_assert(!takes_bare_surprise<CampaignEncounter>);
static_assert(static_cast<unsigned>(Surprise::party) == 1 &&
              static_cast<unsigned>(Surprise::monsters) == 2 &&
              static_cast<unsigned>(Surprise::both) == 3);

CampaignEncounter encounter_fixture()
{
    CampaignEncounter encounter;
    encounter.field.geometry = {40, 26, std::vector<Terrain>(40 * 26)};
    for (int y = 0; y < 26; ++y)
    {
        encounter.field.geometry.terrain[y * 40 + 10] = Terrain::obstacle;
    }
    encounter.field.geometry.terrain[13 * 40 + 25] = Terrain::difficult;
    encounter.field.tiles.resize(40 * 26, 7);
    encounter.enemies = {{1000, "bandit", "First enemy", Side::opposition, {}},
                         {1001, "bandit", "Second enemy", Side::opposition, {}}};
    return encounter;
}

void campaign_encounters()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto pc = party->add_pc(character("wizard", "Wounded mage"));
    party->add_pc(character("fighter", "Companion"));
    auto checkpoint = party->checkpoint();
    checkpoint.roster[0].vitals = {
        1, false, "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"};
    party->restore(std::move(checkpoint));
    const auto wounded = party->member(pc).vitals;
    const auto still_wounded = [&](const VitalState &state)
    {
        return state.hit_points == wounded.hit_points && state.dead == wounded.dead &&
               state.resources == wounded.resources;
    };
    // At distance 0 both sides share the party's exploration square, each in
    // the half at its back, facing the other.
    const std::array<Cell, 4> party_origins{{{27, 13}, {26, 12}, {27, 12}, {28, 13}}};
    const std::array<Cell, 4> enemy_origins{{{27, 12}, {28, 13}, {27, 13}, {26, 12}}};
    for (unsigned facing = 0; facing < 4; ++facing)
    {
        auto observed = std::make_shared<EncounterObservation>();
        {
            CombatDemo fight(std::make_unique<ObservedModule>(observed));
            fight.campaign_party(party);
            auto encounter = encounter_fixture();
            encounter.facing = por::MapDirection{facing};
            encounter.surprise = static_cast<Surprise>(facing);
            const auto fights_so_far = party->state().next_combat_scope;
            fight.encounter(encounter, 1234);
            // The seed with the party's count of fights mixed in, so each rolls its own.
            check(observed->seed == 1234 + (fights_so_far - 1) * 0x9E3779B97F4A7C15ULL,
                  "Encounter forwards deterministic seed");
            const auto &handed = observed->encounter;
            check(handed.battlefield.terrain == encounter.field.geometry.terrain &&
                      fight.battlefield_tiles(fight.combat().snapshot().battlefield) ==
                          encounter.field.tiles,
                  "Placement preserves original walls, difficult terrain and tiles");
            check(handed.participants.size() == 4,
                  "Every party member and enemy reaches the rules module");
            std::set<Cell> positions;
            for (const auto &participant : handed.participants)
            {
                check(participant.cell.x > 10 &&
                          handed.battlefield.at(participant.cell) != Terrain::obstacle,
                      "All participants remain in the party's reachable component");
                check(positions.insert(participant.cell).second,
                      "Combatants occupy distinct cells");
                check(participant.surprised ==
                          (participant.side == Side::party ? facing == 1 : facing == 2),
                      "Original surprise codes select the correct side");
            }
            check(handed.participants[0].cell == party_origins[facing] &&
                      handed.participants[2].cell == enemy_origins[facing],
                  "Party origin and enemy formation follow encounter facing");
            check(handed.participants[0].state && still_wounded(*handed.participants[0].state) &&
                      still_wounded(party->member(pc).vitals),
                  "Encounter setup preserves wounds and spent resources");
            check(party->in_combat(), "Successful encounter owns the party edit lock");
            rejects(
                [&]
                {
                    fight.encounter(encounter, 1234);
                });
            rejects(
                [&]
                {
                    (void)fight.save_combat();
                });
            rejects(
                [&]
                {
                    fight.restore_combat({});
                });
        }
        check(!party->in_combat(), "Encounter teardown releases the party");
    }
    CombatDemo fight(module());
    fight.campaign_party(party);
    const auto rejected = [&](CampaignEncounter encounter)
    {
        rejects(
            [&]
            {
                fight.encounter(std::move(encounter), 1234);
            });
        check(!fight.has_combat() && !party->in_combat() && still_wounded(party->member(pc).vitals),
              "Failed encounter setup leaves party and combat ownership unchanged");
    };
    auto invalid = encounter_fixture();
    invalid.surprise = static_cast<Surprise>(4);
    rejected(invalid);
    invalid = encounter_fixture();
    invalid.field.geometry.terrain.pop_back();
    rejected(invalid);
    invalid = encounter_fixture();
    invalid.distance = 3;
    rejected(invalid);
    invalid = encounter_fixture();
    invalid.field.geometry.width = 65;
    rejected(invalid);
    invalid = encounter_fixture();
    std::fill(invalid.field.geometry.terrain.begin(), invalid.field.geometry.terrain.end(),
              Terrain::obstacle);
    rejected(invalid);
    // Enough floor cells in total, but diagonal corner contact is not a passage.
    invalid = encounter_fixture();
    const auto open = Terrain::open, wall = Terrain::obstacle;
    invalid.field.geometry = {3, 3, {open, wall, open, wall, open, wall, open, wall, open}};
    rejected(invalid);
    invalid = encounter_fixture();
    invalid.enemies[0].definition = "unsupported";
    rejected(invalid);
    invalid = encounter_fixture();
    invalid.enemies[0].id = pc;
    rejected(invalid);
    fight.encounter(encounter_fixture(), 1234);
    check(fight.has_combat() && party->in_combat(),
          "Valid encounter can start after rejected attempts");
}

#ifndef PRODUCTION_BUILD
// Plays on until it is the member's turn, everyone ending theirs.
void wait_for_turn(CombatDemo &fight, MemberId member)
{
    for (unsigned n = 0; n < 200 && fight.combat().snapshot().actor != member; ++n)
    {
        const auto commands = fight.combat().legal_commands();
        const auto keeps_order = std::ranges::find(commands, "initiative_keep", &Command::verb);
        const auto ends = std::ranges::find(commands, "end", &Command::verb);
        const auto next = keeps_order != commands.end() ? keeps_order
                          : ends != commands.end()      ? ends
                                                        : commands.begin();
        check(next != commands.end() && fight.submit(*next), "Wait for the member's turn");
    }

    check(fight.combat().snapshot().actor == member, "The member's turn comes");
}

std::optional<Command> offered(const CombatDemo &fight, std::string_view verb)
{
    const auto commands = fight.combat().legal_commands();
    const auto found = std::ranges::find(commands, verb, &Command::verb);
    return found == commands.end() ? std::nullopt : std::optional{*found};
}

// The Admin Panel's tools during a fight: what they change reaches the member
// where it fights, its turn goes on, and the party keeps the change.
void a_fight_takes_a_member_the_testing_tools_changed()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto wizard = party->add_pc(character("wizard", "Mage"));
    const auto fighter = party->add_pc(character("fighter", "Guard"));
    CombatDemo fight(module());
    fight.campaign_party(party);
    fight.encounter(encounter_fixture(), 1234);

    wait_for_turn(fight, fighter);
    const auto before = fight.combat().snapshot();
    check(!before.physical_inventory, "This fight begins without any Light or thrown weapon");

    const auto view_of = [&](MemberId member)
    {
        const auto state = fight.combat().snapshot();
        return *std::ranges::find(state.combatants, member, &CombatantView::id);
    };

    const auto hurt = view_of(fighter);
    check(!offered(fight, "action_surge"), "A level 1 Fighter has no Action Surge");

    fight.change_member_for_testing(fighter,
                                    [&]
                                    {
                                        party->award_experience(300, "test:level", fighter);
                                        party->advance(fighter,
                                                       party->default_advancement(fighter));
                                    });

    const auto raised = view_of(fighter);
    check(party->member(fighter).character.sheet().level == 2 &&
              raised.max_hit_points == party->hit_point_maximum(fighter) &&
              raised.hit_points - hurt.hit_points == raised.max_hit_points - hurt.max_hit_points &&
              raised.max_hit_points > hurt.max_hit_points && offered(fight, "action_surge"),
          "A level taken in the fight gives its Hit Points and its feature at once");

    fight.change_member_for_testing(fighter,
                                    [&]
                                    {
                                        party->take_item(fighter, item(8));
                                    });

    const auto given = party->member(fighter).character.inventory().items().back().id;
    const auto live_items = fight.combat().snapshot().held_items;

    check(std::ranges::any_of(live_items,
                              [&](const HeldItemView &held)
                              {
                                  return held.holder == fighter && held.inventory_id == given;
                              }),
          "An item given in the fight is in the recipient's combat inventory on the same turn");

    const auto after = fight.combat().snapshot();
    check(after.actor == before.actor && after.round == before.round &&
              std::ranges::equal(after.combatants, before.combatants, {}, &CombatantView::id,
                                 &CombatantView::id) &&
              view_of(fighter).initiative == hurt.initiative &&
              view_of(fighter).movement_feet == hurt.movement_feet,
          "The turn, its order and its movement go on as they were");

    const auto fighter_state = party->member(fighter).vitals;

    fight.change_member_for_testing(wizard,
                                    [&]
                                    {
                                        auto state = party->checkpoint();
                                        auto &member = state.roster.front();
                                        check(srd5::enable_all_test_spells(party->rule_module(),
                                                                           member.character.sheet(),
                                                                           member.vitals) > 0,
                                              "The wizard has a class spell list");
                                        member.vitals.spells_always_ready = true;
                                        party->restore(std::move(state));
                                    });

    check(party->member(fighter).vitals == fighter_state,
          "A grant to one member leaves the others as they were");

    fight.change_member_for_testing(wizard,
                                    [&]
                                    {
                                        party->award_experience(300, "test:wizard-level", wizard);
                                        party->advance(wizard, party->default_advancement(wizard));
                                    });

    check(party->member(wizard).character.sheet().level == 2 &&
              party->member(wizard).vitals.spells_always_ready,
          "Leveling up in combat preserves the Wizard's existing permanent grant");

    // Mirror Image cannot be cast while its previous effect is active.
    for (const auto spell : {"mirror_image", "see_invisibility"})
    {
        wait_for_turn(fight, wizard);
        const auto cast = offered(fight, spell);
        check(cast && fight.submit(*cast),
              std::string("The Wizard casts from the retained grant: ") + spell);
        check(party->member(wizard).vitals.spells_always_ready,
              "The party keeps the lasting grant as the fight goes on");
        const auto end = offered(fight, "end");
        check(end && fight.submit(*end), "End the Wizard's turn after casting");
    }

    const auto kept = party->checkpoint();

    rejects(
        [&]
        {
            fight.change_member_for_testing(wizard,
                                            [&]
                                            {
                                                party->add_coins(Coin::gold, 5);
                                                throw std::runtime_error("refused");
                                            });
        });

    check(party->in_combat() && party->state().wealth == kept.wealth,
          "A change that is refused leaves the party as it was, in its fight");

    rejects(
        [&]
        {
            party->take_item(fighter, item(8));
        });
}
#endif

// A camp interruption hands the whole party over resting; each conscious
// member wakes up Prone, and no enemy is affected.
void camp_ambush_encounter()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("wizard", "Sleeping mage"));
    party->add_pc(character("fighter", "Sleeping guard"));
    auto observed = std::make_shared<EncounterObservation>();
    CombatDemo fight(std::make_unique<ObservedModule>(observed));
    fight.campaign_party(party);
    auto ambush = encounter_fixture();
    ambush.party_resting = true;
    fight.encounter(ambush, 1234);
    for (const auto &participant : observed->encounter.participants)
    {
        check(participant.resting == (participant.side == Side::party),
              "Every party member, and no enemy, starts the camp ambush resting");
    }
    const auto log = fight.combat().snapshot().log();
    for (const auto *line : {"Sleeping mage wakes up prone.", "Sleeping guard wakes up prone."})
    {
        check(std::count(log.begin(), log.end(), line) == 1,
              "Each interrupted sleeper wakes up Prone, once");
    }
}

// The party's exploration square walled in on every side, in an open arena:
// a band facing a party at distance 0 has only the half of that square ahead
// of the party, which holds 23 monsters (PLACE-1).
CampaignEncounter walled_in_band(std::size_t monsters)
{
    CampaignEncounter encounter;
    encounter.field.geometry = {50, 25, std::vector<Terrain>(50 * 25)};
    encounter.field.tiles.resize(50 * 25, 7);
    encounter.field.walled[2][6] = {true, true, true, true};
    for (std::size_t n = 0; n < monsters; ++n)
    {
        encounter.enemies.push_back(
            {static_cast<EntityId>(1000 + n), "bandit", "Bandit", Side::opposition, {}});
    }
    return encounter;
}

// Ids of the monsters that reached the rules module.
std::vector<EntityId> placed_monsters(const Encounter &encounter)
{
    std::vector<EntityId> ids;
    for (const auto &participant : encounter.participants)
    {
        if (participant.side == Side::opposition)
        {
            ids.push_back(participant.id);
        }
    }
    return ids;
}

// Where the original engine had no room for a monster it left it out of the
// fight (PLACE-1), but a fight never starts without any monster.
void crowded_band_leaves_monsters_out()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    auto observed = std::make_shared<EncounterObservation>();
    {
        CombatDemo fight(std::make_unique<ObservedModule>(observed));
        fight.campaign_party(party);
        fight.encounter(walled_in_band(25), 1234);
        const auto ids = placed_monsters(observed->encounter);
        check(ids.size() == 23 && ids.front() == 1000 && ids.back() == 1022,
              "The first 23 monsters fill their half-square and the last two are left out");
    }
    auto rubble = walled_in_band(3);
    for (int y = 10; y <= 12; ++y)
    {
        for (int x = 16; x <= 30; ++x)
        {
            rubble.field.geometry.terrain[y * 50 + x] = Terrain::obstacle;
        }
    }
    {
        CombatDemo fight(std::make_unique<ObservedModule>(observed));
        fight.campaign_party(party);
        fight.encounter(rubble, 1234);
        check(placed_monsters(observed->encounter) == std::vector<EntityId>{1000},
              "With no room for any monster, the first still fights and the rest are left out");
    }
}

// A wilderness field's trees can close in the open square nearest the arena's
// centre, so the squares reachable from it are fewer than the fighters. The
// original stands everyone on its formation square whatever is reachable
// (PlaceAllCreatures), so the fight still begins with every fighter.
void enclosed_square_does_not_stop_a_fight()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    party->add_pc(character("cleric", "Second"));
    CampaignEncounter encounter;
    encounter.field.geometry = {50, 25, std::vector<Terrain>(50 * 25)};
    encounter.field.tiles.resize(50 * 25, 7);
    for (const Cell tree : {Cell{24, 13}, Cell{26, 13}, Cell{25, 12}, Cell{25, 14}})
    {
        encounter.field.geometry.terrain[tree.y * 50 + tree.x] = Terrain::obstacle;
    }
    encounter.distance = 2;
    encounter.enemies = {{1000, "bandit", "First enemy", Side::opposition, {}},
                         {1001, "bandit", "Second enemy", Side::opposition, {}}};
    auto observed = std::make_shared<EncounterObservation>();
    CombatDemo fight(std::make_unique<ObservedModule>(observed));
    fight.campaign_party(party);
    fight.encounter(encounter, 1234);
    const auto &handed = observed->encounter;
    check(handed.participants.size() == 4,
          "Both members and both monsters fight beside a one-square pocket");
    for (const auto &participant : handed.participants)
    {
        check(handed.battlefield.at(participant.cell) == Terrain::open &&
                  participant.cell != Cell{25, 13},
              "Everyone stands on an open square of the formation, not in the pocket");
    }
}

// The original leaves out a creature it has no room for: an ally too large
// for any free space stays out of the fight, which goes on without it.
void ally_without_room_is_left_out()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    CampaignEncounter encounter;
    // One open row: no two-by-two space anywhere.
    encounter.field.geometry = {4, 2, std::vector<Terrain>(8, Terrain::obstacle)};
    for (int x = 0; x < 4; ++x)
    {
        encounter.field.geometry.terrain[x] = Terrain::open;
    }
    encounter.field.tiles.resize(8, 7);
    encounter.enemies = {{1000, "bandit", "Enemy", Side::opposition, {}}};
    encounter.positions = {{0, 0}, {3, 0}};
    Participant ally{1100, "bandit", "Large ally", Side::party, {}};
    ally.footprint = {2, 2};
    encounter.allies = {ally};
    auto observed = std::make_shared<EncounterObservation>();
    CombatDemo fight(std::make_unique<ObservedModule>(observed));
    fight.campaign_party(party);
    fight.encounter(encounter, 1234);
    const auto &handed = observed->encounter;
    check(handed.participants.size() == 2 && std::ranges::none_of(handed.participants,
                                                                  [](const auto &p)
                                                                  {
                                                                      return p.id == 1100;
                                                                  }),
          "An ally with no room is left out and the fight begins");
}

void allied_campaign_movement()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto mover = party->add_pc(character());
    party->add_pc(character("cleric", "Ally"));
    party->add_pc(character("wizard", "Second ally"));
    CampaignEncounter encounter;
    encounter.field.geometry = {7, 3, std::vector<Terrain>(21, Terrain::obstacle)};
    for (int x = 0; x < 7; ++x)
    {
        encounter.field.geometry.terrain[7 + x] = Terrain::open;
    }
    encounter.enemies = {{1000, "bandit", "Enemy", Side::opposition, {6, 1}}};
    encounter.positions = {{0, 1}, {1, 1}, {2, 1}, {6, 1}};
    std::unique_ptr<CombatDemo> fight;
    for (unsigned seed = 0; seed < 100 && !fight; ++seed)
    {
        auto candidate = std::make_unique<CombatDemo>(module());
        candidate->campaign_party(party);
        candidate->encounter(encounter, seed);
        if (candidate->combat().snapshot().actor == mover)
        {
            fight = std::move(candidate);
        }
    }
    check(bool(fight), "Find an initial turn for a normally created campaign member");
    const auto before = party->member(mover).vitals;
    const auto commands = fight->combat().legal_commands();
    const auto move = std::find_if(commands.begin(), commands.end(),
                                   [](const auto &c)
                                   {
                                       return c.verb == "move" && c.destination == Cell{4, 1};
                                   });
    check(move != commands.end() && fight->submit(*move),
          "Campaign member can move through two created allies");
    check(party->member(mover).vitals == before && party->state().time_minutes == 0 &&
              party->state().subminute_milliseconds == 0,
          "Allied transit preserves campaign vitals/resources and does not end the turn");
    finish(*fight);
    check(!party->in_combat(),
          "Campaign combat with allied transit finishes and unlocks the party");
    const auto saved = encode_campaign(*party, nullptr, "allied-transit");
    auto rules = module();
    auto loaded =
        decode_campaign(saved, *srd5::character_rules(), *rules, "allied-transit", nullptr);
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(std::move(loaded.party));
    check(encode_campaign(restored, nullptr, "allied-transit") == saved,
          "Campaign handoff and reload retain exact post-transit vitals, resources and time");
}

void standalone_checkpoints()
{
    CombatDemo fight(module());
    rejects(
        [&]
        {
            (void)fight.save_combat();
        });
    fight.training(42);
    const auto checkpoint = fight.save_combat();
    rejects(
        [&]
        {
            fight.restore_combat("malformed");
        });
    check(fight.save_combat() == checkpoint, "Failed restore preserves the live combat session");
    CombatDemo restored(module());
    restored.restore_combat(checkpoint);
    const auto command = choose_demo_command(fight.combat());
    check(fight.submit(command) && restored.submit(command),
          "Restored adapter accepts the same command");
    check(fight.save_combat() == restored.save_combat(),
          "Adapter checkpoint resumes deterministically");
}

// A replacement module can create a session whose initial snapshot is invalid.
// Rejection must not strand a party in combat or install the rejected session.
class InvalidInitialSession final : public CombatSession
{
  public:
    Snapshot build_snapshot() const override
    {
        return {};
    }

    std::vector<Command> legal_commands() const override
    {
        return {};
    }

    std::vector<Cell> movement_reach(EntityId) const override
    {
        return {};
    }

    std::vector<MovePreview> move_previews() const override
    {
        return {};
    }

    std::vector<Cell> movement_path(EntityId, Cell) const override
    {
        return {};
    }

    bool submit(const Command &) override
    {
        return false;
    }

    void turn_against_party(const std::vector<EntityId> &) override
    {
    }

    std::string save() const override
    {
        return {};
    }
};

class InvalidInitialModule final : public test::ForwardingModule
{
  public:
    InvalidInitialModule() : ForwardingModule(module())
    {
    }

    std::unique_ptr<CombatSession> create(Encounter, std::uint64_t) const override
    {
        return std::make_unique<InvalidInitialSession>();
    }
};

void combat_ownership()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party->add_pc(character());
    const auto before = party->member(id).vitals;
    CombatDemo invalid(std::make_unique<InvalidInitialModule>());
    invalid.campaign_party(party);
    rejects(
        [&]
        {
            invalid.encounter(bandit_encounter(), 42);
        });
    check(!invalid.has_combat() && !party->in_combat(),
          "Failed handoff releases its lock without installing combat");
    check(party->member(id).vitals == before, "Failed handoff preserves party vitals");
    party->select(PartySlot{0});
    {
        CombatDemo active(module());
        active.campaign_party(party);
        active.encounter(bandit_encounter(), 42);
        check(party->in_combat(), "Successful handoff holds the edit lock");
        const auto checkpoint = active.combat().save();
        rejects(
            [&]
            {
                active.encounter(bandit_encounter(), 42);
            });
        check(party->in_combat() && active.combat().save() == checkpoint,
              "Rejected restart retains active combat and lock");
        {
            CombatDemo contender(module());
            contender.campaign_party(party);
            rejects(
                [&]
                {
                    contender.encounter(bandit_encounter(), 42);
                });
        }
        check(party->in_combat(), "Rejected contender cannot release another session's lock");
    }
    check(!party->in_combat(), "Destroying an unfinished combat releases the edit lock");
    party->select(PartySlot{0});
}

#ifndef PRODUCTION_BUILD
void admin_experience_grants()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto first = party.add_pc(character("fighter", "First"));
    const auto second = party.add_pc(character("fighter", "Second"));
    party.give_experience_for_testing(second, 299);
    check(party.member(first).experience == 0 && party.member(second).experience == 299 &&
              !party.can_advance(second),
          "An exact Admin XP grant below the threshold affects only its recipient");
    party.give_experience_for_testing(second, 1);
    check(party.member(second).experience == 300 && party.can_advance(second) &&
              party.member(second).character.sheet().level == 1,
          "Admin XP follows normal advancement without automatically changing the level");

    rejects(
        [&]
        {
            party.give_experience_for_testing(second, std::numeric_limits<unsigned>::max());
        });

    check(party.member(second).experience == 300, "A rejected Admin XP grant leaves XP intact");
}
#endif

void progression_and_services()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto pc = party.add_pc(character("fighter", "Progress"));
    auto damaged = party.checkpoint();
    damaged.roster[0].vitals.hit_points -= 2;
    party.restore(std::move(damaged));
    const auto starting_hp = party.member(pc).character.sheet().hit_points;
    party.award_experience(300, "quest:slums");
    check(party.member(pc).experience == 300 && party.member(pc).character.sheet().level == 1 &&
              party.can_advance(pc),
          "XP enables manual advancement without changing the level");
    const auto preview = party.preview_advancement(pc, party.default_advancement(pc));
    check(preview.character.sheet().level == 2 &&
              party.member(pc).character.sheet().hit_points == starting_hp,
          "Advancement preview does not mutate the character");
    party.advance(pc, party.default_advancement(pc));
    check(party.member(pc).character.sheet().hit_points > starting_hp &&
              party.profile(pc).hit_points == party.member(pc).character.sheet().hit_points,
          "Level HP applies to combat profile");
    party.award_experience(300, "quest:slums");
    check(party.member(pc).experience == 300, "Repeated reward id does not award XP twice");
    check(party.rest() && party.time_hours() == 8 &&
              party.member(pc).vitals.hit_points == party.member(pc).character.sheet().hit_points,
          "Long rest restores HP and advances campaign time");
    check(!party.rest() && party.time_hours() == 8,
          "Repeated long rest is denied without advancing time");
    party.advance_time(std::chrono::minutes(16 * 60));
    check(party.rest() && party.time_hours() == 32, "Long rest is allowed after the required wait");
    rejects(
        [&]
        {
            party.temple_service(pc, TempleService::cure_light_wounds, 100);
        });
    auto wounded = party.checkpoint();
    wounded.roster[0].vitals = {
        0, false, "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 1 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0",
        "Unconscious"};
    party.restore(std::move(wounded));
    check(!party.rest() && party.time_hours() == 32,
          "Unconscious members cannot start a long rest");
    party.set_wealth({0, 0, 0, 50, 0, 0, 0});
    auto before = party.checkpoint();
    auto temple_before = party.member(pc).vitals;
    rejects(
        [&]
        {
            party.temple_service(pc, TempleService::cure_light_wounds, 100);
        });
    check(party.state().wealth[3] == 50 && party.member(pc).vitals == temple_before,
          "Rejected temple request is atomic");
    check(party.state().random_state == before.random_state,
          "Rejected payment preserves random state");
    party.set_wealth({0, 0, 0, 100, 0, 0, 0});
    party.temple_service(pc, TempleService::cure_light_wounds, 100);
    check(party.member(pc).vitals.hit_points > 0 && party.state().wealth[3] == 0 &&
              party.member(pc).vitals.resources ==
                  "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0",
          "Healing charges once, clears death saves and preserves spent resources");
    const auto checkpoint = party.checkpoint();
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(checkpoint);
    check(restored.member(pc).vitals == party.member(pc).vitals && restored.time_hours() == 32 &&
              restored.state().wealth[3] == 0,
          "Native checkpoint retains recovery, payments and clock");
    restored.award_experience(300, "quest:slums");
    check(restored.member(pc).experience == 300, "Checkpoint retains claimed rewards");
    auto dead = checkpoint;
    dead.roster[0].vitals = {
        0, true, "SRD13 0 0 0 0 0 0 0 0 0 0 0 3 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
    party.restore(dead);
    rejects(
        [&]
        {
            party.temple_service(pc, TempleService::cure_light_wounds, 100);
        });
    check(party.member(pc).vitals.dead, "Cheap healing cannot resurrect");
    party.restore(checkpoint);
    party.remove(pc);
    rejects(
        [&]
        {
            party.temple_service(pc, TempleService::cure_light_wounds, 100);
        });
    check(!party.rest(), "Empty party cannot rest");
    party.rejoin(pc);
    rejects(
        [&]
        {
            party.award_experience(std::numeric_limits<unsigned>::max(), "overflow");
        });
    check(party.member(pc).experience == 300 && party.state().claimed_rewards.size() == 1,
          "Overflow does not partially award XP");
    party.award_experience(600, "next quest");
    check(party.member(pc).experience == 900 && party.member(pc).character.sheet().level == 2 &&
              party.can_advance(pc),
          "Further XP waits for another explicit confirmation");
}

void caster_advancement()
{
    for (const auto *klass : {"wizard", "cleric"})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        auto c = character(klass);
        auto draft = c.creation_data();
        draft.race = "dwarf";
        c = Character(*srd5::character_rules(), draft, {});
        const auto pc = party.add_pc(c);
        auto spent = party.checkpoint();
        const bool wizard = std::string_view(klass) == "wizard";
        spent.roster[0].vitals = {
            c.sheet().hit_points - 2, false,
            wizard ? "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                   : "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
        party.restore(spent);
        party.award_experience(299, "below");
        check(party.member(pc).character.sheet().level == 1, "Below threshold does not advance");
        party.award_experience(1, "threshold");
        party.advance(pc, party.default_advancement(pc));
        const auto &m = party.member(pc);
        const auto growth =
            std::max(1, c.sheet().hit_die / 2 + 1 + c.sheet().modifiers[Ability::constitution]) + 1;
        check(m.character.sheet().hit_points == c.sheet().hit_points + growth &&
                  m.vitals.hit_points == m.character.sheet().hit_points - 2,
              "Dwarven growth preserves HP deficit");
        check(m.vitals.resources ==
                  (wizard ? "SRD13 0 1 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                          // A level-two Cleric gains two Channel Divinity uses.
                          : "SRD13 0 1 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 0 0 0 0 2 0 FX9 1 0 0"),
              "Advancement grants new slot without refilling spent slots");
        check(
            party.rest() &&
                party.member(pc).vitals.resources ==
                    (wizard
                         ? "SRD13 0 3 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                         : "SRD13 0 3 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 0 0 0 0 2 0 FX9 1 0 0"),
            "Level-two long rest restores three slots and safely stands the rested character");
        auto participants = party.participants();
        participants.push_back({1000, "bandit", "Bandit", Side::opposition, {9, 4}});
        auto rules = module();
        auto combat = rules->create({{12, 9, std::vector<Terrain>(108)}, participants}, 42);
        const auto saved = combat->save();
        check(rules->restore(saved)->save() == saved,
              "Advanced profile and resources round-trip through combat checkpoint");
    }
}

void temple_party_purse()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto other = party.add_pc(character()), target = party.add_pc(character("wizard"));
    party.set_wealth({0, 0, 0, 90, 0, 0, 0});
    auto state = party.checkpoint();
    state.roster[1].vitals = {
        0, false, "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 1 1 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"};
    party.restore(state);
    rejects(
        [&]
        {
            party.temple_service(target, TempleService::cure_light_wounds, 100);
        });
    check(party.state().wealth[3] == 90 && party.member(target).vitals == state.roster[1].vitals,
          "Too little party gold charges nothing");
    party.set_wealth({0, 0, 0, 130, 0, 0, 0});
    party.temple_service(target, TempleService::cure_light_wounds, 100);
    check(party.state().wealth[3] == 30 && party.member(target).vitals.hit_points > 0 &&
              party.member(other).vitals == state.roster[0].vitals,
          "The party's gold heals only the requested target");
}

void dynamic_checkpoint()
{
    auto rules = module();
    const auto c = character("wizard");
    const auto profile = rules->character_profile(c.sheet(), {});
    Encounter e{{4, 4, std::vector<Terrain>(16)},
                {{1, "campaign-character", "Mage", Side::party, {0, 0}, profile.data},
                 {2, "bandit", "Bandit", Side::opposition, {3, 3}}}};
    auto session = rules->create(e, 42);
    const auto bytes = session->save();
    auto restored = rules->restore(bytes);
    check(restored->save() == bytes, "Dynamic character profile round-trips exactly");
    const auto command = choose_demo_command(*session);
    check(session->submit(command) && restored->submit(command), "Restored command accepted");
    check(session->save() == restored->save(), "Dynamic checkpoint deterministic continuation");
    for (const auto &choice : srd5::character_rules()->choices(CreationField::character_class))
    {
        const auto pc = character(choice.id);
        const auto p = rules->character_profile(pc.sheet(), {});
        const int expected =
            10 + pc.sheet().modifiers[Ability::dexterity] +
            (choice.id == "monk"        ? pc.sheet().modifiers[Ability::wisdom]
             : choice.id == "barbarian" ? pc.sheet().modifiers[Ability::constitution]
                                        : 0);
        check(p.armor_class == std::max(expected, 10 + pc.sheet().modifiers[Ability::dexterity]) &&
                  p.hit_points == pc.sheet().hit_points,
              "All twelve classes have correct unarmored AC and HP profiles");
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(pc);
        auto participants = party.participants();
        participants[0].cell = {0, 0};
        participants.push_back({1000, "bandit", "Bandit", Side::opposition, {3, 3}});
        auto fight = rules->create({{4, 4, std::vector<Terrain>(16)}, participants}, 42);
        const auto snapshot = fight->snapshot();
        check(std::any_of(snapshot.combatants.begin(), snapshot.combatants.end(),
                          [&](const auto &actor)
                          {
                              return actor.id == id && actor.hit_points == pc.sheet().hit_points;
                          }),
              "Every created class enters campaign combat with its derived HP");
        check(rules->restore(fight->save())->save() == fight->save(),
              "Every class combat checkpoint restores");
    }
    e.participants[0].state = VitalState{99999, false, {}};
    rejects(
        [&]
        {
            (void)rules->create(e, 42);
        });
    e.participants[0].state = VitalState{
        1, false, "SRD13 0 99 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
    rejects(
        [&]
        {
            (void)rules->create(e, 42);
        });
}

// Party combat looks that cannot be loaded name their files, and each member
// then shows the original icon it was saved with.
void unloadable_combat_looks()
{
    const auto folder = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art";
    const auto options = folder / "combat-weapon-options.tsv";
    const auto shipped = por::load_combat_looks(folder / "combat-body-looks.tsv", options);
    check(shipped.looks && shipped.problem.empty(), "The shipped combat looks load");
    const auto missing = por::load_combat_looks(folder / "no-such-looks.tsv", options);
    check(!missing.looks && missing.problem.find("no-such-looks.tsv") != std::string::npos,
          "Missing combat looks are named");
    const opengold::test::TemporaryDirectory scratch("opengold-broken-looks");
    const auto broken = scratch.path() / "broken-looks.tsv";
    std::ofstream(broken) << "not\ta\tcatalog\n";
    const auto unreadable = por::load_combat_looks(folder / "combat-body-looks.tsv", broken);
    check(!unreadable.looks && unreadable.problem.find(broken.string()) != std::string::npos,
          "Combat looks that cannot be read are named");
    const auto directory =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (directory.empty())
    {
        return;
    }
    const auto art = por::CharacterArt::load(directory);
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(character());
    const auto &member = party.member(id);
    const auto original = por::party_combat_icons(member, art, nullptr);
    const auto appearance = member.character.appearance();
    check(original.ready.rgba == art.icon(appearance, por::IconPose::ready).rgba &&
              original.action.rgba == art.icon(appearance, por::IconPose::action).rgba &&
              original.missing_combination.empty(),
          "Without combat looks a member shows the original icon it was saved with");
    const auto looked = por::party_combat_icons(member, art, &*shipped.looks);
    check(looked.ready.rgba == por::resolve_combat_appearance(member, *shipped.looks)
                                   .icon(art, por::IconPose::ready)
                                   .rgba,
          "With combat looks a member shows the look its gear selects");
}

void combat_demo_fixture()
{
    const auto directory =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (directory.empty())
    {
        return;
    }
    auto characters = srd5::character_rules();
    auto scene = make_combat_demo(module(), *characters, directory);
    {
        // Play-testing: chosen classes in their kits at a chosen level.
        const std::vector<std::string> classes{"druid", "warlock", "druid"};
        const auto custom =
            make_combat_demo(module(), *characters, directory, {.classes = classes, .level = 4});
        const auto &roster = custom.party->state().roster;
        check(roster.size() == 3 &&
                  custom.encounter.positions.size() == 3 + custom.encounter.enemies.size() &&
                  std::all_of(roster.begin(), roster.end(),
                              [](const auto &m)
                              {
                                  return m.character.sheet().level == 4 && !m.equipped.empty();
                              }) &&
                  roster[0].character.creation_data().name !=
                      roster[2].character.creation_data().name,
              "A play-test party has the chosen classes, kits and level, two Druids distinct");
    }
    // Everyone in the pool can level up on the default choices. A Chthonic Tiefling
    // Wizard's False Life, in its book since level 2, is always prepared from 3, and
    // no longer counts as a choice, whether or not it was prepared before.
    for (const auto prepare_false_life : {false, true})
    {
        const auto pool = character_pool(*characters, por::CharacterArt::load(directory));
        for (const auto &member : pool)
        {
            auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
            const auto id = party->add_pc(member);
            party->award_experience(party->rule_module().experience_for_level(5), "test");
            while (party->can_advance(id))
            {
                auto choice = party->default_advancement(id);
                const bool learned =
                    choice.spell_learning &&
                    std::ranges::any_of(*choice.spell_learning,
                                        [](const auto &group)
                                        {
                                            return std::ranges::find(group.second, "false_life") !=
                                                   group.second.end();
                                        });
                const auto &sheet = party->member(id).character.sheet();
                if (prepare_false_life && learned && sheet.level == 1 && sheet.race == "Tiefling" &&
                    !choice.spells.empty())
                {
                    choice.spells.back() = "false_life";
                }
                party->advance(id, choice);
            }
            const auto &sheet = party->member(id).character.sheet();
            check(sheet.level == 5, sheet.name + " levels up on the default choices");
        }
    }
    // A character draws the carried bow it shoots, and strikes without the shield
    // it took off for it, each by the game's own equipment drawing.
    {
        const auto looks = por::CombatBodyCatalog::load(
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art/combat-body-looks.tsv",
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art/combat-weapon-options.tsv");
        const auto pool = character_pool(*characters, por::CharacterArt::load(directory));
        const auto fighter =
            std::ranges::find_if(pool,
                                 [](const auto &candidate)
                                 {
                                     return candidate.creation_data().character_class == "fighter";
                                 });
        check(fighter != pool.end(), "The pool has a Fighter");
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party->add_pc(*fighter);
        outfit_pool_member(*party, id);
        const auto &member = party->member(id);
        const auto worn = por::resolve_combat_appearance(member, looks);
        const auto bare = por::resolve_wielded_appearance(member, looks, {}, true);
        std::string sword_key, bow_key;
        for (const auto &item : member.character.inventory().items())
        {
            if (item.definition_id.find("bow") != std::string::npos)
            {
                bow_key = item.definition_id;
            }
            else if (item.definition_id.find("sword") != std::string::npos)
            {
                sword_key = item.definition_id;
            }
        }
        check(!sword_key.empty() && !bow_key.empty(), "The Fighter has a sword and a bow");
        const auto sword = por::resolve_wielded_appearance(member, looks, sword_key, true);
        const auto sword_alone = por::resolve_wielded_appearance(member, looks, sword_key, false);
        check(sword.selection.body == worn.selection.body,
              "In its hand at the start of a fight, the sword looks as it does on the sheet");
        check(worn.selection.label.find("Shield") != std::string::npos &&
                  sword_alone.selection.matched &&
                  sword_alone.selection.label.find("Shield") == std::string::npos,
              "A Fighter's sword shows with its shield, then alone: " + worn.selection.label);
        check(bare.selection.body != worn.selection.body,
              "With the sword out of its hand, the sword is not drawn");
        const auto drawn = por::resolve_wielded_appearance(member, looks, bow_key, false);
        check(drawn.selection.matched && drawn.selection.body != worn.selection.body,
              "A Fighter draws its carried bow with its own body");
        check(por::resolve_wielded_appearance(member, looks, "no_such_item", true).selection.body ==
                  bare.selection.body,
              "A weapon it does not carry is not drawn");
    }
    // The demo's kobolds fight as a campaign's do: a short sword and no thrown
    // daggers from the stat block, which their art would not show.
    {
        const auto monsters = std::make_shared<const por::MonsterBundle>(por::load_monster_bundle(
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/monsters",
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "asset-pack/monsters",
            test::png_size_only));
        const auto armed =
            make_combat_demo(module(), *characters, directory, {.monsters = monsters});
        check(!armed.encounter.enemies.empty(), "The demo has its kobolds");
        for (const auto &enemy : armed.encounter.enemies)
        {
            const bool leader = enemy.definition == "slums-kobold-leader";
            check(enemy.melee_weapon == "shortsword", "A kobold swings the short sword it holds");
            check(enemy.ranged_weapon ==
                      (leader ? std::string("shortbow") : std::string(rules::no_ranged_weapon)),
                  "Only the kobold leader carries a bow");
            check(enemy.holds_shield == leader, "Only the kobold leader holds a shield");
        }
    }
    auto mapped =
        make_combat_demo(module(), *characters, directory,
                         {.body_catalog_file = std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                               "data/art/combat-body-looks.tsv"});
    const auto character_art = por::CharacterArt::load(directory);
    const auto looks = por::CombatBodyCatalog::load(
        std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art/combat-body-looks.tsv",
        std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/art/combat-weapon-options.tsv");
    for (std::size_t i = 0; i < mapped.encounter.art.size(); ++i)
    {
        const auto &image = mapped.encounter.art[i];
        if (i < 6)
        {
            const auto resolved =
                por::resolve_combat_appearance(mapped.party->member(image.entity), looks);
            check(image.image.rgba == resolved.icon(character_art, por::IconPose::ready).rgba &&
                      image.action &&
                      image.action->rgba ==
                          resolved.icon(character_art, por::IconPose::action).rgba,
                  "Showcase uses the shared equipment appearance in both poses");
        }
        else
        {
            check(image.image.rgba == scene.encounter.art[i].image.rgba && image.action &&
                      scene.encounter.art[i].action &&
                      image.action->rgba == scene.encounter.art[i].action->rgba,
                  "Equipment mapping never changes encounter creature artwork");
        }
    }
    const auto heroes = scene.party->participants();
    check(heroes.size() == 6 && scene.encounter.enemies.size() == 13 &&
              scene.encounter.art.size() == 19 && scene.encounter.positions.size() == 19,
          "Showcase contains six visible heroes, twelve Kobolds and one leader");
    std::set<std::string> classes;
    unsigned goliaths = 0;
    for (std::size_t i = 0; i < 6; ++i)
    {
        const auto &hero = scene.party->member(heroes[i].id);
        classes.insert(hero.character.creation_data().character_class);
        goliaths += hero.character.creation_data().race == "goliath";
        check(hero.character.sheet().level == 1 && hero.equipped.size() == 2,
              "Every showcase hero is level one and has a weapon and armor equipped");
        const auto &inventory = hero.character.inventory();
        const auto weapon = inventory.find(hero.equipped[0]),
                   armor = inventory.find(hero.equipped[1]);
        check(weapon && armor &&
                  (armor->get().definition_id == "chain_mail" ||
                   armor->get().definition_id == "leather") &&
                  (weapon->get().definition_id == "longsword" ||
                   weapon->get().definition_id == "mace" ||
                   weapon->get().definition_id == "dagger" ||
                   weapon->get().definition_id == "quarterstaff"),
              "Equipped items are a weapon and armor");
        const auto profile = scene.party->profile(hero.id);
        check(!profile.strength_dexterity_disadvantage, "Showcase armor is class trained");
    }
    check(classes.size() == 6 && goliaths >= 1, "Showcase has six distinct classes and a Goliath");
    std::set<Cell> kobolds;
    unsigned leaders = 0;
    for (std::size_t i = 0; i < scene.encounter.enemies.size(); ++i)
    {
        const auto &actor = scene.encounter.enemies[i];
        const bool leader = actor.definition == "slums-kobold-leader";
        check((leader || actor.definition == "slums-kobold") && actor.side == Side::opposition,
              "Surrounding enemies use Kobold rules");
        leaders += leader;
        kobolds.insert(scene.encounter.positions[i + 6]);
    }
    check(leaders == 1 && kobolds.contains({6, 4}), "One leader occupies the top of the ring");
    const auto leader_index =
        std::find_if(scene.encounter.enemies.begin(), scene.encounter.enemies.end(),
                     [](const auto &actor)
                     {
                         return actor.definition == "slums-kobold-leader";
                     }) -
        scene.encounter.enemies.begin();
    check(scene.encounter.art[6 + leader_index].image.rgba != scene.encounter.art[6].image.rgba,
          "Leader uses its own original combat icon");
    const auto catalog = por::CreatureCatalog::load(directory);
    const auto normal = catalog.find({2, 0}), chief = catalog.find({2, 1}),
               sword_chief = catalog.find({2, 11});
    check(normal && chief && sword_chief, "Original Slums Kobold records exist");
    const auto has_gear = [](const auto &creature, std::string_view name)
    {
        return std::any_of(creature.equipment.begin(), creature.equipment.end(),
                           [&](const auto &item)
                           {
                               return item.label() == name;
                           });
    };
    check(!has_gear(normal->get(), "Short Bow") && has_gear(chief->get(), "Short Bow") &&
              has_gear(chief->get(), "Arrow") && !has_gear(sword_chief->get(), "Short Bow"),
          "Only original Kobold leader record 1 carries a bow and arrows");
    for (const auto &cell : std::array<Cell, 5>{{{9, 4}, {9, 7}, {7, 8}, {4, 8}, {4, 5}}})
    {
        check(!kobolds.contains(cell), "Removed Kobolds leave six openings in the ring");
    }
    CombatDemo fight(module());
    fight.campaign_party(scene.party);
    auto invalid = scene.encounter;
    invalid.positions.pop_back();
    rejects(
        [&]
        {
            fight.encounter(invalid, 42);
        });
    check(!scene.party->in_combat(), "Invalid authored formation does not lock the party");
    const auto expected_positions = scene.encounter.positions;
    fight.encounter(std::move(scene.encounter), 42);
    check(fight.has_combat() && fight.combat().snapshot().combatants.size() == 19,
          "Game campaign encounter handoff starts the complete Kobold fight");
    for (std::size_t i = 0; i < expected_positions.size(); ++i)
    {
        const auto id = i < 6 ? heroes[i].id : static_cast<EntityId>(1000 + i - 6);
        const auto &actors = fight.combat().snapshot().combatants;
        const auto actor = std::find_if(actors.begin(), actors.end(),
                                        [&](const auto &value)
                                        {
                                            return value.id == id;
                                        });
        check(actor != actors.end() && actor->cell == expected_positions[i],
              "Game combat preserves the surrounded formation");
    }
}

using Bytes = std::vector<std::uint8_t>;

std::shared_ptr<const por::EclProgram> program(Bytes body)
{
    Bytes bytes{0, 0};
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    bytes.insert(bytes.end(), body.begin(), body.end());
    return std::make_shared<const por::EclProgram>(
        por::EclProgram::decode(bytes, "party integration"));
}

void settle(por::RolfTourSession &town)
{
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase != por::TourPhase::faulted, "Town script fault");
}

// A script's PICTURE of an animated record animates, not only its first frame; a
// still record does not.
void scripted_picture_animates()
{
    const auto animates = [](std::uint8_t record)
    {
        auto gate = program({32, 0, 20, 0});
        auto scene = program({58,   33,   0,  20, 0,      2,  0, 255, 9, 0,    255,  1,
                              0xE1, 0x6D, 14, 0,  record, 15, 0, 1,   1, 0x19, 0x6c, 0});
        auto resources = std::make_shared<por::PhlanResources>();
        resources->map = por::GeoMap{};
        resources->programs[0] = gate;
        resources->programs[20] = scene;
        auto district = std::make_shared<por::PhlanResources>();
        district->map = por::GeoMap{};
        district->animations[4] = {{17, {}}, {15, {}}};
        district->animations[5] = {{0, {}}};
        district->script = 20;
        district->bank = 2;
        resources->districts[20] = district;
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        (void)party->add_pc(character("fighter"));
        por::RolfTourSession town({}, gate, {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle(town);
        (void)town.observe_view();
        check(town.explore(por::ExplorationCommand::look), "The gate starts the script");
        settle(town);
        check(town.picture().has_value(), "The script shows its picture");
        return town.scene_animation() != nullptr;
    };
    check(animates(4), "A scripted picture with several frames animates");
    check(!animates(5), "A scripted picture with one frame stays still");
}

void monster_picture_before_combat()
{
    // SETUP MONSTER selects sprite 4 and picture 4; after COMBAT is requested the
    // picture must hold combat back until the player dismisses it.
    auto gate = program({32, 0, 20, 0});
    auto encounter =
        program({58, 33, 0, 20, 0, 2, 0, 255, 12, 0, 4, 0, 0, 0, 4, 11, 0, 4, 0, 1, 0, 4, 36, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = gate;
    resources->programs[20] = encounter;
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->encounter_creatures[4].stored.name = "Test orc";
    district->encounter_creatures[4].stored.hostile = 1; // the monsters' side, as records have
    district->conversions[4] = {"slums-orc", 100, 75};
    district->combat_archive = {9, 0, 4, 0, 0, 0, 0, 25, 0, 26, 0, 24};
    district->combat_archive.resize(37, 0);
    district->combat_archive[12] = 1;
    district->combat_archive[14] = 2;
    district->combat_archive[20] = 1;
    // One uncompressed DAX record holding three 8x1 approach-sprite frames.
    district->sprite_archive = {9, 0, 4, 0, 0, 0, 0, 76, 0, 77, 0, 75, 3};
    for (int frame = 0; frame < 3; ++frame)
    {
        Bytes header(21, 0);
        header[4] = 1;
        header[6] = 1;
        district->sprite_archive.insert(district->sprite_archive.end(), header.begin(),
                                        header.end());
        district->sprite_archive.insert(district->sprite_archive.end(), 4, 0x11);
    }
    district->animations[4] = {{17, {}}, {15, {}}};
    district->script = 20; // the Slums script loads it
    district->bank = 2;
    resources->districts[20] = district;
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter"));
    por::RolfTourSession town({}, gate, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    (void)town.observe_view();
    check(town.explore(por::ExplorationCommand::look), "Synthetic gate starts the encounter");
    settle(town);
    check(town.snapshot().phase == por::TourPhase::combat && !town.pending_encounter(),
          "Combat waits while the monster close-up shows");
    check(town.monster_picture() && town.monster_picture()->size() == 2 &&
              (*town.monster_picture())[0].delay == 17,
          "The close-up is SETUP MONSTER's PIC record");
    check(town.scene_animation() == town.monster_picture(),
          "The close-up already playing beside the party is the one before the fight");
    check(town.start_encounter() && town.pending_encounter() && !town.monster_picture(),
          "A key press dismisses the close-up and releases combat");
    check(!town.start_encounter(), "The close-up is dismissed only once");
}

// A weak party's roaming group can have no members: the script loads no one and
// its COMBAT passes without a fault.
void encounter_with_nobody()
{
    auto gate = program({32, 0, 20, 0});
    auto encounter =
        program({58, 33, 0, 20, 0, 2, 0, 255, 9, 0, 3, 1, 0x19, 0x6c, 11, 0, 0, 0, 0, 0, 0, 36, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = gate;
    resources->programs[20] = encounter;
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->script = 20;
    district->bank = 2;
    resources->districts[20] = district;
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter"));
    por::RolfTourSession town({}, gate, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    (void)town.observe_view();
    check(town.explore(por::ExplorationCommand::look), "The event starts");
    settle(town);
    check(!town.pending_encounter().has_value() && town.script_diagnostics().empty(),
          "An encounter with no monsters is no fight and no fault");
}

// Fights of a campaign do not share their dice, though the game gives each the
// same seed: they differ by the count of fights and by the party's dice. The
// same save repeats them; a reload above Easy changes the party's dice.
void each_fight_rolls_its_own_dice()
{
    auto gate = program({32, 0, 20, 0});
    auto encounter =
        program({58, 33, 0, 20, 0, 2, 0, 255, 9, 0, 3, 1, 0x19, 0x6c, 11, 0, 4, 0, 1, 0, 4, 36, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = gate;
    resources->programs[20] = encounter;
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->encounter_creatures[4].stored.name = "Test orc";
    district->encounter_creatures[4].stored.hostile = 1;
    district->conversions[4] = {"slums-orc", 100, 75};
    district->combat_archive = {9, 0, 4, 0, 0, 0, 0, 25, 0, 26, 0, 24};
    district->combat_archive.resize(37, 0);
    district->combat_archive[12] = 1;
    district->combat_archive[14] = 2;
    district->combat_archive[20] = 1;
    district->script = 20;
    district->bank = 2;
    resources->districts[20] = district;
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter"));
    por::RolfTourSession town({}, gate, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    (void)town.observe_view();
    check(town.explore(por::ExplorationCommand::look), "The event starts");
    settle(town);
    check(town.pending_encounter().has_value(), "The fight is ready");
    const auto fight_log = [&](std::uint64_t fights_so_far)
    {
        auto state = party->checkpoint();
        state.next_combat_scope = fights_so_far;
        party->restore(std::move(state));
        CombatDemo combat(module());
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), 42);
        for (unsigned n = 0;
             n < 40 && combat.combat().snapshot().outcome == rules::Outcome::ongoing; ++n)
        {
            check(combat.submit(choose_demo_command(combat.combat(), Searching::everyone)),
                  "Combat accepts the command");
        }
        return combat.combat().snapshot().log();
    };
    const auto before = party->checkpoint();
    const auto first = fight_log(1);
    party->restore(before);
    const auto again = fight_log(1);
    party->restore(before);
    const auto second = fight_log(2);
    party->restore(before);
    check(first == again, "A reload's fight repeats its dice");
    check(first != second, "The next fight rolls different dice");
    auto reseeded = before;
    reseeded.random_state.value += 12345;
    party->restore(reseeded);
    check(fight_log(1) != first, "New party dice give the fight new rolls");
    party->restore(before);
}

void rejected_combat_handoff()
{
    // Enter a synthetic Slums district, change HP, then request one actual orc.
    // A rejected handoff must restore the entire event, not fabricate a victory.
    auto gate = program({32, 0, 20, 0});
    auto encounter =
        program({58, 33, 0, 20, 0, 2, 0, 255, 9, 0, 3, 1, 0x19, 0x6c, 11, 0, 4, 0, 1, 0, 4, 36, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = gate;
    resources->programs[20] = encounter;
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->encounter_creatures[4].stored.name = "Test orc";
    district->encounter_creatures[4].stored.hostile = 1; // the monsters' side, as records have
    district->conversions[4] = {"slums-orc", 100, 75};
    // One literal DAX record with an authored 16x1 combat icon, no original data.
    district->combat_archive = {9, 0, 4, 0, 0, 0, 0, 25, 0, 26, 0, 24};
    district->combat_archive.resize(37, 0);
    district->combat_archive[12] = 1;
    district->combat_archive[14] = 2;
    district->combat_archive[20] = 1;
    district->script = 20; // the Slums script loads it
    district->bank = 2;
    resources->districts[20] = district;
    for (const auto *klass : {"rogue", "fighter"})
    {
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party->add_pc(character(klass));
        const auto before = party->checkpoint();
        por::RolfTourSession town({}, gate, {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle(town);
        (void)town.observe_view();
        const auto known_before = town.snapshot().seen;
        check(!town.reject_combat("Stale rejection"),
              "No combat rejection outside a pending handoff");
        check(town.explore(por::ExplorationCommand::look),
              "Synthetic gate starts an encounter event");
        settle(town);
        check(town.pending_encounter().has_value() &&
                  town.snapshot().phase == por::TourPhase::combat,
              "Script reaches the actual campaign combat boundary");
        check(party->member(id).vitals.hit_points == 3, "Event applies its pre-combat HP change");
        (void)town.observe_view();
        {
            CombatDemo combat(module());
            combat.campaign_party(party);
            combat.encounter(*town.pending_encounter(), 42);
            check(party->in_combat() && combat.has_combat(),
                  "Every supported class reaches campaign combat");
            check(!town.reject_combat("Cannot cancel active combat"),
                  "Rejection cannot bypass an active combat owner");
        }
        check(town.reject_combat("Combat initialization failed"),
              "Failed handoff rolls back its event");
        check(!town.pending_encounter() && !party->in_combat(),
              "Rollback clears the encounter and edit lock");
        check(party->member(id).vitals == before.roster[0].vitals &&
                  party->state().claimed_rewards == before.claimed_rewards,
              "Rollback restores party HP and resources without rewards");
        check(town.snapshot().area_id == 0 && town.script_variable(por::ecl_character_hit_points) ==
                                                  before.roster[0].vitals.hit_points,
              "Rollback restores the map and original script state");
        check(town.snapshot().seen == known_before,
              "Failed district event restores exploration knowledge atomically");
        check(town.snapshot().dialogue.find("Combat initialization failed") != std::string::npos,
              "The actual failure remains visible in the exploration notice");
        check(!town.reject_combat("Duplicate"), "Rejection is applied once");
        check(town.choose(town.snapshot().continue_ticket, 0) && town.can_leave(),
              "Acknowledging the notice restores navigation");
        check(town.explore(por::ExplorationCommand::turn_right),
              "Exploration accepts commands after the failed encounter");
    }
}

// A synthetic district whose gate starts one encounter with `orcs` Test orcs.
std::shared_ptr<por::PhlanResources> orc_encounter_resources(std::uint8_t orcs = 1)
{
    auto gate = program({32, 0, 20, 0});
    auto encounter = program({58, 33, 0, 20, 0, 2, 0, 255, 11, 0, 4, 0, orcs, 0, 4, 36, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = gate;
    resources->programs[20] = encounter;
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->encounter_creatures[4].stored.name = "Test orc";
    district->encounter_creatures[4].stored.hostile = 1; // the monsters' side, as records have
    district->conversions[4] = {"slums-orc", 100, 75};
    district->combat_archive = {9, 0, 4, 0, 0, 0, 0, 25, 0, 26, 0, 24};
    district->combat_archive.resize(37, 0);
    district->combat_archive[12] = 1;
    district->combat_archive[14] = 2;
    district->combat_archive[20] = 1;
    district->script = 20; // the Slums script loads it
    district->bank = 2;
    resources->districts[20] = district;
    return resources;
}

// Walks the synthetic gate into its encounter and returns the fight's opening
// snapshot.
Snapshot start_orc_encounter(por::RolfTourSession &town,
                             const std::shared_ptr<CampaignParty> &party)
{
    town.campaign_party(party);
    settle(town);
    check(town.explore(por::ExplorationCommand::look), "Synthetic gate starts the encounter");
    settle(town);
    check(town.pending_encounter().has_value(), "The encounter reaches combat");
    CombatDemo combat(module());
    combat.campaign_party(party);
    combat.encounter(*town.pending_encounter(), 42);
    return combat.combat().snapshot();
}

// A member who died in an earlier fight sits out the next one. Winning it must
// still return the party to exploration with its rewards.
void victory_beside_dead_member()
{
    const auto resources = orc_encounter_resources();
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter"));
    const auto fallen = party->add_pc(character("fighter", "Bo"));
    auto state = party->checkpoint();
    state.roster[1].vitals.hit_points = 0;
    state.roster[1].vitals.dead = true;
    party->restore(std::move(state));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    auto result = start_orc_encounter(town, party);
    check(std::none_of(result.combatants.begin(), result.combatants.end(),
                       [&](const auto &unit)
                       {
                           return unit.id == fallen;
                       }),
          "The dead member does not fight");
    result.outcome = Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == Side::opposition)
        {
            unit.hit_points = 0;
        }
    }
    check(town.resolve_combat(result) && town.snapshot().phase != por::TourPhase::combat,
          "The victory resolves although a dead member sat it out");
}

// The original's Attack Ally: once a member attacks its own side, the
// party's companion fights for the monsters and leaves the party after the
// fight, and the script hears that an ally was attacked (0x6E33).
void attack_ally_turns_companions()
{
    const auto resources = orc_encounter_resources();
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto leader = party->add_pc(character("fighter"));
    const auto companion = party->recruit("por:MON3CHA:99", character("fighter", "Gil"));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    (void)start_orc_encounter(town, party);
    auto result = [&]
    {
        CombatDemo combat(module());
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), 42);
        combat.attack_allies(leader);
        return combat.combat().snapshot();
    }();
    const auto side_of = [&](EntityId id)
    {
        return std::ranges::find(result.combatants, id, &rules::CombatantView::id)->side;
    };
    check(result.allies_attacked && side_of(companion) == Side::opposition &&
              side_of(leader) == Side::party,
          "Attacking an ally turns the companion against the party");
    result.outcome = Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == Side::opposition)
        {
            unit.hit_points = 0;
        }
    }
    check(town.resolve_combat(result), "The fight against the turned companion resolves");
    settle(town);
    const auto &slots = party->state().slots;
    check(std::ranges::find(slots, companion) == slots.end() &&
              std::ranges::find(slots, leader) != slots.end() &&
              town.script_variable(por::EclAddress{0x6E33}) == 1,
          "The companion leaves the party and the script hears an ally was attacked");
}

// When every monster runs off the field the party wins, but nothing is left to
// pay experience or treasure. The fight must still end, once.
void victory_when_every_monster_fled()
{
    const auto resources = orc_encounter_resources();
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter"));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    auto result = start_orc_encounter(town, party);
    const auto before = party->checkpoint();
    result.outcome = Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == Side::opposition)
        {
            unit.fled = true;
        }
    }
    check(town.resolve_combat(result) && town.snapshot().phase != por::TourPhase::combat,
          "A victory over monsters that all fled ends the fight");
    check(party->state().claimed_rewards == before.claimed_rewards &&
              party->state().roster[0].experience == before.roster[0].experience,
          "Monsters that all got away are worth no experience or treasure");
}

// A monster the original engine had no room for was left out of the fight
// (PLACE-1): the result does not name it, and it is worth neither experience
// nor treasure.
void victory_with_a_monster_left_out()
{
    const auto resources = orc_encounter_resources(2);
    // Weak enough that the session's fit keeps both for a party of two.
    auto district = std::make_shared<por::PhlanResources>(*resources->districts.at(20));
    district->conversions[4].fit_xp = 10;
    resources->districts[20] = district;
    const auto experience_won = [&](bool leave_one_out)
    {
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        (void)party->add_pc(character("fighter"));
        (void)party->add_pc(character("fighter", "Bo"));
        por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
        auto result = start_orc_encounter(town, party);
        check(std::count_if(result.combatants.begin(), result.combatants.end(),
                            [](const auto &unit)
                            {
                                return unit.side == Side::opposition;
                            }) == 2,
              "Both orcs are staged for the fight");
        if (leave_one_out)
        {
            std::erase_if(result.combatants,
                          [](const auto &unit)
                          {
                              return unit.id == 1001;
                          });
        }
        result.outcome = Outcome::victory;
        for (auto &unit : result.combatants)
        {
            if (unit.side == Side::opposition)
            {
                unit.hit_points = 0;
            }
        }
        check(town.resolve_combat(result) && town.snapshot().phase != por::TourPhase::combat,
              "The victory resolves whether or not every monster fought");
        return party->state().roster[0].experience;
    };
    const auto both = experience_won(false), one = experience_won(true);
    check(one > 0 && one < both, "A monster left out of the fight is worth no experience");
}

// On Hard and above a monster brings its potions, wands and scrolls into the
// fight, and what it uses is gone from the loot (DIFF-1).
void monsters_bring_their_gear()
{
    const auto resources = orc_encounter_resources();
    auto district = std::make_shared<por::PhlanResources>(*resources->districts.at(20));
    por::Equipment wand, potion;
    wand.stored.type = 79;
    wand.stored.effect_codes = {5, 88, 0}; // five charges of Magic Missiles
    potion.stored.type = 71;
    potion.stored.effect_codes = {1, 85, 0}; // one Potion of Healing
    district->encounter_creatures[4].equipment = {wand, potion};
    resources->districts[20] = district;
    const auto encounter = [&](Difficulty difficulty, por::RolfTourSession &town,
                               const std::shared_ptr<CampaignParty> &party)
    {
        town.difficulty(difficulty);
        town.campaign_party(party);
        settle(town);
        check(town.explore(por::ExplorationCommand::look), "Synthetic gate starts the encounter");
        settle(town);
        return town.pending_encounter().value().enemies.front().inventory;
    };
    {
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        (void)party->add_pc(character("fighter"));
        por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
        check(encounter(Difficulty::normal, town, party).empty(),
              "On Normal a monster brings no gear into the fight");
    }
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party->add_pc(character("fighter"));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    const auto gear = encounter(Difficulty::hard, town, party);
    check(gear.size() == 2 && gear[0].definition == "wand:magic_missiles" &&
              gear[0].quantity == 5 && gear[1].definition == "potion_of_healing",
          "On Hard the orc brings its wand and potion");
    auto result = [&]
    {
        CombatDemo combat(module());
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), 42);
        return combat.combat().snapshot();
    }();
    result.outcome = Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == Side::opposition)
        {
            unit.hit_points = 0;
            unit.item_uses_left = {{gear[0].inventory_id, 2}, {gear[1].inventory_id, 0}};
        }
    }
    check(town.resolve_combat(result) && town.snapshot().phase == por::TourPhase::treasure &&
              town.treasure_pile().size() == 1,
          "The victory leaves one item in the treasure, not the drunk potion");
    check(party->selected() == id && town.take_treasure(town.snapshot().continue_ticket, 0) &&
              town.leave_treasure(town.snapshot().continue_ticket),
          "The member takes the wand and the party leaves the treasure");
    const auto items = party->member(id).character.inventory().items();
    check(items.size() == 1 && items[0].definition_id == "wand:magic_missiles" &&
              items[0].quantity == 2,
          "The wand taken from the treasure holds the two charges left");
}

// A member charmed onto the monsters' side keeps its own gear when the
// fight is won: only the monsters' used gear leaves the loot.
void a_charmed_member_keeps_its_gear()
{
    const auto resources = orc_encounter_resources();
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto fighter = party->add_pc(character("fighter"));
    const auto charmed = party->add_pc(character("fighter"));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    check(town.explore(por::ExplorationCommand::look), "Synthetic gate starts the encounter");
    settle(town);
    auto result = [&]
    {
        CombatDemo combat(module());
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), 42);
        return combat.combat().snapshot();
    }();
    result.outcome = Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == Side::opposition)
        {
            unit.hit_points = 0;
        }
        if (unit.id == charmed)
        {
            unit.side = Side::opposition;
            unit.item_uses_left = {{1, 1}};
        }
    }
    check(std::ranges::count(result.combatants, Side::opposition, &rules::CombatantView::side) >
              std::ranges::count_if(result.combatants,
                                    [](const rules::CombatantView &unit)
                                    {
                                        return unit.id >= 1000;
                                    }),
          "The charmed member fights for the monsters");
    check(town.resolve_combat(result) && town.snapshot().diagnostic.empty() &&
              town.snapshot().phase != por::TourPhase::faulted &&
              party->member(fighter).experience > 0,
          "The fight a charmed member with a charged item ends pays the victory: " +
              town.snapshot().dialogue + town.snapshot().diagnostic);
}

// Resolving a fight loses members and claims rewards before the original
// script hears the result. Whichever step fails, the party ends either fully
// rewarded or exactly as it was before the event (Effective C++ Item 29).
void failed_combat_result_rolls_back()
{
    const auto resources = orc_encounter_resources();
    for (long failing = 0;; ++failing)
    {
        check(failing < 100000, "Resolving the fight eventually completes");
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        const auto fighter = party->add_pc(character("fighter"));
        const auto before_event = encode_campaign(*party, nullptr, "rollback");
        por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
        auto result = start_orc_encounter(town, party);
        result.outcome = Outcome::victory;
        for (auto &unit : result.combatants)
        {
            if (unit.side == Side::opposition)
            {
                unit.hit_points = 0;
            }
        }
        const auto before_result = encode_campaign(*party, nullptr, "rollback");
        bool failed = false;
        bool escaped = false;
        {
            const test::FailingAllocation failure(failing, test::FailureSpan::one);
            try
            {
                (void)town.resolve_combat(result);
            }
            catch (const std::bad_alloc &)
            {
                escaped = true;
            }
            failed = failure.failed();
        }
        if (!failed)
        {
            check(party->member(fighter).experience > 0 &&
                      town.snapshot().phase != por::TourPhase::combat,
                  "Without a failure the victory is paid and the fight ends");
            return;
        }
        const auto after = encode_campaign(*party, nullptr, "rollback");
        if (escaped)
        {
            check(after == before_result, "A failure that escapes leaves the party untouched");
        }
        else if (!town.script_diagnostics().empty())
        {
            check(after == before_event,
                  "A failed result rolls the party back to the event's start");
        }
        else
        {
            check(party->member(fighter).experience > 0,
                  "A failure survived on the way still pays");
        }
    }
}

// Six-bit packed ECL text, as the original scripts store it.
Bytes packed_text(std::string_view text)
{
    Bytes bytes;
    unsigned bits = 0, held = 0;
    for (const char c : text)
    {
        held = held << 6 | (static_cast<unsigned>(c) & 0x3f);
        bits += 6;
        while (bits >= 8)
        {
            bits -= 8;
            bytes.push_back(static_cast<std::uint8_t>(held >> bits));
            held &= (1u << bits) - 1;
        }
    }
    if (bits)
    {
        bytes.push_back(static_cast<std::uint8_t>(held << (8 - bits)));
    }
    return bytes;
}

// A training hall's YES: the script names its class word, then PROGRAM 0 lists
// the hall's services until the party leaves (docs/RECOVERY-GUIDE.md).
void training_hall_service()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto ada = party->add_pc(character("fighter", "Ada"));
    const auto bea = party->add_pc(character("wizard", "Bea"));
    party->set_wealth({0, 0, 0, 1300, 0, 0, 0});
    const auto word = packed_text("FIGHTERS ");
    Bytes body{9, 128, static_cast<std::uint8_t>(word.size())};
    body.insert(body.end(), word.begin(), word.end());
    body.insert(body.end(), {129, 0x2c, 0x98, 56, 0, 0, 9, 0, 1, 1, 0x11, 0x98, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    por::RolfTourSession hall({}, program(body), {}, 0x9914, {}, resources);
    hall.campaign_party(party);
    settle(hall);
    hall.explore(por::ExplorationCommand::look);
    settle(hall);
    const auto choices = [&]
    {
        return hall.snapshot().choices;
    };
    const auto pick = [&](std::string_view label)
    {
        const auto list = choices();
        const auto found = std::find(list.begin(), list.end(), label);
        check(found != list.end(), ("The hall offers " + std::string(label)).c_str());
        return hall.choose(hall.snapshot().continue_ticket,
                           static_cast<std::size_t>(found - list.begin()));
    };
    check(hall.snapshot().phase == por::TourPhase::awaiting_continue &&
              choices() == std::vector<std::string>{"Ada: session of experience, 150 XP (1,000 gp)",
                                                    "Ada: skill lesson", "Cancel"} &&
              hall.snapshot().dialogue ==
                  "The Fighters' hall trains Fighters, Barbarians, Paladins and Rangers.",
          "The Fighters' hall lists the Fighter's services, not the Wizard's");
    check(!hall.choose(hall.snapshot().continue_ticket + 1, 0), "A stale ticket is refused");
    check(pick("Ada: session of experience, 150 XP (1,000 gp)") &&
              party->member(ada).experience == 150 && party->state().wealth[3] == 300 &&
              hall.snapshot().dialogue.starts_with("Ada gains 150 experience.") &&
              choices().front() == "Ada: session of experience (bought at this level)",
          "A session grants half the experience to level 2 for 1,000 gp, once a level");
    check(pick("Ada: session of experience (bought at this level)") &&
              hall.snapshot().dialogue.starts_with(
                  "Ada has already trained in this at this level.") &&
              party->state().wealth[3] == 300,
          "A second session at the same level is refused and charges nothing");
    check(pick("Ada: skill lesson") && choices().back() == "Back" &&
              hall.snapshot().dialogue == "Choose a lesson for Ada.",
          "The lesson list opens");
    const auto lessons = choices();
    const auto expertise =
        std::find_if(lessons.begin(), lessons.end(),
                     [](const auto &label)
                     {
                         return label.find("Expertise (500 gp)") != std::string::npos;
                     });
    check(expertise != lessons.end() && pick(*expertise) &&
              hall.snapshot().dialogue.starts_with("The party's gold cannot pay 500 gp.") &&
              party->state().wealth[3] == 300,
          "Expertise the party cannot afford is refused");
    check(choices().back() == "Back" && pick("Stealth (250 gp)") &&
              hall.snapshot().dialogue.starts_with("Ada learns Stealth.") &&
              party->state().wealth[3] == 50 &&
              choices()[1] == "Ada: skill lesson (learned at this level)",
          "A Ranger's Stealth is taught at the Fighters' hall for 250 gp");
    check(pick("Cancel"), "The party leaves");
    settle(hall);
    check(hall.can_leave() && hall.script_variable(por::EclAddress{0x9811}) == 1,
          "Leaving lets the hall's script go on");
    (void)bea;
}

void recovery_hosts()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto pc = party->add_pc(character());
    auto state = party->checkpoint();
    state.roster[0].vitals = {
        1, false, "SRD13 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"};
    party->restore(state);
    auto resources = std::make_shared<por::PhlanResources>();
    auto p = program({0});
    por::RolfTourSession allowed({}, p, {}, 0x9914, {}, resources);
    allowed.campaign_party(party);
    settle(allowed);
    check(allowed.explore(por::ExplorationCommand::camp), "Camp starts pre-camp entry");
    settle(allowed);
    check(allowed.can_leave() && party->time_hours() == 8 &&
              party->member(pc).vitals.hit_points == party->member(pc).character.sheet().hit_points,
          "Allowed ECL camp recovers party");
    check(allowed.script_variable(por::ecl_character_hit_points) ==
              party->member(pc).vitals.hit_points,
          "Camp synchronizes script HP");
    check(allowed.script_variable(por::ecl_clock_hour) == 20,
          "Camp updates original hour register");
    allowed.explore(por::ExplorationCommand::look);
    settle(allowed);
    check(party->member(pc).vitals.hit_points == party->member(pc).character.sheet().hit_points,
          "Next event does not overwrite recovered HP");
    party->restore(state);
    auto denied_program = program({9, 0, 255, 1, 0xd3, 0x6d, 0});
    por::RolfTourSession denied({}, denied_program, {}, 0x9914, {}, resources);
    denied.campaign_party(party);
    settle(denied);
    denied.explore(por::ExplorationCommand::camp);
    settle(denied);
    check(denied.can_leave() && party->state().time_minutes == 0 &&
              party->member(pc).vitals.hit_points == 1,
          "Denied pre-camp gives no time or recovery");
    // Slot 2 arms a guaranteed five-minute interruption. Slot 3 records execution.
    Bytes bytes{0, 0};
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    Bytes pre{9, 0, 1, 1, 0xd2, 0x6d, 9, 0, 101, 1, 0xd3, 0x6d, 0};
    const unsigned interrupt = 0x9915 + static_cast<unsigned>(pre.size());
    bytes[16] = interrupt & 255;
    bytes[17] = static_cast<std::uint8_t>(interrupt >> 8);
    bytes.insert(bytes.end(), pre.begin(), pre.end());
    bytes.insert(bytes.end(), {9, 0, 1, 1, 0x10, 0x98, 0});
    auto interrupted_program = std::make_shared<const por::EclProgram>(
        por::EclProgram::decode(bytes, "camp interruption"));
    por::RolfTourSession interrupted({}, interrupted_program, {}, 0x9914, {}, resources);
    interrupted.campaign_party(party);
    settle(interrupted);
    interrupted.explore(por::ExplorationCommand::camp);
    settle(interrupted);
    check(interrupted.can_leave() && interrupted.script_variable(por::EclAddress{0x9810}) == 1 &&
              party->state().time_minutes == 5 && party->member(pc).vitals.hit_points == 1,
          "Interruption entry runs without granting rest benefits");
    check(interrupted.script_variable(por::ecl_clock_minute_ones) == 5,
          "Interruption advances original minute register");
    party->restore(state);
    auto inn_program = program({56, 0, 9, 0});
    por::RolfTourSession inn({}, inn_program, {}, 0x9914, {}, resources);
    inn.campaign_party(party);
    settle(inn);
    inn.explore(por::ExplorationCommand::look);
    settle(inn);
    check(inn.can_leave() && party->time_hours() == 8 &&
              inn.script_variable(por::ecl_clock_hour) == 20,
          "PROGRAM 9 replies with restored HP and advanced clock");
    party->restore(state);
    auto temple_program = program({9, 0, 1, 1, 0xe2, 0x6d, 36, 9, 0, 1, 1, 0x11, 0x98, 0});
    por::RolfTourSession temple({}, temple_program, {}, 0x9914, {}, resources);
    temple.campaign_party(party);
    settle(temple);
    temple.explore(por::ExplorationCommand::look);
    settle(temple);
    // The Heal list (TEMPLE-1): a service, the member, then its price confirmed.
    const auto pick = [](por::RolfTourSession &session, std::string_view label)
    {
        const auto &s = session.snapshot();
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n].starts_with(label))
            {
                return session.choose(s.continue_ticket, n);
            }
        }
        return false;
    };
    const auto name = party->member(pc).character.sheet().name;
    const auto ticket = temple.snapshot().continue_ticket;
    check(!temple.choose(ticket + 1, 0) && pick(temple, "Cure Light Wounds (100 gp)") &&
              pick(temple, name),
          "Temple lists Cure Light Wounds and the wounded member; a stale ticket is rejected");
    check(temple.snapshot().dialogue == "The party's gold cannot pay 100 gp." &&
              party->member(pc).vitals.hit_points == 1 &&
              party->state().random_state == state.random_state,
          "Unaffordable temple choice leaves request and party unchanged");
    party->set_wealth({0, 0, 0, 100, 0, 0, 0});
    check(pick(temple, name), "With the gold, choose the member again");
    const auto confirm = temple.snapshot().continue_ticket;
    check(pick(temple, "Pay") && !temple.choose(confirm, 0),
          "Temple payment accepted exactly once");
    check(pick(temple, "Leave"), "Leave the temple");
    settle(temple);
    check(temple.can_leave() && temple.script_variable(por::ecl_temple_service) == 0 &&
              temple.script_variable(por::EclAddress{0x9811}) == 1 &&
              party->state().wealth[3] == 0 && party->member(pc).vitals.hit_points > 1,
          "Temple resumes ECL with healed HP and charged purse");
    // An unsupported continuation refunds the complete service, including dice.
    party->restore(state);
    party->set_wealth({0, 0, 0, 100, 0, 0, 0});
    auto failed = program({9, 0, 1, 1, 0xe2, 0x6d, 36, 56, 0, 0, 0});
    por::RolfTourSession rollback({}, failed, {}, 0x9914, {}, resources);
    rollback.campaign_party(party);
    settle(rollback);
    rollback.explore(por::ExplorationCommand::look);
    settle(rollback);
    check(pick(rollback, "Cure Light Wounds") && pick(rollback, name) && pick(rollback, "Pay") &&
              pick(rollback, "Leave"),
          "Service before unsupported continuation");
    settle(rollback);
    if (party->state().wealth[3] != 100 || party->member(pc).vitals.hit_points != 1 ||
        party->state().random_state != state.random_state)
    {
        throw std::runtime_error(
            "Failed service rollback: gold=" + std::to_string(party->state().wealth[3]) +
            ", HP=" + std::to_string(party->member(pc).vitals.hit_points) + ", " +
            rollback.snapshot().dialogue);
    }
    check(pick(rollback, "Continue") && rollback.can_leave(),
          "Rollback clears pending temple ticket");
}

void reward_reentry()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto pc = party->add_pc(character("wizard"));
    party->recruit("guard", character());
    for (unsigned payment = 0; payment < 2; ++payment)
    {
        party->award_experience(300, "test:reward");
        check(party->member(pc).experience == 300 && party->state().claimed_rewards.size() == 1,
              "A reward is paid only once");
    }
    CombatDemo fight(module());
    fight.campaign_party(party);
    fight.encounter(bandit_encounter(), 42);
    finish(fight);
    check(!fight.submit({}), "Finished combat rejects more commands");
}

// WHO; write selected HP; store; FIND ITEM; shop; exit.
std::shared_ptr<const por::EclProgram> shop_program()
{
    return program({57, 0,    0,    9,    0,    3,    1,    0x19, 0x6c, 10,   0,    129,  10,
                    0,  0,    39,   0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
                    0,  0,    0,    0,    0,    54,   9,    0,    1,    1,    0x6c, 0x6e, 36,
                    29, 1,    0x10, 0x98, 30,   1,    0x1b, 0x6c, 0,    0,    1,    0x11, 0x98,
                    1,  0x12, 0x98, 1,    0x13, 0x98, 1,    0x14, 0x98, 54,   0,    7,    0,
                    70, 50,   0,    59,   22,   9,    0,    1,    1,    0x15, 0x98, 0});
}

void shop_buyer_switch()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    auto first = party->add_pc(character("fighter", "First"));
    (void)party->add_pc(character("cleric", "Second"));
    party->set_wealth({0, 0, 0, 300, 0, 0, 0});
    auto p = shop_program();
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs.emplace(0, p);
    resources->treasure[54] = {item(59)};
    resources->npc_profiles.emplace(7, character("fighter", "Script guard"));
    por::RolfTourSession town({}, p, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    check(town.can_select_member(), "Members can be selected while exploring");
    town.explore(por::ExplorationCommand::look);
    settle(town);
    check(!town.can_select_member(), "Selection is frozen during WHO and other prompts");
    town.choose(town.snapshot().continue_ticket, 1);
    settle(town);
    check(town.snapshot().phase == por::TourPhase::shopping && town.can_select_member(),
          "The buyer can change while shopping");
    party->select(PartySlot{0});
    check(town.buy(town.snapshot().continue_ticket, 0), "Buy for the newly chosen buyer");
    check(party->state().wealth[3] == 290 &&
              party->member(first).character.inventory().items().size() == 1,
          "The party's gold pays and the new buyer gets the item");
    town.leave_shop(town.snapshot().continue_ticket);
    settle(town);
    check(town.script_variable(por::EclAddress{0x6BC1}) == 290,
          "Leaving the shop hands the party's gold to the original script");
}

// A slot scan can leave the script on the empty slot a companion then takes.
void companion_joins_scanned_slot()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("fighter", "First"));
    party->set_wealth({0, 0, 0, 300, 0, 0, 0});
    // LOAD CHARACTER of the empty slot 6; ADD NPC 7 with morale 70; exit.
    auto p = program({10, 0, 6, 54, 0, 7, 0, 70, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs.emplace(0, p);
    resources->npc_profiles.emplace(7, character("fighter", "Script guard"));
    por::RolfTourSession town({}, p, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    town.explore(por::ExplorationCommand::look);
    settle(town);
    check(party->state().slots[6], "The companion joins in the slot the script scanned");
    check(party->state().wealth == Purse{0, 0, 0, 300, 0, 0, 0},
          "A companion joining in the scanned slot leaves the purse alone");
}

// A Mummy's curse takes hit points as a day ends. When that day ends while a script
// runs, the script's record must follow, not read back as a heal past the maximum.
void curse_lowers_hit_points_during_a_script()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto first = party->add_pc(character("fighter", "First"));
    const auto profile = party->profile(first);
    std::optional<rules::VitalState> cursed;
    for (std::uint64_t seed = 1; seed < 40 && !cursed; ++seed)
    {
        auto fight = module()->create(
            {{10, 4, std::vector<Terrain>(40)},
             {{1, "mummy", "Monster", Side::opposition, {1, 1}},
              {2, "campaign-character", "Hero", Side::party, {2, 1}, profile.data}}},
            seed);
        for (unsigned step = 0; step < 20 && !cursed; ++step)
        {
            const auto now = fight->snapshot();
            if (now.outcome != Outcome::ongoing)
            {
                break;
            }
            const auto legal = fight->legal_commands();
            const auto melee = std::find_if(legal.begin(), legal.end(),
                                            [](const auto &command)
                                            {
                                                return command.verb == "melee" &&
                                                       command.actor == 1 && command.target == 2;
                                            });
            if (!fight->submit(melee != legal.end() ? *melee : legal.front()))
            {
                break;
            }
            for (const auto &unit : fight->snapshot().combatants)
            {
                if (unit.id == 2 && unit.status.find("Cursed") != std::string::npos)
                {
                    cursed = unit.persistent;
                }
            }
        }
    }
    check(cursed.has_value(), "A Rotting Fist hit curses");
    auto state = party->checkpoint();
    state.roster.front().vitals = *cursed;
    state.roster.front().vitals.hit_points = party->hit_point_maximum(state.slots[0]);
    party->restore(std::move(state));
    // To just before the day's end; the script's clock carries it over.
    party->advance_time(std::chrono::hours{23} + std::chrono::minutes{50});
    const auto before = party->member(party->state().slots[0]).vitals.hit_points;
    const auto minutes_before = party->state().time_minutes;
    // ECL CLOCK of 255 steps, a minute each by default; exit.
    auto p = program({52, 0, 255, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs.emplace(0, p);
    por::RolfTourSession town({}, p, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    town.explore(por::ExplorationCommand::look);
    settle(town);
    check(town.script_diagnostics().empty(), "The curse's day passing mid-script is no fault");
    // The Look's ten minutes, then the clock's 255 steps of a minute.
    check(party->state().time_minutes - minutes_before == 10 + 255,
          "Pool's ECL CLOCK passes its steps' minutes");
    check(party->member(party->state().slots[0]).vitals.hit_points < before,
          "The curse takes its hit points while the script runs");
}

void script_handoff()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    auto first = party->add_pc(character("fighter", "First")),
         second = party->add_pc(character("cleric", "Second"));
    party->set_wealth({0, 0, 0, 300, 0, 0, 0});
    auto p = shop_program();
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs.emplace(0, p);
    resources->treasure[54] = {item(59)};
    resources->npc_profiles.emplace(7, character("fighter", "Script guard"));
    por::RolfTourSession town({}, p, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    town.explore(por::ExplorationCommand::look);
    settle(town);
    check(town.snapshot().choices.size() == 2, "WHO displays real party");
    const auto ticket = town.snapshot().continue_ticket;
    check(!town.choose(ticket + 1, 1) && town.choose(ticket, 1) && !town.choose(ticket, 1),
          "WHO handles ticket once");
    settle(town);
    check(party->selected() == second && party->member(second).vitals.hit_points == 3,
          "ECL HP writes target selected real character");
    check(town.snapshot().phase == por::TourPhase::shopping,
          "Original shop opens for selected member");
    check(party->selected() == second, "Script slot scans do not change the chosen buyer");
    check(town.buy(town.snapshot().continue_ticket, 0), "Buy for selected member");
    check(party->state().wealth[3] == 290 &&
              party->member(second).character.inventory().items().size() == 1 &&
              party->member(first).character.inventory().empty(),
          "The party's gold buys for the selected member");
    check(por::party_has_item(*party, 59), "Script item query sees purchase");
    town.leave_shop(town.snapshot().continue_ticket);
    settle(town);
    check(town.script_variable(por::EclAddress{0x6BC1}) == 290 && town.can_leave(),
          "Shop return synchronizes selected character");
    // PARTY STRENGTH ran with the level-one fighter at full HP and the cleric at 3 HP:
    // (HP + 5 for THAC0 20) / 10 and (4 + 3 + 5) / 10.
    const auto first_hp = party->member(first).character.sheet().hit_points;
    check(town.script_variable(por::EclAddress{0x9810}) == (first_hp + 5) / 10 + 1 &&
              town.script_variable(por::EclAddress{0x9811}) == 12 &&
              town.script_variable(por::EclAddress{0x9812}) == 12 &&
              town.script_variable(por::EclAddress{0x9813}) == 12 &&
              town.script_variable(por::EclAddress{0x9814}) == 12,
          "ECL movement queries share encounter-menu conversion units; the fourth is the slowest");
    check(town.script_variable(por::EclAddress{0x9815}) == 1,
          "FIND ITEM drives actual bytecode branch after purchase");
    check(party->state().slots[6] && party->member(party->state().slots[6]).morale == 70,
          "ADD NPC uses explicit conversion and requested morale");
    party->equip(second, 1);
    check(party->profile(second).armor_class ==
              12 + party->member(second).character.sheet().modifiers[Ability::dexterity],
          "Cleric equips purchased shield");
    // A supported store followed by an unsupported query (CHECK PARTY of a
    // record byte no script asks about) must roll the party back.
    const auto hp = party->member(second).vitals.hit_points;
    auto failed =
        program({10, 0, 1, 9,    0,    0, 1,    0x19, 0x6c, 10,   0,    129, 30,   1,    0x10, 0x6b,
                 0,  0, 1, 0x11, 0x98, 1, 0x12, 0x98, 1,    0x13, 0x98, 1,   0x14, 0x98, 0});
    por::RolfTourSession rollback({}, failed, {}, 0x9914, {}, resources);
    rollback.campaign_party(party);
    settle(rollback);
    rollback.explore(por::ExplorationCommand::look);
    settle(rollback);
    check(rollback.snapshot().phase == por::TourPhase::awaiting_continue &&
              party->member(second).vitals.hit_points == hp,
          "Unsupported event restores authoritative party checkpoint");
}
} // namespace

void original_loot()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto first = party.add_pc(character());
    (void)party.add_pc(character("cleric", "Bo"));
    party.set_wealth({0, 65530, 0, 0, 0, 0, 0});
    por::Equipment scroll;
    scroll.stored.type = 62;
    scroll.stored.magic_bonus = 1;
    scroll.stored.stack_size = 1;
    check(party.award_loot({70, 3, 5, 0, 0, 0, 0}, {scroll}, "test:loot"),
          "Collect original coins and item");
    check(party.state().wealth == Purse{0, 65530, 0, 4, 0, 0, 0},
          "Mixed loot rounds up once and leaves legacy coins in the purse");
    check(party.member(first).item_sources.size() == 1 &&
              party.member(first).character.inventory().items()[0].definition_id ==
                  "por:unsupported:62",
          "Magic loot retains provenance without inventing a rules conversion");
    check(party.award_loot({70, 3, 5, 0, 0, 0, 0}, {scroll}, "test:loot") &&
              party.state().wealth == Purse{0, 65530, 0, 4, 0, 0, 0},
          "Duplicate loot cannot pay twice");
    party.set_wealth({0, 0, 0, purse_limit, 0, 0, 0});
    const auto before = party.checkpoint();
    check(!party.award_loot({0, 1, 0, 0, 0, 0, 0}, {scroll}, "test:overflow"),
          "A full party purse retains pending loot");
    check(party.state().claimed_rewards == before.claimed_rewards &&
              party.member(first).item_sources.size() == 1,
          "Failed collection changes neither reward history nor inventory");
}

// After a won fight every NPC who is up takes its shares of the coins: its
// record's weight, or one share where the record gives none, of shares that
// count one for each other member, scaled by the leader's Charisma (the
// owner, 2026-12-20).
void npcs_take_shares_by_the_leaders_charisma()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto leader = party.add_pc(character());
    party.add_pc(character("fighter", "Bo"));
    const auto hireling = party.recruit("test:hireling", character("fighter", "Hireling"));
    const auto guard = party.recruit("test:guard", character("fighter", "Guard"));
    const auto takings = npc_takings(party, {0, 0, 0, 1000, 0, 0, 0},
                                     [hireling](const PartyMember &member)
                                     {
                                         return member.id == hireling ? 3U : 0U;
                                     });
    const auto percent = static_cast<unsigned>(original::npc_share_percent(
        party.member(leader).character.sheet().scores[Ability::charisma]));
    // Six shares: one for each player character, three for the hireling and
    // one for the guard, whose record gives none.
    check(takings.size() == 2 && takings[0].member == hireling &&
              takings[0].coins[3] == 1000 / 6 * 3 * percent / 100 && takings[1].member == guard &&
              takings[1].coins[3] == 1000 / 6 * percent / 100,
          "Each NPC takes its weight's shares, scaled by the leader's Charisma");
    const CoinRates krynn_rates{{1, 5, 10, 25, 50}, 4};
    check(npc_taking_text(party.coin_rates(), "Guard", {0, 1, 0, 12, 0, 2, 0}) ==
                  "Guard takes 12 gp and 2 gems." &&
              npc_taking_text(krynn_rates, "Guard", {0, 0, 0, 0, 5, 0, 0}) ==
                  "Guard takes 5 steel." &&
              npc_taking_text(krynn_rates, "Guard", {1, 2, 3, 4, 5, 6, 7}) ==
                  "Guard takes 7 steel, 6 gems and 7 jewelry.",
          "The game says what each NPC took in the purse's unit");
}

// The originals pay every fight's loot and experience however many fights a
// campaign holds (Pools of Darkness postcbt.pas), and Pools of Darkness's
// story route claims over 1,024 rewards.
void many_fights_claim_their_rewards()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto first = party.add_pc(character());
    constexpr unsigned fights = 1500;
    for (unsigned fight = 0; fight < fights; ++fight)
    {
        const auto reward = "test:fight:" + std::to_string(fight);
        check(party.award_loot({0, 0, 0, 1, 0, 0, 0}, {}, reward + ":loot"),
              "A fight's loot is collected");
        party.award_experience(1, reward);
    }
    check(party.state().claimed_rewards.size() == 2 * fights && party.state().wealth[3] == fights &&
              party.member(first).experience == fights,
          "Every fight pays its loot and experience");
    const auto saved = encode_campaign(party, nullptr, "many-fights");
    CampaignParty loaded(module(), GoldBoxGame::pool_of_radiance);
    loaded.restore(
        decode_campaign(saved, *srd5::character_rules(), *module(), "many-fights", nullptr).party);
    check(loaded.state().claimed_rewards == party.state().claimed_rewards,
          "A save keeps every claimed reward");
}

// PARTY STRENGTH reads equivalent AD&D values (docs/CAMPAIGN-GUIDE.md): Gold Box THAC0 by
// class group and level, AC of worn armor, current HP and spellcaster levels.
void party_strength()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    auto armored = character("fighter", "Armored");
    const auto mail = armored.add_item({.definition_id = "chain_mail", .name = "Chain mail"});
    const auto shield = armored.add_item({.definition_id = "shield", .name = "Shield"});
    const auto fighter = party.add_pc(std::move(armored));
    party.equip(fighter, mail);
    party.equip(fighter, shield);
    const auto cleric = party.add_pc(character("cleric", "Cleric"));
    const auto wizard = party.add_pc(character("wizard", "Wizard"));
    const auto rogue = party.add_pc(character("rogue", "Rogue"));
    const auto set_hit_points = [&](std::map<MemberId, int> hit_points)
    {
        auto state = party.checkpoint();
        for (auto &member : state.roster)
        {
            member.vitals.hit_points = hit_points.at(member.id);
        }
        party.restore(std::move(state));
    };

    // Fighter (5 + 5 for THAC0 20) / 10 = 1; Cleric (4 x level 1 + 5 + 5) / 10 = 1;
    // Wizard (5 + 8 x level 1, THAC0 21) / 10 = 1; Rogue (4 + 5) / 10 = 0.
    // Chain mail and shield are AD&D AC 4, which adds nothing above AC 0.
    set_hit_points({{fighter, 5}, {cleric, 5}, {wizard, 5}, {rogue, 4}});
    check(por::party_strength(party) == 3, "Level-one party strength uses AD&D-equivalent values");

    // These hit points tell the groups apart: the Cleric (4 + 1 + 5) and Wizard
    // (8 + 2) add 1 each, but read as Fighters (1 + 5, 2 + 5) they would add 0.
    set_hit_points({{fighter, 5}, {cleric, 1}, {wizard, 2}, {rogue, 4}});
    check(por::party_strength(party) == 3, "Cleric and magic-user groups come from the class ID");

    party.award_experience(900, "strength-levels");
    for (const auto id : {fighter, wizard})
    {
        for (unsigned level = 2; level <= 3; ++level)
        {
            party.advance(id, party.default_advancement(id));
        }
    }
    // Fighter level 3 is THAC0 18: (5 + 15) / 10 = 2. Wizard level 3: (5 + 24) / 10 = 2.
    set_hit_points({{fighter, 5}, {cleric, 5}, {wizard, 5}, {rogue, 4}});
    check(por::party_strength(party) == 5,
          "Fighter THAC0 and magic-user levels follow the original");

    // Fighter (20 + 15) / 10 = 3.
    set_hit_points({{fighter, 20}, {cleric, 5}, {wizard, 5}, {rogue, 4}});
    check(por::party_strength(party) == 6, "Current hit points add with the other terms");
}

// Under the SRD rules Valjevo Castle's trap door is a Constitution save
// against DC 13 (CASTLE-1): the record's petrification save (0x9B) is the
// d20 the member must reach, and a failure leaves it Petrified until Greater
// Restoration.
void srd_trap_door_save()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(character());
    const auto bonus = party.saving_throw_bonus(id, rules::Ability::constitution);
    check(bonus.has_value(), "An SRD member has a Constitution save bonus");
    const auto reply = por::party_character_reply(party, PartySlot{0});
    const auto save =
        std::ranges::find(reply.writes, por::EclAddress{0x6B9B}, &por::EclMemoryWrite::address);
    check(save != reply.writes.end() && std::cmp_equal(save->value, 13 - *bonus),
          "The trap door's d20 must reach 13 less the Constitution save bonus");
    check(!party.temple_service_helps(id, rules::TempleService::stone_to_flesh),
          "The member starts as flesh");
    party.turn_to_stone(id);
    check(party.temple_service_helps(id, rules::TempleService::stone_to_flesh),
          "A failed glance leaves the member Petrified");
}

// Scripts read each member's Gold Box race at character byte 0x72; Podol
// Plaza's disguise check counts the members who are not human (7).
void script_race_codes()
{
    const auto race_code = [](const Character &c)
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        party.add_pc(Character(c));
        const auto reply = por::party_character_reply(party, PartySlot{0});
        const auto race =
            std::ranges::find(reply.writes, por::EclAddress{0x6B72}, &por::EclMemoryWrite::address);
        return race == reply.writes.end() ? -1 : static_cast<int>(race->value);
    };
    const auto as_species = [](const Character &human, std::string species)
    {
        auto draft = human.creation_data();
        draft.race = std::move(species);
        std::erase_if(draft.training,
                      [](const auto &entry)
                      {
                          return entry.first.starts_with("species:");
                      });
        return Character(*srd5::character_rules(), draft, human.appearance());
    };
    const auto human = character();
    check(race_code(human) == 7, "A Human is the original's human");
    check(race_code(as_species(human, "dwarf")) == 1, "A Dwarf keeps the original's dwarf code");
    check(race_code(as_species(human, "orc")) == 6, "An Orc is the original's half-orc");
    check(race_code(as_species(human, "goliath")) == 6,
          "A species the original lacks is a non-human person, not a monster");
}

// Carrying capacity (SRD 5.2.1): Strength times 15 pounds, doubled by a
// Goliath's Powerful Build. Weight, not the number of items, decides what a
// member can take or buy; coins weigh nothing.
void carrying_capacity()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto human = character();
    auto draft = human.creation_data();
    draft.race = "goliath";
    std::erase_if(draft.training,
                  [](const auto &entry)
                  {
                      return entry.first.starts_with("species:");
                  });
    const auto pc = party.add_pc(human);
    const auto big = party.add_pc(Character(*srd5::character_rules(), draft, human.appearance()));
    const auto strength = [&](MemberId id)
    {
        return static_cast<unsigned>(party.member(id).character.sheet().scores[Ability::strength]);
    };
    check(party.carrying_capacity(pc) == strength(pc) * 15,
          "A Human carries Strength times 15 pounds");
    check(party.carrying_capacity(big) == strength(big) * 30,
          "Powerful Build doubles a Goliath's carrying capacity");

    const auto start = party.carried_weight(big);
    party.take_item(big, item(55));
    check(party.carried_weight(big) == start + 5500, "Chain mail weighs the SRD's 55 pounds");
    auto potion = item(71);
    potion.stored.effect_codes = {1, 85, 0};
    potion.stored.weight = 3;
    party.take_item(big, potion);
    check(party.carried_weight(big) == start + 5530,
          "An item the SRD gives no weight weighs its original record's, ten coins a pound");

    // Light items go past the old 16-item limit.
    auto feather = potion;
    feather.stored.weight = 0;
    for (unsigned n = 0; n < 20; ++n)
    {
        party.take_item(pc, feather);
    }
    check(party.member(pc).character.inventory().items().size() >= 20,
          "A member carries any number of items its Strength can bear");

    // An item that would go past the capacity is refused, taken or bought.
    auto anvil = potion;
    anvil.stored.weight = static_cast<std::uint16_t>(
        (party.carrying_capacity(pc) * 100 - party.carried_weight(pc)) / 10 + 1);
    const auto carried = party.member(pc).character.inventory().items().size();
    rejects(
        [&]
        {
            party.take_item(pc, anvil);
        });
    party.set_wealth({0, 0, 0, 1000, 0, 0, 0});
    rejects(
        [&]
        {
            party.purchase(pc, anvil);
        });
    check(party.member(pc).character.inventory().items().size() == carried &&
              party.state().wealth[3] == 1000,
          "An item too heavy to carry is refused, and nothing is paid");
    anvil.stored.weight -= 1;
    party.take_item(pc, anvil);
    check(party.carried_weight(pc) == party.carrying_capacity(pc) * 100 ||
              party.carried_weight(pc) + 10 > party.carrying_capacity(pc) * 100,
          "A member can carry right up to its capacity");
}

// A shop or treasure draws in dark red what the chosen member cannot use
// fully: untrained weapons and armor, a scroll of the kind its class cannot
// read, and an item with no SRD conversion.
void usable_items()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto fighter = party.add_pc(character("fighter", "Ada"));
    const auto wizard = party.add_pc(character("wizard", "Bo"));
    auto scroll = item(61);
    scroll.stored.effect_codes = {21, 94, 0};
    check(party.can_use(fighter, item(36)) && party.can_use(fighter, item(55)),
          "A Fighter uses a long sword and chain mail");
    check(!party.can_use(wizard, item(36)) && !party.can_use(wizard, item(55)),
          "A Wizard is not trained with a long sword or chain mail");
    check(party.can_use(wizard, scroll) && !party.can_use(fighter, scroll),
          "A Wizard reads an arcane scroll; a Fighter cannot");
    check(!party.can_use(fighter, item(49)), "An item with no SRD conversion is not usable");
}

// A forwarding double answers as the module it wraps, for the virtuals
// RulesModule gives a default body too (#238).
void forwarding_defaults()
{
    const AlternateEquipmentRules wrapped;
    const auto direct = module();
    const auto sheet = character().sheet();
    const VitalState vitals{sheet.hit_points, false, {}};
    check(wrapped.camp_action_gold(sheet, "revivify") ==
                  direct->camp_action_gold(sheet, "revivify") &&
              wrapped.camp_action_gold(sheet, vitals, "revivify") ==
                  direct->camp_action_gold(sheet, vitals, "revivify") &&
              wrapped.camp_action_gold(sheet, "revivify") == 300,
          "A forwarding double prices Revivify as the wrapped module does");
    RandomState first{7}, second{7};
    check(wrapped.reincarnation_species(first) == direct->reincarnation_species(second) &&
              first.value == second.value,
          "A forwarding double rolls Reincarnate's species");
    check(wrapped.fitted_state(sheet, vitals, sheet).resources ==
              direct->fitted_state(sheet, vitals, sheet).resources,
          "A forwarding double fits a new body");
    check(!wrapped.keeps_away({}, {}) && !direct->keeps_away({}, {}),
          "A forwarding double asks the wrapped module about camp wards");
}

// An NPC goes into a fight marked as one, with its morale (rules::Participant
// npc_byte): the flag and half its morale, as the originals' ADD NPC writes
// its record (eclvm.pas, EclAddNpc). A player character is not marked.
void npcs_fight_marked_as_npcs()
{
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto pc = party.add_pc(character());
    const auto guard = party.recruit("test:guard", character("fighter", "Guard"));
    const auto scout = party.recruit("test:scout", character("fighter", "Scout"), 61);
    const auto marked = [&](MemberId id)
    {
        for (const auto &p : party.participants())
        {
            if (p.id == id)
            {
                return p.npc_byte;
            }
        }
        return std::optional{std::uint8_t{0}};
    };
    check(!marked(pc) && marked(guard) == 0x80 + 50 && marked(scout) == 0x80 + 30,
          "NPCs fight marked as NPCs with half their morale; a player character does not");
}

int main()
{
    try
    {
        npcs_fight_marked_as_npcs();
        party_strength();
        script_race_codes();
        srd_trap_door_save();
        forwarding_defaults();
        weapon_comparison_previews_the_loadout();
        two_weapon_equipment();
        equipment_rule_boundary();
        combat_body_assignments();
        party_combat_appearance();
        all_weapon_equipment();
        goliath_occupancy();
        carrying_capacity();
        usable_items();
        original_loot();
        many_fights_claim_their_rewards();
        npcs_take_shares_by_the_leaders_charisma();
        roster_and_equipment();
        eight_player_characters();
        party_leader();
        party_order();
        hirelings_in_party_order();
        class_weapon_proficiency();
        stabilization_handoff();
        remaining_turn_handoff();
        fight_reports_change_the_members_items();
        repeated_fight_reports_end_as_the_last_one();
        a_kept_fight_report_ends_with_its_fight();
        fight_made_items_are_kept_once_when_the_fight_ends();
        an_abandoned_fight_keeps_nothing_it_made();
        a_fight_made_item_that_cannot_be_kept_is_refused();
        untrained_equipment();
        combat_handoff();
        combat_start_facing();
        campaign_encounters();
#ifndef PRODUCTION_BUILD
        a_fight_takes_a_member_the_testing_tools_changed();
#endif
        camp_ambush_encounter();
        crowded_band_leaves_monsters_out();
        enclosed_square_does_not_stop_a_fight();
        ally_without_room_is_left_out();
        allied_campaign_movement();
        standalone_checkpoints();
        combat_ownership();
#ifndef PRODUCTION_BUILD
        admin_experience_grants();
#endif
        progression_and_services();
        caster_advancement();
        temple_party_purse();
        dynamic_checkpoint();
        unloadable_combat_looks();
        combat_demo_fixture();
        script_handoff();
        companion_joins_scanned_slot();
        curse_lowers_hit_points_during_a_script();
        shop_buyer_switch();
        rejected_combat_handoff();
        encounter_with_nobody();
        each_fight_rolls_its_own_dice();
        victory_beside_dead_member();
        failed_combat_result_rolls_back();
        victory_when_every_monster_fled();
        attack_ally_turns_companions();
        victory_with_a_monster_left_out();
        monsters_bring_their_gear();
        a_charmed_member_keeps_its_gear();
        monster_picture_before_combat();
        scripted_picture_animates();
        recovery_hosts();
        training_hall_service();
        reward_reentry();
        std::cout << "Party integration tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
