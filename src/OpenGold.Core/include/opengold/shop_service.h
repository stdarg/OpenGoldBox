#ifndef OPENGOLD_SHOP_SERVICE_H
#define OPENGOLD_SHOP_SERVICE_H

#include "opengold/equipment.h"
#include "opengold/shop_data.h"
#include "opengold/tour_snapshot.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace opengold
{
class CampaignParty;
}

namespace opengold::por
{
struct PhlanResources;
class TownServiceHost;

// The town's shops (host_shops.cpp): what each sells, and the shop the party
// is in.
class ShopService
{
  public:
    // The shops data/shops describes, each selling its record's items at its
    // prices from the original lists of `town`; see RolfTourSession::shops.
    void shops(const PhlanResources *town, std::vector<opengold::ShopSite> sites,
               opengold::ShopStock stock);

    [[nodiscard]] const std::vector<opengold::ShopSite> &shops() const noexcept
    {
        return shops_;
    }

    // Every shop's items, in the order of shops(), at their prices (SELL-1).
    [[nodiscard]] const std::vector<std::vector<Equipment>> &town_stock() const noexcept
    {
        return shop_stocks_;
    }

    // The items the next shop sells, which the script's TREASURE lists add
    // to, and the open shop's.
    [[nodiscard]] std::vector<Equipment> &shop_stock() noexcept
    {
        return treasure_;
    }

    [[nodiscard]] const std::vector<Equipment> &shop_stock() const noexcept
    {
        return treasure_;
    }

    // The shop data/shops places on the party's square, if any, stocks the
    // next shop with its record's items.
    bool stock_from_site(const TownServiceHost &host);
    // Opens the shop screen on shop_stock(), answering the script's `request`
    // when the party leaves, or 0 for a shop the party walked into. A Secret,
    // Curse or Gateway shop's script names its `price_level` (cell 7F6Dh);
    // the later platinum stores use cell 28h and scale each unit of a stack.
    void enter_shop(TownServiceHost &host, std::uint64_t request,
                    std::optional<std::uint16_t> price_level);
    // The same quote drives the listing, affordability, hover and purchase.
    [[nodiscard]] static std::uint32_t platinum_price(const Equipment &item, std::uint16_t level,
                                                      const CoinRates &rates) noexcept;
    [[nodiscard]] std::uint32_t price(const Equipment &item,
                                      const CampaignParty *party) const noexcept;
    // OpenGoldBox's shop on the party's square opens (SECRET-1).
    void open_own_shop(TownServiceHost &host);
    // The open shop steps aside for a menu of its own (Gateway's Appraise),
    // and its screen returns as it was when the party is done there.
    bool step_aside(TownServiceHost &host, std::uint64_t ticket);
    void step_back(TownServiceHost &host);

    void charm_keeper() noexcept
    {
        keeper_charmed_ = true;
    }

    bool buy(TownServiceHost &host, std::uint64_t ticket, std::size_t item);
    bool leave_shop(TownServiceHost &host, std::uint64_t ticket);

    void leave_after_script(PartyPose inside) noexcept
    {
        left_shop_pose_ = inside;
    }

    // Where the party stood when it left a shop since the last call, if it
    // did: once the shop's script ends, the party stands outside its door.
    [[nodiscard]] std::optional<PartyPose> take_left_shop_pose() noexcept
    {
        return std::exchange(left_shop_pose_, std::nullopt);
    }

    // Forgets the open shop and its stock, as a new run of the tour, a
    // rolled-back event or a loaded save does.
    void close() noexcept
    {
        treasure_.clear();
        shop_request_ = 0;
        price_level_.reset();
        platinum_store_ = false;
        keeper_charmed_ = false;
    }

  private:
    opengold::ShopStock kept_ = opengold::ShopStock::modified;
    std::vector<opengold::ShopSite> shops_;
    std::vector<std::vector<Equipment>> shop_stocks_; // each shop's items, as shops_
    std::vector<Equipment> treasure_;
    // The script's shop request the party is shopping for; 0 at a shop
    // OpenGoldBox opens itself (SECRET-1).
    std::uint64_t shop_request_{};
    bool platinum_store_{};
    bool keeper_charmed_{};
    std::optional<std::uint16_t> price_level_; // the open shop's, if it has one
    std::string aside_dialogue_;               // the shop's words while it steps aside
    // The party's pose as it leaves a shop: once the shop's script ends, the
    // party stands outside its door (step_out_of_shop).
    std::optional<PartyPose> left_shop_pose_;
};
} // namespace opengold::por
#endif
