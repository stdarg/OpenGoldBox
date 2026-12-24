#ifndef OPENGOLD_DISTRICT_WALLS_H
#define OPENGOLD_DISTRICT_WALLS_H

#include "opengold/wall_art.h"
#include <functional>
#include <memory>

namespace opengold::por
{
namespace detail
{
template <class Value> class Lazy;
}

// A district's walls, put together when first shown: a game builds every
// district at once, and each one's new art is decoded only if the party goes
// there. Copies share them.
class DistrictWalls
{
  public:
    DistrictWalls() = default;
    explicit DistrictWalls(WallArtSet ready);
    explicit DistrictWalls(std::function<WallArtSet()> build);

    [[nodiscard]] const WallArtSet &get() const;

  private:
    std::shared_ptr<detail::Lazy<WallArtSet>> walls_;
};
} // namespace opengold::por
#endif
