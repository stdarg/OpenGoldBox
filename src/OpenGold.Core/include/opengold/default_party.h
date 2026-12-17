#ifndef OPENGOLD_DEFAULT_PARTY_H
#define OPENGOLD_DEFAULT_PARTY_H
#include "opengold/campaign_party.h"
#include "opengold/character_art.h"
#include "opengold/companions.h"
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace opengold
{
// An item a default party member starts with: under the original rules an
// item type of its game (its ITEMS file's numbering) and the name it shows;
// under the SRD an equipment key. Readied ones are worn or held.
struct DefaultItem
{
    int type{-1};
    std::string key, name;
    unsigned quantity{1};
    bool readied{};
};

// Points a Buck Rogers character spends on one skill on creation's skill
// screen, the skill named as the screen names it.
struct DefaultSkillPoints
{
    std::string skill;
    int points{};
};

// What a Buck Rogers game's creation asks besides the race, gender, career
// and the first six scores: the seventh score, Tech; the body icon, which is
// the character's picture; the skill screen's points; and a Warrior's weapon
// specializations, each an item template's weapon type and its name.
struct DefaultBuckRogersChoices
{
    int tech{};
    unsigned body_icon{};
    std::vector<DefaultSkillPoints> skills;
    std::vector<DefaultItem> specializations;
};

// One of a game's six default party members (data/default_parties/<game
// folder>.json, docs/PROJECT-REFERENCE.md): the same person under each rule
// set, with one look, and the spells it starts with memorized or prepared.
// A game whose SRD party is not made yet has no SRD character.
struct DefaultPartyMember
{
    std::string name, gender;
    // The portrait and the combat icon; the icon's size follows the race.
    // None for a Buck Rogers character, whose body icon is its picture.
    std::optional<por::CharacterAppearance> appearance;

    struct Original
    {
        // No alignment in the Buck Rogers games.
        std::string race, character_class, alignment;
        // A Krynn cleric's god, chosen on its creation's page (the draft's
        // background); empty for everyone else.
        std::string deity;
        // The rolls the creation's own roll is made into (set_rolled_scores),
        // or in the Buck Rogers games the scores Modify Character sets.
        rules::AbilityArray<int> scores{};
        std::vector<DefaultItem> items;
        // The spells its creation lets it choose (Treasures' magic-user's of
        // levels 1 to 3); empty where the creation offers no choice.
        std::vector<std::string> learned;
        std::vector<std::string> spells;
        std::optional<DefaultBuckRogersChoices> buck_rogers;
    } original;

    struct Srd
    {
        // Made as a companion is (build_companion), at level 1, with no items.
        CompanionDefinition character;
        std::vector<DefaultItem> items;
    };

    std::optional<Srd> srd;
};

// Reads one game's default party. Throws std::runtime_error, naming the file,
// the member and the field, on a file the game cannot use.
[[nodiscard]] std::vector<DefaultPartyMember> load_default_party(const std::filesystem::path &file);

// Adds the default party to `party`, each member made by the party's creation
// rules as a new character is: under the original rules its fixed rolls in the
// creation's own roll (each game's starting experience, training, gold and
// platinum), a Krynn cleric's god, a Buck Rogers character's scores by Modify
// Character and its skills, specializations and body icon by creation's
// pages, its items given readied, and its spells memorized at a Long Rest;
// under the SRD as a level-1 companion with 3d6 x 10 gold pieces. Their items
// cost nothing. Throws, leaving the party as it was, when the rules refuse a
// member or the file has no SRD character for the SRD rules.
void add_default_party(CampaignParty &party, std::span<const DefaultPartyMember> members);
} // namespace opengold
#endif
