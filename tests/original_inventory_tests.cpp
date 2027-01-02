#include "installed_games.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/dice.h"
#include "opengold/ecl_address.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/vault_service.h"
#include "opengold/original_content.h"
#include "original_creation_support.h"
#include "repository_data.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace
{
using namespace opengold;
using test::check;

std::shared_ptr<const por::EclProgram> service_script(GoldBoxGame game, bool temple)
{
    const auto memory = por::ecl_memory(game);
    const auto target = memory.origin + 21;
    const auto flag =
        por::game_address(temple ? por::ecl_temple_service : por::ecl_shop_service, game).location;
    std::vector<std::uint8_t> bytes(memory.record_header_size, 0);
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(target),
                                   static_cast<std::uint8_t>(target >> 8)});
    }
    // SAVE 1 into the native service flag, COMBAT without monsters, END.
    bytes.insert(bytes.end(), {0, 9, 0, 1, 1, static_cast<std::uint8_t>(flag),
                               static_cast<std::uint8_t>(flag >> 8), 36, 0});
    return std::make_shared<por::EclProgram>(
        por::EclProgram::decode(bytes, "shop or temple", game));
}

void settle(por::RolfTourSession &site)
{
    for (unsigned n = 0; n < 100 && site.snapshot().phase == por::TourPhase::running; ++n)
    {
        site.advance(.5);
    }
}

void choose(por::RolfTourSession &site, std::string label)
{
    const auto &choices = site.snapshot().choices;
    const auto item = std::ranges::find(choices, label);
    check(item != choices.end(), "The menu offers " + label + ": " + site.snapshot().dialogue);
    check(site.choose(site.snapshot().continue_ticket,
                      static_cast<std::size_t>(item - choices.begin())),
          "The party chooses " + label);
}

void trading_a_scroll_warns_about_pending_scribing()
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    constexpr unsigned scroll_type = 39;
    original::Content content;
    content.game = game;
    content.item_types.resize(scroll_type + 1);
    auto &scroll_template = content.item_types[scroll_type];
    scroll_template.worn_location = 11;
    por::Equipment scroll;
    scroll.stored.type = scroll_type;
    scroll.stored.stack_size = 1;
    scroll.base = scroll_template;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    CampaignParty party(original::rules_module(std::move(content)), creation);
    const auto add_member = [&](const char *name)
    {
        return test::add_original_character(party, creation, {25, "human", "magic_user", name});
    };
    const auto giver = add_member("Giver");
    const auto taker = add_member("Taker");

    // Pool's Magic Missile is spell 15. The high bit marks it for scribing.
    scroll.stored.effect_codes[0] = 15;
    scroll.stored.write_item_fields();
    party.take_item(giver, scroll);
    const auto plain = party.member(giver).character.inventory().items().back().id;
    scroll.stored.effect_codes[0] = 0x80 | 15;
    scroll.stored.write_item_fields();
    party.take_item(giver, scroll);
    const auto marked = party.member(giver).character.inventory().items().back().id;
    const auto before = encode_campaign(party, nullptr, "pending scribing");
    check(party.can_trade_item(giver, marked) && party.trade_loses_scribing(giver, marked) &&
              !party.trade_loses_scribing(giver, plain) && !party.trade_loses_scribing(giver, 0),
          "Only a carried scroll marked for scribing warns before a trade");
    check(encode_campaign(party, nullptr, "pending scribing") == before,
          "Querying whether a trade loses scribing does not transfer it");
    party.trade_item(giver, plain, taker);
    check(!party.member(giver).character.inventory().find(plain) &&
              party.trade_loses_scribing(giver, marked) &&
              party.member(taker).character.inventory().items().size() == 1,
          "Trading the unmarked scroll leaves the marked scroll and its pending spell behind");
}

void a_readied_bag_holds_pools_packed_gear()
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        return;
    }
    auto world = load_campaign(folder, game, {&repository_encounters()});
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, game)), creation);
    CharacterCreator creator(creation, 25);
    creator.select(rules::CreationField::race, "human");
    creator.select(rules::CreationField::character_class, "fighter");
    creator.name("Carrier");
    test::walk_original_creation(creator);
    auto draft = creator.create_character().creation_data();
    auto scores = creator.sheet().scores;
    scores[rules::Ability::strength] = 10;
    creation->set_rolled_scores(draft, scores);
    const auto id = party->add_pc(Character(*creation, draft, {}));
    world.campaign_party(party);
    party->add_coins(Coin::gold, 5);
    // Pool gdconsts.pas template 18, the Bag of Holding.
    por::Equipment bag;
    bag.stored.type = 73;
    bag.stored.name_components = {186, 167, 73};
    bag.stored.value = 25000;
    bag.stored.weight = 150;
    bag.base = world.resources()->item_templates.at(bag.stored.type);
    bag.stored.write_item_fields();
    party->take_item(id, bag);
    const auto bag_id = party->member(id).character.inventory().items().back().id;
    const auto item = [&](unsigned weight)
    {
        por::Equipment result;
        result.stored.type = 36;
        result.stored.name_components[2] = 36;
        result.base = world.resources()->item_templates.at(result.stored.type);
        result.stored.weight = static_cast<std::uint16_t>(weight);
        result.stored.write_item_fields();
        return result;
    };
    party->take_item(id, item(1300));
    const auto packed = party->checkpoint();
    check(party->carrying_capacity(id) == 150 && party->carried_weight(id) == 14500,
          "Strength 10 carries 1,500 native weight units");
    test::rejects(
        [&]
        {
            party->purchase(id, item(100), 5);
        });
    check(party->purse_gold() == 5 && party->member(id).character.inventory().items().size() == 2,
          "An unaffordable load takes no payment and creates no record");
    test::TourAccess::offer_loot(world, {.items = {item(100)}, .reward_id = "holding:reward"});
    check(!world.take_treasure(world.snapshot().continue_ticket, 0) &&
              world.treasure_pile().size() == 1,
          "The overweight item remains on the ground");
    (void)party->equip(id, bag_id);
    check(party->carried_weight(id) == 1500 &&
              world.take_treasure(world.snapshot().continue_ticket, 0) &&
              world.treasure_pile().empty(),
          "Readying the bag permits the same original loot and keeps the readied-weight floor");
    party->purchase(id, item(100), 5);
    check(party->purse_gold() == 0, "The same weight can also be bought while the bag is readied");
    party->restore(packed);
    (void)party->equip(id, bag_id);
    test::rejects(
        [&]
        {
            party->take_item(id, item(1351));
        });
    party->take_item(id, item(1350));
    // Each addition fits at the time it is taken, until the 5,000-unit allowance fills.
    for (unsigned n = 0; n < 3; ++n)
    {
        party->take_item(id, item(1000));
    }
    check(party->carried_weight(id) == 8000,
          "The bag discounts at most 5,000 units of packed gear");
}

