// Quick combat, as in the original (QUICK-1): the campaign party keeps who the
// computer plays and whether it casts spells in saves, a fight's end returns
// every member to the player unless Quick is kept, and with magic off the
// computer casts no spell for a Quick member.
#include "opengold/campaign_encounter.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character.h"
#include "opengold/combat_demo.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <tuple>
#include <utility>
#include <cstdint>
#include <cstddef>

using namespace opengold;
using namespace opengold::rules;

namespace
{
const auto root = std::filesystem::path(OPENGOLD_SOURCE_DIR);

using opengold::test::check;

std::unique_ptr<RulesModule> module()
{
    return srd5::load(root / "data/rules/srd-5.2.1/combat.rules");
}

// A level-one Druid with Produce Flame, which the computer lights at once.
Character druid()
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "druid";
    d.background = "sage";
    d.alignment = "neutral_good";
    d.name = "Druid";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    d.rolls[4] = {{6, 6, 6, 1}, 3};
    d.training = {{"class:druid", {"nature", "medicine"}},
                  {"class:druid:primal_order", {"warden"}}};
    d.cantrips = {"produce_flame", "shillelagh"};
    d.spells = SpellChoices{
        {},
        std::vector<std::string>{"cure_wounds", "entangle", "faerie_fire", "thunderwave"},
        {},
        {}};
    return Character(*srd5::character_rules(), d, {});
}

bool casts(const CombatSession &fight, const Command &command)
{
    const auto state = fight.snapshot();
    for (const auto &a : state.combatants)
    {
        if (a.id == state.actor)
        {
            return std::any_of(a.spells.begin(), a.spells.end(),
                               [&](const auto &spell)
                               {
                                   return command.verb == spell ||
                                          command.verb.starts_with(spell + "_");
                               });
        }
    }
    return false;
}

void party_keeps_quick()
{
    CampaignParty party(module());
    const auto id = party.add_pc(druid());
    check(!party.member(id).quick && !party.state().quick_magic, "Nobody starts on Quick");
    party.set_quick(id);
    party.set_quick_magic(true);
    const auto saved = encode_campaign(party, nullptr, "quick");
    check(saved.starts_with("OPENGOLD-CAMPAIGN " + std::to_string(opengold::save_version) + "\n"),
          "Campaign saves carry the save version");
    CampaignParty loaded(module());
    loaded.restore(
        decode_campaign(saved, *srd5::character_rules(), *module(), "quick", nullptr).party);
    check(loaded.member(id).quick && loaded.state().quick_magic,
          "Quick and Quick magic survive a save, for the next fight");
    loaded.take_control();
    check(!loaded.member(id).quick && loaded.state().quick_magic,
          "Taking control returns every member; Quick magic stays as set");
}

// When a fight ends every member is back under the player's control, unless
// the Options screen keeps Quick for the next fight.
void fight_ends_quick()
{
    for (const bool keep : {false, true})
    {
        auto party = std::make_shared<CampaignParty>(module());
        const auto id = party->add_pc(druid());
        party->set_quick(id);
        party->set_quick_magic(true);
        CombatDemo fight(module());
        fight.campaign_party(party);
        fight.keep_quick(keep);
        CampaignEncounter encounter;
        encounter.field.geometry = {12, 9, std::vector<Terrain>(108)};
        encounter.enemies = {{1000, "bandit", "Bandit", Side::opposition, {9, 4}}};
        fight.encounter(std::move(encounter), 42);
        for (unsigned n = 0; n < 2000 && fight.combat().snapshot().outcome == Outcome::ongoing; ++n)
        {
            check(party->member(id).quick, "The member stays on Quick while the fight lasts");
            check(fight.submit(choose_demo_command(fight.combat(), Searching::party)),
                  "The computer's command is legal");
        }
        check(fight.combat().snapshot().outcome != Outcome::ongoing, "The fight ends");
        check(party->member(id).quick == keep,
              keep ? "Keep Quick leaves the member on Quick for the next fight"
                   : "The fight's end returns the member to the player");
        check(party->state().quick_magic, "Quick magic stays as set");
    }
}

