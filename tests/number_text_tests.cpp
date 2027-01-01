#include "number_text.h"
#include "test_support.h"
#include <cstddef>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace
{
using opengold::original::spaced_numbers;
using opengold::test::check;

// The same text put together the plain way, which saves already on disk hold.
std::string expected_text(const std::string &prefix, const std::vector<int> &numbers)
{
    std::string text = prefix;

    for (const auto number : numbers)
    {
        text += ' ' + std::to_string(number);
    }

    return text;
}

void known_text()
{
    const std::vector<int> numbers{0, 7, 10, -1, 100};
    check(spaced_numbers("profile", numbers) == "profile 0 7 10 -1 100",
          "Each number follows a space");
    check(spaced_numbers("profile", {}) == "profile", "No numbers leave the prefix alone");
}

void every_width()
{
    std::vector<int> numbers{0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()};

    for (long long power = 1; power <= 1'000'000'000; power *= 10)
    {
        for (const auto value : {power - 1, power, power + 1})
        {
            numbers.push_back(static_cast<int>(value));
            numbers.push_back(static_cast<int>(-value));
        }
    }

    check(spaced_numbers("p", numbers) == expected_text("p", numbers),
          "Numbers of every width are written as before");
}

void long_lists()
{
    // Lengths on both sides of each place the text is gathered and appended,
    // with narrow and wide numbers to move where that falls.
    for (const int number : {0, 42, std::numeric_limits<int>::min()})
    {
        for (std::size_t count = 0; count <= 600; ++count)
        {
            const std::vector<int> numbers(count, number);
            check(spaced_numbers("p", numbers) == expected_text("p", numbers),
                  std::to_string(count) + " numbers of " + std::to_string(number) +
                      " are all written");
        }
    }
}
} // namespace

int main()
{
    try
    {
        known_text();
        every_width();
        long_lists();
        std::cout << "Number text checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
