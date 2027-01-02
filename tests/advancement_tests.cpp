#include "combat_fixture.h"
#include "opengold/campaign_save.h"
#include "opengold/srd5.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <tuple>
#include <cctype>
#include "opengold/character_creator.h"
#include "split_aim.h"
#include "installed_games.h"
#include "test_support.h"
using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;
using opengold::test::rejects;

auto module()
{
    return srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                      "data/rules/srd-5.2.1/combat.rules");
}

Character character(std::string klass)
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = klass;
    d.alignment = "neutral_good";
    d.background = "sage";
    d.name = "Advancement " + klass;
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    return Character(*srd5::character_rules(), d, {});
}

std::string saved(const CampaignParty &p)
{
    return encode_campaign(p, nullptr, "advancement-fixture");
}

bool offers(const CombatSession &s, std::string_view verb)
{
    const auto commands = s.legal_commands();
    return std::any_of(commands.begin(), commands.end(),
                       [&](const auto &c)
                       {
                           return c.verb == verb;
                       });
}

Command command(const CombatSession &s, std::string_view verb)
{
    for (const auto &c : s.legal_commands())
    {
        if (c.verb == verb)
        {
            return c;
        }
    }
    throw std::runtime_error("Missing command: " + std::string(verb));
}

CombatantView unit(const CombatSession &s, EntityId id)
{
    for (const auto &c : s.snapshot().combatants)
    {
        if (c.id == id)
        {
            return c;
        }
    }
    throw std::runtime_error("Missing actor");
}

auto duel(const RulesModule &rules, const CampaignParty &party)
{
    auto participants = party.participants();
    participants[0].cell = {1, 1};
    participants.push_back({99, "vanguard", "Target", Side::opposition, {8, 1}});
    Encounter encounter{{30, 9, std::vector<Terrain>(270)}, participants};
    for (unsigned seed = 0; seed < 100; ++seed)
    {
        auto combat = rules.create(encounter, seed);
        if (combat->snapshot().actor == participants[0].id)
        {
            return combat;
        }
    }
    throw std::runtime_error("No first initiative seed");
}

void copies_share_a_history()
{
    const opengold::SharedHistory<int> nothing;
    check(nothing.entries().empty(), "A new history has no entries");

    opengold::SharedHistory<int> first(std::vector<int>{1, 2});
    auto copy = first;
    check(&copy.entries() == &first.entries(), "A copy shares the entries");

    copy.detach_for_change().push_back(3);
    check(first.entries().size() == 2 && copy.entries().size() == 3,
          "A change to a copy leaves the other as it was");

    auto third = first;
    const auto &unshared = third.detach_for_change();
    check(unshared.capacity() > unshared.size(), "A copy leaves room for one more entry");

    const auto *held = &copy.entries();
    copy.detach_for_change().push_back(4);
    check(&copy.entries() == held, "A history nobody shares is changed where it is");
}

void dwarf_class_sources()
{
    for (const auto &[klass, die] : std::vector<std::pair<std::string, int>>{{"barbarian", 12},
                                                                             {"bard", 8},
                                                                             {"cleric", 8},
                                                                             {"druid", 8},
                                                                             {"fighter", 10},
                                                                             {"monk", 8},
                                                                             {"paladin", 10},
                                                                             {"ranger", 10},
                                                                             {"rogue", 8},
                                                                             {"sorcerer", 6},
                                                                             {"warlock", 8},
                                                                             {"wizard", 6}})
    {
        auto draft = character(klass).creation_data();
        draft.race = "dwarf";
        draft.rolls[2] = {{6, 4, 4, 1}, 3};
        const auto adjustments = srd5::character_rules()->adjustments("sage");
        for (unsigned i = 0; i < adjustments.size(); ++i)
        {
            if (adjustments[i].bonuses[Ability::constitution] == 0)
            {
                draft.adjustment = i;
                break;
            }
        }
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        auto id = party.add_pc(Character(*srd5::character_rules(), draft, {}));
        party.award_experience(2700, "dwarf-source");
        const unsigned maximum =
            klass == "fighter" || klass == "cleric" || klass == "wizard" ? 4 : 1;
        for (unsigned level = 1; level <= maximum; ++level)
        {
            if (level > 1)
            {
                auto choice = party.default_advancement(id);
                if (level == 4)
                {
                    choice.abilities = {};
                    choice.abilities[Ability::constitution] = 2;
                }
                party.advance(id, choice);
            }
            const auto &sheet = party.member(id).character.sheet();
            const int expected = die + 3 + (level - 1) * (die / 2 + 4) + (level == 4 ? 4 : 0);
            check(
                sheet.hit_points == expected,
                "All starting classes and supported advancement have independent Dwarf HP totals");
            check(sheet.racial_messages.front().source == "Dwarven Toughness: +{hp} maximum HP." &&
                      sheet.racial_messages.front().arguments[0].value == std::to_string(level),
                  "All class paths expose the attained Toughness contribution");
            if (level > 1)
            {
                check(sheet.hp_explanation ==
                          "Level " + std::to_string(level) + ": " + std::to_string(expected) +
                              " maximum HP; gain " +
                              std::to_string(die / 2 + 4 + (level == 4 ? 4 : 0)) + ".",
                      "A level-up's Hit Point line tells the player the new maximum and the gain");
            }
            auto bytes = saved(party);
            CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
            restored.restore(decode_campaign(bytes, *srd5::character_rules(), *module(),
                                             "advancement-fixture", nullptr)
                                 .party);
            check(restored.member(id).character.sheet().racial_modifiers ==
                          sheet.racial_modifiers &&
                      saved(restored) == bytes,
                  "Reload preserves source explanation and campaign bytes");
        }
    }
}

