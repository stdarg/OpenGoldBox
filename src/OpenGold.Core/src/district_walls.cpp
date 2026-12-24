#include "opengold/district_walls.h"
#include "lazy.h"
#include <utility>

namespace opengold::por
{
DistrictWalls::DistrictWalls(WallArtSet ready)
    : walls_(std::make_shared<detail::Lazy<WallArtSet>>(std::move(ready)))
{
}

DistrictWalls::DistrictWalls(std::function<WallArtSet()> build)
    : walls_(std::make_shared<detail::Lazy<WallArtSet>>(std::move(build)))
{
}

const WallArtSet &DistrictWalls::get() const
{
    static const WallArtSet none;

    return walls_ ? walls_->get() : none;
}
} // namespace opengold::por