void acquisitions_respect_the_native_record_cap(GoldBoxGame game, por::RolfTourSession &world,
                                                const std::shared_ptr<CampaignParty> &owner,
                                                MemberId id)
{
    auto &party = *owner;
    const auto snapshot = party.checkpoint();
    por::Equipment item;
    item.stored.type = 36;
    item.stored.name_components[2] = 36;
    item.stored.value = 1;
    item.stored.weight = 1;
    item.base = world.resources()->item_templates.at(36);
    item.stored.write_item_fields();
    auto arrows = item;
    arrows.stored.name_components[2] = 22;
    arrows.stored.stack_size = 10;
    arrows.stored.write_item_fields();
    world.campaign_party(owner);
    party.set_wealth({0, 0, 0, 100, 100, 0, 0});
    for (unsigned i = 0; i < 14; ++i)
    {
        party.take_item(id, item);
    }
    party.take_item(id, arrows);
    test::TourAccess::offer_shop_stock(world, {item});
    check(world.buy(world.snapshot().continue_ticket, 0), "The shop supplies the sixteenth record");
    const auto full = party.checkpoint();
    const auto items = [&]
    {
        return party.member(id).character.inventory().items();
    };
    check(items().size() == 16 && !world.buy(world.snapshot().continue_ticket, 0) &&
              party.state().wealth == full.wealth && items().size() == 16,
          std::string(game_title(game)) +
              " rejects a seventeenth separate shop record without charging");
    test::TourAccess::offer_loot(world, {.items = {item}, .reward_id = "pack:ordinary"});
    check(!world.take_treasure(world.snapshot().continue_ticket, 0) &&
              world.treasure_pile().size() == 1,
          "Full-pack rejection leaves the original item in the treasure pile");
    party.drop(id, items().front().id);
    check(world.take_treasure(world.snapshot().continue_ticket, 0) && world.treasure_pile().empty(),
          "After releasing a slot the same treasure can be collected");
    party.restore(full);
    const bool joins = game == GoldBoxGame::pools_of_darkness ||
                       game == GoldBoxGame::treasures_of_the_savage_frontier ||
                       game == GoldBoxGame::death_knights_of_krynn ||
                       game == GoldBoxGame::dark_queen_of_krynn;
    test::TourAccess::offer_shop_stock(world, {arrows});
    check(world.buy(world.snapshot().continue_ticket, 0) == joins && items().size() == 16,
          "Only the later games join an incoming compatible shop stack in a full pack");
    if (joins)
    {
        check(items().back().quantity == 20 &&
                  party.member(id).item_sources.at(items().back().id).stored.stack_size == 20,
              "Native and campaign quantities both contain the merged shop record");
        arrows.stored.stack_size = 250;
        arrows.stored.write_item_fields();
        test::TourAccess::offer_loot(world, {.items = {arrows}, .reward_id = "pack:overflow"});
        check(world.take_treasure(world.snapshot().continue_ticket, 0) && items().size() == 17 &&
                  items()[15].quantity + items()[16].quantity == 270 &&
                  (items()[15].quantity == 255 || items()[16].quantity == 255),
              "The native duplicate exception at sixteen keeps both records of a 255 overflow");
        const auto saved = encode_campaign(party, nullptr, "full pack", game);
        party.restore(decode_campaign(saved, *party.character_rules(), party.rule_module(),
                                      "full pack", nullptr)
                          .party);
        check(items().size() == 17, "A legitimately oversized pack survives loading");
    }
    else
    {
        check(party.state().wealth == full.wealth, "Earlier shop retains the full pack's money");
    }
    party.restore(snapshot);
}

por::Equipment dart_bundle(const por::RolfTourSession &world)
{
    por::Equipment dart;
    dart.stored.type = 9;
    dart.stored.stored_name = "Dart";
    dart.stored.stack_size = 4;
    dart.stored.weight = 5;
    dart.stored.write_item_fields();
    dart.base = world.resources()->item_templates.at(dart.stored.type);
    return dart;
}

void use_and_reload_darts(CampaignParty &party, MemberId buyer, std::uint64_t id, unsigned quantity)
{
    const auto initial_records = party.member(buyer).character.inventory().items().size();
    rules::Encounter encounter;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    encounter.participants = party.participants();
    encounter.participants.front().cell = {1, 2};
    original::Combatant goblin;
    goblin.hit_points = goblin.max_hit_points = 1;
    goblin.armor_class = 20;
    encounter.participants.push_back(
        {99, "goblin", "Goblin", rules::Side::opposition, {4, 2}, goblin.encode()});
    auto fight = party.rule_module().create(std::move(encounter), 181);
    party.begin_combat();
    const auto commands = fight->legal_commands();
    const auto aim =
        std::ranges::find_if(commands,
                             [](const rules::Command &command)
                             {
                                 return command.verb == "throw" && command.target == 99;
                             });
    check(aim != commands.end() && fight->submit(*aim) && fight->projectile_cues().size() == 1,
          "A lethal dart spends only one throw on its target");
    party.apply_combat(fight->snapshot());
    party.end_combat();
    const auto &inventory = party.member(buyer).character.inventory();
    const auto after = inventory.find(id);
    check(after && after->get().quantity == quantity - 1 &&
              inventory.items().size() == initial_records &&
              party.member(buyer).equipped == std::vector{id},
          "Combat consumes one dart from the same readied stack");
    const auto saved = encode_campaign(party, nullptr, "darts");
    const auto loaded =
        decode_campaign(saved, *party.character_rules(), party.rule_module(), "darts", nullptr);
    const auto restored = std::ranges::find(loaded.party.roster, buyer, &PartyMember::id);
    check(restored != loaded.party.roster.end(),
          "Reload preserves the fighter who bought the darts");
    const auto stack = restored->character.inventory().find(id);
    check(stack && stack->get().quantity == quantity - 1 &&
              restored->character.inventory().items().size() == initial_records &&
              restored->equipped == std::vector{id},
          "Reload preserves the readied dart stack and its remaining count");
}

void purchased_darts_keep_the_readied_stack(por::RolfTourSession &world, CampaignParty &party,
                                            MemberId buyer)
{
    const auto previous = party.checkpoint();
    const auto dart = dart_bundle(world);
    party.purchase(buyer, dart, 0);
    const auto id = party.member(buyer).character.inventory().items().back().id;
    party.equip(buyer, id, rules::EquipmentOperation::equip);
    party.purchase(buyer, dart, 0);
    const auto count = [&]
    {
        const auto stack = party.member(buyer).character.inventory().find(id);
        check(stack.has_value(), "The original dart stack retains its inventory ID");
        return stack->get().quantity;
    };
    check(count() == 8 && party.member(buyer).character.inventory().items().size() == 1 &&
              party.member(buyer).equipped == std::vector{id},
          "Buying another four darts extends the original readied stack");
    auto enchanted = dart;
    enchanted.stored.magic_bonus = 1;
    enchanted.stored.write_item_fields();
    party.purchase(buyer, enchanted, 0);
    check(count() == 8 && party.member(buyer).character.inventory().items().size() == 2,
          "Enchanted darts stay separate from ordinary ones");

    use_and_reload_darts(party, buyer, id, 8);
    party.restore(previous);
}

