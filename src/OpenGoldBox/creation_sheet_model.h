#ifndef OPENGOLDBOX_CREATION_SHEET_MODEL_H
#define OPENGOLDBOX_CREATION_SHEET_MODEL_H
#include "opengold/character.h"
#include "opengold/message.h"
#include "opengold/srd5.h"
#include <optional>
#include <string>
#include <vector>

// The Character sheet step of character creation as a classic AD&D sheet:
// the facts sheet_text gives a created character (character_sheet_text.h),
// grouped in the sheet's sections, with each ability's classic columns. Every
// label and value is an untranslated message, so this builds and is tested
// without Godot; the creation view translates it (creation_sheet.gd draws it).
// Under the SRD. The original rules' D&D characters have the sheet of
// character_sheet_model.h, and Buck Rogers's keep their text sheet.
namespace presentation::creation_sheet
{
using opengold::rules::Message;

// How a value affects the character, for its colour (UI style guide, 6.2):
// it helps, it hurts, or it is a plain fact.
enum class Effect
{
    plain,
    helps,
    hurts
};

// A labelled value, such as "Race: Human", with a note on a second line
// (an SRD skill's training and where it comes from).
struct Fact
{
    Message label, value;
    Effect effect{Effect::plain};
    Message note;
};

// One ability: its name and score, then its classic columns.
struct AbilityRow
{
    Message name, score;
    Effect score_effect{Effect::plain};
    std::vector<Fact> columns;
};

// A titled list of labelled values, such as the saving throws.
struct Group
{
    Message title;
    std::vector<Fact> rows;
};

// An SRD skill as the training rules give it, with the grants it comes from,
// which the view names (training_control.h).
struct Skill
{
    Fact fact;
    bool proficient{}, expertise{};
    std::vector<opengold::rules::FeatureGrant> sources;
};

struct CreationSheet
{
    std::string name;
    // Race, class, level, alignment, age or background, gender and, under
    // the SRD, the classes the character aims for.
    std::vector<Fact> identity;
    // Experience and money, at the header's right.
    std::vector<Fact> standing;
    // Lines under the header: Krynn's moons, orders and deity.
    std::vector<Message> remarks;
    std::vector<AbilityRow> abilities;
    std::vector<Message> ability_notes;
    // The large boxes: Armor Class, Hit Points, THAC0 or Initiative, speed
    // and, under the SRD, the Proficiency Bonus. Hit Points come second.
    std::vector<Fact> combat;
    // How the Hit Points add up.
    std::vector<Message> hit_point_notes;
    // Beside the boxes, under them: Hit Point Dice and Passive Perception.
    std::vector<Group> centre;
    // The right column, under the portrait.
    std::vector<Group> side;
    // SRD skills, for the right column.
    std::vector<Skill> skills;
    // Below the columns (SRD): features and choices, prepared spells,
    // whether training is complete, and weapon masteries.
    std::vector<Group> details;
    std::optional<bool> training_complete;
    std::vector<opengold::rules::TrainingEntry> masteries;
    std::vector<opengold::InventoryItem> inventory;
};

// The sheet of an SRD character just made, with the Armor Class and speed
// `rules` give it with nothing readied, as sheet_text shows them. Throws
// std::invalid_argument for a character under the original rules.
[[nodiscard]] CreationSheet creation_sheet(const opengold::rules::RulesModule &rules,
                                           const opengold::Character &character);

// A message that is shown as it is, never translated: a name or a number.
[[nodiscard]] Message literal(std::string value);
} // namespace presentation::creation_sheet
#endif
