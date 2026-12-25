#include "../src/OpenGold.Core/src/dark_queen_campaign.h"
#include "installed_games.h"
#include "opengold/authored_items.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/creature_art.h"
#include "opengold/character_creator.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "original_creation_support.h"
#include "repository_data.h"
#include "test_support.h"
#include "tour_access.h"

#include <array>
#include <iostream>

namespace
{
using namespace opengold;
using test::check;

// Five native entry jumps to the same event. The isolated opening starts at
// the END immediately before the event, just as in the Pool reward fixtures.
std::shared_ptr<const por::EclProgram> reward_script(GoldBoxGame game,
                                                     std::optional<unsigned> monster, unsigned icon,
                                                     bool jewelry, bool mixed_reward = false)
{
    const auto memory = por::ecl_memory(game);
    const auto target = memory.origin + 21;
    std::vector<std::uint8_t> bytes(memory.record_header_size, 0);
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(target),
                                   static_cast<std::uint8_t>(target >> 8)});
    }
    bytes.push_back(0);
    if (monster)
    {
        bytes.insert(bytes.end(), {11, 0, static_cast<std::uint8_t>(*monster), 0, 1, 0,
                                   static_cast<std::uint8_t>(icon)});
    }
    if (jewelry)
    {
        bytes.push_back(39);
        if (later_ecl_commands(game))
        {
            bytes.insert(bytes.end(), {0, 0, 0, 0, 0, 1, 0, 0});
            if (mixed_reward)
            {
                bytes.back() = 2;
                bytes.insert(bytes.end(), {0, 249, 0, 250});
            }
        }
        else
        {
            bytes.insert(bytes.end(), {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 255});
            if (mixed_reward)
            {
                bytes.back() = 124;
            }
        }
    }
    bytes.insert(bytes.end(), {36, 0});
    return std::make_shared<por::EclProgram>(
        por::EclProgram::decode(bytes, "postcombat fixture", game));
}

enum class Status
{
    standing,
    dead,
    down,
    stoned,
    animated,
    fled
};

void recipients_and_coins(GoldBoxGame game, const std::shared_ptr<CampaignParty> &party,
                          const PartyState &initial, const por::RolfTourSession &world)
{
    auto site = world.detached_copy();
    site.campaign_party(party);
    for (auto condition : {Status::standing, Status::dead, Status::down, Status::stoned,
                           Status::animated, Status::fled})
    {
        auto next = initial;
        auto &last = next.roster.back();
        rules::Snapshot victory;
        victory.outcome = rules::Outcome::victory;
        victory.combatants.push_back({.id = last.id, .fled = condition == Status::fled});
        switch (condition)
        {
        case Status::dead:
            last.vitals.dead = true;
            last.vitals.hit_points = 0;
            break;
        case Status::down:
            last.vitals.hit_points = 0;
            break;
        case Status::stoned:
            last.vitals.description = original::stoned_description;
            break;
        case Status::animated:
        {
            auto profile =
                original::Combatant::decode(
                    party->rule_module().character_profile(last.character.sheet(), {}).data)
                    .value();
            profile.effects.push_back({32, 0, 3, true});
            last.vitals.resources = profile.encode();
            break;
        }
        default:
            break;
        }
        party->restore(std::move(next));
        const auto reward = std::string("test:victory");
        test::TourAccess::battle_award(site, 301, reward, victory);
        test::TourAccess::battle_award(site, 301, reward, victory);
        for (std::size_t n = 0; n < initial.roster.size(); ++n)
        {
            const unsigned share = condition == Status::standing ? 100 : n == 2 ? 0 : 150;
            const auto &before = initial.roster[n];
            check(party->member(before.id).experience == before.experience + share,
                  std::string(game_title(game)) + " divides and pays once to the enabled members");
        }
        const auto bytes = encode_campaign(*party, nullptr, "reward", game);
        auto loaded = decode_campaign(bytes, *party->character_rules(), party->rule_module(),
                                      "reward", nullptr);
        party->restore(std::move(loaded.party));
        test::TourAccess::battle_award(site, 301, reward, victory);
        check(party->member(initial.roster[0].id).experience ==
                  initial.roster[0].experience + (condition == Status::standing ? 100 : 150),
              "A reloaded paid battle cannot pay twice");
    }
    party->restore(initial);
    auto all_down = initial;
    for (auto &member : all_down.roster)
    {
        member.vitals.hit_points = 0;
    }
    party->restore(std::move(all_down));
    rules::Snapshot victory;
    victory.outcome = rules::Outcome::victory;
    test::TourAccess::battle_award(site, 301, "test:no-survivors", victory);
    for (const auto &member : initial.roster)
    {
        check(party->member(member.id).experience == member.experience,
              "With no eligible survivors the award has no divisor or recipient");
    }
    party->restore(initial);
    por::PendingLoot wealth;
    const bool early = game == GoldBoxGame::pool_of_radiance ||
                       game == GoldBoxGame::curse_of_the_azure_bonds ||
                       game == GoldBoxGame::secret_of_the_silver_blades ||
                       game == GoldBoxGame::gateway_to_the_savage_frontier;
    const bool champions = game == GoldBoxGame::champions_of_krynn;
    for (std::size_t coin = 0; coin < 7; ++coin)
    {
        wealth.wealth = {};
        const std::array<unsigned, 7> counts{
            champions ? 100U : 200U, 20, champions ? 10U : 2U, 1, 10, 1, 1};
        wealth.wealth[coin] = counts[coin];
        const unsigned expected = coin < 4    ? (early || champions ? 1 : 0)
                                  : coin == 4 ? (early ? 50 : 20)
                                  : coin == 5 ? 250
                                              : 2200;
        check(test::TourAccess::loot_experience(site, wealth) == expected,
              std::string(game_title(game)) + " values denomination " + std::to_string(coin));
    }
    por::Equipment enchanted;
    enchanted.stored.magic_bonus = 1;
    wealth.items = {enchanted};
    wealth.wealth = {};
    check(test::TourAccess::loot_experience(site, wealth) == 400, "A +1 item is worth 400 XP");
    if (early || champions)
    {
        por::PendingLoot half;
        half.wealth[0] = champions ? 50 : 100;
        check(test::TourAccess::loot_experience(site, half, &half) == 1,
              "Monster and scripted coins reach a whole XP together");
    }
}