// Rules key on the class, never its label: every class's sheet is offered its
// next level, and a misspelt or translated label is rejected instead of being
// read as a character with no class features to advance.
void class_identity()
{
    const auto rules = module();
    for (const auto &choice : srd5::character_rules()->choices(CreationField::character_class))
    {
        check(rules->advancement_options(character(choice.id).sheet()).level == 2,
              "Every class is recognised by its rules");
    }
    auto misspelt = character("wizard").sheet();
    misspelt.character_class = "Wizzard";
    rejects(
        [&]
        {
            (void)rules->advancement_options(misspelt);
        });
}

void progression()
{
    for (const char *klass : {"fighter", "cleric", "wizard"})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(character(klass));
        const auto level1 = saved(party);
        rejects(
            [&]
            {
                party.advance(id, {});
            });
        check(saved(party) == level1, "Insufficient XP is atomic");
        check(!party.level_due(party.member(id)), "No level is due without its experience");
        party.award_experience(2700, "fourth-level");
        check(party.level_due(party.member(id)), "Experience makes a level due");
        check(party.member(id).character.sheet().level == 1, "XP does not auto-advance");
        auto wounded = party.checkpoint();
        wounded.roster[0].vitals.hit_points -= 3;
        wounded.roster[0].vitals.resources =
            std::string_view(klass) == "fighter"
                ? "SRD13 1 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0"
            : std::string_view(klass) == "wizard"
                ? "SRD13 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                : "SRD13 0 1 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 \"\" 0 0 0 0 0 0 0 FX9 1 0 0";
        party.restore(std::move(wounded));
        party.begin_combat();
        check(!party.can_advance(id), "Advancement unavailable during combat");
        check(party.level_due(party.member(id)), "The level stays due during combat");
        rejects(
            [&]
            {
                party.advance(id, {});
            });
        party.end_combat();
        for (unsigned level = 2; level <= 4; ++level)
        {
            const auto before = saved(party);
            const auto old = party.member(id);
            auto choice = party.default_advancement(id);
            if (level == 4)
            {
                choice.abilities = {};
                choice.abilities[Ability::constitution] = 2;
            }
            auto bad = choice;
            bad.spells.push_back("unimplemented");
            rejects(
                [&]
                {
                    party.advance(id, bad);
                });
            check(saved(party) == before, "Rejected spell cannot change state or choices");
            if (level == 4)
            {
                bad = choice;
                bad.abilities[Ability::constitution] = 1;
                rejects(
                    [&]
                    {
                        party.advance(id, bad);
                    });
                check(saved(party) == before, "Incomplete ability allocation is atomic");
            }
            const auto preview = party.preview_advancement(id, choice);
            check(saved(party) == before, "Preview is entirely read only");
            party.advance(id, choice);
            const auto &now = party.member(id);
            check(std::cmp_equal(now.character.sheet().level, level) &&
                      now.vitals == preview.vitals,
                  "Confirmation matches HP and resource preview");
            check(now.character.sheet().hit_points - now.vitals.hit_points == 3,
                  "Level-up preserves pre-existing HP deficit");
            check(now.character.advancements().size() == level - 1,
                  "Each confirmed choice is retained");
            check(old.character.advancements().size() == level - 2,
                  "A copy taken before the level keeps its own history");
            check(party.level_due(now) == (level < 4),
                  "A level stays due until the last one earned is gained");
            auto fallen = old;
            fallen.vitals.dead = true;
            check(party.level_due(old) && !party.level_due(fallen), "No level is due to the dead");

            if (level == 4)
            {
                check(now.character.sheet().modifiers[Ability::constitution] ==
                          old.character.sheet().modifiers[Ability::constitution] + 1,
                      "Constitution ability points update modifier");
                const int expected = old.character.sheet().hit_die / 2 + 1 +
                                     old.character.sheet().modifiers[Ability::constitution] + 4;
                check(now.character.sheet().hit_points - old.character.sheet().hit_points ==
                          expected,
                      "Constitution growth applies retroactively to all four levels");
            }
            const auto bytes = saved(party);
            auto loaded = decode_campaign(bytes, *srd5::character_rules(), *module(),
                                          "advancement-fixture", nullptr);
            CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
            restored.restore(std::move(loaded.party));
            check(saved(restored) == bytes,
                  "Level and choice history survive full save reconstruction");
        }
        check(!party.can_advance(id), "Supported progression stops at level four");
        check(party.member(id).vitals.resources ==
                  (std::string_view(klass) == "fighter"
                       ? "SRD13 2 0 0 0 0 0 0 0 0 0 0 0 0 4 0 0 0 \"\" 0 1 0 0 0 0 0 FX9 1 0 0"
                   : std::string_view(klass) == "wizard"
                       ? "SRD13 0 3 3 0 0 0 0 0 0 0 0 0 0 4 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                       // A Cleric's two Channel Divinity uses arrive at level two.
                       : "SRD13 0 3 3 0 0 0 0 0 0 0 0 0 0 4 0 0 0 \"\" 0 0 0 0 0 2 0 FX9 1 0 0"),
              "Only new resource capacity is added across three advancements");
    }
    CampaignParty capped(module(), GoldBoxGame::pool_of_radiance);
    auto high = character("fighter").creation_data();
    for (auto &roll : high.rolls)
    {
        roll = {{6, 6, 6, 1}, 3};
    }
    const auto creation = srd5::character_rules();
    // Starting points stop at 20 (SRD 5.2.1, pages 5 and 20).
    check(creation->allocate_points(high, {2, 0, 0, 0, 0, 0}).has_value() &&
              !creation->allocate_points(high, {3, 0, 0, 0, 0, 0}),
          "An 18 can take two starting points, up to 20");
    // A character saved before that limit, with six points on an 18, still
    // loads as it was saved.
    auto older = high;
    older.rules_data = "attributes-v1 6 0 0 0 0 0";
    CampaignParty boosted(module(), GoldBoxGame::pool_of_radiance);
    const auto strong = boosted.add_pc(Character(*creation, older, {}));
    boosted.award_experience(2700, "starting-points");
    for (unsigned level = 2; level <= 4; ++level)
    {
        boosted.advance(strong, boosted.default_advancement(strong));
    }

    const auto bytes = saved(boosted);
    auto loaded = decode_campaign(bytes, *creation, *module(), "advancement-fixture", nullptr);
    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
    restored.restore(std::move(loaded.party));
    check(restored.member(strong).character.sheet().scores[Ability::strength] == 24 &&
              saved(restored) == bytes,
          "An older starting Strength 24 survives training, advancement and a save round trip");

    const auto cap = capped.add_pc(Character(*srd5::character_rules(), high, {}));
    capped.award_experience(2700, "cap");
    for (unsigned level = 2; level <= 3; ++level)
    {
        capped.advance(cap, capped.default_advancement(cap));
    }
    auto invalid = capped.default_advancement(cap);
    invalid.abilities = {};
    invalid.abilities[Ability::constitution] = 2;
    const auto unchanged = saved(capped);
    rejects(
        [&]
        {
            capped.advance(cap, invalid);
        });
    check(saved(capped) == unchanged, "Ability cap rejects without partially applying level or HP");
}