void joined_darts_keep_the_readied_stack(
    const por::RolfTourSession &world, const std::shared_ptr<const rules::CharacterRules> &creation,
    const std::filesystem::path &folder)
{
    CampaignParty party(
        original::rules_module(load_original_content(folder, GoldBoxGame::pool_of_radiance)),
        creation);
    const auto member =
        test::add_original_character(party, creation, {25, "human", "magic_user", "Dart thrower"});
    const auto dart = dart_bundle(world);
    for (unsigned pack = 0; pack < 15; ++pack)
    {
        party.take_item(member, dart, ItemAcquisition::native_import);
    }
    const auto &before = party.member(member).character.inventory();
    check(before.items().size() == 15, "The magic-user carries fifteen original packs");
    const auto id = before.items().front().id;
    party.join_like_items(member, id);
    party.equip(member, id, rules::EquipmentOperation::equip);
    use_and_reload_darts(party, member, id, 60);
}

// Take All evens out the loads through the games' own pickup, which joins
// stacks in four of them.
void share_a_native_pile(por::RolfTourSession &world, CampaignParty &party, MemberId first)
{
    const auto before = party.checkpoint();
    const auto second = party.add_pc(party.member(first).character);
    const auto third = party.add_pc(party.member(first).character);
    std::vector<por::Equipment> pile;
    for (unsigned index = 0; index < 24; ++index)
    {
        por::Equipment item;
        const bool arrows = index % 3 == 0;
        item.stored.type = 36;
        item.stored.name_components[2] = arrows ? 22 : 36;
        item.stored.weight = static_cast<std::uint16_t>(arrows ? 1 : 20 + index);
        item.stored.value = 10;
        item.stored.stack_size = arrows ? 10 : 0;
        item.base = world.resources()->item_templates.at(36);
        item.stored.write_item_fields();
        pile.push_back(std::move(item));
    }
    const auto started = std::chrono::steady_clock::now();
    const auto taken = party.take_all_loot(pile, {}, false);
    const auto spent = std::chrono::steady_clock::now() - started;
    check(taken.size() == pile.size(), "The party carries the whole pile");
    const auto [least, most] = std::minmax(
        {party.carried_weight(first), party.carried_weight(second), party.carried_weight(third)});
    // The three carry alike, so equal weights are equal shares.
    check(most - least <= 200, "Three alike share the pile evenly: " + std::to_string(least) +
                                   " to " + std::to_string(most));
    check(spent < std::chrono::seconds(2), "Take All stays responsive");
    party.restore(before);
}

void split_join_and_trade_native_items(GoldBoxGame game, por::RolfTourSession &world,
                                       CampaignParty &party, MemberId first)
{
    const auto initial = party.checkpoint();
    const auto &creation = *party.character_rules();
    const auto recipient = party.add_pc(party.member(first).character);
    auto gear = [&](unsigned count)
    {
        por::Equipment item;
        item.stored.type = 36;
        item.stored.name_components[2] = 36;
        item.stored.weight = 1;
        item.stored.value = 1;
        item.stored.stack_size = static_cast<std::uint8_t>(count);
        item.base = world.resources()->item_templates.at(36);
        item.stored.write_item_fields();
        return item;
    };
    for (unsigned count : {5U, 42U})
    {
        const auto before = party.checkpoint();
        party.take_item(first, gear(count));
        const auto stack = party.member(first).character.inventory().items().back().id;
        (void)party.equip(first, stack);
        party.take_item(first, gear(0)); // An unrelated pack entry after the split stack.
        const auto half = party.halve_item(first, stack);
        const auto entries = party.member(first).character.inventory().items();
        check(entries[0].id == stack && entries[0].quantity == count - count / 2 &&
                  entries[1].id == half && entries[1].quantity == count / 2 &&
                  party.member(first).equipped == std::vector<std::uint64_t>{stack} &&
                  party.member(first).item_sources.at(half).stored.readied_raw == 0,
              "Halve leaves the original readied and places its new half immediately after it");
        test::rejects(
            [&]
            {
                party.trade_item(first, stack, recipient);
            });
        test::rejects(
            [&]
            {
                party.trade_item(first, half, first);
            });
        party.trade_item(first, half, recipient);
        check(!party.member(first).character.inventory().find(half) &&
                  party.member(recipient).character.inventory().items().back().quantity ==
                      count / 2,
              "A companion receives exactly the selected half");
        const auto saved = encode_campaign(party, nullptr, "pack trade", game);
        party.restore(
            decode_campaign(saved, creation, party.rule_module(), "pack trade", nullptr).party);
        const auto moved = party.member(recipient).character.inventory().items().back().id;
        party.trade_item(recipient, moved, first);
        test::rejects(
            [&]
            {
                party.join_like_items(first, stack);
            });
        party.unequip(first, stack);
        const auto returned = party.member(first).character.inventory().items().back().id;
        party.equip(first, returned, rules::EquipmentOperation::equip);
        check(!party.pack_action_refusal(first, stack, PackAction::join).empty(),
              "A readied matching stack cannot be absorbed");
        party.unequip(first, returned);
        party.join_like_items(first, stack);
        const auto joined = encode_campaign(party, nullptr, "pack trade", game);
        party.restore(
            decode_campaign(joined, creation, party.rule_module(), "pack trade", nullptr).party);
        check(party.member(first).item_sources.at(stack).stored.stack_size == count &&
                  party.member(first).character.inventory().find(stack)->get().quantity == count,
              "Joining the returned half restores its selected native record");
        party.restore(before);
    }
    {
        const auto before_split = party.checkpoint();
        party.take_item(first, gear(5));
        const auto bundle = party.member(first).character.inventory().items().back().id;
        for (unsigned n = 1; n < 16; ++n)
        {
            party.take_item(first, gear(0));
        }
        const auto full = encode_campaign(party, nullptr, "full pack", game);
        test::rejects(
            [&]
            {
                (void)party.split_item(first, bundle, 4);
            });
        check(full == encode_campaign(party, nullptr, "full pack", game),
              "A split refused for lack of a free record preserves every item");
        party.drop(first, party.member(first).character.inventory().items().back().id);
        const auto before = encode_campaign(party, nullptr, "invalid quantities", game);
        for (const unsigned keep : {0, 5, 6})
        {
            test::rejects(
                [&]
                {
                    (void)party.split_item(first, bundle, keep);
                });
        }
        check(before == encode_campaign(party, nullptr, "invalid quantities", game),
              "Zero, full and oversized quantities leave the bundle untouched");
        const auto extra = party.split_item(first, bundle, 4);
        const auto &inventory = party.member(first).character.inventory();
        check(inventory.find(bundle)->get().quantity == 4 &&
                  inventory.find(extra)->get().quantity == 1,
              "Splitting uses the requested quantity and retains the original record");
        party.restore(before_split);
    }
    party.take_item(first, gear(1));
    auto item = party.member(first).character.inventory().items().back().id;
    test::rejects(
        [&]
        {
            party.halve_item(first, item);
        });
    auto charged = gear(0);
    charged.stored.effect_codes = {7, 3, 0};
    charged.stored.hidden_name_words = 3;
    charged.stored.cursed_raw =
        1; // Packed cursed gear may be traded under the DOS availability check.
    charged.stored.write_item_fields();
    party.take_item(first, charged);
    item = party.member(first).character.inventory().items().back().id;
    for (unsigned n = 0; n < 16; ++n)
    {
        party.take_item(recipient, gear(0));
    }
    const auto before = encode_campaign(party, nullptr, "rejected trade", game);
    test::rejects(
        [&]
        {
            party.trade_item(first, item, recipient);
        });
    check(before == encode_campaign(party, nullptr, "rejected trade", game),
          "A rejected trade cannot change either inventory or its serial numbers");
    party.drop(recipient, party.member(recipient).character.inventory().items().back().id);
    party.trade_item(first, item, recipient);
    const auto kept = party.member(recipient).character.inventory().items().back().id;
    check(party.member(recipient).item_sources.at(kept).stored.raw == charged.stored.raw,
          "A traded native record keeps its charges, identification and packed curse");
    const auto npc = party.recruit("test:native-trade", party.member(first).character, 90);
    party.take_item(npc, gear(5));
    const auto theirs = party.member(npc).character.inventory().items().back().id;
    test::rejects(
        [&]
        {
            party.trade_item(npc, theirs, first);
        });
    // The Options screen's Gifts to NPCs: a point of morale for each 100 gold
    // pieces an item handed to an NPC is worth; off, as in the originals.
    auto gift = [&](unsigned value)
    {
        auto valuable = gear(0);
        valuable.stored.value = static_cast<std::uint16_t>(value);
        valuable.stored.write_item_fields();
        party.take_item(first, valuable);
        return party.member(first).character.inventory().items().back().id;
    };
    party.trade_item(first, gift(500), npc);
    check(party.member(npc).morale == 90, "Off, a gift leaves an NPC's morale as the original");
    party.gifts_raise_npc_morale(true);
    const auto ring = gift(500);
    party.trade_item(first, ring, npc);
    check(party.member(npc).morale == 95, "On, a 500 gold gift raises an NPC's morale by 5");
    party.trade_item(first, gift(99), npc);
    party.trade_item(first, gift(5000), npc);
    check(party.member(npc).morale == 100,
          "A gift under 100 gold adds nothing, and morale stops at 100");
    auto fallen = party.checkpoint();
    auto &ally = *std::ranges::find(fallen.roster, npc, &PartyMember::id);
    ally.vitals.hit_points = 0;
    party.restore(std::move(fallen));
    party.trade_item(npc, ring, first);
    check(party.member(npc).morale == 95, "Taking a gift back costs what it gave");
    party.gifts_raise_npc_morale(false);
    party.trade_item(npc, theirs, first);
    while (party.member(first).character.inventory().items().size() < 16)
    {
        party.take_item(first, gear(0));
    }
    item = party.member(first).character.inventory().items()[1].id;
    test::rejects(
        [&]
        {
            party.halve_item(first, item);
        });
    party.restore(initial);
}

