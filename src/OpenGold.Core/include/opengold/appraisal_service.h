#ifndef OPENGOLD_APPRAISAL_SERVICE_H
#define OPENGOLD_APPRAISAL_SERVICE_H

#include "opengold/coin_purse.h"
#include "opengold/gold_box_game.h"
#include "opengold/message.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace opengold::por
{
class TownServiceHost;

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
    // Shows the appraisal menu: the gems and jewelry the purse holds.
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
    enum class Choice
    {
        gem,
        jewelry,
        sell,
        keep,
        back
    };

    // The gem or piece of jewelry just valued, which leaves the purse when
    // it is valued and awaits the party's Sell or Keep.
    struct Appraised
    {
        Coin kind{};
        unsigned value{};
    };

    bool open_{};
    std::optional<Appraised> appraised_;
    std::vector<Choice> choices_;
    void show(TownServiceHost &host, std::vector<rules::Message> notice);
};
} // namespace opengold::por
#endif
