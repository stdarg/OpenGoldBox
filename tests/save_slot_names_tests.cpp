#include "save_slot_names.h"
#include "test_support.h"
#include <exception>
#include <iostream>
#include <string>

namespace
{

using opengold::test::check;
using presentation::decoded_save_name;
using presentation::encoded_save_name;

// Saves already on players' disks carry these names, so the encoding is fixed.
void file_names()
{
    check(encoded_save_name("Quick save") == "517569636b2073617665",
          "A name is written as the hexadecimal of its bytes");
    check(decoded_save_name("517569636b2073617665") == "Quick save",
          "The file name reads back as the name");
    check(encoded_save_name("").empty(), "An empty name encodes to nothing");
}

void round_trips()
{
    std::string every_byte;

    for (int byte = 0; byte < 256; ++byte)
    {
        every_byte += static_cast<char>(byte);
    }

    check(decoded_save_name(encoded_save_name(every_byte)) == every_byte,
          "Every byte survives, so names in any language do");

    const std::string awkward = "a/b\\c: \"d\"? *<e>|.";
    const auto stem = encoded_save_name(awkward);

    check(stem.find_first_not_of("0123456789abcdef") == std::string::npos,
          "No character a system forbids reaches the file name");
    check(decoded_save_name(stem) == awkward, "Such a name reads back unchanged");
}

void other_files()
{
    check(decoded_save_name("414").empty(), "An odd number of digits is not a save name");
    check(decoded_save_name("4A").empty(), "Uppercase digits are never written");
    check(decoded_save_name("41zz").empty(), "One bad pair rejects the whole name");
    check(decoded_save_name("autosave").empty(), "An ordinary file name is not a save name");
}

} // namespace

int main()
{
    try
    {
        file_names();
        round_trips();
        other_files();
        std::cout << "Save slot name checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
