#include "save_slot_names.h"

#include <cstddef>

namespace presentation
{
namespace
{

// The value of a lowercase hexadecimal digit, or -1.
int hex_digit_value(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }

    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }

    return -1;
}

} // namespace

std::string encoded_save_name(std::string_view name)
{
    static constexpr std::string_view hex = "0123456789abcdef";
    std::string result;

    for (unsigned char c : name)
    {
        result += hex[c >> 4];
        result += hex[c & 15];
    }

    return result;
}

std::string decoded_save_name(std::string_view stem)
{
    std::string result;

    if (stem.size() % 2)
    {
        return {};
    }

    for (std::size_t i = 0; i < stem.size(); i += 2)
    {
        const int high = hex_digit_value(stem[i]);
        const int low = hex_digit_value(stem[i + 1]);

        if (high < 0 || low < 0)
        {
            return {};
        }

        result += static_cast<char>(high * 16 + low);
    }

    return result;
}

} // namespace presentation