void linked_scrolls(GoldBoxGame game, por::RolfTourSession &world, CampaignParty &party,
                    MemberId donor)
{
    const auto initial = party.checkpoint();
    const auto recipient = party.add_pc(party.member(donor).character);
    por::Equipment bundle;
    bundle.base = world.resources()->item_templates.at(73);
    bundle.stored.type = 73;
    bundle.stored.stack_size = 3;
    bundle.stored.weight = 3;
    bundle.stored.value = 6;
    bundle.stored.stored_name = "Bundle of 3 Scrolls";
    for (unsigned n = 1; n <= 3; ++n)
    {
        auto &child = bundle.bundle_scrolls.emplace_back();
        child.stored.type = n == 2 ? 40 : 39;
        child.stored.value = static_cast<std::uint16_t>(n);
        child.stored.effect_codes = {static_cast<std::uint8_t>(n), 3, 0};
        child.stored.stored_name = "Scroll " + std::to_string(n);
        child.base = world.resources()->item_templates.at(child.stored.type);
        child.stored.write_item_fields();
    }
    bundle.stored.write_item_fields();
    party.take_item(donor, bundle, ItemAcquisition::native_import);
    const auto original = party.member(donor).character.inventory().items().back().id;
    const auto packed = party.checkpoint();
    auto full = packed;
    for (auto &member : full.roster)
    {
        if (member.id == recipient)
        {
            auto inventory = member.character.inventory();
            for (unsigned n = 0; n < 16; ++n)
            {
                const auto id = inventory.add({"packed", "Packed", 1, -1});
                (void)id;
            }
            member.character.replace_inventory(std::move(inventory));
        }
    }
    party.restore(std::move(full));
    test::rejects(
        [&]
        {
            party.trade_item(donor, original, recipient);
        });
    check(party.member(donor).item_sources.at(original).bundle_scrolls.size() == 3,
          "A rejected transfer leaves all linked scrolls in place");
    party.restore(packed);
    party.trade_item(donor, original, recipient);
    check(!party.member(donor).item_sources.contains(original),
          "The donor releases its complete scroll chain");
    const auto save = encode_campaign(party, nullptr, "bundle", game);
    party.restore(
        decode_campaign(save, *party.character_rules(), party.rule_module(), "bundle", nullptr)
            .party);
    const auto received = party.member(recipient).character.inventory().items().back().id;
    const auto &linked = party.member(recipient).item_sources.at(received).bundle_scrolls;
    check(linked.size() == 3 && linked[0].stored.raw == bundle.bundle_scrolls[0].stored.raw &&
              linked[1].stored.raw == bundle.bundle_scrolls[1].stored.raw &&
              linked[2].stored.raw == bundle.bundle_scrolls[2].stored.raw,
          "Trade and campaign reload preserve the three independent native records in order");
    por::VaultContents vault;
    vault.items.push_back(party.member(recipient).item_sources.at(received));
    const auto restored_vault = por::decode_vault(por::encode_vault(vault));
    check(restored_vault.items.front().bundle_scrolls[1].stored.raw == linked[1].stored.raw,
          "A separate vault file preserves its linked scroll records");
    const auto first = party.halve_item(recipient, received);
    const auto &holder = party.member(recipient);
    check(
        holder.item_sources.at(first).stored.raw == bundle.bundle_scrolls[0].stored.raw &&
            holder.item_sources.at(received).stored.value == 5 &&
            holder.item_sources.at(received).stored.weight == 2 &&
            holder.item_sources.at(received).bundle_scrolls.size() == 2,
        "Halving three unbundles the first scroll and retains the other two at their combined value");
    const auto second = party.halve_item(recipient, received);
    check(
        party.member(recipient).item_sources.at(second).stored.type == 40 &&
            party.member(recipient).item_sources.at(received).stored.type == 39 &&
            party.member(recipient).item_sources.at(received).bundle_scrolls.empty(),
        "Halving two promotes both underlying scrolls and retains the selected inventory identity");
    party.restore(initial);
}