// The save the level-up screens' check loads (level_up_buttons_tests.gd): a
// level-3 Fighter with the experience for levels 4 and 5, and a new Wizard
// with none.
void write_level_up_fixture()
{
    const auto folder = opengold::test::installed_game_folder(GoldBoxGame::pool_of_radiance);

    if (folder.empty())
    {
        return;
    }

    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto fighter = party.add_pc(character("fighter"));
    party.award_experience(6500, "fifth-level");

    for (unsigned level = 2; level <= 3; ++level)
    {
        party.advance(fighter, party.default_advancement(fighter));
    }

    party.add_pc(character("wizard"));
    write_campaign_file(std::filesystem::path(OPENGOLD_BINARY_DIR) / "level-up-ui.ogs",
                        encode_campaign(party, nullptr, campaign_asset_identity(folder)));
}

void hp_history()
{
    struct Example
    {
        int constitution;
        unsigned increase;
        std::array<int, 4> hp;
    };

    // SRD p. 23: gain HP using the old modifier, then apply the feat's
    // Constitution modifier increase once per attained level.
    for (const auto example : {Example{3, 2, {2, 3, 4, 9}}, Example{3, 1, {2, 3, 4, 9}},
                               Example{4, 1, {3, 4, 5, 6}}, Example{4, 2, {3, 4, 5, 10}},
                               Example{5, 2, {3, 4, 5, 10}}, Example{14, 2, {8, 14, 20, 30}}})
    {
        for (const bool dwarf : {false, true})
        {
            for (const bool unconscious : {false, true})
            {
                auto draft = character("wizard").creation_data();
                draft.race = dwarf ? "dwarf" : "human";
                // Authored legal dice, with the fourth (lowest) die discarded.
                draft.rolls[2] = example.constitution == 14
                                     ? AbilityRoll{{6, 4, 4, 1}, 3}
                                     : AbilityRoll{{example.constitution - 2, 1, 1, 1}, 3};
                const auto adjustments = srd5::character_rules()->adjustments("sage");
                for (unsigned i = 0; i < adjustments.size(); ++i)
                {
                    if (adjustments[i].bonuses[Ability::constitution] == 0)
                    {
                        draft.adjustment = i;
                        break;
                    }
                }
                CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
                const auto id = party.add_pc(Character(*srd5::character_rules(), draft, {}));
                party.award_experience(2700, "hp-history");
                for (unsigned level = 1; level <= 4; ++level)
                {
                    if (level > 1)
                    {
                        auto choice = party.default_advancement(id);
                        if (level == 4)
                        {
                            auto state = party.checkpoint();
                            auto &vital = state.roster[0].vitals;
                            vital.hit_points =
                                unconscious ? 0 : party.member(id).character.sheet().hit_points - 2;
                            vital.resources =
                                unconscious
                                    ? "SRD13 0 1 1 0 0 0 0 0 0 0 1 2 0 3 6000 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                                    : "SRD13 0 1 1 0 0 0 0 0 0 0 0 0 0 3 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0";
                            party.restore(std::move(state));
                            choice.abilities = {};
                            choice.abilities[Ability::constitution] = example.increase;
                            choice.abilities[Ability::intelligence] = 2 - example.increase;
                        }
                        party.advance(id, choice);
                    }
                    const auto expected = example.hp[level - 1] + (dwarf ? int(level) : 0);
                    check(
                        party.member(id).character.sheet().hit_points == expected,
                        "HP history follows the SRD sequence even when earlier gains were clamped");
                    check(party.profile(id).hit_points == expected,
                          "Combat profile independently reconstructs the HP history");
                    const auto correct_source = [&](const Message &m)
                    {
                        return m.source == "Dwarven Toughness: +{hp} maximum HP." &&
                               m.arguments.size() == 1 && m.arguments[0].name == "hp" &&
                               m.arguments[0].value == std::to_string(level);
                    };
                    const auto &sheet = party.member(id).character.sheet();
                    check(std::count_if(sheet.racial_messages.begin(), sheet.racial_messages.end(),
                                        correct_source) == int(dwarf),
                          "Species explanation gives total Toughness at the attained level");
                    if (dwarf)
                    {
                        check(sheet.racial_modifiers.starts_with(
                                  "Dwarven Toughness: +" + std::to_string(level) + " maximum HP."),
                              "Plain-text source agrees with localized source");
                    }
                    const auto bytes = saved(party);
                    auto loaded = decode_campaign(bytes, *srd5::character_rules(), *module(),
                                                  "advancement-fixture", nullptr);
                    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
                    restored.restore(std::move(loaded.party));
                    check(saved(restored) == bytes,
                          "Each level reconstructs exactly from saved advancement choices");
                    const auto &restored_sources =
                        restored.member(id).character.sheet().racial_messages;
                    check(
                        std::count_if(restored_sources.begin(), restored_sources.end(),
                                      correct_source) == int(dwarf),
                        "Reload reconstructs current racial contribution without stale level-one text");
                }
                const auto &member = party.member(id);
                const int maximum = example.hp[3] + (dwarf ? 4 : 0);
                check(
                    member.vitals.hit_points == (unconscious ? 0 : maximum - 2),
                    "Constitution advancement preserves wounds and does not wake an unconscious character");
                check(
                    member.vitals.resources ==
                        (unconscious
                             ? "SRD13 0 1 2 0 0 0 0 0 0 0 1 2 0 4 6000 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"
                             : "SRD13 0 1 2 0 0 0 0 0 0 0 0 0 0 4 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0"),
                    "HP growth preserves death saves and existing spell expenditure");
                auto malformed = member.character.sheet();
                ++malformed.hit_points;
                rejects(
                    [&]
                    {
                        (void)module()->character_profile(malformed, {});
                    });
                malformed = member.character.sheet();
                malformed.hit_point_modifiers.pop_back();
                rejects(
                    [&]
                    {
                        (void)module()->character_profile(malformed, {});
                    });
                malformed = member.character.sheet();
                malformed.hit_point_modifiers[1] = 6;
                rejects(
                    [&]
                    {
                        (void)module()->character_profile(malformed, {});
                    });
                malformed = member.character.sheet();
                --malformed.hit_point_modifiers.back();
                rejects(
                    [&]
                    {
                        (void)module()->character_profile(malformed, {});
                    });
                if (!unconscious)
                {
                    auto rules = module();
                    auto combat = duel(*rules, party);
                    check(unit(*combat, id).max_hit_points == maximum &&
                              unit(*combat, id).hit_points == maximum - 2,
                          "Combat uses corrected maximum and wounded current HP");
                    check(rules->restore(combat->save())->save() == combat->save(),
                          "HP history survives a combat checkpoint");
                }
            }
        }
    }
}

