// Play with Default Party: each game's own default party
// (data/default_parties, docs/PROJECT-REFERENCE.md), made by the game's creation
// rules under the original rules and under the SRD. The original rules read
// the game's files, each game's folder found by its files
// (installed_games.h); a game whose files are not here is skipped. The SRD parties need no game
// files; Gateway, Pools of Darkness, Treasures, the Krynn games and the Buck
// Rogers games have none.
#include "opengold/authored_items.h"
#include "opengold/buck_rogers_creation.h"
#include "opengold/campaign_party.h"
#include "opengold/character_art.h"
#include "opengold/default_party.h"
#include "opengold/game_census.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original_spells.h"
#include "opengold/srd5.h"
#include "opengold/ua_design.h"
#include "opengold/ua_session.h"
#include "installed_games.h"
#include "test_support.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::test::check;
using opengold::test::rejects;

const std::filesystem::path source_dir(OPENGOLD_SOURCE_DIR);

[[nodiscard]] std::vector<opengold::DefaultPartyMember> party_of(GoldBoxGame game)
{
    return opengold::load_default_party(source_dir / "data/default_parties" /
                                        (std::string(opengold::game_folder(game)) + ".json"));
}

// The folder of `game` the developer has, or empty.
[[nodiscard]] std::filesystem::path developer_folder(GoldBoxGame game)
{
    return opengold::test::installed_game_folder(game);
}

[[nodiscard]] std::vector<opengold::MemberId> members_of(const opengold::CampaignParty &party)
{
    std::vector<opengold::MemberId> ids;
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            ids.push_back(id);
        }
    }
    return ids;
}

// What every default party has: its six members in the file's order, with
// full Hit Points, their looks, their readied items in use, and money (gold,
// or Curse's platinum; a Buck Rogers character's credits are in its record).
void check_party(const opengold::CampaignParty &party,
                 const std::vector<opengold::DefaultPartyMember> &file, const std::string &what,
                 const opengold::por::CharacterArt *art)
{
    const auto ids = members_of(party);
    check(ids.size() == 6, what + " has six members");
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        const auto &member = party.member(ids[n]);
        const auto &sheet = member.character.sheet();
        const auto &wanted = file[n];
        check(sheet.name == wanted.name, what + ": member " + std::to_string(n + 1) + " is " +
                                             wanted.name + ", not " + sheet.name);
        check(sheet.hit_points > 0 && member.vitals.hit_points == sheet.hit_points,
              what + ": " + sheet.name + " starts with full Hit Points");
        if (wanted.appearance)
        {
            check(member.character.appearance().portrait_head == wanted.appearance->portrait_head,
                  what + ": " + sheet.name + " has the file's portrait");
            if (art)
            {
                art->validate(member.character.appearance());
            }
        }
        const auto &items = sheet.original ? wanted.original.items : wanted.srd->items;
        std::size_t readied = 0;
        for (const auto &item : items)
        {
            readied += item.readied ? 1 : 0;
        }
        check(member.character.inventory().items().size() == items.size(),
              what + ": " + sheet.name + " carries the file's items");
        check(member.equipped.size() == readied,
              what + ": " + sheet.name + " has its readied items in use: " +
                  std::to_string(member.equipped.size()) + " of " + std::to_string(readied));
    }
    const auto &purse = party.state().wealth;
    check(file.front().original.buck_rogers || purse[3] > 0 || purse[4] > 0,
          what + " brings its money");
}

// The experience each game's creation starts a single-class character with.
// In the Krynn games it follows the class and in the Buck Rogers games the
// career: these come from the rules' own tables.
[[nodiscard]] unsigned starting_experience(GoldBoxGame game,
                                           const opengold::rules::CharacterSheet &sheet)
{
    const auto profession = static_cast<opengold::original::Profession>(sheet.original->profession);
    switch (game)
    {
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
    case GoldBoxGame::dark_queen_of_krynn:
        return static_cast<unsigned>(opengold::original::starting_experience(profession, game));
    case GoldBoxGame::countdown_to_doomsday:
    case GoldBoxGame::matrix_cubed:
        return *opengold::original::career_experience_for_level(
            profession, opengold::original::buck_rogers_starting_level(game), game);
    case GoldBoxGame::curse_of_the_azure_bonds:
        return 25000;
    case GoldBoxGame::secret_of_the_silver_blades:
        return 200000;
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return 3000;
    case GoldBoxGame::pools_of_darkness:
        return 1500001;
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return 22600;
    default:
        return 0;
    }
}

