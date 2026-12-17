#pragma once

#include <array>

namespace opengold::original::kit_ai
{
// The kit considers memorized IDs below 128 (aiturn.c). Its 126 character and
// monster spells precede the item-only powers. These are the two columns used
// by spell selection and target rating from CKIT's spelltab.c.
inline constexpr std::array<unsigned char, 137> priorities{
    1, 1, 0, 1, 0, 1, 1, 0, 2, 5, 0, 0, 0, 0, 5, 1, 1, 0, 2, 2, 4, 0, 7, 0, 2, 0, 0, 1,
    1, 2, 0, 3, 1, 4, 0, 2, 0, 3, 0, 4, 1, 5, 0, 2, 4, 1, 7, 5, 6, 1, 7, 1, 2, 3, 4, 0,
    1, 0, 1, 0, 0, 1, 5, 1, 5, 3, 0, 6, 1, 4, 2, 4, 5, 6, 0, 7, 1, 1, 1, 1, 6, 7, 0, 6,
    7, 4, 7, 6, 0, 0, 5, 6, 5, 7, 1, 5, 1, 2, 1, 4, 9, 0, 8, 9, 0, 0, 0, 4, 3, 3, 8, 3,
    0, 7, 9, 3, 3, 4, 3, 6, 5, 0, 3, 3, 6, 0, 3, 2, 7, 6, 0, 0, 7, 5, 1, 1, 1,
};
inline constexpr std::array<unsigned char, 137> blockers{
    1,   2,   0,  0,   5,  8,  9,  10,  0,   11, 5, 12, 12, 14, 0,  8,  9,   16,  17,  0,
    53,  19,  52, 20,  21, 22, 51, 23,  24,  25, 0, 28, 29, 30, 38, 0,  0,   33,  0,   34,
    0,   49,  0,  36,  37, 0,  0,  39,  52,  25, 0, 45, 46, 41, 42, 0,  45,  0,   21,  5,
    0,   1,   11, 0,   0,  0,  0,  0,   45,  3,  0, 0,  32, 0,  0,  0,  5,   0,   71,  69,
    11,  35,  0,  111, 0,  27, 0,  63,  0,   13, 0, 0,  68, 52, 73, 11, 25,  0,   0,   36,
    0,   0,   0,  0,   0,  0,  0,  52,  119, 0,  0, 57, 0,  65, 0,  25, 106, 121, 122, 11,
    118, 123, 0,  0,   0,  0,  39, 113, 0,   52, 0, 0,  0,  0,  73, 25, 0,
};
} // namespace opengold::original::kit_ai