void web_dimension_reward(const std::shared_ptr<CampaignParty> &party, const PartyState &initial,
                          const por::RolfTourSession &world)
{
    party->restore(initial);
    const auto game = GoldBoxGame::pools_of_darkness;
    // 9292 sets the encounter's local flag and calls the original LOAD MONSTER
    // subroutine. The three TREASUREs and COMBAT immediately follow.
    auto site = world.detached_copy();
    site.campaign_party(party);
    test::TourAccess::inspect_instruction(site, 83, 0x9292);
    for (unsigned n = 0; n < 100 && site.snapshot().phase == por::TourPhase::running; ++n)
    {
        site.advance(.5);
    }
    if (site.monster_picture())
    {
        check(site.start_encounter(), "Dismiss the Web Dimension close-up");
    }
    check(site.pending_encounter() && !site.pending_encounter()->enemies.empty(),
          "The installed Web Dimension spider fight starts: " + site.snapshot().dialogue);
    rules::Snapshot result;
    result.identity = party->identity();
    result.outcome = rules::Outcome::victory;
    for (const auto id : party->state().slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &member = party->member(id);
        result.combatants.push_back({.id = id,
                                     .side = rules::Side::party,
                                     .hit_points = member.vitals.hit_points,
                                     .max_hit_points = member.character.sheet().hit_points,
                                     .persistent = member.vitals});
    }
    for (const auto &enemy : site.pending_encounter()->enemies)
    {
        result.combatants.push_back({.id = enemy.id,
                                     .side = rules::Side::opposition,
                                     .hit_points = 0,
                                     .max_hit_points = 12,
                                     .dead = true});
    }
    check(site.resolve_combat(result), "The installed Web Dimension fight awards its loot");
    const auto &pile = site.treasure_pile();
    const std::array<unsigned, 3> ids{110, 130, 149};
    check(pile.size() >= ids.size() && site.snapshot().phase == por::TourPhase::treasure &&
              std::ranges::none_of(pile,
                                   [game](const auto &item)
                                   {
                                       return original_item::is_mundane_ammunition(game,
                                                                                   item.stored);
                                   }),
          "The Web Dimension grants authored loot and filters mundane ammunition");
    const auto quantities = [&]
    {
        std::array<unsigned, 3> result{};
        for (const auto &[id, carried] : party->member(party->selected()).item_sources)
        {
            for (std::size_t n = 0; n < ids.size(); ++n)
            {
                const auto &expected = world.resources()->item_definitions.at(ids[n]).stored;
                if (carried.stored.type == expected.type &&
                    carried.stored.name_components == expected.name_components &&
                    carried.stored.magic_bonus == expected.magic_bonus)
                {
                    result[n] += std::max<unsigned>(1, carried.stored.stack_size);
                }
            }
        }
        return result;
    };
    auto expected = quantities();
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        const auto &definition = world.resources()->item_definitions.at(ids[n]).stored;
        const auto item =
            std::ranges::find_if(site.treasure_pile(),
                                 [&](const por::Equipment &entry)
                                 {
                                     const auto &record = entry.stored;
                                     return record.type == definition.type &&
                                            record.name_components == definition.name_components &&
                                            record.magic_bonus == definition.magic_bonus;
                                 });
        check(item != site.treasure_pile().end(),
              "The authored treasure includes its enchanted arrows");
        expected[n] += std::max<unsigned>(1, item->stored.stack_size);
        const auto row = static_cast<std::size_t>(item - site.treasure_pile().begin());
        check(site.take_treasure(site.snapshot().continue_ticket, row),
              "The selected member can collect the Web Dimension item");
    }
    check(quantities() == expected, "The party keeps the enchanted arrows, cloak and javelins");
    const auto saved = encode_campaign(*party, nullptr, "web", game);
    party->restore(
        decode_campaign(saved, *party->character_rules(), party->rule_module(), "web", nullptr)
            .party);
    check(quantities() == expected, "The recovered Web Dimension equipment survives reload");
}