// A Buck Rogers member as its creation's pages left it: the file's seven
// scores, set by Modify Character; its body icon; a Warrior's
// specializations, each a weapon the specialization page offers; every skill
// point spent on the skills listed; 1,000 credits; and, on joining, the two
// items every new character carries.
void buck_rogers_choices(opengold::CampaignParty &party,
                         const std::vector<opengold::DefaultPartyMember> &file, GoldBoxGame game,
                         const std::filesystem::path &folder)
{
    namespace og = opengold::original;
    const auto what = std::string(opengold::game_title(game)) + "'s original party";
    const auto stock = opengold::load_buck_rogers_stock(folder, game);
    const auto offered = og::specializable_weapon_types(stock.templates);
    const auto ids = members_of(party);
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        const auto &chosen = *file[n].original.buck_rogers;
        const auto record = og::buck_rogers_record_of(party.game_record(ids[n]));
        check(record.has_value(), what + ": " + file[n].name + " is the game's own record");
        const auto &creature = record->creature;
        for (std::size_t ability = 0; ability < 6; ++ability)
        {
            const auto wanted = file[n].original.scores[opengold::rules::all_abilities[ability]];
            check(creature.abilities[ability] == wanted &&
                      creature.current_abilities[ability] == creature.abilities[ability],
                  what + ": " + file[n].name + " has the file's scores");
        }
        check(creature.abilities[6] == chosen.tech, what + ": " + file[n].name + " has its Tech");
        check(creature.icon == chosen.body_icon, what + ": " + file[n].name + " has its icon");
        check(creature.level == og::buck_rogers_starting_level(game) && creature.credits == 1000,
              what + ": " + file[n].name + " starts at the game's level with 1,000 credits");
        for (const auto &weapon : chosen.specializations)
        {
            const auto type = static_cast<std::uint8_t>(weapon.type);
            const auto found =
                std::ranges::find(stock.templates, type, &opengold::buck_rogers::Item::type);
            check(std::ranges::find(offered, type) != offered.end() &&
                      found != stock.templates.end() &&
                      opengold::buck_rogers_item_name(*found, stock.item_words) == weapon.name,
                  what + ": " + file[n].name + " specializes in an offered weapon, " + weapon.name);
            check(og::specialization_level(creature, type) > 0,
                  what + ": " + file[n].name + " is specialized in " + weapon.name);
        }
        for (const auto &spent : chosen.skills)
        {
            unsigned number = 1;
            while (og::skill_definition(og::skill_numbered(number)).name != spent.skill)
            {
                ++number;
            }
            check(og::level_of(creature.skills, og::skill_numbered(number)) >= spent.points,
                  what + ": " + file[n].name + " has its points in " + spent.skill);
        }
        opengold::outfit_buck_rogers_character(party, ids[n], stock);
        check(og::buck_rogers_record_of(party.game_record(ids[n]))->items.size() == 2,
              what + ": " + file[n].name + " joins with the two free items");
    }
}

// Completing the final caster's choices closes the rest even when more
// non-casters follow in the configured roster.
void casters_finish_before_the_last_default_member()
{
    constexpr auto game = GoldBoxGame::pool_of_radiance;
    const auto folder = developer_folder(game);
    if (folder.empty())
    {
        return;
    }
    auto members = party_of(game);
    std::stable_partition(members.begin(), members.end(),
                          [](const auto &member)
                          {
                              return !member.original.spells.empty();
                          });
    check(!members.front().original.spells.empty() && members.back().original.spells.empty(),
          "The regression party has a caster followed by a non-caster");
    opengold::CampaignParty party(
        opengold::original::rules_module(opengold::load_original_content(folder, game)),
        opengold::original::character_rules(opengold::original::default_aging, game));
    opengold::add_default_party(party, members);
    const auto ids = members_of(party);
    check(ids.size() == members.size() && !party.state().spell_rest,
          "The default party is complete and its spell selection is closed");
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        check(party.member(ids[n]).character.sheet().name == members[n].name &&
                  party.memorized_spells(ids[n]).size() == members[n].original.spells.size(),
              "Every member retains their place and their selected spells");
    }
}

