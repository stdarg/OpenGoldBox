#ifndef OPENGOLDBOX_CREATION_RACE_PAGE_H
#define OPENGOLDBOX_CREATION_RACE_PAGE_H
#include "opengold/original_race_facts.h"
#include <godot_cpp/variant/string.hpp>
#include <string_view>

// What the first creation page says of the race it highlights, as the themed
// BBCode themed_rich_text.gd renders: every benefit, limit and resistance the
// game's rules give the race, and how age works there.
namespace presentation
{
// Under a D&D game's original rules. `description` is the race's own line.
[[nodiscard]] godot::String original_race_page(std::string_view description,
                                               opengold::original::Race race,
                                               opengold::GoldBoxGame game,
                                               opengold::original::Aging aging);
// Under the SRD rules. `description` is the species' own text, which lists
// its traits; `species` is its creation id.
[[nodiscard]] godot::String srd_species_page(std::string_view description,
                                             std::string_view species);
} // namespace presentation
#endif
