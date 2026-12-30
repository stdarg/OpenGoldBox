#include "opengold/rolf_tour.h"
#include "opengold/treasure_service.h"
#include "opengold/authored_items.h"
#include "opengold/creature_art.h"
#include "opengold/random_treasure.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace opengold::por
{
void RolfTourSession::join_scrolls(MemberId reader, std::uint64_t item)
{
    if (!campaign_ || !town_ || town_->item_templates.size() <= 73)
    {
        throw std::runtime_error("Scroll bundle template unavailable");
    }
    campaign_->join_scrolls(reader, item, town_->item_templates[73]);
}

bool TreasureService::awaits(const std::string &reward_id) const
{
    return std::any_of(pending_loot_.begin(), pending_loot_.end(),
                       [&](const auto &pending)
                       {
                           return pending.reward_id == reward_id;
                       });
}

void TreasureService::restore_loot(std::vector<PendingLoot> loot)
{
    pending_loot_ = std::move(loot);
    staged_treasure_.reset();
}

PendingLoot TreasureService::take_staged()
{
    auto loot = std::move(*staged_treasure_);
    staged_treasure_.reset();
    return loot;
}

void TreasureService::claim_loot(TownServiceHost &host)
{
    auto *campaign = host.campaign();
    if (!campaign)
    {
        return;
    }
    for (auto it = pending_loot_.begin(); it != pending_loot_.end();)
    {
        if (std::ranges::find(campaign->state().claimed_rewards, it->reward_id) !=
            campaign->state().claimed_rewards.end())
        {
            it = pending_loot_.erase(it);
            continue;
        }
        std::erase_if(it->items,
                      [&host, campaign](const auto &item)
                      {
                          return original_item::excludes_ammunition(
                              host.game(), item.stored,
                              campaign->rule_module().plays_original_records());
                      });
        const auto before = host.held_items();
        if (campaign->award_loot(it->wealth, it->items, it->reward_id))
        {
            host.equip_gained(before);
            LootTaken taken{.wealth = coin_receipt(it->wealth, campaign->coin_rates()).value()};
            for (const auto &item : it->items)
            {
                taken.items.push_back(item.label());
            }
            host.screen().loot_taken.push_back(std::move(taken));
            it = pending_loot_.erase(it);
            ++host.screen().revision;
        }
        else
        {
            ++it;
        }
    }
}

void TreasureService::pile_loot(TownServiceHost &host)
{
    auto *campaign = host.campaign();
    if (!campaign)
    {
        return;
    }
    for (auto it = pending_loot_.begin(); it != pending_loot_.end();)
    {
        std::erase_if(it->items,
                      [&host, campaign](const auto &item)
                      {
                          return original_item::excludes_ammunition(
                              host.game(), item.stored,
                              campaign->rule_module().plays_original_records());
                      });
        const auto &claimed = campaign->state().claimed_rewards;
        const bool repeat =
            std::find(claimed.begin(), claimed.end(), it->reward_id) != claimed.end();
        if (repeat)
        {
            it = pending_loot_.erase(it);
            continue;
        }
        const auto rates = campaign->coin_rates();
        const auto money = gold_value(it->wealth, rates, CoinRounding::up);
        if (money > purse_limit - treasure_money_)
        {
            ++it;
            continue;
        }
        for (const auto kind : {Coin::gems, Coin::jewelry})
        {
            const auto count = coins(it->wealth, kind);
            if (count != 0)
            {
                const auto valuable = make_valuable(host, kind, 0);
                it->items.insert(it->items.end(), count, valuable);
                coins(it->wealth, kind) = 0;
            }
        }
        // The event can only offer its reward once, including when the party leaves it behind.
        if (!campaign->award_loot({}, {}, it->reward_id))
        {
            ++it;
            continue;
        }
        treasure_money_ += static_cast<unsigned>(money);
        treasure_pile_.insert(treasure_pile_.end(), std::make_move_iterator(it->items.begin()),
                              std::make_move_iterator(it->items.end()));
        it = pending_loot_.erase(it);
        ++host.screen().revision;
    }
}

void TreasureService::open_treasure(TownServiceHost &host, std::uint64_t request,
                                    std::vector<EclMemoryWrite> writes,
                                    std::optional<EclConditions> conditions, bool after_combat)
{
    host.log_player("finds a treasure of " + std::to_string(pile_size()) + " entries");
    treasure_request_ = request;
    after_combat_ = after_combat;
    treasure_writes_ = std::move(writes);
    host.screen().phase = TourPhase::treasure;
    host.screen().continue_ticket = host.new_ticket();
    host.screen().choices.clear();
    host.screen().diagnostic.clear();
    ++host.screen().revision;
    treasure_conditions_ = conditions;
}

namespace
{
bool credit_treasure(TownServiceHost &host, Coin kind, unsigned count)
{
    if (count == 0)
    {
        return false;
    }
    try
    {
        host.campaign()->add_coins(kind, count);
    }
    catch (const std::exception &error)
    {
        host.screen().diagnostic = error.what();
        ++host.screen().revision;
        return false;
    }
    return true;
}
} // namespace

bool TreasureService::take_money(TownServiceHost &host)
{
    const auto coin = static_cast<Coin>(host.campaign()->coin_rates().price_coin);
    if (!credit_treasure(host, coin, treasure_money_))
    {
        return false;
    }
    host.log_player("takes " + std::to_string(treasure_money_) + " coins for the party");
    treasure_money_ = 0;
    return true;
}

bool TreasureService::take_treasure(TownServiceHost &host, std::uint64_t ticket, std::size_t item)
{
    if (host.screen().phase != TourPhase::treasure || !ticket ||
        ticket != host.screen().continue_ticket || item >= pile_size() || !host.campaign())
    {
        return false;
    }
    if (item == treasure_pile_.size())
    {
        if (!take_money(host))
        {
            return false;
        }
        host.screen().diagnostic.clear();
        host.screen().continue_ticket = host.new_ticket();
        ++host.screen().revision;
        return true;
    }
    auto *campaign = host.campaign();
    const auto &entry = treasure_pile_[item];
    host.screen().gear_changes.clear();
    if (valuable_kind(host.game(), entry) == Coin::gems)
    {
        if (!credit_treasure(host, Coin::gems, 1))
        {
            return false;
        }
    }
    else
    {
        const auto taker = campaign->selected();
        if (!taker)
        {
            return false;
        }
        const auto before = host.held_items();
        try
        {
            campaign->take_item(taker, entry, ItemAcquisition::shop_or_loot);
        }
        catch (const std::exception &e)
        {
            host.screen().diagnostic = e.what();
            ++host.screen().revision;
            return false;
        }
        host.equip_gained(before);
    }
    host.log_player("takes " + entry.label() + " (item " + std::to_string(item + 1) + " of " +
                    std::to_string(treasure_pile_.size()) + ")");
    treasure_pile_.erase(treasure_pile_.begin() + static_cast<std::ptrdiff_t>(item));
    host.screen().diagnostic.clear();
    // A new ticket: the list the view shows has changed.
    host.screen().continue_ticket = host.new_ticket();
    ++host.screen().revision;
    return true;
}

bool TreasureService::leave_treasure(TownServiceHost &host, std::uint64_t ticket)
{
    if (host.screen().phase != TourPhase::treasure || !ticket ||
        ticket != host.screen().continue_ticket)
    {
        return false;
    }
    host.log_player(pile_size() == 0 ? "leaves the treasure"
                                     : "leaves " + std::to_string(pile_size()) + " entries behind");
    // The script reads its character afresh: the member may have taken items.
    auto reply = host.character_reply(host.selected_character());
    reply.writes.insert(reply.writes.end(), treasure_writes_.begin(), treasure_writes_.end());
    reply.conditions = std::exchange(treasure_conditions_, std::nullopt);
    if (!host.script_machine().resume_host(treasure_request_, reply))
    {
        host.fail("The script did not take the treasure's end");
        return true;
    }
    treasure_pile_.clear();
    treasure_money_ = 0;
    treasure_writes_.clear();
    treasure_request_ = 0;
    after_combat_ = false;
    host.screen().continue_ticket = 0;
    host.screen().diagnostic.clear();
    host.screen().phase = TourPhase::running;
    ++host.screen().revision;
    host.advance(0);
    return true;
}

std::size_t TreasureService::collect(TownServiceHost &host, std::uint64_t ticket,
                                     std::span<const LootPickup> pickups)
{
    auto *campaign = host.campaign();
    if (!campaign || host.screen().phase != TourPhase::treasure || !ticket ||
        ticket != host.screen().continue_ticket || pile_size() == 0)
    {
        return 0;
    }
    const auto before = host.held_items();
    std::vector<std::size_t> gems;
    for (std::size_t item = 0; item < treasure_pile_.size(); ++item)
    {
        if (valuable_kind(host.game(), treasure_pile_[item]) == Coin::gems)
        {
            gems.push_back(item);
        }
    }
    if (std::ranges::any_of(pickups,
                            [&](const LootPickup &pickup)
                            {
                                return std::ranges::binary_search(gems, pickup.item);
                            }))
    {
        throw std::logic_error("Shared gems do not belong in a pack assignment");
    }
    auto taken = campaign->collect_loot(treasure_pile_, pickups);
    host.screen().diagnostic.clear();
    if (credit_treasure(host, Coin::gems, static_cast<unsigned>(gems.size())))
    {
        taken.insert(taken.end(), gems.begin(), gems.end());
    }
    const auto count = taken.size() + take_money(host);
    if (count == 0)
    {
        return 0;
    }
    std::ranges::sort(taken);
    for (auto it = taken.rbegin(); it != taken.rend(); ++it)
    {
        treasure_pile_.erase(treasure_pile_.begin() + static_cast<std::ptrdiff_t>(*it));
    }
    host.screen().gear_changes.clear();
    host.screen().continue_ticket = host.new_ticket();
    ++host.screen().revision;
    host.equip_gained(before);
    host.log_player("collects " + std::to_string(count) + " entries from the treasure");
    return count;
}

bool RolfTourSession::collecting_combat_loot() const noexcept
{
    return campaign_ && snapshot_.phase == TourPhase::treasure &&
           treasure_service_.post_combat_loot();
}

LootAppraisal RolfTourSession::appraise_treasure(std::size_t item) const
{
    return campaign_ ? campaign_->appraise_loot(treasure_pile().at(item), {.town = town_stock()})
                     : LootAppraisal{};
}

LootPlanner RolfTourSession::plan_treasure_pickup(bool eligible_only) const
{
    std::vector<Equipment> personal;
    std::vector<std::size_t> indices;
    const auto &pile = treasure_pile();
    for (std::size_t item = 0; item < pile.size(); ++item)
    {
        if (valuable_kind(game(), pile[item]) != Coin::gems)
        {
            personal.push_back(pile[item]);
            indices.push_back(item);
        }
    }
    auto plan = campaign_->plan_loot(personal, {.town = town_stock()}, eligible_only);
    return [plan = std::move(plan), indices = std::move(indices)](const std::atomic_bool *stop)
    {
        auto pickups = plan(stop);
        for (auto &pickup : pickups)
        {
            pickup.item = indices.at(pickup.item);
        }
        return pickups;
    };
}

std::size_t RolfTourSession::collect_treasure(std::uint64_t ticket,
                                              std::span<const LootPickup> pickups)
{
    return treasure_service_.collect(*this, ticket, pickups);
}

namespace
{
// A creature's gear by MONnITM place. With an export, an original item the
// Combat Sprite Catalog left out is not carried (#274).
// Gear the catalog added to a creature (#274), each as a plain item of its
// original type from New Phlan's shop lists. A type no list sells is left out.
std::vector<Equipment> added_gear(const ExportedMonster *exported, const PhlanResources &town)
{
    std::vector<Equipment> gear;
    for (const auto &added : exported ? exported->equipment : std::vector<MonsterItem>{})
    {
        if (added.source_index >= 0 || added.source_type < 0)
        {
            continue;
        }
        const auto plain = [&]() -> const Equipment *
        {
            for (const auto &[record, list] : town.treasure)
            {
                for (const auto &item : list)
                {
                    if (item.stored.type == added.source_type && !item.stored.magic_bonus &&
                        !item.stored.cursed_raw)
                    {
                        return &item;
                    }
                }
            }
            return nullptr;
        }();
        if (plain)
        {
            gear.push_back(*plain);
        }
    }
    return gear;
}
} // namespace

bool RolfTourSession::take_treasure(std::uint64_t ticket, std::size_t item)
{
    return treasure_service_.take_treasure(*this, ticket, item);
}

bool RolfTourSession::leave_treasure(std::uint64_t ticket)
{
    return treasure_service_.leave_treasure(*this, ticket);
}

PendingLoot RolfTourSession::encounter_loot(unsigned area, std::vector<unsigned> records,
                                            std::string reward, bool items,
                                            std::vector<SpentGear> spent) const
{
    // Dark Queen shares one creature table across every map. The earlier
    // games keep New Phlan's fights on the town and the rest on districts.
    const auto district = town_->districts.find(area);
    const PhlanResources *resources =
        area == 0 || game() == GoldBoxGame::dark_queen_of_krynn
            ? town_.get()
            : (district == town_->districts.end() ? nullptr : district->second.get());
    if (!resources || records.empty() || records.size() > 56 || reward.empty() ||
        reward.size() > 160 ||
        std::any_of(records.begin(), records.end(),
                    [&](auto id)
                    {
                        return !resources->encounter_creatures.contains(id);
                    }))
    {
        throw EclError("Invalid pending encounter loot");
    }
    PendingLoot loot;
    loot.reward_id = std::move(reward);
    loot.records = std::move(records);
    loot.include_items = items;
    loot.area = area;
    // Save validation reconstructs the creature's gear before attaching a
    // party. The reader filters the saved items for the saved ruleset.
    const bool keep_enchanted_ammunition = !campaign() || plays_original_records();
    for (auto id : loot.records)
    {
        const auto &creature = resources->encounter_creatures.at(id);
        for (unsigned coin = 0; coin < 7; ++coin)
        {
            loot.wealth[coin] += creature.stored.wealth[coin];
        }
        if (!items)
        {
            continue;
        }
        auto gear = carried_gear(creature, EncounterHost::exported_creature(*this, *resources, id));
        // One monster of this record used its gear in the fight (DIFF-1).
        if (const auto used = std::find_if(spent.begin(), spent.end(),
                                           [&](const auto &s)
                                           {
                                               return s.record == id;
                                           });
            used != spent.end())
        {
            if (used->equipment_destroyed)
            {
                spent.erase(used);
                continue; // Its coins were included above; none of its equipment survived.
            }
            for (const auto &[index, left] : used->uses_left)
            {
                if (index >= gear.size() || !gear[index])
                {
                    throw EclError("Invalid spent monster gear");
                }
                gear[index] = item_after_uses(std::move(*gear[index]), left, game());
            }
            spent.erase(used);
        }
        for (auto &item : gear)
        {
            if (item &&
                !original_item::excludes_ammunition(game(), item->stored,
                                                    keep_enchanted_ammunition) &&
                !opengold::original_item::never_left_as_loot(game(), item->stored.type))
            {
                loot.items.push_back(std::move(*item));
            }
        }
        for (auto &item :
             added_gear(EncounterHost::exported_creature(*this, *resources, id), *town_))
        {
            item.index = loot.items.size();
            loot.items.push_back(std::move(item));
        }
    }
    return loot;
}

std::string RolfTourSession::treasure_identity(std::uint16_t address) const
{
    // A TREASURE instruction is identified by its script and original address.
    constexpr std::string_view digits = "0123456789abcdef";
    std::string hex;
    for (int shift = 12; shift >= 0; shift -= 4)
    {
        hex += digits[(address >> shift) & 15];
    }
    const std::string archive = "ECL" + std::to_string(current_area_ ? area_resources().bank : 3);
    return "por:" + archive + ":" + std::to_string(current_script_) + ":treasure:" + hex + ":v1";
}

void RolfTourSession::stage_treasure(const EclRequest &request)
{
    // Operands: copper, silver, electrum, gold, platinum, gems, jewelry, then an
    // item code: an ITEMn list below 128, 128 + n random items, or 255 for none.
    const auto items = request.arguments.at(7).number();
    if (!campaign_)
    {
        throw EclError("Treasure awards require a campaign party");
    }
    PendingLoot loot;
    for (unsigned coin = 0; coin < 7; ++coin)
    {
        loot.wealth[coin] = request.arguments.at(coin).number();
    }
    loot.reward_id = treasure_identity(request.instruction->address);
    // An instruction whose list comes from a script cell gives each list once:
    // the Temple of Bane's three trapdoors share one (ECL1:24 0xAA34).
    if (request.instruction->operands.at(7).tag != 0)
    {
        loot.reward_id += ":list:" + std::to_string(items);
    }
    loot.include_items = false;
    if (items < 128)
    {
        // A fixed list from the area's item archive.
        const auto &lists = area_resources().treasure;
        const auto found = lists.find(items);
        if (found == lists.end())
        {
            throw EclError("Unknown treasure list " + std::to_string(items));
        }
        // ECL2:20 AB2F is the Slums (0, 0) cache. A second event uses the
        // same list. Change the item copied for this invocation alone.
        constexpr auto slums_cache = 0xAB2F;
        const bool cache = game() == GoldBoxGame::pool_of_radiance && current_area_ == 20 &&
                           current_script_ == 20 && request.instruction->address == slums_cache &&
                           items == 41;
        for (auto item : found->second)
        {
            if (cache && item.stored.type == original_item::arrows && item.stored.stack_size == 20)
            {
                // Use the same lowest-bonus bundle as generated treasure.
                auto record = plain_treasure_item(game(), item.stored.type);
                record.stored_name = std::to_string(record.stack_size) + " Arrows +1";
                record.raw.front() = static_cast<std::uint8_t>(record.stored_name.size());
                std::ranges::copy(record.stored_name, record.raw.begin() + 1);
                record.write_item_fields();
                item = named_equipment(std::move(record), item.base, town_->item_words);
            }
            if (original_item::excludes_ammunition(game(), item.stored, plays_original_records()))
            {
                continue;
            }
            item.index = loot.items.size();
            loot.items.push_back(std::move(item));
        }
    }
    else if (items != 255)
    {
        // Rolled on the script's own saved random stream, as the original did here.
        const auto roll = [&](unsigned sides)
        {
            return machine_.host_random(request.id, sides) + 1;
        };
        for (auto &item : random_treasure(
                 game(), items - 128, roll, town_->item_templates, town_->item_words,
                 uses_original_pool_rules() ? PoolTreasure::as_curse : PoolTreasure::own,
                 plays_original_records() ? TreasureAmmunition::enchanted
                                          : TreasureAmmunition::none))
        {
            item.index = loot.items.size();
            loot.items.push_back(std::move(item));
        }
    }
    // Gateway's TREASURE puts each item at the head of the list (eclvm.pas
    // EclTreasure), so a list, a shop's stock too, shows last item first.
    if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        std::ranges::reverse(loot.items);
        // The items still waiting for a COMBAT stay in its list behind the
        // new ones; only the money is the new TREASURE's. Ascore's magic-user
        // leaves his bracers so (ECL6:20 0x970E), handed out by the next fight.
        if (treasure_service_.staged())
        {
            auto waiting = treasure_service_.take_staged();
            std::ranges::move(waiting.items, std::back_inserter(loot.items));
        }
        for (std::size_t at = 0; at < loot.items.size(); ++at)
        {
            loot.items[at].index = at;
        }
    }
    treasure_service_.stage(std::move(loot));
}