// Under the original rules each game's creation sets the starting level:
// level 1 in Pool of Radiance, trained up from each later game's starting
// experience (Gateway's 3,000 to Pools of Darkness's 1,500,001); the casters
// have their spells memorized, and Treasures' magic-user knows the spells
// chosen on its creation's page. Pools of Darkness's and Death Knights'
// creation then gives each its equipment, and Champions' its knights, as the
// games do; a Buck Rogers character's pages make its record.
void original_party(GoldBoxGame game, const opengold::por::CharacterArt *art)
{
    const auto folder = developer_folder(game);
    if (folder.empty())
    {
        std::cout << opengold::game_title(game)
                  << "'s files are not here; its original party is not made.\n";
        return;
    }
    const auto file = party_of(game);
    opengold::CampaignParty party(
        opengold::original::rules_module(opengold::load_original_content(folder, game)),
        opengold::original::character_rules(opengold::original::default_aging, game));
    auto input = file;
    if (game == GoldBoxGame::pool_of_radiance)
    {
        input.front().original.items.push_back(
            {.type = opengold::original_item::arrows, .name = "Arrows", .quantity = 40});
    }
    opengold::add_default_party(party, input);
    const auto what = std::string(opengold::game_title(game)) + "'s original party";
    check_party(party, file, what, art);
    const auto ids = members_of(party);
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        const auto &member = party.member(ids[n]);
        const auto &sheet = member.character.sheet();
        check(sheet.original.has_value(), what + ": " + sheet.name + " is an original character");
        // Every member of the Realms games after Pool of Radiance's is of one
        // class; a Champions knight starts at level 1.
        const unsigned lowest_level =
            game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::champions_of_krynn ? 1
                                                                                             : 2;
        check(game == GoldBoxGame::pool_of_radiance
                  ? sheet.level == 1 && member.experience == 0
                  : std::cmp_greater_equal(sheet.level, lowest_level) &&
                        member.experience == starting_experience(game, sheet),
              what + ": " + sheet.name + " starts at the game's own level, not level " +
                  std::to_string(sheet.level) + " with " + std::to_string(member.experience));
        check(sheet.prepared_spells.size() == file[n].original.spells.size(),
              what + ": " + sheet.name + " has its spells memorized");
        for (const auto &spell : file[n].original.learned)
        {
            const auto &known = sheet.original->known_spells;
            const auto number = opengold::original::spell_number(spell);
            check(number && std::ranges::find(known, *number) != known.end(),
                  what + ": " + sheet.name + " knows " + spell + ", chosen at creation");
        }
    }
    // The casters' Long Rest is over before the game begins.
    check(!party.state().spell_rest && !party.state().training_rest,
          what + " begins with its Long Rest finished");
    if (opengold::is_buck_rogers(game))
    {
        buck_rogers_choices(party, file, game, folder);
        return;
    }
    if (game != GoldBoxGame::pools_of_darkness && game != GoldBoxGame::death_knights_of_krynn &&
        game != GoldBoxGame::champions_of_krynn && game != GoldBoxGame::dark_queen_of_krynn)
    {
        return;
    }
    // Champions gives only a knight its creation's equipment, packed.
    const auto definitions = opengold::load_item_definitions(folder, game);
    for (const auto id : ids)
    {
        opengold::outfit_original_character(party, id, definitions);
        const auto &member = party.member(id);
        const bool champions = game == GoldBoxGame::champions_of_krynn;
        const bool outfitted = !champions || member.character.sheet().original->knight_order != 0;
        check(!outfitted || !(champions ? member.character.inventory().items().empty()
                                        : member.equipped.empty()),
              what + ": " + member.character.sheet().name + " has its creation's equipment");
    }
}

// A game whose SRD party is not made yet refuses the SRD rules, naming why,
// and adds no one.
void srd_party_not_made(GoldBoxGame game)
{
    const auto file = party_of(game);
    opengold::CampaignParty party(
        opengold::srd5::load(source_dir / "data/rules/srd-5.2.1/combat.rules"),
        opengold::srd5::character_rules());
    rejects(
        [&]
        {
            opengold::add_default_party(party, file);
        },
        std::string(opengold::game_title(game)) + "'s default party has no SRD characters");
    check(members_of(party).empty(),
          std::string(opengold::game_title(game)) + ": a refused SRD party adds no one");
}

