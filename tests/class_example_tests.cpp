#include "opengold/srd5.h"
#include "test_support.h"
#include <cstdlib>
#include <filesystem>
#include <iostream>

using namespace opengold;
using namespace opengold::rules;
using opengold::test::check;

// The Class step's SRD facts: each class's new character and the note of each
// level it gains after.
namespace
{
CharacterDraft draft(std::string character_class)
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = std::move(character_class);
    d.background = "soldier";
    d.alignment = "neutral_good";
    d.rolled = true;
    for (auto &roll : d.rolls)
    {
        roll = {{6, 5, 4, 1}, 3};
    }
    return d;
}
} // namespace

int main(int argc, char **)
{
    try
    {
        const auto rules = srd5::character_rules();
        const auto module = srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                       "data/rules/srd-5.2.1/combat.rules");
        const auto classes = rules->choices(CreationField::character_class);
        check(classes.size() == 12, "The SRD rules have twelve classes");
        for (const auto &choice : classes)
        {
            const auto example = srd5::class_example(*module, draft(choice.id));
            const auto &first = example.first_level;
            check(first.level == 1 && first.character_class == choice.label,
                  choice.id + " starts at level 1 in its class");
            check(first.hit_points == first.hit_die + first.modifiers[Ability::constitution],
                  choice.id + " starts with its whole Hit Die and its Constitution modifier");
            check(example.later_levels.size() == 14,
                  choice.id + " has a note for each level from 2 to the rules' highest, 15");
            for (std::size_t at = 0; at < example.later_levels.size(); ++at)
            {
                check(!example.later_levels[at].description.empty(),
                      choice.id + " level " + std::to_string(at + 2) + " is described");
                if (argc > 1)
                {
                    std::cout << choice.id << ' ' << at + 2 << (example.later_levels[at].feat ? " FEAT" : "")
                              << ": " << example.later_levels[at].description << '\n';
                }
            }
        }
        const auto fighter = srd5::class_example(*module, draft("fighter"));
        check(fighter.first_level.hit_die == 10 &&
                  fighter.first_level.save_proficiencies[Ability::strength] &&
                  fighter.first_level.save_proficiencies[Ability::constitution] &&
                  !fighter.first_level.save_proficiencies[Ability::wisdom],
              "A Fighter has a d10 and saves with Strength and Constitution");
        check(fighter.later_levels[3].description == "Extra Attack: two attacks with each Attack action.\n"
                                         "Tactical Shift: after Second Wind, move up to half "
                                         "Speed without provoking Opportunity Attacks.\n"
                                         "Proficiency Bonus +3.",
              "A Fighter's level 5 is its level-up's own note: " +
                  fighter.later_levels[3].description);
        const auto feat_at = [&](unsigned level)
        {
            return fighter.later_levels.at(level - 2).feat;
        };
        check(feat_at(4) && feat_at(6) && feat_at(8) && feat_at(12) && feat_at(14) &&
                  !feat_at(5) && !feat_at(10),
              "A Fighter is offered a feat at levels 4, 6, 8, 12 and 14");
        check(fighter.heavy_armor && fighter.shields && fighter.martial_weapons,
              "A Fighter is trained with every armor and weapon");
        const auto rogue = srd5::class_example(*module, draft("rogue"));
        check(rogue.light_armor && !rogue.medium_armor && !rogue.shields &&
                  !rogue.martial_weapons && rogue.light_martial_weapons &&
                  rogue.finesse_martial_weapons,
              "A Rogue wears Light armor and wields Light or Finesse Martial weapons");
        const auto wizard = srd5::class_example(*module, draft("wizard"));
        check(!wizard.light_armor && !wizard.shields && !wizard.light_martial_weapons,
              "A Wizard is trained with no armor and only Simple weapons");
        // Whatever the draft had chosen for another class is not carried over.
        auto chosen = draft("wizard");
        chosen.training["class:fighter"] = {"athletics"};
        check(srd5::class_example(*module, chosen).first_level.hit_die == 6,
              "Earlier training choices do not reach the example");
        std::cout << "Class example tests passed\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
