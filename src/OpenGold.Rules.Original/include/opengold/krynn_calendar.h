#ifndef OPENGOLD_KRYNN_CALENDAR_H
#define OPENGOLD_KRYNN_CALENDAR_H

#include <array>
#include <cstdint>

namespace opengold::original
{
// Solinari, Lunitari and Nuitari, in native display and script order.
struct KrynnMoons
{
    std::array<int, 3> phases{}, counters{};
};
[[nodiscard]] std::uint64_t krynn_calendar_day(std::uint64_t minutes) noexcept;
[[nodiscard]] KrynnMoons krynn_moons(std::uint64_t days) noexcept;
} // namespace opengold::original

#endif
