#ifndef OPENGOLD_ORIGINAL_NUMBER_TEXT_H
#define OPENGOLD_ORIGINAL_NUMBER_TEXT_H

#include <span>
#include <string>
#include <string_view>

namespace opengold::original
{
// `prefix`, then each number in decimal after a space: the text a combatant's
// numbers are saved as. Every combat snapshot writes it for every combatant.
[[nodiscard]] std::string spaced_numbers(std::string_view prefix, std::span<const int> numbers);
} // namespace opengold::original

#endif
