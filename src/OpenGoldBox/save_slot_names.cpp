#include "save_slot_names.h"

namespace presentation
{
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
        const auto digit = [](char c)
        {
            return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        };

        const int high = digit(stem[i]), low = digit(stem[i + 1]);

        if (high < 0 || low < 0)
        {
            return {};
        }

        result += static_cast<char>(high * 16 + low);
    }

    return result;
}
} // namespace presentation
