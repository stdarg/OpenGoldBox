#include "opengold/loot_knapsack.h"
#include "opengold/campaign_party.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <atomic>
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <optional>
#include <random>
#include <tuple>
using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;

Character create(std::string name, bool wizard)
{
    CharacterDraft draft;
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = wizard ? "wizard" : "fighter";
    draft.background = wizard ? "sage" : "soldier";
    draft.alignment = "neutral_good";
    draft.name = std::move(name);
    draft.rolled = true;
    draft.rolls.fill({{5, 5, 5, 1}, 3});
    draft.rolls[static_cast<std::size_t>(Ability::charisma)] =
        wizard ? AbilityRoll{{6, 6, 6, 1}, 3} : AbilityRoll{{3, 3, 2, 1}, 3};
    return Character(*srd5::character_rules(), draft, {});
}

void campaign_loot()
{
    std::ifstream rules(OPENGOLD_SOURCE_DIR "/data/rules/srd-5.2.1/combat.rules");
    check(static_cast<bool>(rules), "Load the SRD rules");
    const std::string content{std::istreambuf_iterator<char>(rules), {}};
    CampaignParty party(srd5::parse_content(content), GoldBoxGame::pool_of_radiance);
    const auto wizard = party.add_pc(create("Tess", true));
    const auto fighter = party.add_pc(create("Ida", false));

    por::Equipment sword;
    sword.stored.type = 36;
    sword.stored.name_components = {0, 0, 36};
    sword.stored.value = 100;
    sword.stored.stack_size = 1;
    const auto previous = party.checkpoint();
    party.make_leader(fighter);
    const auto offered = party.appraise_loot(sword, {});
    check(offered.known && offered.restricted && offered.eligible == std::vector{fighter},
          "The identified sword lists only the character trained to use it");
    party.make_leader(wizard);
    check(party.appraise_loot(sword, {}).value > offered.value,
          "Changing leaders changes the estimate through Charisma");
    auto hidden = sword;
    hidden.stored.name_components[1] = 0xa2;
    hidden.stored.hidden_name_words = 2;
    hidden.stored.value = 5000;
    const auto unseen = party.appraise_loot(hidden, {});
    check(!unseen.known && !unseen.restricted && unseen.value < offered.value,
          "The estimate and profile do not expose an unidentified enchantment");

    auto taken = party.take_all_loot(std::span{&sword, 1}, {}, false);
    check(taken == std::vector<std::size_t>{0} &&
              party.member(fighter).character.inventory().items().size() == 1 &&
              party.member(wizard).character.inventory().items().empty(),
          "Take All prefers the trained character when both can carry the loot");

    party.restore(previous);
    por::Equipment load;
    load.stored.type = 250;
    load.stored.weight = static_cast<std::uint16_t>(party.carrying_capacity(fighter) * 10);
    party.take_item(fighter, load);
    check(party.take_all_loot(std::span{&sword, 1}, {}, true).empty(),
          "A restricted item stays behind when the only eligible member is full");
    taken = party.take_all_loot(std::span{&sword, 1}, {}, false);
    check(taken == std::vector<std::size_t>{0} &&
              party.member(wizard).character.inventory().items().size() == 1 &&
              party.member(fighter).character.inventory().items().size() == 1,
          "With strict matching off, another member carries the loot without losing existing gear");
}

auto score(std::vector<LootCarrier> carriers, const std::vector<LootCandidate> &items,
           const std::vector<std::optional<std::size_t>> &choices, bool strict)
{
    unsigned val{}, count{}, elig{};
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (!choices[i])
        {
            continue;
        }
        const auto id = *choices[i];
        auto &bin = carriers.at(id);
        const auto &item = items[i];
        const bool eligible = item.eligible & (1U << id);
        if (!bin.pack_slots || bin.weight < item.weight ||
            (strict && item.class_restricted && !eligible))
        {
            return std::tuple{false, 0U, false, 0U, 0U};
        }
        --bin.pack_slots;
        bin.weight -= item.weight;
        val += item.sale_value;
        elig += item.class_restricted && eligible;
        ++count;
    }
    return std::tuple{true, val, count == items.size(), elig, count};
}

