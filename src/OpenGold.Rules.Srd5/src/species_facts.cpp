#include "opengold/srd5_species_facts.h"
#include "opengold/srd5.h"
#include <algorithm>

namespace opengold::srd5
{
SpeciesFacts species_facts(std::string_view species)
{
    SpeciesFacts facts;
    facts.speed_feet = species == "goliath" ? 35 : 30;
    if (species == "elf")
    {
        facts.wood_elf_speed_feet = 35;
    }
    facts.small = species == "gnome" || species == "halfling";
    rules::CharacterDraft draft;
    draft.race = std::string(species);
    const auto groups = character_rules()->training_options(draft);
    facts.chooses_size = std::ranges::any_of(groups,
                                             [&](const auto &group)
                                             {
                                                 return group.id == "species:" +
                                                                        std::string(species) +
                                                                        ":size";
                                             });
    return facts;
}
} // namespace opengold::srd5