// Treasures' magic-user must list as many spells as its creation's page asks.
void treasures_spell_choice_is_whole()
{
    const auto folder = developer_folder(GoldBoxGame::treasures_of_the_savage_frontier);
    if (folder.empty())
    {
        return;
    }
    auto file = party_of(GoldBoxGame::treasures_of_the_savage_frontier);
    auto mage = std::ranges::find(file, std::string("magic_user"),
                                  [](const opengold::DefaultPartyMember &member)
                                  {
                                      return member.original.character_class;
                                  });
    check(mage != file.end() && !mage->original.learned.empty(),
          "Treasures' party has a magic-user who chooses spells");
    mage->original.learned.pop_back();
    opengold::CampaignParty party(
        opengold::original::rules_module(
            opengold::load_original_content(folder, GoldBoxGame::treasures_of_the_savage_frontier)),
        opengold::original::character_rules(opengold::original::default_aging,
                                            GoldBoxGame::treasures_of_the_savage_frontier));
    rejects(
        [&]
        {
            opengold::add_default_party(party, file);
        },
        "A Treasures magic-user short of its creation's spell choices is refused");
}

// The original rules of `game`, from its files.
[[nodiscard]] opengold::CampaignParty original_rules_party(GoldBoxGame game,
                                                           const std::filesystem::path &folder)
{
    return opengold::CampaignParty(
        opengold::original::rules_module(opengold::load_original_content(folder, game)),
        opengold::original::character_rules(opengold::original::default_aging, game));
}

// A Krynn cleric must have its god, as creation's page asks for one.
void krynn_cleric_needs_a_god()
{
    const auto game = GoldBoxGame::champions_of_krynn;
    const auto folder = developer_folder(game);
    if (folder.empty())
    {
        return;
    }
    auto file = party_of(game);
    auto cleric = std::ranges::find_if(file,
                                       [](const opengold::DefaultPartyMember &member)
                                       {
                                           return !member.original.deity.empty();
                                       });
    check(cleric != file.end(), "Champions' party has a cleric of a god");
    cleric->original.deity.clear();
    auto party = original_rules_party(game, folder);
    rejects(
        [&]
        {
            opengold::add_default_party(party, file);
        },
        "A Krynn cleric without a god is refused");
    check(members_of(party).empty(), "A refused Krynn party adds no one");
}

// A Countdown character must spend every point its skill screen gives.
void buck_rogers_skill_points_are_spent()
{
    const auto game = GoldBoxGame::countdown_to_doomsday;
    const auto folder = developer_folder(game);
    if (folder.empty())
    {
        return;
    }
    auto file = party_of(game);
    file.front().original.buck_rogers->skills.pop_back();
    auto party = original_rules_party(game, folder);
    rejects(
        [&]
        {
            opengold::add_default_party(party, file);
        },
        "A Countdown character leaving skill points unspent is refused");
}

// Unlimited Adventures' party plays a design, here the kit's own templates:
// made under the kit's rules with the design's start, then given its gems,
// jewelry and set of equipment as every new character of the design is
// (ua::outfit_new_character), its casters' first-level spells memorized.
void ua_original_party(const opengold::por::CharacterArt *art)
{
    const auto folder = developer_folder(GoldBoxGame::unlimited_adventures);
    if (folder.empty() || !opengold::ua::is_kit_folder(folder))
    {
        std::cout << "Unlimited Adventures' kit is not here; its original party is not made.\n";
        return;
    }
    const opengold::ua::DesignFiles files(folder, {});
    const auto file = party_of(GoldBoxGame::unlimited_adventures);
    opengold::CampaignParty party(
        opengold::original::rules_module(opengold::ua::load_design_content(files)),
        opengold::original::character_rules(opengold::original::default_aging,
                                            GoldBoxGame::unlimited_adventures));
    opengold::add_default_party(party, file);
    const std::string what = "Unlimited Adventures' original party";
    check_party(party, file, what, art);
    for (std::size_t n = 0; n < file.size(); ++n)
    {
        const auto id = members_of(party)[n];
        const auto &sheet = party.member(id).character.sheet();
        check(sheet.original && sheet.level >= 4,
              what + ": " + sheet.name + " starts at the design's level");
        check(sheet.prepared_spells.size() == file[n].original.spells.size(),
              what + ": " + sheet.name + " has its spells memorized");
        opengold::ua::outfit_new_character(party, id, files);
    }
    check(!party.member(members_of(party)[1]).character.inventory().items().empty(),
          what + ": the design's equipment arms its fighter");
}