void ability_sources()
{
    for (const Ability ability : {Ability::strength, Ability::wisdom})
    {
        auto draft = character("fighter").creation_data();
        draft.background = "soldier";
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(Character(*srd5::character_rules(), draft, {}));
        const auto verify = [&](const CharacterSheet &sheet, unsigned count)
        {
            check(sheet.ability_adjustments.size() == count,
                  "Only acquired ability grants appear as sources");
            const auto &background = sheet.ability_adjustments.front();
            check(background.source_id == "background:soldier" && background.level == 1 &&
                      background.label == "Soldier background",
                  "Background source has its own stable identity and acquisition level");
            check(background.bonuses == AbilityArray<int>{2, 1, 0, 0, 0, 0},
                  "Soldier bonuses remain the original +2 Strength and +1 Dexterity");
            if (count == 2)
            {
                const auto &feat = sheet.ability_adjustments.back();
                AbilityArray<int> expected{};
                expected[ability] = 2;
                check(
                    feat.source_id == "feat:ability_score_improvement" && feat.level == 4 &&
                        feat.bonuses == expected,
                    "Level-four feat points retain their source, including abilities outside the background");
                check(feat.label == "Level 4 Ability Score Improvement" &&
                          feat.label_message.source == "Level {level} Ability Score Improvement",
                      "The feat explanation identifies its acquisition level");
            }
            for (const auto each : all_abilities)
            {
                int total = 0;
                for (const auto &source : sheet.ability_adjustments)
                {
                    total += source.bonuses[each];
                }
                check(total == sheet.bonuses[each] &&
                          sheet.base[each] + total == sheet.scores[each],
                      "Separate sources sum exactly to the displayed final scores");
            }
        };
        verify(party.member(id).character.sheet(), 1);
        party.award_experience(2700, "ability-sources");
        for (unsigned level = 2; level <= 3; ++level)
        {
            party.advance(id, party.default_advancement(id));
            verify(party.member(id).character.sheet(), 1);
        }
        auto choice = party.default_advancement(id);
        choice.abilities = {};
        choice.abilities[ability] = 2;
        auto invalid = choice;
        invalid.abilities[ability] = 1;
        rejects(
            [&]
            {
                party.advance(id, invalid);
            });
        verify(party.member(id).character.sheet(), 1);
        const auto before = saved(party);
        const auto preview = party.preview_advancement(id, choice);
        verify(preview.character.sheet(), 2);
        check(saved(party) == before, "Preview leaves saved source choices untouched");
        party.advance(id, choice);
        verify(party.member(id).character.sheet(), 2);
        const auto bytes = saved(party);
        auto loaded = decode_campaign(bytes, *srd5::character_rules(), *module(),
                                      "advancement-fixture", nullptr);
        CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
        restored.restore(std::move(loaded.party));
        verify(restored.member(id).character.sheet(), 2);
        check(saved(restored) == bytes,
              "Source records reconstruct from saved choices without changing campaign bytes");
    }
}

