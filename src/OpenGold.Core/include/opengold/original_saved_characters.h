#ifndef OPENGOLD_ORIGINAL_SAVED_CHARACTERS_H
#define OPENGOLD_ORIGINAL_SAVED_CHARACTERS_H

#include "opengold/campaign_party.h"
#include "opengold/character_art.h"
#include "opengold/creature_catalog.h"
#include "opengold/gold_box_game.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// Predecessor-format character and party transfers under the original rules.
namespace opengold
{

// One character read from DOS, with the optional files that belong to it.
struct OriginalSavedCharacter
{
    std::filesystem::path record_file;
    // The saved game's letter for a saved game's member; none for a
    // character saved alone.
    std::optional<char> saved_game;
    // Its record, its items named as its game names them, and its effects.
    por::Creature creature;
    // Its portrait and combat icon as its record has them.
    por::CharacterAppearance appearance;
    // Buck Rogers keeps its character, ordinary and alternate gear, skills and effects together.
    std::string buck_record;
};

// Where an original game keeps its saves in its folder: SAVE, as each
// game's installer sets it in its CFG file. Empty when there is no such
// game folder.
[[nodiscard]] std::filesystem::path original_save_folder(const std::filesystem::path &game_folder);

// The player characters `game` saved in `save_folder`, as the original lists
// them: each record file of its game's record size whose record is no NPC's;
// those saved alone first, then the saved games' members, each by file name.
// Their items are named from `game_folder`. Throws when a listed
// character's items or effects, or the game folder's items, cannot be read.
[[nodiscard]] std::vector<OriginalSavedCharacter>
read_original_saved_characters(const std::filesystem::path &save_folder,
                               const std::filesystem::path &game_folder, GoldBoxGame game);

// Only removed individuals for a sequel's Add Character command. Secret takes
// the Curse character file alone and deliberately ignores all sidecars.
[[nodiscard]] std::vector<OriginalSavedCharacter>
read_removed_characters(const std::filesystem::path &save_folder,
                        const std::filesystem::path &game_folder, GoldBoxGame game);

struct OriginalSavedParty
{
    std::vector<OriginalSavedCharacter> members;
    std::uint32_t champions_bank_lots{};
};

// The previous game's party slots actually present, A to J. Dark Queen reads
// numbered Death Knights members. The four Pascal loaders use the header's
// saved list of file names in its original order.
[[nodiscard]] std::vector<std::filesystem::path>
original_party_files(const std::filesystem::path &save_folder, GoldBoxGame game);
[[nodiscard]] OriginalSavedParty read_original_party(const std::filesystem::path &party_file,
                                                     const std::filesystem::path &game_folder,
                                                     GoldBoxGame game);

// Adds the character to `party`, whose rules are its game's original rules,
// as the original loads it into its party: its record whole, with its
// experience, its items, readied as they were, and its money into the
// party's purse. Eligible sequel imports retain their game's saved effects. Throws, adding no one,
// when the six PC positions are taken.
MemberId add_original_saved_character(CampaignParty &party, const OriginalSavedCharacter &saved);

} // namespace opengold

#endif