// Under the SRD the same six people are level-1 characters of the nearest
// species and class.
void srd_party(GoldBoxGame game, const opengold::por::CharacterArt *art)
{
    const auto file = party_of(game);
    opengold::CampaignParty party(
        opengold::srd5::load(source_dir / "data/rules/srd-5.2.1/combat.rules"),
        opengold::srd5::character_rules());
    opengold::add_default_party(party, file);
    const auto what = std::string(opengold::game_title(game)) + "'s SRD party";
    check_party(party, file, what, art);
    const auto ids = members_of(party);
    for (std::size_t n = 0; n < ids.size(); ++n)
    {
        const auto &character = party.member(ids[n]).character;
        const auto &sheet = character.sheet();
        check(!sheet.original && sheet.level == 1, what + ": " + sheet.name + " is level 1");
        // Each listed spell is a cantrip it knows, one it learned or one it
        // prepared.
        const auto &draft = character.creation_data();
        for (const auto &spell : file[n].srd->character.spells)
        {
            bool found = draft.cantrips &&
                         std::ranges::find(*draft.cantrips, spell) != draft.cantrips->end();
            found = found ||
                    std::ranges::find(sheet.prepared_spells, spell) != sheet.prepared_spells.end();
            if (draft.spells)
            {
                for (const auto &[group, picks] : draft.spells->learning)
                {
                    found = found || std::ranges::find(picks, spell) != picks.end();
                }
            }
            check(found, what + ": " + sheet.name + " has " + spell);
        }
    }
}

// A member the rules refuse adds no one.
void a_refused_member_adds_no_one()
{
    auto file = party_of(GoldBoxGame::pool_of_radiance);
    file[5].srd->character.character_class = "no_such_class";
    opengold::CampaignParty party(
        opengold::srd5::load(source_dir / "data/rules/srd-5.2.1/combat.rules"),
        opengold::srd5::character_rules());
    rejects(
        [&]
        {
            opengold::add_default_party(party, file);
        },
        "An unknown class is refused");
    check(members_of(party).empty(), "A refused default party adds no one");
}

// A file the game cannot use names what is wrong.
void an_unusable_file_is_refused()
{
    rejects(
        [&]
        {
            (void)opengold::load_default_party(source_dir / "data/default_parties/NONE.json");
        },
        "A missing file is refused");
}
} // namespace

int main()
{
    try
    {
        casters_finish_before_the_last_default_member();
        std::optional<opengold::por::CharacterArt> art;
        if (const auto pool = developer_folder(GoldBoxGame::pool_of_radiance); !pool.empty())
        {
            art = opengold::por::CharacterArt::load(pool);
        }
        for (const auto game :
             {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
              GoldBoxGame::secret_of_the_silver_blades})
        {
            srd_party(game, art ? &*art : nullptr);
            original_party(game, art ? &*art : nullptr);
        }
        for (const auto game :
             {GoldBoxGame::gateway_to_the_savage_frontier, GoldBoxGame::pools_of_darkness,
              GoldBoxGame::treasures_of_the_savage_frontier, GoldBoxGame::champions_of_krynn,
              GoldBoxGame::death_knights_of_krynn, GoldBoxGame::dark_queen_of_krynn,
              GoldBoxGame::countdown_to_doomsday, GoldBoxGame::matrix_cubed})
        {
            srd_party_not_made(game);
            original_party(game, art ? &*art : nullptr);
        }
        treasures_spell_choice_is_whole();
        krynn_cleric_needs_a_god();
        buck_rogers_skill_points_are_spent();
        srd_party(GoldBoxGame::unlimited_adventures, art ? &*art : nullptr);
        ua_original_party(art ? &*art : nullptr);
        a_refused_member_adds_no_one();
        an_unusable_file_is_refused();
        std::cout << "Default party tests passed\n";
        return 0;
    }
    catch (const std::exception &failure)
    {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