int unit_hit_points(const rules::Snapshot &state, EntityId id)
{
    const auto found = std::find_if(state.combatants.begin(), state.combatants.end(),
                                    [&](const auto &unit)
                                    {
                                        return unit.id == id;
                                    });
    return found->hit_points;
}

// DIFF-2: on Easy a won fight leaves no member down; otherwise the member stays so.
void easy_spares_the_winners()
{
    const auto play = [](bool spared)
    {
        const auto rules = module();
        const auto profile = rules->character_profile(druid().sheet(), {}).data;
        rules::VitalState down;
        down.hit_points = 0;
        rules::VitalState frail;
        frail.hit_points = 1;
        Encounter encounter{
            {12, 6, std::vector<Terrain>(72)},
            {{1, "campaign-character", "Standing", Side::party, {1, 1}, profile},
             {2, "campaign-character", "Fallen", Side::party, {1, 3}, profile, down},
             {98, "bandit", "Enemy", Side::opposition, {2, 1}, {}, frail}}};
        encounter.spares_the_party = spared;
        auto fight = rules->create(std::move(encounter), 5);
        for (unsigned n = 0; n < 400 && fight->snapshot().outcome == rules::Outcome::ongoing; ++n)
        {
            check(fight->submit(choose_demo_command(*fight)), "The command is legal");
        }
        const auto state = fight->snapshot();
        check(state.outcome == rules::Outcome::victory, "The party wins");
        const auto log = state.log();
        return std::pair{unit_hit_points(state, 2),
                         std::find(log.begin(), log.end(), "Fallen gets back up.") != log.end()};
    };
    const auto [spared_hp, spared_said] = play(true);
    check(spared_hp == 1 && spared_said, "On Easy a downed member gets back up after a win");
    const auto [normal_hp, normal_said] = play(false);
    check(normal_hp == 0 && !normal_said, "Otherwise a downed member stays down");
}

// The Slums trolls' room: the ogre stands on the one square beside the last
// member standing that the troll could reach, with members down around them.
// A way around the creatures longer than a turn's move takes the troll to her
// other side; with none, it does not charge on the spot.
void blocked_monster_goes_around()
{
    const auto play = [](bool way_around)
    {
        const auto rules = module();
        const auto profile = rules->character_profile(druid().sheet(), {}).data;
        std::vector<Terrain> terrain(56, Terrain::obstacle);
        std::vector<std::pair<int, int>> open{{1, 1}, {2, 1}, {3, 1}, {2, 2},
                                              {3, 2}, {4, 2}, {5, 2}, {4, 3}};
        if (way_around)
        {
            // Eleven squares, more than a charging troll covers in a turn.
            open.insert(
                open.end(),
                {{1, 2}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {2, 6}, {3, 6}, {4, 6}, {4, 5}, {4, 4}});
        }
        for (const auto &[x, y] : open)
        {
            terrain[y * 7 + x] = Terrain::open;
        }
        rules::VitalState down;
        down.hit_points = 0;
        Encounter encounter{
            {7, 8, terrain},
            {{1, "campaign-character", "Last", Side::party, {4, 2}, profile},
             {2, "campaign-character", "Down 1", Side::party, {1, 1}, profile, down},
             {3, "campaign-character", "Down 2", Side::party, {2, 2}, profile, down},
             {4, "campaign-character", "Down 3", Side::party, {3, 2}, profile, down},
             {98, "troll", "Troll", Side::opposition, {2, 1}},
             {99, "ogre", "Ogre", Side::opposition, {3, 1}}}};
        auto fight = rules->create(std::move(encounter), 5);
        bool struck = false;
        for (unsigned n = 0; n < 120 && !struck && fight->snapshot().outcome == Outcome::ongoing;
             ++n)
        {
            const auto state = fight->snapshot();
            auto command = choose_demo_command(*fight);
            if (state.actor != 98 && state.actor != 99)
            {
                const auto legal = fight->legal_commands();
                command = *std::find_if(legal.begin(), legal.end(),
                                        [](const Command &c)
                                        {
                                            return c.verb == "end";
                                        });
            }
            struck = state.actor == 98 && command.target == 1 && command.verb != "move";
            check(fight->submit(command), "The command is legal");
        }
        const auto log = fight->snapshot().log();
        return std::pair{struck, std::find(log.begin(), log.end(), "Troll charges.") != log.end()};
    };
    check(play(true).first, "A troll goes around the creatures to strike the last one standing");
    const auto [struck, charged] = play(false);
    check(!struck && !charged, "With no way around, the troll does not charge on the spot");
}

