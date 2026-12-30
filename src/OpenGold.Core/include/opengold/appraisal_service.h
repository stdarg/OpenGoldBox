#ifndef OPENGOLD_APPRAISAL_SERVICE_H
#define OPENGOLD_APPRAISAL_SERVICE_H

#include "opengold/coin_purse.h"
#include "opengold/gold_box_game.h"
#include "opengold/message.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace opengold
{
class CampaignParty;
}

namespace opengold::por
{
class TownServiceHost;
struct Equipment;

[[nodiscard]] Equipment make_valuable(const TownServiceHost &host, Coin kind, unsigned value);
[[nodiscard]] std::optional<Coin> valuable_kind(GoldBoxGame game, const Equipment &item) noexcept;
[[nodiscard]] unsigned valuable_sale_price(const CampaignParty &party, const Equipment &item);

// Pool, Curse and Gateway use the original gem prices and item words.
[[nodiscard]] constexpr bool pool_appraisal_table(GoldBoxGame game) noexcept
{
    return game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier;
}

// The shared appraisal choice at shops and qualifying temples (money.pas / money.c).
class AppraisalService
{
  public:
    // Shows the gems and jewelry held by party members or in the legacy purse.
    void open(TownServiceHost &host);
    // The party chose the menu's `choice`. Returns false when the party is
    // done appraising, for the shop or temple to show its own menu again.
    bool choose(TownServiceHost &host, std::size_t choice);

    [[nodiscard]] bool appraising() const noexcept
    {
        return open_;
    }

    // Forgets the menu, as a new run of the tour or a loaded save does.
    void close() noexcept
    {
        open_ = false;
        appraised_.reset();
        choices_.clear();
    }

  private:
    struct HeldValuable
    {
        std::uint32_t owner{};
        std::uint64_t item{};
    };
    enum class Action
    {
        gem,
        jewelry,
        carried,
        sell,
        keep,
        back
    };

    struct Choice
    {
        Action action{};
        HeldValuable held{};
    };

    struct Appraised
    {
        Coin kind{};
        unsigned price{};
        unsigned legacy_value{};
        HeldValuable held{};
    };

    bool open_{};
    std::optional<Appraised> appraised_;
    std::vector<Choice> choices_;
    void show(TownServiceHost &host, std::vector<rules::Message> notice);
};
} // namespace opengold::por
#endif