void legacy_scroll_counts(por::RolfTourSession &world, CampaignParty &party, MemberId recipient)
{
    constexpr auto game = GoldBoxGame::secret_of_the_silver_blades;
    const auto initial = party.checkpoint();
    std::vector<std::uint64_t> ids;
    for (unsigned type : {39, 40})
    {
        por::Equipment item;
        item.base = world.resources()->item_templates.at(type);
        check(item.base.worn_location == 10, "Secret stores both scroll types in slot ten");
        item.stored.type = static_cast<std::uint8_t>(type);
        item.stored.stored_name = "Scroll";
        item.stored.effect_codes = {3, 2, 0};
        item.stored.write_item_fields();
        party.take_item(recipient, item);
        ids.push_back(party.member(recipient).character.inventory().items().back().id);
    }
    auto historical = party.checkpoint();
    for (auto &member : historical.roster)
    {
        if (member.id == recipient)
        {
            auto inventory = member.character.inventory();
            for (const auto id : ids)
            {
                inventory.set_quantity(id, 3);
            }
            member.character.replace_inventory(std::move(inventory));
        }
    }
    party.restore(std::move(historical));
    const auto current = encode_campaign(party, nullptr, "scrolls", game);
    for (unsigned version : {59, 60, 61, 62})
    {
        auto old = current;
        old.replace(old.find(' ') + 1, 2, std::to_string(version));
        const auto loaded =
            decode_campaign(old, *party.character_rules(), party.rule_module(), "scrolls", nullptr);
        const auto owner = std::ranges::find(loaded.party.roster, recipient, &PartyMember::id);
        for (const auto id : ids)
        {
            check(
                owner->character.inventory().find(id)->get().quantity == 1 &&
                    owner->item_sources.at(id).stored.effect_codes[1] == 2,
                "Earlier saves restore the physical scroll count without removing the second spell");
        }
    }
    party.restore(initial);
}

void settle_inventory_fixture(por::RolfTourSession &world, GoldBoxGame game)
{
    for (unsigned step = 0; !world.can_leave() && step < 500; ++step)
    {
        const auto &shown = world.snapshot();
        if (shown.phase == por::TourPhase::running)
        {
            world.advance(1);
        }
        else if (shown.phase == por::TourPhase::awaiting_continue)
        {
            world.continue_dialogue(shown.continue_ticket);
        }
        else if (shown.phase == por::TourPhase::treasure)
        {
            world.leave_treasure(shown.continue_ticket);
        }
        else if (shown.phase == por::TourPhase::shopping)
        {
            world.leave_shop(shown.continue_ticket);
        }
        else if (shown.phase == por::TourPhase::awaiting_input && !shown.choices.empty())
        {
            world.choose(shown.continue_ticket, 0);
        }
        else
        {
            break;
        }
    }
    check(world.can_leave(), std::string(game_title(game)) + " reaches free exploration " +
                                 std::to_string(static_cast<int>(world.snapshot().phase)) + " " +
                                 world.snapshot().dialogue);
}

void write_control_fixture(GoldBoxGame game, const std::filesystem::path &folder,
                           const std::filesystem::path &fixture_folder, por::RolfTourSession &world,
                           const std::shared_ptr<CampaignParty> &party, MemberId donor)
{
    por::Equipment stack;
    stack.stored.type = 36;
    stack.stored.stored_name = "Trade stack";
    stack.stored.stack_size = 5;
    stack.stored.weight = 1;
    stack.stored.write_item_fields();
    stack.base = world.resources()->item_templates.at(stack.stored.type);
    party->take_item(donor, stack);
    std::filesystem::create_directories(fixture_folder);
    world.campaign_party(party);

    if (game == GoldBoxGame::death_knights_of_krynn || game == GoldBoxGame::dark_queen_of_krynn)
    {
        // Use a native END in Gargath or Palanthas. The UI fixture requires
        // free exploration, without a fight or a campaign award.
        const unsigned script = game == GoldBoxGame::death_knights_of_krynn ? 36 : 4;
        const auto &program = *world.resources()->programs.at(script);
        const auto walk = por::walk_reachable(program);
        const auto end = std::ranges::find(walk.instructions, 0, &por::EclInstruction::opcode);
        check(end != walk.instructions.end(), "The installed district script reaches END");
        test::TourAccess::inspect_instruction(world, script, end->address);
    }

    settle_inventory_fixture(world, game);
    const auto saved = encode_campaign(*party, &world, campaign_asset_identity(folder), game);
    std::ofstream out(fixture_folder / (std::string(game_folder(game)) + ".ogs"), std::ios::binary);
    out << saved;
    check(out.good(), "The Godot inventory fixture is written");
}