void magic_off_casts_nothing()
{
    const auto rules = module();
    const auto profile = rules->character_profile(druid().sheet(), {}).data;
    auto fight = rules->create({{12, 6, std::vector<Terrain>(72)},
                                {{1, "campaign-character", "Druid", Side::party, {1, 1}, profile},
                                 {98, "bandit", "Enemy", Side::opposition, {6, 1}}}},
                               5);
    for (unsigned turns = 0; fight->snapshot().actor != 1 && turns < 4; ++turns)
    {
        for (const auto &command : fight->legal_commands())
        {
            if (command.verb == "end" || command.verb == "initiative_keep")
            {
                check(fight->submit(command), "Reach the Druid's turn");
                break;
            }
        }
    }
    check(fight->snapshot().actor == 1, "The Druid acts");
    check(casts(*fight, choose_quick_command(*fight, true)),
          "With Quick magic on, the computer casts for the Druid");
    for (unsigned n = 0; n < 6 && fight->snapshot().actor == 1; ++n)
    {
        const auto command = choose_quick_command(*fight, false);
        check(!casts(*fight, command), "With Quick magic off, the computer casts no spell");
        check(fight->submit(command), "The computer's command is legal");
    }
}

void quick_chooses_the_more_accurate_attack()
{
    for (const bool melee_more_accurate : {false, true})
    {
        const auto rules = srd5::parse_content(
            "OPENGOLD_SRD5 1 quick-test\n"
            "creature target 14 100 0 5 1 1 4 0 0 0 0 0 0 0 0 0 0 1 0\n"
            "creature player 15 100 20 30 " +
            std::string(melee_more_accurate ? "8 1 4 0 4 3 12 9 " : "4 3 12 9 8 1 4 0 ") +
            "80 320 0 0 0 1 0\ninnate_ranged player\n");
        for (const bool adjacent : {false, true})
        {
            const Cell enemy = adjacent ? Cell{2, 2} : Cell{4, 2};
            auto battle = rules->create({{8, 6, std::vector<Terrain>(48)},
                                         {{1, "player", "Player", Side::party, {1, 2}},
                                          {100, "target", "Enemy", Side::opposition, enemy},
                                          {101, "target", "Far enemy", Side::opposition, {6, 2}}}},
                                        12);
            for (unsigned step = 0; step < 4 && battle->snapshot().actor != 1; ++step)
            {
                check(battle->submit(choose_demo_command(*battle)), "Reach the player's turn");
            }
            check(battle->snapshot().actor == 1, "The player acts first");
            const auto first = choose_quick_command(*battle, false);
            const std::string_view expected =
                melee_more_accurate ? (adjacent ? "melee" : "move") : "ranged";
            check(
                first.verb == expected,
                "SRD Quick chooses the higher hit chance after accounting for ranged disadvantage: got " +
                    first.verb);
            check(battle->submit(first), "The chosen weapon action or approach is legal");
            if (first.verb == "move")
            {
                check(choose_quick_command(*battle, false).verb == "melee",
                      "The projected melee choice ends in a legal swing");
            }
        }
    }
}