// Independent SRD p.87 allocation matrix through every currently playable
// advancement route. Class-completion issues retain the other six routes.
void asi_conformance()
{
    const auto rules = module();
    constexpr AbilityArray<const char *> names{"strength",     "dexterity", "constitution",
                                               "intelligence", "wisdom",    "charisma"};
    for (const char *klass : {"barbarian", "bard", "cleric", "druid", "fighter", "monk", "paladin",
                              "ranger", "rogue", "sorcerer", "warlock", "wizard"})
    {
        CampaignParty early(module(), GoldBoxGame::pool_of_radiance);
        const auto id = early.add_pc(character(klass));
        early.award_experience(2700, "asi-prerequisite");
        auto choice = early.default_advancement(id);
        choice.feat = "ability_score_improvement";
        choice.abilities = {2, 0, 0, 0, 0, 0};
        const auto before = saved(early);
        rejects(
            [&]
            {
                early.advance(id, choice);
            });
        check(saved(early) == before,
              "All twelve classes reject a level-one ASI entitlement atomically");
    }
    for (const auto ability : all_abilities)
    {
        for (unsigned bonus : {1u, 2u})
        {
            auto d = character("fighter").creation_data();
            d.background = ability_index(ability) < 2   ? "soldier"
                           : ability_index(ability) < 5 ? "sage"
                                                        : "acolyte";
            d.rolls[d.assignment[ability]] = {{6, 6, 6, 1}, 3};
            // The next ability in sheet order, wrapping past Charisma.
            const auto next = all_abilities[(ability_index(ability) + 1) % all_abilities.size()];
            const auto adjustments = srd5::character_rules()->adjustments(d.background);
            bool found = false;
            for (unsigned i = 0; i < adjustments.size(); ++i)
            {
                if (adjustments[i].bonuses[ability] == int(bonus))
                {
                    d.adjustment = i;
                    found = true;
                    break;
                }
            }
            check(found, "Independent cap fixture has requested background allocation");
            CampaignParty capped(module(), GoldBoxGame::pool_of_radiance);
            const auto id = capped.add_pc(Character(*srd5::character_rules(), d, {}));
            capped.award_experience(2700, "asi-cap");
            for (unsigned level = 2; level <= 3; ++level)
            {
                capped.advance(id, capped.default_advancement(id));
            }
            check(capped.member(id).character.sheet().scores[ability] == 18 + int(bonus),
                  "Cap fixture begins at19 or20");
            auto choice = capped.default_advancement(id);
            choice.abilities = {};
            choice.abilities[ability] = bonus == 1 ? 2 : 1;
            choice.abilities[next] = bonus == 1 ? 0 : 1;
            const auto before = saved(capped);
            rejects(
                [&]
                {
                    capped.advance(id, choice);
                });
            check(saved(capped) == before, "Every ability rejects21 atomically");
            if (bonus == 1)
            {
                choice.abilities[ability] = 1;
                choice.abilities[next] = 1;
                capped.advance(id, choice);
                check(capped.member(id).character.sheet().scores[ability] == 20 &&
                          capped.member(id).character.sheet().modifiers[ability] == 5,
                      "Every ability can legally reach20");
            }
        }
    }
    for (const char *klass : {"fighter", "cleric", "wizard", "rogue", "paladin", "ranger"})
    {
        for (bool npc : {false, true})
        {
            CampaignParty baseline(module(), GoldBoxGame::pool_of_radiance);
            auto h = character(klass);
            h.add_item({.definition_id = "quarterstaff", .name = "Quarterstaff"});
            const auto id = npc ? baseline.recruit("asi:recruited", std::move(h))
                                : baseline.add_pc(std::move(h));
            baseline.equip(id, 1);
            baseline.award_experience(2700, "asi-matrix");
            for (unsigned level = 2; level <= 3; ++level)
            {
                baseline.advance(id, baseline.default_advancement(id));
            }
            auto wounded = baseline.checkpoint();
            wounded.roster.front().vitals.hit_points -= 3;
            baseline.restore(std::move(wounded));
            const auto original = baseline.member(id);
            const auto initial = saved(baseline);
            if (!npc)
            {
                if (const auto dir = opengold::test::installed_game_folder(
                        opengold::GoldBoxGame::pool_of_radiance);
                    !dir.empty())
                {
                    write_campaign_file(
                        std::filesystem::path(OPENGOLD_BINARY_DIR) /
                            ("asi-" + std::string(klass) + "-ui.ogs"),
                        encode_campaign(baseline, nullptr, campaign_asset_identity(dir)));
                }
            }
            for (std::size_t first_index = 0; first_index < 6; ++first_index)
            {
                for (std::size_t second_index = first_index; second_index < 6; ++second_index)
                {
                    const auto first = all_abilities[first_index];
                    const auto second = all_abilities[second_index];
                    CampaignParty p(module(), GoldBoxGame::pool_of_radiance);
                    p.restore(baseline.checkpoint());
                    auto choice = p.default_advancement(id);
                    choice.feat = "ability_score_improvement";
                    choice.abilities = {};
                    ++choice.abilities[first];
                    ++choice.abilities[second];
                    auto invalid = choice;
                    --invalid.abilities[first];
                    rejects(
                        [&]
                        {
                            p.advance(id, invalid);
                        });
                    check(saved(p) == initial,
                          "Incomplete allocation preserves entire PC/recruited campaign");
                    invalid = choice;
                    ++invalid.abilities[first];
                    rejects(
                        [&]
                        {
                            p.advance(id, invalid);
                        });
                    check(saved(p) == initial, "Excess allocation preserves entire campaign");
                    const auto preview = p.preview_advancement(id, choice);
                    check(saved(p) == initial, "All legal ASI previews preserve state and RNG");
                    p.advance(id, choice);
                    const auto &member = p.member(id);
                    const auto &sheet = member.character.sheet();
                    check(sheet.level == 4 && member.vitals == preview.vitals,
                          "Every allocation commits exactly its preview");
                    for (const auto ability : all_abilities)
                    {
                        const int score = original.character.sheet().scores[ability] +
                                          int(choice.abilities[ability]);
                        const int modifier = score / 2 - 5;
                        check(
                            sheet.scores[ability] == score &&
                                sheet.modifiers[ability] == modifier &&
                                sheet.saving_throws[ability] ==
                                    modifier + (sheet.save_proficiencies[ability] ? 2 : 0),
                            "ASI updates each score, modifier and trained/untrained saving throw exactly once");
                    }
                    for (const auto &skill : sheet.training.skills)
                    {
                        check(skill.bonus == sheet.scores[skill.ability] / 2 - 5 +
                                                 (skill.expertise    ? 4
                                                  : skill.proficient ? 2
                                                                     : 0),
                              "Skill totals use final ability and unchanged training");
                    }
                    const int old_con =
                        original.character.sheet().scores[Ability::constitution] / 2 - 5;
                    const int new_con = sheet.scores[Ability::constitution] / 2 - 5;
                    const int maximum = original.character.sheet().hit_points +
                                        std::max(1, sheet.hit_die / 2 + 1 + old_con) +
                                        4 * (new_con - old_con);
                    check(sheet.hit_points == maximum && member.vitals.hit_points == maximum - 3,
                          "Retroactive Constitution applies once while preserving wounds");
                    check(member.equipped == original.equipped &&
                              member.character.inventory().items().size() ==
                                  original.character.inventory().items().size(),
                          "Advancement preserves physical equipment");
                    std::map<std::string, std::string> selections;
                    for (const auto ability : all_abilities)
                    {
                        if (choice.abilities[ability])
                        {
                            selections[names[ability]] = std::to_string(choice.abilities[ability]);
                        }
                    }
                    const FeatureGrant expected{"feat:ability_score_improvement",
                                                "class:" + std::string(klass) +
                                                    ":ability_score_improvement",
                                                4, selections};
                    check(std::count(sheet.grants.begin(), sheet.grants.end(), expected) == 1,
                          "ASI has one exact source, acquisition level and allocation record");
                    auto forged = sheet;
                    forged.grants.push_back(expected);
                    rejects(
                        [&]
                        {
                            (void)rules->character_profile(forged, {});
                        });
                    forged = sheet;
                    for (auto &grant : forged.grants)
                    {
                        if (grant == expected)
                        {
                            grant.level = 3;
                        }
                    }
                    rejects(
                        [&]
                        {
                            (void)rules->character_profile(forged, {});
                        });
                    const auto profile = p.profile(id);
                    check(
                        profile.hit_points == maximum &&
                            profile.melee_attack_bonus ==
                                sheet.scores[Ability::strength] / 2 - 5 + 2 &&
                            profile.armor_class == 10 + sheet.scores[Ability::dexterity] / 2 - 5,
                        "Actual combat profile uses advanced HP, Strength attack and Dexterity AC");
                    auto c = duel(*rules, p);
                    check(unit(*c, id).max_hit_points == maximum &&
                              unit(*c, id).hit_points == maximum - 3,
                          "Combat receives advanced HP and wounds");
                    check(rules->restore(c->save())->save() == c->save(),
                          "Advanced combat checkpoint preserves exact state");
                    const auto bytes = saved(p);
                    CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
                    restored.restore(decode_campaign(bytes, *srd5::character_rules(), *rules,
                                                     "advancement-fixture", nullptr)
                                         .party);
                    check(saved(restored) == bytes,
                          "All allocation/class/ownership histories reconstruct canonically");
                    if (first == Ability::constitution && second == Ability::constitution)
                    {
                        check(bool(restored.rest(RestKind::short_rest)),
                              "Advanced character can Short Rest");
                        restored.finish_short_rest(restored.state().short_rest->ticket);
                        // A Hunter Ranger may change its Hunter's Prey.
                        if (restored.state().training_rest)
                        {
                            restored.keep_rest_training(restored.state().training_rest->ticket, id);
                        }
                        check(bool(restored.rest(RestKind::long_rest)),
                              "Advanced character can Long Rest");
                        check(restored.member(id).character.sheet().grants == sheet.grants,
                              "Rests do not consume or repeat ASI");
                    }
                }
            }
        }
    }
}