void write_shop_trade_fixture(const std::filesystem::path &folder,
                              const std::filesystem::path &fixture_folder,
                              por::RolfTourSession &world, CampaignParty &party,
                              const std::shared_ptr<const rules::CharacterRules> &creation,
                              MemberId donor)
{
    const auto recipient =
        test::add_original_character(party, creation, {25, "human", "magic_user", "Recipient"});
    check(party.member(recipient).equipped.empty(), "The magic-user starts without armor");
    const auto dart = dart_bundle(world);
    for (unsigned stack = 0; stack < 15; ++stack)
    {
        party.take_item(recipient, dart, ItemAcquisition::native_import);
    }

    por::Equipment bracers;
    bracers.stored.type = 77; // Pool's Bracers, separate from its gauntlets.
    bracers.stored.magic_bonus = 4;
    bracers.stored.weight = 1;
    bracers.stored.value = 100;
    bracers.decoded_name = "Bracers AC 6";
    bracers.stored.write_item_fields();
    bracers.base = world.resources()->item_templates.at(bracers.stored.type);
    party.take_item(donor, bracers);
    const auto full_pack = party.state().slots[1];
    por::Equipment filler;
    filler.stored.type = 36;
    filler.stored.weight = 1;
    filler.stored.stored_name = "Pack filler";
    filler.stored.write_item_fields();
    filler.base = world.resources()->item_templates.at(filler.stored.type);
    auto sword = filler;
    sword.stored.stored_name = "Long Sword";
    sword.stored.weight = 2;
    sword.stored.value = 6;
    sword.stored.write_item_fields();
    party.take_item(donor, sword);
    const auto take_gear =
        [&](MemberId wearer, std::uint8_t type, const char *name, std::uint16_t weight, bool cursed)
    {
        por::Equipment gear;
        gear.stored.type = type;
        gear.stored.stored_name = name;
        gear.stored.weight = weight;
        gear.stored.value = 26;
        gear.stored.stack_size = 1;
        gear.stored.cursed_raw = cursed ? 1 : 0;
        gear.stored.write_item_fields();
        gear.base = world.resources()->item_templates.at(type);
        party.take_item(wearer, gear);
        return party.member(wearer).character.inventory().items().back().id;
    };
    const std::uint16_t chain_weight = 151;
    const auto leather = take_gear(donor, 50, "Leather Armor", 100, false);
    take_gear(donor, 55, "Chain Mail", chain_weight, false);
    take_gear(donor, 58, "Plate Mail", 400, true);
    party.equip(donor, leather, rules::EquipmentOperation::equip);
    take_gear(donor, 23, "Mace", 1, false);
    take_gear(donor, 43, "Long Bow", 1, false);
    take_gear(donor, 12, "Flail", 1, true);
    take_gear(donor, 59, "Shield", 1, false);
    por::Equipment unknown;
    unknown.stored.type = 23;
    unknown.stored.stored_name = "Unappraised Mace";
    unknown.stored.name_components[2] = 1;
    unknown.stored.hidden_name_words = 1;
    unknown.stored.magic_bonus = 3;
    unknown.stored.weight = 1;
    unknown.stored.write_item_fields();
    unknown.base = world.resources()->item_templates.at(unknown.stored.type);
    check(!unknown.identified(), "The hover fixture hides its magic bonus");
    party.take_item(donor, unknown);
    for (unsigned index = 0; index < 14; ++index)
    {
        party.take_item(full_pack, filler);
    }
    const auto burdened_chain = take_gear(full_pack, 55, "Chain Mail", chain_weight, false);
    party.equip(full_pack, burdened_chain, rules::EquipmentOperation::equip);
    auto heavy = filler;
    heavy.stored.stored_name = "Heavy pack filler";
    heavy.stored.weight =
        static_cast<std::uint16_t>(party.carrying_capacity(full_pack) * 10 - 14 - chain_weight);
    heavy.stored.write_item_fields();
    party.take_item(full_pack, heavy);
    const auto load = party.inventory_load(full_pack);
    check(load.carried == load.capacity && load.loaded_movement_feet < load.free_movement_feet,
          "The full pack reaches the rules' carrying limit and reduces movement");

    // Start on the street square outside Ashforge Arms (13, 8).
    for (const auto facing : {por::MapDirection::north, por::MapDirection::east,
                              por::MapDirection::south, por::MapDirection::west})
    {
        const auto x = static_cast<unsigned>(13 - por::step_x(facing));
        const auto y = static_cast<unsigned>(8 - por::step_y(facing));
        const auto &street = world.map().at(x, y);
        const auto side = por::index(facing);
        if (street.event_number() != 0 || street.doors[side] > 1 ||
            (street.walls[side] && !street.doors[side]))
        {
            continue;
        }
        test::TourAccess::place(world, {x, y, facing});
        const auto saved = encode_campaign(party, &world, campaign_asset_identity(folder),
                                           GoldBoxGame::pool_of_radiance);
        std::ofstream out(fixture_folder / "POOLRAD-shop-trade.ogs", std::ios::binary);
        out << saved;
        check(out.good(), "The shop trade fixture is written");
        return;
    }
    check(false, "The shop trade fixture has a street entrance");
}

// A magic-user's pack for the scroll dialog's check, in Pool of Radiance: a
// scroll of one spell cast on a member while exploring; one of several, with
// one such spell, one the reader may learn and one above its level; and one of
// spells cast only in a fight.
void write_scroll_dialog_fixture(const std::filesystem::path &folder,
                                 const std::filesystem::path &fixture_folder,
                                 por::RolfTourSession &world,
                                 const std::shared_ptr<const rules::CharacterRules> &creation)
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, game)), creation);
    const auto reader =
        test::add_original_character(*party, creation, {25, "human", "magic_user", "Reader"});
    const auto companion =
        test::add_original_character(*party, creation, {26, "human", "fighter", "Companion"});
    check(party->member(companion).vitals.hit_points > 0, "The reader has a member to cast on");
    party->select(PartySlot{0});

    const auto give_scroll = [&](const char *name, std::array<std::uint8_t, 3> spells)
    {
        por::Equipment scroll;
        scroll.stored.type = 61; // Pool's magic-user scroll.
        scroll.stored.stored_name = name;
        scroll.stored.effect_codes = spells;
        scroll.stored.weight = 1;
        scroll.stored.write_item_fields();
        scroll.base = world.resources()->item_templates.at(scroll.stored.type);
        party->take_item(reader, scroll);
    };

    constexpr std::uint8_t charm_person = 10, detect_magic = 11, enlarge = 12, magic_missile = 15,
                           fireball = 47, haste = 48, lightning_bolt = 51;
    give_scroll("Scroll of One Spell", {enlarge, 0, 0});
    give_scroll("Scroll of Mixed Spells", {fireball, detect_magic, magic_missile});
    give_scroll("Scroll of Battle Spells", {lightning_bolt, haste, charm_person});
    world.campaign_party(party);
    settle_inventory_fixture(world, game);
    // The Wayfarer's Rest has a safe room behind the door to the south.
    test::TourAccess::place(world, {4, 11, por::MapDirection::south});
    party->add_coins(Coin::gold, 100);
    const auto saved = encode_campaign(*party, &world, campaign_asset_identity(folder), game);
    std::ofstream out(fixture_folder / "POOLRAD-scroll-dialog.ogs", std::ios::binary);
    out << saved;
    check(out.good(), "The scroll dialog fixture is written");
}

