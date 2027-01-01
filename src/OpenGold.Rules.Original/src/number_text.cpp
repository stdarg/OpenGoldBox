#include "number_text.h"

#include <array>
#include <charconv>
#include <cstddef>

namespace opengold::original
{
std::string spaced_numbers(std::string_view prefix, std::span<const int> numbers)
{
    // A space and the widest int ("-2147483648").
    constexpr std::size_t widest_number = 12;
    std::string text(prefix);
    text.reserve(text.size() + numbers.size() * 4);

    // Gathered here and appended in large pieces: an append for each number
    // costs more than writing it.
    std::array<char, 512> piece;
    std::size_t used = 0;

    for (const auto number : numbers)
    {
        if (used + widest_number > piece.size())
        {
            text.append(piece.data(), used);
            used = 0;
        }

        piece[used++] = ' ';

        // Most of a combatant's numbers are a single digit, many of them zero.
        if (number >= 0 && number < 10)
        {
            piece[used++] = static_cast<char>('0' + number);
        }
        else
        {
            const auto end =
                std::to_chars(piece.data() + used, piece.data() + piece.size(), number).ptr;
            used = static_cast<std::size_t>(end - piece.data());
        }
    }

    text.append(piece.data(), used);
    return text;
}
} // namespace opengold::original
