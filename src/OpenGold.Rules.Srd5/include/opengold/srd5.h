#ifndef OPENGOLD_SRD5_H
#define OPENGOLD_SRD5_H
#include "opengold/rules.h"
#include "opengold/character_rules.h"
#include <filesystem>

namespace opengold::srd5
{
// Reads a pinned, curated content pack. Unknown definitions/mechanics fail.
[[nodiscard]] std::unique_ptr<rules::RulesModule> load(const std::filesystem::path &content_pack);
// The returned module owns its parsed content; the input may be discarded.
[[nodiscard]] std::unique_ptr<rules::RulesModule> parse_content(std::string_view content);
[[nodiscard]] std::unique_ptr<rules::CharacterRules> character_rules();
// The tags of the records this module writes into a campaign save as text
// (rules::VitalState::resources). Each names its record's layout, which the
// save version covers (docs/CAMPAIGN-GUIDE.md): a new tag needs a new save version.
[[nodiscard]] std::vector<std::string_view> saved_record_formats();
// Pure SRD arithmetic, also used by the deterministic combat resolver.
[[nodiscard]] std::string equipment_note(const rules::CharacterSheet &sheet, std::string_view item);
// What one charged item's quantity counts ("charges", "missiles"); empty when the
// quantity counts items (MAGIC-3).
[[nodiscard]] std::string_view charge_noun(std::string_view item) noexcept;
// A spell's English label, such as "Fireball"; empty for an unknown id.
[[nodiscard]] std::string_view spell_label(std::string_view spell) noexcept;
// A character's details by kind, named for the player: species choices and
// traits, subclass, class features and choices, feats, cantrips and spells.
// Skills, Expertise and Weapon Mastery are left to the sheet's training.
struct SheetDetail
{
    std::string heading;
    std::vector<std::string> names;
};
[[nodiscard]] std::vector<SheetDetail> sheet_details(const rules::CharacterSheet &sheet,
                                                     const rules::CharacterDraft &creation);
// A class as these rules build it, for the Class step of creation: the new
// character of the draft, and what each later level in that class brings, from
// level 2 to the rules' highest, as its level-up describes it. Training the
// class leaves to choice is filled with each group's first options, so the
// sheet's chosen training is an example; its fixed numbers are the class's.
// `module` must be this module (load or parse_content).
struct ClassLevelNote
{
    std::string description;
    // Whether the level also offers a feat or ability points.
    bool feat{};
};
struct ClassExample
{
    rules::CharacterDraft creation;
    rules::CharacterSheet first_level;
    std::vector<ClassLevelNote> later_levels;
    // The armor the class starts trained with, and the Martial weapons besides
    // the Simple weapons every class is trained with: all of them, or only
    // those that are Light or Finesse.
    bool light_armor{}, medium_armor{}, heavy_armor{}, shields{};
    bool martial_weapons{}, light_martial_weapons{}, finesse_martial_weapons{};
};
[[nodiscard]] ClassExample class_example(const rules::RulesModule &module,
                                         rules::CharacterDraft draft);
// A feat's English label, such as "Magic Initiate (Cleric)"; empty for an unknown id.
[[nodiscard]] std::string_view feat_label(std::string_view feat) noexcept;
// Whether the inventory's Use works for the item outside combat: the Manual of
// Bodily Health, a healing or Giant Strength potion (MAGIC-3), or a Wand of
// Secrets (SECRET-1).
[[nodiscard]] bool usable_outside_combat(std::string_view item) noexcept;
[[nodiscard]] int ability_modifier(int score) noexcept;
// What a character adds to its Initiative roll, from the profile its rules
// give it (rules::RulesModule::character_profile): Dexterity's modifier, with
// Alert's Proficiency Bonus or half of it for a Bard's Jack of All Trades.
[[nodiscard]] int initiative_bonus(const rules::CharacterProfile &profile);
// The Proficiency Bonus at a character level (SRD 5.2.1 p. 23): +2 at 1 to 4,
// +3 at 5 to 8, up to +6 at 17 to 20.
[[nodiscard]] int proficiency_bonus(int level) noexcept;
// A character's Hit Point Dice by size, largest first, as SRD 5.2.1 (p. 25)
// keeps a multiclass character's: each class's die once per level in it.
struct HitDice
{
    int die{}, count{};
    bool operator==(const HitDice &) const = default;
};
[[nodiscard]] std::vector<HitDice> hit_dice(const rules::CharacterSheet &sheet);
// Ordinary saving throws: 1 means every roll saves; 21 means no d20 roll saves.
[[nodiscard]] int minimum_save_roll(int difficulty_class, int bonus) noexcept;
// Minimum natural d20 result, including the weapon's automatic critical hit (18–20).
[[nodiscard]] int minimum_attack_roll(int bonus, int armor_class, int critical_from) noexcept;
[[nodiscard]] bool attack_hits(int natural_roll, int bonus, int armor_class) noexcept;
} // namespace opengold::srd5
#endif