void appraisal(GoldBoxGame game, const std::filesystem::path &fixture_folder)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        if (!fixture_folder.empty())
        {
            std::filesystem::remove(fixture_folder / (std::string(game_folder(game)) + ".ogs"));
        }
        return;
    }
    auto world = load_campaign(folder, game, {&repository_encounters()});
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, game)), creation);
    CharacterCreator creator(creation, 25);
    creator.select(rules::CreationField::race, krynn_game(game) ? "krynn_human" : "human");
    creator.select(rules::CreationField::character_class, "fighter");
    creator.name("Appraiser");
    test::walk_original_creation(creator);
    const auto buyer = party->add_pc(creator.create_character());
    if (!fixture_folder.empty())
    {
        party->add_pc(creator.create_character());
        write_control_fixture(game, folder, fixture_folder, world, party, buyer);
        if (game == GoldBoxGame::pool_of_radiance)
        {
            write_shop_trade_fixture(folder, fixture_folder, world, *party, creation, buyer);
            write_scroll_dialog_fixture(folder, fixture_folder, world, creation);
        }
        return;
    }
    acquisitions_respect_the_native_record_cap(game, world, party, buyer);
    if (game == GoldBoxGame::pool_of_radiance)
    {
        purchased_darts_keep_the_readied_stack(world, *party, buyer);
        joined_darts_keep_the_readied_stack(world, creation, folder);
    }
    share_a_native_pile(world, *party, buyer);
    split_join_and_trade_native_items(game, world, *party, buyer);
    if (game == GoldBoxGame::dark_queen_of_krynn ||
        game == GoldBoxGame::secret_of_the_silver_blades)
    {
        linked_scrolls(game, world, *party, buyer);
    }
    if (game == GoldBoxGame::secret_of_the_silver_blades)
    {
        legacy_scroll_counts(world, *party, buyer);
    }
    const auto original = party->checkpoint();
    const bool early = game == GoldBoxGame::pool_of_radiance ||
                       game == GoldBoxGame::curse_of_the_azure_bonds ||
                       game == GoldBoxGame::gateway_to_the_savage_frontier;
    const auto resources = std::make_shared<por::PhlanResources>(*world.resources());
    resources->opening_script.reset();
    for (const bool temple : {false, true})
    {
        party->restore(original);
        party->set_wealth({0, 0, 0, 0, 0, 1, 1});
        por::RolfTourSession site({}, service_script(game, temple), {},
                                  por::ecl_memory(game).origin + 20, {}, resources);
        site.campaign_party(party);
        settle(site);
        if (krynn_game(game))
        {
            // Retained dungeon map for Champions, Gargath for Death Knights,
            // or the first installed Dark Queen 3D district.
            const auto map = game == GoldBoxGame::champions_of_krynn ? 49U
                             : game == GoldBoxGame::death_knights_of_krynn ? 36U
                             : resources->districts.upper_bound(0)->first;
            test::TourAccess::enter_indoor_map(site, map);
        }
        check(site.explore(por::ExplorationCommand::look), "The native service event starts");
        settle(site);
        if (temple)
        {
            const auto &choices = site.snapshot().choices;
            const bool offers =
                std::ranges::find(choices, "Appraise gems and jewelry") != choices.end();
            check(offers == !vga_engine(game),
                  std::string(game_title(game)) +
                      " temple availability: " + site.snapshot().dialogue);
            if (!offers)
            {
                continue;
            }
            choose(site, "Appraise gems and jewelry");
        }
        else
        {
            check(site.snapshot().phase == por::TourPhase::shopping && site.appraises() &&
                      site.appraise_at_shop(site.snapshot().continue_ticket),
                  std::string(game_title(game)) +
                      " opens the appraisal counter: " + site.snapshot().dialogue);
            choose(site, "Close");
            check(party->state().wealth[5] == 1 && party->state().wealth[6] == 1 &&
                      site.appraise_at_shop(site.snapshot().continue_ticket),
                  "Backing out leaves the purse intact");
        }
        auto random = party->state().random_state;
        const int roll = roll_die(random, 100);
        const unsigned value = (roll <= 25   ? 10
                                : roll <= 50 ? 50
                                : roll <= 70 ? 100
                                : roll <= 90 ? 500
                                : roll <= 99 ? 1000
                                             : 5000) /
                               (early ? 1 : 2);
        const auto rates = party->coin_rates();
        const auto unit = static_cast<Coin>(rates.price_coin);
        const auto multiplier = vga_engine(game) && !krynn_game(game)
                                    ? rates.worth[4] / rates.worth[rates.price_coin]
                                    : 1;
        const auto payout = value * multiplier;
        choose(site, "Appraise a gem");
        choose(site,
               "Sell for " + std::to_string(payout) + (unit == Coin::platinum ? " steel" : " gp"));
        check(coins(party->state().wealth, unit) == payout && party->state().wealth[5] == 0,
              "The displayed sale amount is paid");
        choose(site, "Appraise a piece of jewelry");
        const auto statement = site.snapshot().dialogue;
        const auto at = statement.find("valued at ");
        check(at != std::string::npos, "The appraiser quotes a value");
        const auto jewel = std::stoul(statement.substr(at + 10)) / multiplier;
        const unsigned tier = roll_die(random, 100);
        const std::array<std::array<unsigned, 3>, 7> jewelry{{{10, 100, 900},
                                                              {20, 200, 1000},
                                                              {40, 300, 1500},
                                                              {50, 500, 2500},
                                                              {70, 1000, 5000},
                                                              {90, 2000, 6000},
                                                              {100, 2000, 10000}}};
        const auto &band = *std::ranges::find_if(jewelry,
                                                 [&](const auto &row)
                                                 {
                                                     return tier <= row[0];
                                                 });
        const unsigned scale = early ? 1 : 2;
        check(jewel == band[1] / scale + roll_die(random, band[2] / scale) - 1,
              "The native jewelry table and random range determine the quote");

        choose(site, "Keep");
        const auto &member = party->member(buyer);
        const auto kept = member.character.inventory().items().back();
        const auto &record = member.item_sources.at(kept.id).stored;
        check(kept.name.find("Jewelry") != std::string::npos && record.type == (early ? 70 : 47) &&
                  record.name_components[2] == (early ? 214 : 123) && record.weight == 1 &&
                  record.value == jewel * (game == GoldBoxGame::dark_queen_of_krynn ? 2 : 1),
              std::string(game_title(game)) + " keeps the appraised native jewelry: " + kept.name);
        const auto kept_choice = member.character.sheet().name + ": " + kept.name;
        check(party->state().wealth[6] == 0 &&
                  site.snapshot().choices ==
                      std::vector<std::string>{"Appraise All", kept_choice, "Close"},
              "The appraisal menu lists the piece now held by its owner");
        const auto data = encode_campaign(*party, nullptr, "appraisal", game);
        party->restore(
            decode_campaign(data, *creation, party->rule_module(), "appraisal", nullptr).party);
        check(party->member(buyer).character.inventory().items().back() == kept &&
                  party->member(buyer).item_sources.at(kept.id).stored.value ==
                      jewel * (game == GoldBoxGame::dark_queen_of_krynn ? 2 : 1),
              "The appraised item's identity and value survive reloading");
        if (game == GoldBoxGame::pool_of_radiance && !temple)
        {
            auto second = creator.create_character();
            second.rename("Collector");
            const auto other = party->add_pc(std::move(second));
            auto unappraised = party->member(buyer).item_sources.at(kept.id);
            unappraised.stored.value = 0;
            unappraised.stored.write_item_fields();
            unappraised.decoded_name = "Unappraised jewelry";
            party->take_item(other, unappraised);
            const auto personal = party->member(other).character.inventory().items().back();
            const auto unappraised_choice =
                party->member(other).character.sheet().name + ": " + personal.name;
            check(party->unappraised_valuable(other, personal.id) &&
                      party->sale_offer(other, personal.id, {}) == 0,
                  "A character-held unappraised piece has no cash offer");
            choose(site, "Close");
            check(site.appraise_at_shop(site.snapshot().continue_ticket),
                  "The shop shows jewelry from both packs");
            const auto before = party->state().wealth[3];
            choose(site, unappraised_choice);
            const auto sale_choice = site.snapshot().choices.front();
            const auto price = std::stoul(sale_choice.substr(std::string("Sell for ").size()));
            choose(site, "Keep");
            check(party->member(other).character.inventory().find(personal.id) &&
                      party->sale_offer(other, personal.id, {}) == price &&
                      party->state().wealth[3] == before,
                  "Keeping appraised jewelry leaves it with its owner at the quoted value");
            const auto label =
                party->member(other).character.inventory().find(personal.id)->get().name;
            const auto option = party->member(other).character.sheet().name + ": " + label;
            // Sell from the owning pack through the ordinary inventory sale after keeping it.
            const auto result = party->sell_with_receipt(other, personal.id, {});
            check(result.amount == price && party->state().wealth[3] == before + price &&
                      !party->member(other).character.inventory().find(personal.id),
                  "The ordinary shop sale removes one piece and pays the full appraisal once");
            choose(site, "Close");
            check(site.appraise_at_shop(site.snapshot().continue_ticket) &&
                      std::ranges::count(site.snapshot().choices, option) == 0 &&
                      party->state().wealth[3] == before + price,
                  "Reopening appraisal shows only the first owner's retained piece");
        }
        if (!temple)
        {
            choose(site, "Close");
            const auto gemstone = party->member(buyer).item_sources.at(kept.id);
            const auto after_jewel = party->checkpoint();
            auto ballast = gemstone;
            const auto capacity = party->carrying_capacity(buyer) * 100;
            ballast.stored.weight =
                static_cast<std::uint16_t>((capacity - party->carried_weight(buyer)) / 10);
            ballast.stored.write_item_fields();
            party->take_item(buyer, ballast);
            check(capacity - party->carried_weight(buyer) < 10,
                  "No capacity remains for another coin of weight: capacity=" +
                      std::to_string(capacity) +
                      " weight=" + std::to_string(party->carried_weight(buyer)) +
                      " ballast=" + std::to_string(ballast.stored.weight));
            party->add_coins(Coin::gems, 1);
            check(site.appraise_at_shop(site.snapshot().continue_ticket),
                  "The laden party asks for an appraisal");
            choose(site, "Appraise a gem");
            check(site.snapshot().choices.size() == 2 &&
                      site.snapshot().choices.front().starts_with("Sell for "),
                  "A laden member can only sell");
            choose(site, site.snapshot().choices.front());
            choose(site, "Close");
            party->restore(after_jewel);
            while (party->member(buyer).character.inventory().items().size() < 16)
            {
                party->take_item(buyer, gemstone);
            }
            party->add_coins(Coin::gems, 1);
            check(site.appraise_at_shop(site.snapshot().continue_ticket),
                  "Reopen the shop's appraisal");
            choose(site, "Appraise a gem");
            check(site.snapshot().choices.size() == 2 &&
                      site.snapshot().choices.front().starts_with("Sell for "),
                  "A full pack offers Sell and Close");
            const auto prior_quote = site.snapshot().choices.front();
            const auto before_exit = party->state().wealth;
            choose(site, "Close");
            check(party->state().wealth == before_exit &&
                      site.appraise_at_shop(site.snapshot().continue_ticket),
                  "Closing with a full pack retains the gem and makes no sale");
            choose(site, "Appraise a gem");
            check(site.snapshot().choices.front() == prior_quote,
                  "The full pack's gem retains its quote after reopening");
            choose(site, prior_quote);
            choose(site, "Close");
        }
    }
    std::cout << game_title(game) << " appraisal passed.\n";
}