// A level-one Fighter, Strength its best score.
Character fighter()
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "male";
    d.character_class = "fighter";
    d.background = "soldier";
    d.alignment = "neutral_good";
    d.name = "Fighter";
    d.rolled = true;

    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }

    d.rolls[0] = {{6, 6, 6, 1}, 3};
    return Character(*srd5::character_rules(), d, {});
}

// Ends the others' turns until the member acts.
void reach_turn_of(CombatSession &fight, EntityId member)
{
    for (unsigned n = 0; n < 8 && fight.snapshot().actor != member; ++n)
    {
        for (const auto &command : fight.legal_commands())
        {
            if (command.verb == "end" || command.verb == "initiative_keep")
            {
                check(fight.submit(command), "Reach the member's turn");
                break;
            }
        }
    }

    check(fight.snapshot().actor == member, "The member acts");
}

// A Quick member's whole turn: the verbs it chose in order, each submitted.
std::string quick_turn(CombatSession &fight, EntityId member, bool magic)
{
    std::string verbs;

    for (unsigned n = 0;
         n < 12 && fight.snapshot().actor == member && fight.snapshot().outcome == Outcome::ongoing;
         ++n)
    {
        const auto command = choose_quick_command(fight, magic);
        verbs += (verbs.empty() ? "" : ", ") + command.verb;
        check(fight.submit(command), "Quick's command is legal: " + command.verb);
    }

    return verbs;
}

// A Fighter in a corridor one square wide, Longsword in hand and a Longbow in
// the pack (#1452). It walks up to the bandit and swings the more accurate
// sword; with an ally on the only square beside the bandit it takes up the bow
// and shoots; and with a wall before the bandit too, it can only end its turn.
void quick_shoots_when_the_way_to_melee_is_closed()
{
    const auto rules = module();
    const std::vector<std::string> worn{"longsword", "chain_mail"};
    const auto profile = rules->character_profile(fighter().sheet(), worn).data;
    const auto ally_profile = rules->character_profile(druid().sheet(), {}).data;
    constexpr int width = 12, height = 5, row = 2;
    constexpr EntityId fighter_id = 1, ally_id = 2, bandit_id = 98;

    enum class Way : std::uint8_t
    {
        open,
        closed_by_an_ally,
        closed_and_walled
    };

    for (const auto &[way, expected] :
         {std::pair{Way::open, "move, melee, end"}, std::pair{Way::closed_by_an_ally, "shoot, end"},
          std::pair{Way::closed_and_walled, "end"}})
    {
        std::vector<Terrain> terrain(width * height, Terrain::obstacle);

        for (int x = 0; x < width; ++x)
        {
            terrain[static_cast<std::size_t>(row * width + x)] = Terrain::open;
        }

        if (way == Way::closed_and_walled)
        {
            terrain[row * width + 4] = Terrain::obstacle;
        }

        Encounter encounter{
            {width, height, terrain},
            {{fighter_id, "campaign-character", "Fighter", Side::party, {1, row}, profile},
             {bandit_id, "bandit", "Bandit", Side::opposition, {6, row}}}};
        encounter.participants.front().inventory = {{12, "longbow", 1, -1}};

        if (way != Way::open)
        {
            encounter.participants.push_back(
                {ally_id, "campaign-character", "Ally", Side::party, {5, row}, ally_profile});
        }

        auto fight = rules->create(std::move(encounter), 5);
        reach_turn_of(*fight, fighter_id);
        const auto verbs = quick_turn(*fight, fighter_id, false);
        check(verbs == expected, "Quick takes its best action: " + verbs);
        const auto log = fight->snapshot().log();

        const auto attacks =
            std::ranges::count_if(log,
                                  [](const std::string &line)
                                  {
                                      return line.starts_with("Fighter -> Bandit: d20");
                                  });

        check(attacks == (way == Way::closed_and_walled ? 0 : 1),
              "The attack on the bandit is resolved: " + verbs);
    }
}

