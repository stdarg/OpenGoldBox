// The Alignment step's page (creation_alignment_model.h): the class and deity
// limits come from the creation rules, and each game shows its own effects.
#include "creation_alignment_model.h"
#include "opengold/original.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <algorithm>
#include <iostream>

using opengold::GoldBoxGame;
using opengold::rules::CharacterDraft;
using opengold::rules::english;
using opengold::test::check;
using namespace presentation::creation_alignment;

namespace
{
using Names = std::vector<std::string>;

CharacterDraft draft_of(std::string race, std::string klass, std::string alignment = {})
{
    CharacterDraft draft;
    draft.race = std::move(race);
    draft.character_class = std::move(klass);
    draft.alignment = std::move(alignment);
    return draft;
}

bool lists(const Names &names, std::string_view name)
{
    return std::ranges::find(names, name) != names.end();
}

// The page's facts in English, one a line, lists joined as the view joins them.
std::string text_of(const Page &page)
{
    std::string text = english(page.name) + "\n" + english(page.meaning) + "\n" +
                       english(page.effects_title);
    for (const auto &fact : page.effects)
    {
        auto message = fact.text;
        std::string list;
        for (const auto &name : fact.listed)
        {
            list += (list.empty() ? "" : ", ") + name;
        }
        message.arguments.push_back({"list", list, false});
        text += "\n" + english(message);
    }
    return text;
}

bool says(const std::string &text, std::string_view part)
{
    return text.find(part) != std::string::npos;
}

void forgotten_realms_limits_come_from_the_rules()
{
    const auto curse = opengold::original::character_rules(
        opengold::original::default_aging, GoldBoxGame::curse_of_the_azure_bonds);
    check(open_alignments(*curse, draft_of("human", "paladin")) == Names{"Lawful Good"},
          "A paladin can only be Lawful Good");
    check(open_alignments(*curse, draft_of("human", "ranger")) ==
              Names{"Lawful Good", "Neutral Good", "Chaotic Good"},
          "A ranger can only be good");
    const auto thief = open_alignments(*curse, draft_of("human", "thief"));
    check(thief.size() == 7 && !lists(thief, "Lawful Good") && !lists(thief, "Chaotic Good"),
          "A thief is never Lawful Good or Chaotic Good");
    check(open_alignments(*curse, draft_of("human", "fighter")).size() == 9,
          "A fighter can be any alignment");
    const auto fighter = draft_of("human", "fighter");
    check(classes_closed_to(*curse, fighter, "lawful_good") == Names{"Thief"},
          "Of a human's classes only the thief cannot be Lawful Good");
    const auto evil = classes_closed_to(*curse, fighter, "chaotic_evil");
    check(evil == Names{"Paladin", "Ranger"}, "A paladin and a ranger cannot be Chaotic Evil");
    check(classes_closed_to(*curse, fighter, "neutral_good") == Names{"Paladin"},
          "Only the paladin cannot be Neutral Good");
    check(deities_open_to(*curse, draft_of("human", "cleric"), "lawful_good").empty(),
          "The Forgotten Realms games choose no deity");
}

void krynn_limits_come_from_the_rules()
{
    const auto champions = opengold::original::character_rules(
        opengold::original::default_aging, GoldBoxGame::champions_of_krynn);
    check(open_alignments(*champions, draft_of("krynn_human", "knight")) == Names{"Lawful Good"},
          "A Knight of Solamnia is Lawful Good");
    check(open_alignments(*champions, draft_of("krynn_human", "fighter")).size() == 6,
          "Krynn offers no evil alignment");
    const auto cleric = draft_of("krynn_human", "cleric");
    check(deities_open_to(*champions, cleric, "lawful_good") ==
                  Names{"Paladine", "Majere", "Kiri-Jolith", "Mishakal"} &&
              deities_open_to(*champions, cleric, "neutral_good").size() == 7 &&
              deities_open_to(*champions, cleric, "lawful_neutral") ==
                  Names{"Sirrion", "Reorx", "Shinare"},
          "Champions: a good deity needs a good cleric; Neutral Good may serve any");
    check(deities_open_to(*champions, draft_of("krynn_human", "fighter"), "lawful_good").empty(),
          "A fighter chooses no deity");
    const auto dark_queen = opengold::original::character_rules(
        opengold::original::default_aging, GoldBoxGame::dark_queen_of_krynn);
    check(deities_open_to(*dark_queen, cleric, "lawful_good") ==
                  Names{"Paladine", "Majere", "Kiri-Jolith", "Mishakal"} &&
              deities_open_to(*dark_queen, cleric, "neutral_good").size() == 4 &&
              deities_open_to(*dark_queen, cleric, "neutral") ==
                  Names{"Sirrion", "Reorx", "Shinare"},
          "Dark Queen: good clerics serve good deities and neutral clerics neutral ones");
}

void the_srd_limits_nothing()
{
    const auto srd = opengold::srd5::character_rules();
    const auto draft = draft_of("human", "", "chaotic_evil");
    check(open_alignments(*srd, draft).size() == 9 &&
              classes_closed_to(*srd, draft, "chaotic_evil").empty(),
          "The SRD limits no class's alignment");
    const auto text = text_of(page(*srd, GoldBoxGame::pool_of_radiance, RuleSet::srd, draft));
    check(says(text, "Chaotic Evil\nA chaotic evil character") &&
              says(text, "in Pool of Radiance, SRD rules") &&
              says(text, "no class limits alignment") && says(text, "Spirit Guardians") &&
              says(text, "takes Force damage") && says(text, "in one temple, a priest's blessing") &&
              !says(text, "Temple of Bane") &&
              !says(text, "Protection from Evil") &&
              says(text, "Alignment has no other effect in this game."),
          "The SRD page in Pool of Radiance:\n" + text);
    const auto secret = text_of(
        page(*srd, GoldBoxGame::secret_of_the_silver_blades, RuleSet::srd, draft));
    check(!says(secret, "Bound swords") && says(secret, "no event, shop, temple"),
          "The SRD page in Secret has no swords and no events:\n" + secret);
}

void each_game_shows_its_own_effects()
{
    const auto rules_of = [](GoldBoxGame game)
    {
        return opengold::original::character_rules(opengold::original::default_aging, game);
    };
    const auto pool = rules_of(GoldBoxGame::pool_of_radiance);
    const auto good = text_of(page(*pool, GoldBoxGame::pool_of_radiance, RuleSet::original,
                                   draft_of("human", "fighter", "lawful_good")));
    check(says(good, "Lawful Good\nA lawful good character") &&
              says(good, "Your class: a Fighter can be any alignment in the list.") &&
              says(good, "these cannot be Lawful Good: Thief.") &&
              says(good, "under Protection from Good") && says(good, "in one temple, a priest's blessing") &&
              !says(good, "Temple of Bane") &&
              says(good, "any character may ready them without harm") &&
              !says(good, "Changing class") && !says(good, "Dispel Evil") &&
              says(good, "Alignment has no other effect in this game."),
          "Pool of Radiance, Lawful Good:\n" + good);
    const auto evil = text_of(page(*pool, GoldBoxGame::pool_of_radiance, RuleSet::original,
                                   draft_of("human", "fighter", "chaotic_evil")));
    check(says(evil, "Chaotic Evil\nA chaotic evil character") &&
              says(evil, "Other classes: every class open to your race can be Chaotic Evil.") &&
              says(evil, "under Protection from Evil") && good != evil,
          "Pool of Radiance, Chaotic Evil:\n" + evil);
    const auto curse = rules_of(GoldBoxGame::curse_of_the_azure_bonds);
    const auto curse_evil =
        text_of(page(*curse, GoldBoxGame::curse_of_the_azure_bonds, RuleSet::original,
                     draft_of("human", "fighter", "chaotic_evil")));
    check(says(curse_evil, "in one town, a commander judges") &&
              !says(curse_evil, "Yulash") && !says(curse_evil, "Red Plume") && says(curse_evil, "Changing class") &&
              says(curse_evil, "Dispel Evil") && says(curse_evil, "Paladin, Ranger.") &&
              !says(curse_evil, "Bound swords"),
          "Curse, Chaotic Evil:\n" + curse_evil);
    const auto neutral =
        text_of(page(*curse, GoldBoxGame::curse_of_the_azure_bonds, RuleSet::original,
                     draft_of("human", "fighter", "neutral")));
    check(says(neutral, "never hinder a neutral character") && !says(neutral, "Dispel Evil"),
          "Curse, True Neutral:\n" + neutral);
    const auto secret = rules_of(GoldBoxGame::secret_of_the_silver_blades);
    const auto secret_evil =
        text_of(page(*secret, GoldBoxGame::secret_of_the_silver_blades, RuleSet::original,
                     draft_of("human", "fighter", "lawful_evil")));
    check(!says(secret_evil, "Dispel Evil") && says(secret_evil, "no event, shop, temple"),
          "Secret, Lawful Evil:\n" + secret_evil);
    const auto champions = rules_of(GoldBoxGame::champions_of_krynn);
    const auto cleric =
        text_of(page(*champions, GoldBoxGame::champions_of_krynn, RuleSet::original,
                     draft_of("krynn_human", "cleric", "lawful_neutral")));
    check(says(cleric, "evil alignments are not offered") && says(cleric, "Red Robes") &&
              says(cleric, "may serve Sirrion, Reorx, Shinare.") &&
              says(cleric, "2,000 experience points") && !says(cleric, "Changing class"),
          "Champions, a neutral cleric:\n" + cleric);
    auto devout = draft_of("krynn_human", "cleric", "lawful_good");
    devout.background = "paladine";
    check(open_alignments(*champions, devout).size() == 6,
          "A cleric's own limits do not count the deity chosen");
    const auto knight =
        text_of(page(*champions, GoldBoxGame::champions_of_krynn, RuleSet::original,
                     draft_of("krynn_human", "knight", "lawful_good")));
    check(says(knight, "a Knight of Solamnia must be Lawful Good.") && !says(knight, "Clerics:"),
          "Champions, a knight:\n" + knight);
    const auto dark_queen = rules_of(GoldBoxGame::dark_queen_of_krynn);
    const auto speaker =
        text_of(page(*dark_queen, GoldBoxGame::dark_queen_of_krynn, RuleSet::original,
                     draft_of("krynn_human", "fighter", "lawful_good")));
    check(says(speaker, "in one story event, alignment only decides which party member speaks") &&
              !says(speaker, "Oracle") && !says(speaker, "tomb"),
          "Dark Queen names no place:\n" + speaker);
    const auto none = page(*pool, GoldBoxGame::pool_of_radiance, RuleSet::original,
                           draft_of("human", "fighter"));
    check(none.name.source.empty() && none.meaning.source.empty() && !none.effects.empty(),
          "With no alignment highlighted the page still shows the game's effects");
}
} // namespace

int main()
{
    try
    {
        forgotten_realms_limits_come_from_the_rules();
        krynn_limits_come_from_the_rules();
        the_srd_limits_nothing();
        each_game_shows_its_own_effects();
        std::cout << "Creation alignment tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