void myth_drannor_grants_blessed_bolts(const std::shared_ptr<CampaignParty> &party,
                                       const PartyState &initial, const por::RolfTourSession &world)
{
    auto site = world.detached_copy();
    site.campaign_party(party);
    // An installed Myth Drannor gift: TREASURE then COMBAT with no monsters.
    test::TourAccess::inspect_instruction(site, 66, 0x8f1e);
    for (int n = 0; n < 100 && site.snapshot().phase == por::TourPhase::running; ++n)
    {
        site.advance(.5);
    }
    const auto take = [&](auto matches)
    {
        const auto &pile = site.treasure_pile();
        const auto row = std::ranges::find_if(pile, matches);
        check(row != pile.end() && site.take_treasure(site.snapshot().continue_ticket,
                                                      static_cast<std::size_t>(row - pile.begin())),
              "The Myth Drannor gift includes both the crossbow and the blessed bolts");
        return party->member(party->selected()).character.inventory().items().back().id;
    };
    const auto member = party->selected();
    const auto bow = take(
        [](const auto &item)
        {
            return item.base.has(por::item_property::fires_quarrels);
        });
    (void)party->equip(member, bow);
    const auto without_bolts = original::Combatant::decode(party->profile(member).data);
    check(without_bolts && without_bolts->missile && without_bolts->missile->needs_no_ammunition &&
              without_bolts->striker && !without_bolts->striker->blessed_bolt,
          "The crossbow fires ordinary shots before the bolts are equipped");
    const auto bolts = take(
        [](const auto &item)
        {
            return item.stored.type == 74;
        });
    (void)party->equip(member, bolts);
    const auto save =
        encode_campaign(*party, nullptr, "Myth Drannor", GoldBoxGame::pools_of_darkness);
    party->restore(decode_campaign(save, *party->character_rules(), party->rule_module(),
                                   "Myth Drannor", nullptr)
                       .party);
    const auto numbers = original::Combatant::decode(party->profile(member).data);
    check(numbers && numbers->missile && !numbers->missile->needs_no_ammunition &&
              numbers->striker && numbers->striker->blessed_bolt,
          "The equipped finite stack keeps its rakshasa-slaying effect after reloading");
    party->restore(initial);
}

