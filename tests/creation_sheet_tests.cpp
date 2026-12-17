// The SRD's Character sheet step (creation_sheet_model.h): it carries every
// fact sheet_text gives a created character.
#include "creation_sheet_model.h"
#include "game_rules.h"
#include "installed_games.h"
#include "opengold/original.h"
#include "test_support.h"
#include <iostream>

using opengold::test::check;
using namespace presentation::creation_sheet;
using opengold::rules::Ability;
using opengold::rules::english;

namespace
{
RulesFiles rules_files()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    return {std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/rules/srd-5.2.1/combat.rules", game};
}

const RulesFiles files = rules_files();
const GameRules original_rules{GameRules::Set::original, opengold::original::default_aging};

std::string signed_text(int value)
{
    return value > 0 ? "+" + std::to_string(value) : std::to_string(value);
}

// The value of the fact labelled `label`, in English; empty when none is.
std::string value_of(const std::vector<Fact> &facts, std::string_view label)
{
    for (const auto &fact : facts)
    {
        if (english(fact.label) == label)
        {
            return english(fact.value);
        }
    }
    return {};
}

const Group *group_titled(const std::vector<Group> &groups, std::string_view title)
{
    for (const auto &group : groups)
    {
        if (english(group.title) == title)
        {
            return &group;
        }
    }
    return nullptr;
}

struct Made
{
    std::shared_ptr<opengold::CampaignParty> party;
    opengold::Character character;
};

Made srd_character(std::string race, std::string klass, std::string background)
{
    auto party = new_campaign_party(GameRules{}, files);
    opengold::rules::CharacterDraft draft;
    draft.name = "Brenna";
    draft.gender = "female";
    draft.race = std::move(race);
    draft.character_class = std::move(klass);
    draft.alignment = "neutral_good";
    draft.background = std::move(background);
    draft.rolled = true;
    for (auto &roll : draft.rolls)
    {
        roll = {{6, 5, 4, 1}, 3};
    }
    opengold::Character character(*party->character_rules(), draft, {});
    return {std::move(party), std::move(character)};
}

// An original character of this race, class and alignment, rolled from
// `seed` until `wanted` accepts its sheet.
template <typename Wanted>
Made original_character(std::string race, std::string profession, std::string alignment,
                        Wanted wanted)
{
    auto party = new_campaign_party(original_rules, files);
    for (std::uint32_t seed = 1; seed < 5000; ++seed)
    {
        opengold::rules::CharacterDraft draft;
        draft.name = "Rowan";
        draft.gender = "male";
        draft.race = race;
        draft.character_class = profession;
        draft.alignment = alignment;
        opengold::RandomState random{seed};
        party->character_rules()->roll_in_place(draft, random);
        opengold::Character character(*party->character_rules(), draft, {});
        if (wanted(character.sheet()))
        {
            return {std::move(party), std::move(character)};
        }
    }
    throw std::runtime_error("No roll makes the character wanted");
}

// The original rules' characters have the sheet of character_sheet_model.h
// (character_sheet_tests.cpp); this one refuses them.
void original_characters_have_their_own_sheet()
{
    const auto made = original_character("human", "fighter", "lawful_good",
                                         [](const opengold::rules::CharacterSheet &)
                                         {
                                             return true;
                                         });
    try
    {
        (void)creation_sheet(made.party->rule_module(), made.character);
    }
    catch (const std::invalid_argument &)
    {
        return;
    }
    check(false, "The SRD's creation sheet refuses a character under the original rules");
}

// The SRD sheet holds what sheet_text shows a created character, and the
// classic SRD fields: modifiers, saving throws, skills, Initiative and the rest.
void srd_sheet()
{
    const auto made = srd_character("dwarf", "fighter", "soldier");
    const auto &s = made.character.sheet();
    const auto sheet = creation_sheet(made.party->rule_module(), made.character);
    check(sheet.name == "Brenna" && value_of(sheet.identity, "Race") == s.race &&
              value_of(sheet.identity, "Class") == s.character_class &&
              value_of(sheet.identity, "Level") == "1" &&
              value_of(sheet.identity, "Alignment") == s.alignment &&
              value_of(sheet.identity, "Background") == s.background &&
              value_of(sheet.identity, "Gender") == s.gender && sheet.standing.empty(),
          "The SRD header holds race, class, level, alignment, background and gender");
    for (std::size_t at = 0; at < 6; ++at)
    {
        const auto ability = opengold::rules::all_abilities[at];
        const auto &row = sheet.abilities[at];
        check(english(row.score) == std::to_string(s.scores[ability]) &&
                  value_of(row.columns, "Modifier") == signed_text(s.modifiers[ability]) &&
                  value_of(row.columns, "Saving throw") ==
                      signed_text(s.saving_throws[ability]) +
                          (s.save_proficiencies[ability] ? " *" : ""),
              "Each ability shows its score, modifier and saving throw, marked when proficient");
    }
    const auto profile = made.party->rule_module().character_profile(s, {});
    check(value_of(sheet.combat, "Armor Class") == std::to_string(profile.armor_class) &&
              value_of(sheet.combat, "Hit points") ==
                  std::to_string(s.hit_points) + " / " + std::to_string(s.hit_points) &&
              value_of(sheet.combat, "Initiative") ==
                  signed_text(s.modifiers[Ability::dexterity]) &&
              value_of(sheet.combat, "Speed") == "30 ft" &&
              value_of(sheet.combat, "Proficiency bonus") == "+2",
          "The SRD boxes: AC, Hit Points, Initiative (a fighter's Dexterity), speed and +2");
    int perception = 0;
    check(sheet.skills.size() == s.training.skills.size() && sheet.skills.size() == 18,
          "Every SRD skill is listed");
    for (std::size_t at = 0; at < sheet.skills.size(); ++at)
    {
        const auto &skill = s.training.skills[at];
        check(english(sheet.skills[at].fact.label) == skill.label &&
                  english(sheet.skills[at].fact.value) == signed_text(skill.bonus) &&
                  sheet.skills[at].proficient == skill.proficient,
              "Each skill has the training rules' modifier and proficiency");
        if (skill.id == "perception")
        {
            perception = skill.bonus;
        }
    }
    check(value_of(sheet.centre.front().rows, "Hit Dice") == "1d10" &&
              value_of(sheet.centre.front().rows, "Passive Perception") ==
                  std::to_string(10 + perception),
          "Hit Dice and Passive Perception (10 + Perception)");
    const auto *features = group_titled(sheet.details, "Features and choices");
    const auto details = opengold::srd5::sheet_details(s, made.character.creation_data());
    check(features && features->rows.size() == details.size() &&
              english(features->rows.front().label) == details.front().heading,
          "The features and choices are the rules' own");
    check(sheet.training_complete == s.training.complete &&
              sheet.masteries.size() == s.training.masteries.size() &&
              sheet.hit_point_notes.size() == s.hp_messages.size(),
          "The training and the Hit Point explanation come along");
    check(english(sheet.ability_notes.front()) == "* Proficient saving throw",
          "The mark is explained");
}
} // namespace

int main()
{
    if (files.original_game.empty())
    {
        std::cout << "Skipped: Pool of Radiance's files are not here\n";
        return 0;
    }
    try
    {
        original_characters_have_their_own_sheet();
        srd_sheet();
        std::cout << "Creation sheet tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