void verify_asi_ui(const char *klass, const char *file)
{
    const auto dir = opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    check(!dir.empty(), "ASI UI comparison needs game assets");
    const auto rules = module();
    const auto assets = campaign_asset_identity(dir);
    CampaignParty expected(module(), GoldBoxGame::pool_of_radiance);
    expected.restore(decode_campaign(read_campaign_file(std::filesystem::path(OPENGOLD_BINARY_DIR) /
                                                        ("asi-" + std::string(klass) + "-ui.ogs")),
                                     *srd5::character_rules(), *rules, assets, nullptr)
                         .party);
    auto choice = expected.default_advancement(1);
    choice.abilities = {0, 0, 1, 1, 0, 0};
    expected.advance(1, choice);
    CampaignParty actual(module(), GoldBoxGame::pool_of_radiance);
    actual.restore(
        decode_campaign(read_campaign_file(file), *srd5::character_rules(), *rules, assets, nullptr)
            .party);
    auto state = expected.checkpoint();
    state.selected_slot = actual.state().selected_slot;
    expected.restore(std::move(state));
    check(
        encode_campaign(actual, nullptr, assets) == encode_campaign(expected, nullptr, assets),
        "UI ASI exactly matches native scores, sources, spells, HP, equipment, resources and history");
    std::cout << "ASI UI/native comparison passed\n";
}