// Successive VGA TREASURE commands add their money and push each item
// onto the head. A deferred award survives a save before any item is taken.
void accumulated_vga_grants(GoldBoxGame game, const std::shared_ptr<CampaignParty> &party,
                            const PartyState &initial, const por::RolfTourSession &world)
{
    const auto memory = por::ecl_memory(game);
    const auto target = memory.origin + 21;
    const auto rates = party->coin_rates();
    for (const bool clear : {false, true})
    {
        auto start = initial;
        start.wealth = {};
        start.wealth[rates.price_coin] = purse_limit;
        party->restore(std::move(start));
        std::vector<std::uint8_t> bytes(memory.record_header_size, 0);
        for (int n = 0; n < 5; ++n)
        {
            bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(target),
                                       static_cast<std::uint8_t>(target >> 8)});
        }
        bytes.push_back(0);
        const auto &defs = world.resources()->item_definitions;
        std::vector<unsigned> keys;
        for (const auto &[key, item] : defs)
        {
            if (key < 255 && item.stored.type != 30 && item.stored.type != 12 &&
                item.stored.type != 74 &&
                std::ranges::none_of(
                    keys,
                    [&](unsigned other)
                    {
                        return defs.at(other).label() == item.label();
                    }))
            {
                keys.push_back(key);
                if (keys.size() == 3)
                {
                    break;
                }
            }
        }
        check(keys.size() == 3, "Three different installed item templates fit the VGA test");
        bytes.insert(bytes.end(),
                     {39, 0, 1, 0, 2, 0, 3, 0, 1, 0, static_cast<std::uint8_t>(keys[0])});
        if (clear)
        {
            bytes.push_back(28);
        }
        bytes.insert(bytes.end(),
                     {39, 0, 2, 0, 3, 0, 4, 0, 2, 0, static_cast<std::uint8_t>(keys[1]), 0,
                      static_cast<std::uint8_t>(keys[2]), 36, 0});
        auto script = std::make_shared<por::EclProgram>(
            por::EclProgram::decode(bytes, "repeated VGA treasure", game));
        auto resources = std::make_shared<por::PhlanResources>(*world.resources());
        resources->opening_script.reset();
        resources->programs[0] = script;
        por::RolfTourSession site({}, script, {}, memory.origin + 20, {}, resources);
        site.campaign_party(party);
        const auto advance = [](por::RolfTourSession &town)
        {
            for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
            {
                town.advance(.5);
            }
        };
        advance(site);
        check(site.explore(por::ExplorationCommand::look), "The party triggers two VGA grants");
        advance(site);
        check(site.snapshot().dialogue.find("Loot is retained") != std::string::npos,
              "A full purse defers all the scripted items and coins");
        const auto saved = encode_campaign(*party, &site, "deferred", game);
        auto load = decode_campaign(saved, *party->character_rules(), party->rule_module(),
                                    "deferred", &site);
        party->restore(std::move(load.party));
        auto restored = std::move(*load.town);
        restored.attach_restored_party(party);
        check(saved == encode_campaign(*party, &restored, "deferred", game),
              "The entire deferred pile round-trips before collection");
        party->set_wealth({});
        check(restored.explore(por::ExplorationCommand::look),
              "The party returns with room for the stored reward");
        advance(restored);
        // Starting the second event first pays the earlier deferred grant into
        // the pack. Its own separate COMBAT puts a fresh grant onto the floor.
        const auto award = whole_coins((clear ? 2U : 3U) * rates.worth[4],
                                       rates.worth[rates.price_coin], CoinRounding::up);
        check(party->state().wealth[rates.price_coin] == 2 * award &&
                  party->state().wealth[5] == 2 * (clear ? 3u : 5u) &&
                  party->state().wealth[6] == 2 * (clear ? 4u : 7u),
              "The deferred and new awards each pay their converted coins, gems and jewelry");
        const auto &claimed = restored.snapshot().loot_taken;
        check(!claimed.empty() && claimed.front().items.size() == (clear ? 2u : 3u),
              "Returning with room grants every stored item from the earlier event");
        for (std::size_t n = 0; n < claimed.front().items.size(); ++n)
        {
            check(claimed.front().items[n] == defs.at(keys[2 - n]).label(),
                  "The saved items retain native list order");
        }
        check(restored.treasure_pile().size() == (clear ? 2u : 3u),
              "Each surviving treasure entry appears once after reloading");
        for (unsigned n = 0; n < restored.treasure_pile().size(); ++n)
        {
            check(restored.treasure_pile()[n].label() == defs.at(keys[2 - n]).label(),
                  "VGA items are shown in native list order");
        }
    }
}

