#ifndef OPENGOLD_COMPANIONS_H
#define OPENGOLD_COMPANIONS_H
#include "opengold/character.h"
#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace opengold
{
// An original NPC who joins the party through ADD NPC, as an SRD character:
// data/companions/companions.json, which the Creature Stats Editor's edits
// reach through opengold_import_edits
// (dev_tools/combat_sprite_catalog/README.md). Skullcrusher (MON4CHA
// 27) is a level-4 Fighter with his record's scores (CADORNA-1).
struct CompanionDefinition
{
    unsigned bank{}, record{}; // the MONnCHA record ADD NPC names
    // An omitted race or gender is chosen from the rules' valid candidates.
    std::string name, race, gender, character_class, alignment, background;
    // The scores rolled, Strength first, before the background's increase of
    // +2 to one ability and +1 to another.
    std::array<int, 6> rolled{};
    rules::Ability plus_two{}, plus_one{};
    // Reached from level 1 with the rules' default choice at each level.
    int level{1};
    std::vector<NewItem> items; // added in order after advancing
    // The cantrips and spells it learns and prepares at level 1, by id; empty
    // for one that casts none or leaves them to its later levels (a default
    // party member's, data/default_parties, or a level-1 companion's).
    std::vector<std::string> spells;
};

// Reads data/companions. Throws std::runtime_error, naming the file, the
// companion and the field, on a file the game cannot use.
[[nodiscard]] std::vector<CompanionDefinition> load_companions(const std::filesystem::path &folder);

// The companion `definition` describes. Throws when the rules refuse it, such
// as an unknown class or a level the class cannot reach. An omitted race or
// gender uses pick(candidate_count); without a picker, tools preview the first.
[[nodiscard]] Character build_companion(const CompanionDefinition &definition,
                                        const rules::CharacterRules &creation,
                                        const rules::RulesModule &rules,
                                        const std::function<unsigned(unsigned)> &pick = {});

// The companion of the monster record `record` of MONnCHA archive `bank`;
// none when `companions` has no definition for it.
[[nodiscard]] std::optional<Character>
original_companion(unsigned bank, unsigned record, std::span<const CompanionDefinition> companions,
                   const rules::CharacterRules &creation, const rules::RulesModule &rules,
                   const std::function<unsigned(unsigned)> &pick = {});
} // namespace opengold
#endif