void feats()
{
    for (const char *feat : {"defense", "savage_attacker"})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(character("fighter"));
        party.award_experience(2700, "xp");
        for (unsigned level = 2; level <= 3; ++level)
        {
            party.advance(id, party.default_advancement(id));
        }
        party.set_wealth({0, 0, 0, 100, 0, 0, 0});
        for (unsigned type : {36, 55})
        {
            por::Equipment e;
            e.stored.type = static_cast<std::uint8_t>(type);
            e.stored.stack_size = 1;
            e.stored.value = 1;
            party.purchase(id, e);
            party.equip(id, party.member(id).character.inventory().items().back().id);
        }
        const auto ac = party.profile(id).armor_class;
        auto choice = party.default_advancement(id);
        choice.feat = feat;
        choice.abilities = {};
        party.advance(id, choice);
        check(party.member(id).character.sheet().ability_adjustments.size() == 1,
              "A feat without ability points does not invent an ability adjustment");
        if (std::string_view(feat) == "defense")
        {
            check(party.profile(id).armor_class == ac + 1, "Defense adds AC in armor");
            party.unequip(id, 2);
            check(party.profile(id).armor_class ==
                      10 + party.member(id).character.sheet().modifiers[Ability::dexterity],
                  "Defense does not grant unarmored AC");
        }
        else
        {
            auto rules = module();
            auto participants = party.participants();
            participants[0].cell = {1, 1};
            participants.push_back({99, "vanguard", "Target", Side::opposition, {2, 1}});
            Encounter e{{12, 9, std::vector<Terrain>(108)}, participants};
            bool hit = false;
            for (unsigned seed = 0; seed < 100 && !hit; ++seed)
            {
                auto combat = rules->create(e, seed);
                if (combat->snapshot().actor != id)
                {
                    continue;
                }
                combat->submit(command(*combat, "melee"));
                for (const auto &log : combat->snapshot().log())
                {
                    hit |= log.find("Savage Attacker") != std::string::npos;
                }
                if (hit)
                {
                    check(rules->restore(combat->save())->save() == combat->save(),
                          "Spent Savage Attacker state survives checkpoint");
                }
            }
            check(hit, "Selected Savage Attacker modifies actual weapon damage");
        }
    }
}

void spells()
{
    for (const char *klass : {"wizard", "cleric"})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(character(klass));
        party.award_experience(2700, "xp");
        for (unsigned level = 2; level <= 4; ++level)
        {
            // A Cleric's default prepares every available spell up to its count.
            auto choice = party.default_advancement(id);
            if (std::string_view(klass) == "wizard" && level >= 3)
            {
                // Earlier preparations stay; the level-two spells join them.
                for (const auto *spell : {"scorching_ray", "blindness"})
                {
                    if (std::find(choice.spells.begin(), choice.spells.end(), spell) ==
                        choice.spells.end())
                    {
                        choice.spells.push_back(spell);
                    }
                }
            }
            party.advance(id, choice);
        }
        auto state = party.checkpoint();
        state.roster[0].vitals.hit_points -= 10;
        party.restore(std::move(state));
        auto rules = module();
        auto combat = duel(*rules, party);
        if (std::string_view(klass) == "wizard")
        {
            check(offers(*combat, "scorching_ray") && offers(*combat, "magic_missile_2"),
                  "Prepared wizard has second-level actions");
            check(submit_aimed(*combat, command(*combat, "scorching_ray")),
                  "Scorching Ray is cast");
            check(unit(*combat, id).persistent.resources.starts_with("SRD13 0 4 2 0 0 0 0 0 0 0 "),
                  "Scorching Ray spends exactly one level-two slot");
            const auto bytes = combat->save();
            auto restored = rules->restore(bytes);
            check(restored->save() == bytes, "New spell resources persist exactly");
        }
        else
        {
            check(offers(*combat, "healing_word") && offers(*combat, "healing_word_2"),
                  "Cleric can select either healing slot level");
            const auto hp = unit(*combat, id).hit_points;
            combat->submit(command(*combat, "healing_word_2"));
            check(unit(*combat, id).hit_points > hp && unit(*combat, id).action,
                  "Healing Word heals and preserves action");
            check(!offers(*combat, "cure_wounds") && !offers(*combat, "healing_word"),
                  "A second spell slot cannot be spent in the same turn");
            const auto bytes = combat->save();
            auto restored = rules->restore(bytes);
            check(restored->save() == bytes && !offers(*restored, "cure_wounds"),
                  "Slot-per-turn restriction survives checkpoint");
        }
        party.begin_combat();
        party.apply_combat(combat->snapshot());
        party.end_combat();
        const auto bytes = saved(party);
        auto loaded = decode_campaign(bytes, *srd5::character_rules(), *rules,
                                      "advancement-fixture", nullptr);
        CampaignParty restored(module(), GoldBoxGame::pool_of_radiance);
        restored.restore(std::move(loaded.party));
        check(saved(restored) == bytes, "Spent second-level slots survive campaign reload");
    }
}
} // namespace