// Saves on players' disks hold these keys, so the text is fixed: "original:" and
// each byte of the record in hexadecimal, but not the ones saying whether the
// item is readied (52) or how many there are (57).
void an_item_key_writes_its_record_as_hexadecimal()
{
    por::ItemRecord item;

    for (std::size_t n = 0; n < item.raw.size(); ++n)
    {
        item.raw[n] = static_cast<std::uint8_t>(n * 4 + 3);
    }

    const std::string expected = "original:"
                                 "03070b0f13171b1f23272b2f33373b3f43474b4f53575b5f63676b6f7377"
                                 "7b7f83878b8f93979b9fa3a7abafb3b7bbbfc3c7cbcf00d7dbdfe300ebef"
                                 "f3f7fb";
    check(por::original_item_key(item) == expected, "A key is its record, byte for byte");
    check(por::original_item_key(por::ItemRecord{}) == "original:" + std::string(126, '0'),
          "Every byte takes two digits, the zeros too");
}

void only_lower_case_hexadecimal_reads_as_an_item_key()
{
    const std::string_view digits = "0123456789abcdef";
    const auto blank = por::original_item_key(por::ItemRecord{});

    // The key's last two characters are the record's last byte.
    for (int code = 0; code < 256; ++code)
    {
        const auto character = static_cast<char>(code);
        const auto value = digits.find(character);

        for (const std::size_t place : {blank.size() - 2, blank.size() - 1})
        {
            auto key = blank;
            key[place] = character;
            const auto read = por::item_of_original_key(key);

            if (value == std::string_view::npos)
            {
                // A colon ends the key early, which leaves it a digit short.
                check(!read, "No other character is a digit");
                continue;
            }

            const auto expected = place == blank.size() - 2 ? value * 16 : value;
            check(read && read->raw.back() == expected, "Each digit has its value");
        }
    }
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        std::filesystem::path fixture_folder;
        if (argc > 1)
        {
            check(argc == 3 && std::string_view(argv[1]) == "--write-control-fixtures",
                  "Usage: opengold_original_inventory_tests [--write-control-fixtures DIRECTORY]");
            fixture_folder = argv[2];
        }
        else
        {
            trading_a_scroll_warns_about_pending_scribing();
            a_readied_bag_holds_pools_packed_gear();
            an_item_key_writes_its_record_as_hexadecimal();
            only_lower_case_hexadecimal_reads_as_an_item_key();
        }
        for (const auto game : gold_box_games)
        {
            if (!is_buck_rogers(game) && game != GoldBoxGame::unlimited_adventures)
            {
                appraisal(game, fixture_folder);
            }
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