void RolfTourSession::award_staged_treasure(bool with_experience)
{
    auto loot = treasure_service_.take_staged();
    const auto &claimed = campaign_->state().claimed_rewards;
    const auto awarded = [&](const std::string &id)
    {
        return std::find(claimed.begin(), claimed.end(), id) != claimed.end() ||
               treasure_service_.awaits(id);
    };
    // The script decides whether a treasure repeats, as the original's flags
    // did: City Hall pays every reward through one instruction. Each award
    // from an instruction already used gets an identity of its own.
    const auto first_award = loot.reward_id;
    for (unsigned award = 2; awarded(loot.reward_id); ++award)
    {
        loot.reward_id = first_award + ":award:" + std::to_string(award);
    }
    // Realms and Krynn COMBAT run its post-combat award even with no monsters. The
    // script's treasure therefore earns experience too, whether it stands
    // alone or accompanies a fight (EclCombat, DetermineLootExp). Keep its
    // claim beside this particular script-authorized treasure award.
    if (with_experience && (realms_game(game()) || krynn_game(game())) && plays_original_records())
    {
        const auto experience = encounters_.treasure_experience(*this, loot);
        if (experience)
        {
            encounters_.award_experience(*this, experience, loot.reward_id + ":experience");
        }
    }
    treasure_service_.add_loot(std::move(loot));
    treasure_service_.pile_loot(*this);
    if (!treasure_service_.pending_loot().empty())
    {
        snapshot_.dialogue += "\nLoot is retained until your party has room in its purses.";
    }
}

} // namespace opengold::por