void compare_to_exhaustive_search()
{
    std::mt19937 rng(56);
    for (int trial = 0; trial < 800; ++trial)
    {
        std::vector<LootCarrier> carriers(1 + rng() % 3);
        for (auto &bin : carriers)
        {
            bin = {unsigned(rng() % 12), unsigned(rng() % 6)};
        }
        std::vector<LootCandidate> items(1 + rng() % 7);
        for (auto &item : items)
        {
            item = {unsigned(rng() % 8), unsigned(rng() % 15), std::uint8_t(rng() % 8),
                    bool(rng() & 1)};
        }
        const bool strict = trial % 2;
        std::vector<std::optional<std::size_t>> chosen(items.size());
        for (const auto &pickup : assign_loot(items, carriers, strict))
        {
            if (chosen.at(pickup.item))
            {
                throw std::runtime_error("The same item was assigned twice");
            }
            chosen[pickup.item] = pickup.carrier;
        }
        const auto result = score(carriers, items, chosen, strict);
        std::vector<std::optional<std::size_t>> choices(items.size());
        auto best = score(carriers, items, choices, strict);
        std::function<void(std::size_t)> brute = [&](std::size_t i)
        {
            if (i == items.size())
            {
                best = std::max(best, score(carriers, items, choices, strict));
                return;
            }
            for (std::size_t holder = 0; holder < carriers.size(); ++holder)
            {
                choices[i] = holder;
                brute(i + 1);
            }
            choices[i].reset();
            brute(i + 1);
        };
        brute(0);
        if (result != best)
        {
            throw std::runtime_error("Take All differed from exhaustive search for pile " +
                                     std::to_string(trial));
        }
    }
}

void over_capacity_pile()
{
    std::mt19937 rng(17);
    std::vector<LootCandidate> items;
    for (unsigned index = 0; index < 36; ++index)
    {
        const auto weight = static_cast<unsigned>(1 + rng() % 180);
        const auto value = static_cast<unsigned>(5 + rng() % 300);
        items.push_back(
            {weight, value, static_cast<std::uint8_t>(index % 6 ? 14 : 0), index % 4 == 0});
    }
    std::vector<LootCarrier> carriers(6, {300, 16});
    const auto check_assignment = [&](bool strict, unsigned gold, unsigned count)
    {
        std::vector<std::optional<std::size_t>> chosen(items.size());
        for (const auto &placement : assign_loot(items, carriers, strict))
        {
            check(!chosen.at(placement.item),
                  "The over-capacity pile takes each item at most once");
            chosen[placement.item] = placement.carrier;
        }
        check(score(carriers, items, chosen, strict) ==
                  std::tuple{true, gold, false, strict ? 6U : 4U, count},
              "Take All reaches the expected optimum within the real weight and pack limits");
    };
    check_assignment(true, 4084, 24);
    items.resize(25);
    for (unsigned carrier = 0; carrier < carriers.size(); ++carrier)
    {
        carriers[carrier].weight += carrier * 13U;
    }
    check_assignment(false, 3813, 23);
}

void individually_uncollectable_loot()
{
    std::vector<LootCandidate> items(18, {2500, 100, 0xff, false});
    items.insert(items.end(), 14, {95000, 1, 0x1, true});
    const std::vector<LootCarrier> carriers = {{46000, 13}, {46100, 12}, {46300, 10},
                                               {46500, 9},  {46700, 8},  {47000, 7}};

    for (const bool strict : {false, true})
    {
        std::vector<std::optional<std::size_t>> chosen(items.size());
        for (const auto &placement : assign_loot(items, carriers, strict))
        {
            check(!chosen.at(placement.item), "Take All assigns each item at most once");
            chosen[placement.item] = placement.carrier;
        }
        check(score(carriers, items, chosen, strict) == std::tuple{true, 1800U, false, 0U, 18U},
              "Take All collects every item that fits and leaves items too heavy for any pack");
    }
}

void cancelled_packing_search()
{
    const std::array items{LootCandidate{100, 10, 0xff, false},
                           LootCandidate{200, 20, 0xff, false}};
    const std::array carriers{LootCarrier{300, 2}, LootCarrier{400, 2}};
    std::atomic_bool stop{false};
    unsigned tried = 0, held = 0;
    const LootPacking packing{.place =
                                  [&](LootPlacement)
                              {
                                  ++tried;
                                  ++held;
                                  stop.store(true, std::memory_order_relaxed);
                                  return true;
                              },
                              .undo =
                                  [&]
                              {
                                  --held;
                              }};
    check(assign_loot(items, carriers, false, &packing, &stop).empty() && tried == 1 && held == 0,
          "Stopping a running search undoes the trial pickup and returns no partial result");
}
} // namespace

int main()
{
    try
    {
        compare_to_exhaustive_search();
        over_capacity_pile();
        individually_uncollectable_loot();
        cancelled_packing_search();
        campaign_loot();
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