// Every class reaches the cap of 15 through ordinary level-ups, with a feat
// or Ability Score Improvement at 4, 8 and 12 (the Fighter also at 6 and 14,
// the Rogue also at 10), and a campaign save that replays it exactly.
void improvements_to_fifteen()
{
    for (const auto &[klass, improvements] :
         std::vector<std::pair<std::string, long>>{{"barbarian", 3},
                                                   {"bard", 3},
                                                   {"cleric", 3},
                                                   {"druid", 3},
                                                   {"fighter", 5},
                                                   {"monk", 3},
                                                   {"paladin", 3},
                                                   {"ranger", 3},
                                                   {"rogue", 4},
                                                   {"sorcerer", 3},
                                                   {"warlock", 3},
                                                   {"wizard", 3}})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(character(klass));
        party.award_experience(165000, "improvements-xp");
        while (party.can_advance(id))
        {
            party.advance(id, party.default_advancement(id));
        }
        const auto &sheet = party.member(id).character.sheet();
        const auto source = "class:" + klass + ":ability_score_improvement";
        const auto at = [&](unsigned level)
        {
            return std::any_of(sheet.grants.begin(), sheet.grants.end(),
                               [&](const auto &g)
                               {
                                   return g.source_id == source && g.level == level;
                               });
        };
        check(sheet.level == 15 &&
                  std::count_if(sheet.grants.begin(), sheet.grants.end(),
                                [&](const auto &g)
                                {
                                    return g.source_id == source;
                                }) == improvements &&
                  at(4) && at(8) && at(12),
              "A " + klass + " reaches 15 with its feats or improvements at 4, 8 and 12");
        CampaignParty copy(module(), GoldBoxGame::pool_of_radiance);
        copy.restore(decode_campaign(saved(party), *srd5::character_rules(), party.rule_module(),
                                     "advancement-fixture", nullptr)
                         .party);
        check(saved(copy) == saved(party), "A " + klass + "'s level 15 save replays exactly");
    }
}

// Every class at its level cap, and characters of the species with their own
// choices, have each detail named for the player under a heading: no grant is
// left as an id.
void sheet_details_named()
{
    const auto named = [](const Character &character, const std::string &who)
    {
        for (const auto &detail : srd5::sheet_details(character.sheet(), character.creation_data()))
        {
            check(detail.heading != "Other" && !detail.names.empty(),
                  who + " has an unnamed detail: " +
                      (detail.names.empty() ? std::string() : detail.names.front()));
            for (const auto &name : detail.names)
            {
                check(name.find('_') == std::string::npos &&
                          !name.empty() && std::isupper(static_cast<unsigned char>(name.front())),
                      who + " shows an id under " + detail.heading + ": " + name);
            }
        }
    };
    for (const auto *klass : {"barbarian", "bard", "cleric", "druid", "fighter", "monk", "paladin",
                              "ranger", "rogue", "sorcerer", "warlock", "wizard"})
    {
        CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
        const auto id = party.add_pc(character(klass));
        party.award_experience(1000000, "sheet-details");
        while (party.can_advance(id))
        {
            party.advance(id, party.default_advancement(id));
        }
        named(party.member(id).character, klass);
    }
    for (const auto &[race, group, option] :
         {std::tuple{"elf", "species:elf:lineage", "high_elf"},
          std::tuple{"tiefling", "species:tiefling:legacy", "infernal"},
          std::tuple{"dragonborn", "species:dragonborn:ancestry", "gold"},
          std::tuple{"goliath", "species:goliath:ancestry", "stone"},
          std::tuple{"dwarf", "", ""}, std::tuple{"orc", "", ""}})
    {
        CharacterCreator creator(srd5::character_rules(), 7);
        creator.select(CreationField::race, race);
        if (*group)
        {
            creator.training_choice({.group = group, .option = option, .selected = true});
        }
        auto draft = creator.draft();
        draft.name = race;
        draft.rolled = true;
        for (auto &r : draft.rolls)
        {
            r = {{6, 5, 4, 1}, 3};
        }
        const Character made(*srd5::character_rules(), draft, {});
        named(made, race);
        const auto details = srd5::sheet_details(made.sheet(), made.creation_data());
        check(!details.empty(), std::string(race) + " has species details");
    }
}

int main(int argc, char **argv)
{
    try
    {
        if (argc == 4 && std::string_view(argv[1]) == "--verify-asi-ui")
        {
            verify_asi_ui(argv[2], argv[3]);
            return 0;
        }
        check(argc == 1, "Unknown advancement test argument");
        asi_conformance();
        copies_share_a_history();
        dwarf_class_sources();
        class_identity();
        progression();
        hp_history();
        ability_sources();
        feats();
        spells();
        improvements_to_fifteen();
        sheet_details_named();
        write_level_up_fixture();
        std::cout << "Manual advancement tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