// A cleric with a healing spell and Bless, whose spell choices compete on Quick.
Character quick_cleric(unsigned level = 1)
{
    CharacterDraft draft;
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = "cleric";
    draft.background = "acolyte";
    draft.alignment = "lawful_good";
    draft.name = "Cleric";
    draft.rolled = true;

    for (auto &roll : draft.rolls)
    {
        roll = {{6, 5, 4, 1}, 3};
    }

    draft.rolls[4] = {{6, 6, 6, 1}, 3};
    draft.cantrips = {"sacred_flame", "spare_the_dying", "resistance"};
    draft.spells = SpellChoices{{}, std::vector<std::string>{"cure_wounds", "bless"}, {}, {}};
    draft.training = {{"class:cleric", {"medicine", "persuasion"}},
                      {"class:cleric:divine_order", {"protector"}}};
    Character hero(*srd5::character_rules(), draft, {});
    VitalState life{hero.sheet().hit_points};
    const auto rules = module();

    while (hero.sheet().level < static_cast<int>(level))
    {
        check(hero.advance(*rules, life, rules->default_advancement(hero.sheet())),
              "Advance the Quick cleric");
    }

    return hero;
}

void quick_heals_the_wounded_ally()
{
    const auto rules = module();
    const auto cleric_profile = rules->character_profile(quick_cleric().sheet(), {}).data;
    const auto ally_sheet = fighter().sheet();
    const auto ally_profile = rules->character_profile(ally_sheet, {}).data;
    const int scratched = ally_sheet.hit_points - 1;

    for (const auto &[magic, reachable, wounded] :
         {std::tuple{true, true, true}, std::tuple{false, true, true},
          std::tuple{true, false, true}, std::tuple{true, true, false}})
    {
        const int before = wounded ? 1 : scratched;
        Encounter encounter{
            {12, 6, std::vector<Terrain>(72)},
            {{1, "campaign-character", "Cleric", Side::party, {1, 2}, cleric_profile},
             {2,
              "campaign-character",
              "Scratched",
              Side::party,
              {2, 2},
              ally_profile,
              VitalState{scratched}},
             {3, "campaign-character", "Wounded", Side::party, reachable ? Cell{1, 3} : Cell{7, 4},
              ally_profile, VitalState{before}},
             {4, "campaign-character", "Full", Side::party, {0, 2}, ally_profile},
             {98, "bandit", "Bandit", Side::opposition, {8, 2}}}};
        auto fight = rules->create(std::move(encounter), 5);
        reach_turn_of(*fight, 1);
        const auto command = choose_quick_command(*fight, magic);
        const bool should_heal = magic && reachable && wounded;
        check((command.verb == "cure_wounds") == should_heal,
              "Quick selects healing only for a useful reachable target with magic on: " +
                  command.verb);

        if (should_heal)
        {
            check(command.target == 3, "Quick chooses the badly wounded ally ahead of others");
        }
        else
        {
            check(command.verb != "end" && command.verb != "guard",
                  "Without a useful cure Quick considers another useful action");
        }

        check(fight->submit(command), "The cleric's chosen action is legal");
        check((unit_hit_points(fight->snapshot(), 3) > before) == should_heal,
              "The chosen cure restores the wounded ally's Hit Points");
        check(unit_hit_points(fight->snapshot(), 2) == scratched,
              "Quick does not waste its cure on the scratched ally");
    }

    for (const auto &[level, spell, verb] :
         {std::tuple{5U, "cure_wounds", "cure_wounds_3"},
          std::tuple{5U, "healing_word", "healing_word_3"}, std::tuple{11U, "heal", "heal"}})
    {
        auto high_sheet = quick_cleric(level).sheet();
        high_sheet.prepared_spells = {spell, "bless"};
        const auto high_profile = rules->character_profile(high_sheet, {}).data;
        Encounter encounter{
            {12, 6, std::vector<Terrain>(72)},
            {{1, "campaign-character", "Cleric", Side::party, {1, 2}, high_profile},
             {2, "campaign-character", "Wounded", Side::party, {1, 3}, ally_profile, VitalState{1}},
             {98, "skeleton", "Skeleton", Side::opposition, {5, 2}}}};
        auto fight = rules->create(std::move(encounter), 5);
        reach_turn_of(*fight, 1);
        auto offered = fight->legal_commands();

        std::erase_if(offered,
                      [&](const Command &command)
                      {
                          const bool healing = command.verb.starts_with("cure_wounds") ||
                                               command.verb.starts_with("healing_word") ||
                                               command.verb == "heal";
                          return (healing && command.verb != verb) ||
                                 command.verb == "divine_spark" || command.verb == "preserve_life";
                      });

        check(std::ranges::any_of(offered,
                                  [&](const Command &command)
                                  {
                                      return command.verb == verb && command.target == 2;
                                  }),
              "The higher-level healing cast is available: " + std::string(verb));

        check(std::ranges::any_of(offered,
                                  [](const Command &command)
                                  {
                                      return command.verb == "turn_undead";
                                  }),
              "Turn Undead competes with the higher-level healing cast");
        const auto command = choose_demo_command(fight->snapshot(), offered, Searching::party);
        check(command.verb == verb && command.target == 2,
              "Quick uses the available healing cast for its wounded ally: " + command.verb);
        check(fight->submit(command) && unit_hit_points(fight->snapshot(), 2) > 1,
              "The higher-level healing cast resolves and restores Hit Points");
    }
}

