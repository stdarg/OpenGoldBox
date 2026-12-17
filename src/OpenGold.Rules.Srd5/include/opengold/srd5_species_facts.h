#ifndef OPENGOLD_SRD5_SPECIES_FACTS_H
#define OPENGOLD_SRD5_SPECIES_FACTS_H
#include <optional>
#include <string_view>

namespace opengold::srd5
{
// What a species gives every character of it before its creation choices,
// for the creation page to show: the Speed the character starts with, whether
// it is Small, and whether it chooses between Medium and Small instead.
// A species changes no ability score, and the module has no age.
struct SpeciesFacts
{
    int speed_feet{};
    // The Speed its Wood Elf lineage gives instead; none for other species.
    std::optional<int> wood_elf_speed_feet;
    bool small{};
    bool chooses_size{};
};

// `species` is a creation choice's id, such as "dwarf".
[[nodiscard]] SpeciesFacts species_facts(std::string_view species);
} // namespace opengold::srd5
#endif