void play_rewards(GoldBoxGame game)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        std::cout << game_title(game) << " is not installed.\n";
        return;
    }
    const auto world = load_campaign(folder, game, {&repository_encounters()});
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    const auto content = load_original_content(folder, game);
    auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    for (unsigned n = 0; n < 3; ++n)
    {
        CharacterCreator creator(creation, 25 + n);
        creator.select(rules::CreationField::race, krynn_game(game) ? "krynn_human" : "human");
        creator.select(rules::CreationField::character_class, "fighter");
        creator.name("Soldier " + std::to_string(n + 1));
        test::walk_original_creation(creator);
        const auto id = party->add_pc(creator.create_character());
        auto draft = party->member(id).character.creation_data();
        while (creation->ability_score(draft, rules::Ability::strength).value() > 15)
        {
            draft = creation->modified(draft, rules::ModifyRow::strength, rules::ModifyStep::lower);
        }
        party->modify(id, draft);
    }
    const auto initial = party->checkpoint();
    recipients_and_coins(game, party, initial, world);
    if (game == GoldBoxGame::pools_of_darkness)
    {
        web_dimension_reward(party, initial, world);
        myth_drannor_grants_blessed_bolts(party, initial, world);
    }
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        accumulated_vga_grants(game, party, initial, world);
    }
    auto resources = world.resources();
    unsigned indoor_map = 0;
    if (krynn_game(game))
    {
        // Dark Queen stores its MONST.GLB catalog in the root, independently
        // of its GEO.GLB dungeon. The EGA games keep monsters in the district.
        indoor_map = game == GoldBoxGame::champions_of_krynn ? 49U
                     : game == GoldBoxGame::death_knights_of_krynn ? 36U
                     : resources->districts.upper_bound(0)->first;
        if (game != GoldBoxGame::dark_queen_of_krynn)
        {
            resources = resources->districts.at(indoor_map);
        }
    }
    if (resources->encounter_creatures.empty())
    {
        const auto area =
            std::ranges::find_if(resources->districts,
                                 [](const auto &entry)
                                 {
                                     return !entry.second->encounter_creatures.empty();
                                 });
        check(area != resources->districts.end(),
              "An installed area contains native monster records");
        resources = area->second;
    }
    auto enemies = std::make_shared<por::PhlanResources>(*resources);
    enemies->opening_script.reset();
    enemies->monsters.reset();
    const auto found = std::ranges::find_if(enemies->encounter_creatures,
                                            [](const auto &entry)
                                            {
                                                return entry.first > 0 && entry.first < 255 &&
                                                       entry.second.stored.rolled_hit_points > 0;
                                            });
    check(found != enemies->encounter_creatures.end(),
          "The area has a monster for the postcombat test");
    unsigned icon = 0;
    while (
        icon < 255 &&
        !(enemies->dark_queen
              ? enemies->dark_queen->icons.icon(icon, {}).has_value()
              : por::creature_art(enemies->combat_archive, icon, nullptr, false, game).has_value()))
    {
        ++icon;
    }
    check(icon < 255, "The area has a native combat icon");
    auto &monster = found->second;
    monster.stored.base_xp_award = 31;
    monster.stored.xp_per_hit_point = 0;
    monster.stored.wealth = {};
    monster.equipment.clear();
    auto root = std::make_shared<por::PhlanResources>(*enemies);
    if (indoor_map)
    {
        // The wilderness controller permits Look only after LOAD FILES has
        // selected a 3D district. Keep both the installed map and its combat assets.
        root = std::make_shared<por::PhlanResources>(*world.resources());
        root->opening_script.reset();
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            root->encounter_creatures = enemies->encounter_creatures;
        }
        else
        {
            root->districts[indoor_map] = enemies;
        }
    }
    if (vga_engine(game))
    {
        // Each title's installed enemy table, with one visible packing difference
        // for the losing monster. Its purse remains available in either outcome.
        auto drops = std::make_shared<por::PhlanResources>(*enemies);
        auto &enemy = drops->encounter_creatures.at(found->first);
        enemy.stored.wealth[3] = 3;
        por::Equipment sword;
        sword.stored.type = 8;
        sword.stored.stored_name = "Packed weapon";
        sword.stored.write_item_fields();
        sword.base = world.resources()->item_templates.at(8);
        enemy.equipment = {sword};
        por::RolfTourSession battlefield({}, reward_script(game, found->first, icon, false), {},
                                         por::ecl_memory(game).origin + 20, {}, drops);
        const auto survives = test::TourAccess::encounter_loot(battlefield, 0, found->first, false);
        const auto destroyed = test::TourAccess::encounter_loot(battlefield, 0, found->first, true);
        check(survives.items.size() == 1 && destroyed.items.empty() &&
                  survives.wealth == destroyed.wealth && destroyed.wealth[3] == 3,
              "A disintegrated monster keeps its native purse in loot but leaves no equipment");

        const auto owner = party->selected();
        party->take_item(owner, sword);
        sword.stored.stored_name = "Readied weapon";
        party->take_item(owner, sword);
        const auto worn = party->member(owner).character.inventory().items().back().id;
        (void)party->equip(owner, worn);
        const auto purse = party->state().wealth;
        party->begin_combat();
        rules::Snapshot outcome;
        outcome.identity = party->identity();
        outcome.outcome = rules::Outcome::victory;
        // The member has already been raised in the fight after losing the gear.
        const auto &hero = party->member(owner);
        rules::CombatantView revived;
        revived.id = owner;
        revived.side = rules::Side::party;
        revived.hit_points = hero.vitals.hit_points;
        revived.max_hit_points = hero.character.sheet().hit_points;
        revived.persistent = hero.vitals;
        revived.equipment_destroyed = true;
        outcome.combatants.push_back(revived);
        party->apply_combat(outcome);
        party->apply_combat(outcome);
        party->end_combat();
        const auto save = encode_campaign(*party, nullptr, "disintegrate", game);
        party->restore(decode_campaign(save, *party->character_rules(), party->rule_module(),
                                       "disintegrate", nullptr)
                           .party);
        const auto &restored = party->member(owner);
        check(
            restored.character.inventory().empty() && restored.item_sources.empty() &&
                restored.equipped.empty() && restored.vitals.hit_points > 0 &&
                party->state().wealth == purse,
            "Repeated settlement and loading a raised member preserve the purse and empty inventory");
        party->restore(initial);
    }
    const bool check_ammunition =
        game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::dark_queen_of_krynn;
    if (check_ammunition)
    {
        por::Equipment ammunition;
        ammunition.stored.type = game == GoldBoxGame::pool_of_radiance ? 73 : 30;
        ammunition.stored.magic_bonus = 2;
        ammunition.stored.stack_size = 24;
        ammunition.stored.stored_name = "Packed enchanted arrows";
        ammunition.stored.write_item_fields();
        ammunition.base = root->item_templates.at(ammunition.stored.type);
        por::Equipment reward;
        reward.stored.type = game == GoldBoxGame::pool_of_radiance ? 36 : 18;
        reward.stored.stored_name = "Scripted weapon";
        reward.stored.write_item_fields();
        reward.base = root->item_templates.at(reward.stored.type);
        auto ordinary = ammunition;
        ordinary.stored.magic_bonus = 0;
        ordinary.stored.stored_name = "Packed ordinary arrows";
        ordinary.stored.write_item_fields();
        root->encounter_creatures.at(found->first).equipment = {ammunition, ordinary};
        root->treasure[124] = {ammunition, reward, ordinary};
        root->item_definitions[249] = ammunition;
        root->item_definitions[250] = reward;
    }
    for (const auto &[with_monster, with_jewel, flight] :
         {std::tuple{true, true, false}, std::tuple{true, false, false},
          std::tuple{false, true, false}, std::tuple{true, true, true}})
    {
        auto start = initial;
        start.slots[2] = {};
        party->restore(std::move(start));
        const auto script =
            reward_script(game, with_monster ? std::optional<unsigned>(found->first) : std::nullopt,
                          icon, with_jewel, check_ammunition);
        root->programs[0] = script;
        por::RolfTourSession site({}, script, {}, por::ecl_memory(game).origin + 20, {}, root);
        site.campaign_party(party);
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            test::TourAccess::dark_queen_combat_set(site, 1);
        }
        const auto advance = [&]
        {
            for (int n = 0; n < 100 && site.snapshot().phase == por::TourPhase::running; ++n)
            {
                site.advance(.5);
            }
        };
        advance();
        if (indoor_map)
        {
            test::TourAccess::enter_indoor_map(site, indoor_map);
            test::TourAccess::place(site, {0, 0, por::MapDirection::north});
        }
        check(site.explore(por::ExplorationCommand::look),
              std::string(game_title(game)) + " runs TREASURE and COMBAT");
        advance();
        if (with_monster)
        {
            if (site.monster_picture())
            {
                check(site.start_encounter(), "Dismiss the monster close-up");
            }
            check(site.pending_encounter().has_value(),
                  std::string(game_title(game)) + " starts the fight, phase " +
                      std::to_string(static_cast<int>(site.snapshot().phase)) + " " +
                      site.snapshot().dialogue + " " + site.snapshot().diagnostic);
            rules::Snapshot result;
            result.identity = party->identity();
            result.outcome = flight ? rules::Outcome::fled : rules::Outcome::victory;
            for (const auto id : party->state().slots)
            {
                if (!id)
                {
                    continue;
                }
                const auto &member = party->member(id);
                result.combatants.push_back({.id = id,
                                             .side = rules::Side::party,
                                             .hit_points = member.vitals.hit_points,
                                             .max_hit_points = member.character.sheet().hit_points,
                                             .persistent = member.vitals,
                                             .fled = flight});
            }
            result.combatants.push_back(
                {.id = 1000, .side = rules::Side::opposition, .hit_points = 0, .dead = true});
            check(site.resolve_combat(result),
                  std::string(game_title(game)) +
                      " accepts the encounter result: " + site.snapshot().diagnostic);
        }
        if (check_ammunition && !flight)
        {
            const auto &pile = site.treasure_pile();
            const auto expected_stacks =
                static_cast<int>(with_jewel) + static_cast<int>(with_monster);
            check(std::ranges::count_if(pile,
                                        [game](const auto &item)
                                        {
                                            return original_item::is_ammunition(game,
                                                                                item.stored) &&
                                                   item.stored.magic_bonus == 2;
                                        }) == expected_stacks &&
                      pile.size() ==
                          static_cast<std::size_t>(expected_stacks) + (with_jewel ? 1u : 0u) &&
                      std::ranges::none_of(site.treasure_pile(),
                                           [game](const auto &item)
                                           {
                                               return original_item::is_mundane_ammunition(
                                                   game, item.stored);
                                           }),
                  std::string(game_title(game)) + " keeps enchanted scripted and monster ammo: " +
                      std::to_string(site.treasure_pile().size()) + " items, jewelry=" +
                      std::to_string(with_jewel) + ", monster=" + std::to_string(with_monster) +
                      ", dialogue=" + site.snapshot().dialogue);
        }
        // In Original Rules each +2 stack contributes 800 treasure XP.
        const unsigned enchanted_xp =
            check_ammunition ? (with_monster ? 800U : 0U) + (with_jewel ? 800U : 0U) : 0U;
        const unsigned share =
            flight ? 0 : ((with_monster ? 31U : 0U) + (with_jewel ? 2200U : 0U) + enchanted_xp) / 2;
        for (std::size_t n = 0; n < 2; ++n)
        {
            const auto &m = initial.roster[n];
            check(party->member(m.id).experience == m.experience + share,
                  std::string(game_title(game)) + " gives the native combined XP " +
                      std::to_string(share) + " for monster=" + std::to_string(with_monster) +
                      " jewelry=" + std::to_string(with_jewel) +
                      " flight=" + std::to_string(flight));
        }
        check(party->state().wealth[6] == initial.wealth[6] + (with_jewel && !flight ? 1 : 0),
              "Picking up the jewel and paying its experience are independent");
        if (game == GoldBoxGame::pool_of_radiance && with_monster && !with_jewel)
        {
            test::TourAccess::defer_loot(
                site, test::TourAccess::encounter_loot(site, 0, found->first, false));
            const auto saved = encode_campaign(*party, &site, "deferred ammunition", game);
            auto decoded = decode_campaign(saved, *party->character_rules(), party->rule_module(),
                                           "deferred ammunition", &site);
            party->restore(std::move(decoded.party));
            decoded.town->attach_restored_party(party);
            check(encode_campaign(*party, &*decoded.town, "deferred ammunition", game) == saved,
                  "Deferred enchanted monster loot survives a save and reload");
        }
    }
    std::cout << game_title(game) << " battle settlement passed.\n";
}
} // namespace

int main()
{
    try
    {
        for (const auto game : gold_box_games)
        {
            if (realms_game(game) || krynn_game(game))
            {
                play_rewards(game);
            }
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
