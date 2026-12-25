#ifndef OPENGOLDBOX_COMBAT_ICON_PALETTE_H
#define OPENGOLDBOX_COMBAT_ICON_PALETTE_H

#include "localization.h"
#include <array>

namespace presentation::combat_palette
{
inline constexpr int head_count = 14;
inline constexpr std::array<const char *, 16> colors{
    N_("Black"),     N_("Blue"),       N_("Green"),       N_("Cyan"),
    N_("Red"),       N_("Magenta"),    N_("Brown"),       N_("Light gray"),
    N_("Dark gray"), N_("Light blue"), N_("Light green"), N_("Light cyan"),
    N_("Light red"), N_("Pink"),       N_("Yellow"),      N_("White")};
inline constexpr std::array<const char *, 6> parts{N_("Weapon"), N_("Body"), N_("Hair / Face"),
                                                   N_("Shield"), N_("Arms"), N_("Legs")};
} // namespace presentation::combat_palette
#endif