// The difficulty setting makes the party's enemies harder, not its own Quick
// members worse: their spell, item and defensive choices use the highest level.
void quick_plays_at_the_highest_level()
{
    const auto rules = module();
    const auto profile = rules->character_profile(druid().sheet(), {}).data;
    auto fight = rules->create({{12, 6, std::vector<Terrain>(72)},
                                {{1, "campaign-character", "Druid", Side::party, {1, 1}, profile},
                                 {98, "bandit", "Enemy", Side::opposition, {6, 1}},
                                 {99, "bandit", "Other", Side::opposition, {6, 3}}}},
                               5);
    bool differs_from_easy = false;
    for (unsigned n = 0; n < 200 && fight->snapshot().outcome == Outcome::ongoing; ++n)
    {
        const auto highest = choose_demo_command(*fight, Searching::by_sight, Difficulty::infernal);
        if (fight->snapshot().actor == 1)
        {
            const auto quick = choose_quick_command(*fight, true);
            const bool weapon_choice = highest.verb == "ranged" || highest.verb == "melee" ||
                                       highest.verb == "shoot" || highest.verb == "throw" ||
                                       highest.verb == "move" || highest.verb == "weapon_select";
            if (!weapon_choice)
            {
                check(quick.verb == highest.verb && quick.target == highest.target &&
                          quick.destination == highest.destination,
                      "Quick uses the highest difficulty's nonweapon tactics");
            }
            const auto easy = choose_demo_command(*fight, Searching::by_sight, Difficulty::easy);
            differs_from_easy = differs_from_easy || easy.verb != highest.verb ||
                                easy.target != highest.target ||
                                easy.destination != highest.destination;
        }
        check(fight->submit(highest), "The computer's command is legal");
    }
    check(differs_from_easy, "The highest level plays differently from Easy");
}
} // namespace

int main()
{
    try
    {
        party_keeps_quick();
        fight_ends_quick();
        easy_spares_the_winners();
        blocked_monster_goes_around();
        magic_off_casts_nothing();
        quick_plays_at_the_highest_level();
        quick_chooses_the_more_accurate_attack();
        quick_shoots_when_the_way_to_melee_is_closed();
        quick_heals_the_wounded_ally();
        std::cout << "Quick combat tests passed\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
