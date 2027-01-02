// Multiclassing (MULTI-1 in docs/SRD-CONTENT-REFERENCE.md): a character takes its
// next level in another class whose prerequisites it meets, with that class's
// level-one features, part of its training and its own level-one choices;
// its levels together keep the SRD's single experience table, and a save
// keeps the class of each level.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <utility>
#include <string_view>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

using namespace opengold;
using namespace opengold::rules;

namespace
{
using opengold::test::check;

std::unique_ptr<RulesModule> module()
{
    std::ifstream in(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                     "data/rules/srd-5.2.1/combat.rules");
    check(bool(in), "Read the rules");
    const std::string content{std::istreambuf_iterator<char>(in), {}};
    return srd5::parse_content(content);
}

// A human Fighter whose ability rolls are each `die` three times: 5 makes
// every score 15, which meets every class's 13.
Character fighter(int die = 5)
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "fighter";
    d.background = "soldier";
    d.alignment = "neutral_good";
    d.name = "Fighter";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{die, die, die, 1}, 3};
    }
    return Character(*srd5::character_rules(), d, {});
}

bool has_grant(const CharacterSheet &sheet, std::string_view id, std::string_view source)
{
    return std::any_of(sheet.grants.begin(), sheet.grants.end(),
                       [&](const auto &g)
                       {
                           return g.id == id && g.source_id == source;
                       });
}

// The party member, a Fighter 3, ready for level 4.
MemberId fighter_three(CampaignParty &party, int die = 5)
{
    const auto id = party.add_pc(fighter(die));
    party.award_experience(2700, "multiclass-xp");
    party.advance(id, party.default_advancement(id));
    party.advance(id, party.default_advancement(id));
    party.award_experience(2700, "multiclass-xp-2");
    return id;
}

// The choices a Rogue 1 taken by this character needs: its skill, Expertise
// and Weapon Mastery, the first of each offered.
AdvancementChoice rogue_entry(const CampaignParty &party, MemberId id)
{
    AdvancementChoice choice;
    choice.character_class = "rogue";
    for (int pass = 0; pass < 2; ++pass)
    {
        for (const auto &group : party.advancement_options(id, choice).training)
        {
            auto &picked = choice.training[group.id];
            picked.clear();
            for (const auto &option : group.options)
            {
                if (picked.size() < group.count)
                {
                    picked.push_back(option.id);
                }
            }
        }
    }
    return choice;
}

// The classes offered at level 4, the starting class first; all available
// with every score 15.
void offered_classes()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    const auto classes = party.advancement_classes(id);
    check(classes.size() == 12 && classes.front().id == "fighter" &&
              std::all_of(classes.begin(), classes.end(),
                          [](const auto &c)
                          {
                              return c.available;
                          }),
          "Every class is offered, the Fighter first");
    const auto rogue = party.advancement_options(id, rogue_entry(party, id));
    check(rogue.level == 4 && rogue.class_level == 1 && rogue.character_class == "rogue",
          "Rogue is offered at level 1, as the character's level 4");
    check(std::any_of(rogue.training.begin(), rogue.training.end(),
                      [](const auto &g)
                      {
                          return g.id == "multiclass:rogue:skill" && g.count == 1;
                      }),
          "A Rogue brings one skill from its list");
}

// SRD 5.2.1 p. 24: 13 in the new class's primary ability and the current
// class's. Rolls of 12 leave Intelligence 12; a Soldier's +2 raises Strength.
void prerequisites()
{
    CampaignParty party(module());
    const auto id = fighter_three(party, 4);
    const auto &sheet = party.member(id).character.sheet();
    const auto classes = party.advancement_classes(id);
    const auto find = [&](std::string_view klass)
    {
        return *std::find_if(classes.begin(), classes.end(),
                             [&](const auto &c)
                             {
                                 return c.id == klass;
                             });
    };
    check(sheet.scores[Ability::intelligence] == 12 && sheet.scores[Ability::strength] >= 13,
          "The fixture's scores");
    check(classes.front().id == "fighter" && classes.front().available,
          "The current class is always offered");
    check(!find("wizard").available && !find("wizard").description.empty(),
          "Intelligence 12 does not open Wizard, and the list says why");
    check(find("barbarian").available, "Strength 13 opens Barbarian");
    AdvancementChoice wizard;
    wizard.character_class = "wizard";
    check(party.advancement_options(id, wizard).level == 0,
          "Wizard offers no level");
}

// Fighter 3 / Rogue 1: the Rogue's d8 and level-one features, its partial
// training, the Fighter's saves only, and Proficiency by total level.
void fighter_rogue()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    const auto before = party.member(id).character.sheet().hit_points;
    party.advance(id, rogue_entry(party, id));
    const auto &sheet = party.member(id).character.sheet();
    check(sheet.level == 4 &&
              sheet.level_classes ==
                  std::vector<std::string>{"fighter", "fighter", "fighter", "rogue"},
          "The level is taken in Rogue");
    // d8 averages 5, Constitution 15 adds 2.
    check(sheet.hit_points == before + 7, "A Rogue level adds the Rogue's die");
    check(has_grant(sheet, "multiclass:rogue", "class:rogue") &&
              has_grant(sheet, "feature:sneak_attack", "class:rogue"),
          "Rogue 1's features and partial training");
    check(!sheet.save_proficiencies[Ability::dexterity] &&
              sheet.save_proficiencies[Ability::strength],
          "No Rogue saves: only the starting class's");
    check(std::count_if(sheet.grants.begin(), sheet.grants.end(),
                        [](const auto &g)
                        {
                            return g.source_id == "class:rogue:expertise";
                        }) == 2,
          "Rogue Expertise in two skills");
    const auto profile = module()->character_profile(sheet, {});
    check(profile.data.find(" fighter fighter fighter rogue ") != std::string::npos,
          "The combat profile carries each level's class");
    // Level 5 in Fighter: Extra Attack at Fighter 4 is not yet; the level is
    // the character's 5th, with the Proficiency Bonus of level 5.
    party.award_experience(6500, "multiclass-xp-3");
    party.advance(id, party.default_advancement(id));
    const auto &next = party.member(id).character.sheet();
    check(next.level == 5 && next.level_classes.back() == "fighter" &&
              next.saving_throws[Ability::strength] ==
                  next.modifiers[Ability::strength] + 3,
          "Fighter 4 / Rogue 1 has the Proficiency Bonus of level 5");
}

// A character of the class, every score 15.
Character starting(std::string_view klass, std::vector<std::string> prepared = {})
{
    CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = std::string(klass);
    d.background = "sage";
    d.alignment = "neutral_good";
    d.name = "Caster";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{5, 5, 5, 1}, 3};
    }
    if (!prepared.empty())
    {
        d.spells = SpellChoices{{}, std::move(prepared), {}, {}};
    }
    auto creation = srd5::character_rules();
    // A group's options can follow another's picks (Expertise), so each
    // group is filled once, after those before it.
    for (const auto &first : creation->training_options(d))
    {
        const auto groups = creation->training_options(d);
        const auto group = std::find_if(groups.begin(), groups.end(),
                                        [&](const auto &g)
                                        {
                                            return g.id == first.id;
                                        });
        auto &picked = d.training[group->id];
        for (const auto &option : group->options)
        {
            if (picked.size() < group->count &&
                std::find(picked.begin(), picked.end(), option.id) == picked.end())
            {
                picked.push_back(option.id);
            }
        }
    }
    return Character(*creation, d, {});
}

// A level taken in `klass`: its training and spell choices, the first of each
// offered, its prepared spells as many as it may.
AdvancementChoice take_level(const CampaignParty &party, MemberId id, std::string_view klass,
                             std::string feat = {})
{
    const auto &rules = party.rule_module();
    const auto &sheet = party.member(id).character.sheet();
    AdvancementChoice choice;
    choice.character_class = std::string(klass);
    choice.feat = std::move(feat);
    for (int pass = 0; pass < 2; ++pass)
    {
        for (const auto &group : party.advancement_options(id, choice).training)
        {
            auto &picked = choice.training[group.id];
            picked.clear();
            for (const auto &option : group.options)
            {
                if (picked.size() < group.count)
                {
                    picked.push_back(option.id);
                }
            }
        }
    }
    auto next = rules.spell_choice_sheet(sheet, choice);
    const auto learning = rules.spell_choice_options(next, SpellChoiceContext::advancement);
    choice.spell_learning.emplace();
    for (const auto &group : learning.learning)
    {
        auto &picked = (*choice.spell_learning)[group.id];
        for (const auto &option : group.options)
        {
            if (picked.size() < group.count)
            {
                picked.push_back(option.id);
            }
        }
    }
    rules.apply_spell_choices(next, SpellChoices{*choice.spell_learning, {}, {}, {}},
                              SpellChoiceContext::advancement, ChoiceCompleteness::partial);
    const auto preparation = rules.spell_choice_options(next, SpellChoiceContext::advancement);
    choice.spells = preparation.locked_prepared;
    for (const auto &spell : preparation.preparation)
    {
        if (choice.spells.size() < preparation.prepared_count &&
            std::find(choice.spells.begin(), choice.spells.end(), spell.id) == choice.spells.end())
        {
            choice.spells.push_back(spell.id);
        }
    }
    return choice;
}

unsigned slots(const CampaignParty &party, MemberId id, unsigned level)
{
    const auto info = party.rule_module().recovery_info(party.member(id).character.sheet(),
                                                        party.member(id).vitals);
    for (const auto &pool : info.resources)
    {
        if (pool.id == "spell_slot:" + std::to_string(level))
        {
            return pool.capacity;
        }
    }
    return 0;
}

// Fighter 3 / Wizard 1: a Wizard's spellbook, cantrips and preparation at its
// level 1, and its own slots.
void fighter_wizard()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    party.advance(id, take_level(party, id, "wizard"));
    const auto &sheet = party.member(id).character.sheet();
    const auto access = party.rule_module().spell_access(sheet);
    check(access.cantrips.size() == 3 && access.spellbook.size() == 6 &&
              access.prepared.size() == 4,
          "Wizard 1: three cantrips, six spells in the book, four prepared");
    check(std::all_of(sheet.prepared_spells.begin(), sheet.prepared_spells.end(),
                      [](const auto &entry)
                      {
                          return entry.ends_with("@wizard");
                      }),
          "A later class's prepared spells name it");
    check(slots(party, id, 1) == 2 && slots(party, id, 2) == 0,
          "A single Spellcasting class keeps its own table: two level-1 slots");
}

// Fighter 3 / Wizard 2: a Soldier Fighter has none of Scholar's skills, so
// Wizard 2 asks for no Expertise. It once asked for one with nothing to
// choose, and the level could not be taken.
void scholar_without_skills()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    party.advance(id, take_level(party, id, "wizard"));
    party.award_experience(6500, "scholar-xp");
    const auto choice = take_level(party, id, "wizard");
    check(std::none_of(party.advancement_options(id, choice).training.begin(),
                       party.advancement_options(id, choice).training.end(),
                       [](const auto &g)
                       {
                           return g.id == "class:wizard:scholar";
                       }),
          "No Scholar choice without one of its skills");
    party.advance(id, choice);
    check(party.member(id).character.sheet().level_classes.back() == "wizard" &&
              party.member(id).character.sheet().level == 5,
          "Fighter 3 / Wizard 2");
}

// Cleric 1 / Wizard 2: the Multiclass Spellcaster table at level 3 (four
// level-1 and two level-2 slots), each class preparing its own spells, and a
// Long Rest preparing for each.
void cleric_wizard()
{
    CampaignParty party(module());
    const auto id = party.add_pc(starting("cleric"));
    party.award_experience(900, "caster-xp");
    party.advance(id, take_level(party, id, "wizard"));
    party.advance(id, take_level(party, id, "wizard"));
    const auto &sheet = party.member(id).character.sheet();
    check(sheet.level_classes == std::vector<std::string>{"cleric", "wizard", "wizard"},
          "Cleric 1 / Wizard 2");
    check(slots(party, id, 1) == 4 && slots(party, id, 2) == 2,
          "Combined slots follow the Multiclass Spellcaster table");
    const auto options =
        party.rule_module().spell_choice_options(sheet, SpellChoiceContext::long_rest);
    check(options.class_preparation.size() == 2 &&
              options.class_preparation[0].character_class == "cleric" &&
              options.class_preparation[0].tag.empty() &&
              options.class_preparation[1].tag == "@wizard",
          "A Long Rest prepares for each spellcasting class");
    // Prepare the Cleric's first spells and keep the Wizard's.
    std::vector<std::string> prepared;
    const auto &cleric = options.class_preparation[0];
    for (const auto &spell : cleric.preparation)
    {
        if (prepared.size() < cleric.count)
        {
            prepared.push_back(spell.id);
        }
    }
    for (const auto &entry : sheet.prepared_spells)
    {
        if (entry.ends_with("@wizard"))
        {
            prepared.push_back(entry);
        }
    }
    auto rested = sheet;
    party.rule_module().apply_spell_choices(rested, SpellChoices{{}, prepared, {}, {}},
                                            SpellChoiceContext::long_rest,
                                            ChoiceCompleteness::complete);
    check(rested.prepared_spells == prepared, "Each class's preparation is kept");
    auto too_many = prepared;
    too_many.push_back(cleric.preparation.back().id);
    auto refused = sheet;
    bool rejected = false;
    try
    {
        party.rule_module().apply_spell_choices(refused, SpellChoices{{}, too_many, {}, {}},
                                                SpellChoiceContext::long_rest,
                                                ChoiceCompleteness::complete);
    }
    catch (const std::exception &)
    {
        rejected = true;
    }
    check(rejected, "A class prepares no more than its own count");
}

#ifndef PRODUCTION_BUILD
// The Admin Panel's spell grant: both casting classes' whole lists, which an
// ordinary grant loses to a cast and a lasting one keeps through casts, a rest
// and a save.
void granted_spells_of_both_classes()
{
    for (const bool lasting : {false, true})
    {
        CampaignParty party(module());
        const auto id = party.add_pc(starting("cleric"));
        const auto guard = party.add_pc(fighter());
        party.award_experience(900, "caster-xp");
        party.advance(id, take_level(party, id, "wizard"));
        const auto own = party.camp_actions(id);

        auto state = party.checkpoint();

        const auto grant = [&](PartyMember &member)
        {
            return srd5::enable_all_test_spells(party.rule_module(), member.character.sheet(),
                                                member.vitals);
        };

        const auto alone = [&](std::string_view klass)
        {
            CampaignParty one_class(module());
            (void)one_class.add_pc(starting(std::string(klass)));
            auto member = one_class.checkpoint().roster.front();
            return grant(member);
        };

        const auto granted = grant(state.roster.front());
        check(granted > alone("cleric") && granted > alone("wizard"),
              "A Cleric/Wizard is granted both classes' spells");
        check(grant(state.roster.back()) == 0, "A Fighter has no spell list");
        state.roster.front().vitals.spells_always_ready = lasting;
        party.restore(std::move(state));

        const auto offers = [&](std::string_view action)
        {
            const auto actions = party.camp_actions(id);
            return std::ranges::find(actions, action, &CampAction::id) != actions.end();
        };

        std::string cast;

        for (const auto &action : party.camp_actions(id))
        {
            if (action.id == "death_ward" &&
                std::ranges::find(own, action.id, &CampAction::id) == own.end())
            {
                cast = action.id;
                break;
            }
        }

        check(!cast.empty(), "A granted spell can be cast in camp");
        party.use_camp_action(id, guard, cast);
        check(offers(cast) == lasting,
              "Only a lasting grant still offers the spell after a cast: " + cast);
        check(party.rest() && offers(cast) == lasting,
              "A rest neither ends nor makes a grant: " + cast);

        CampaignParty restored(module());
        restored.restore(decode_campaign(encode_campaign(party, nullptr, "grant"),
                                         *srd5::character_rules(), *module(), "grant", nullptr)
                             .party);
        check(restored.member(id).vitals == party.member(id).vitals &&
                  restored.camp_actions(id).size() == party.camp_actions(id).size(),
              "A save keeps the grant as it is");
    }
}
#endif

// Bard 1 / Cleric 1: both lists have Cure Wounds, Healing Word and more, and
// a spell is prepared for one class only, so the Cleric's preparation leaves
// out the Bard's prepared spells. It once offered them, and the level was
// refused as a duplicate.
void shared_list()
{
    CampaignParty party(module());
    const auto id = party.add_pc(
        starting("bard", {"cure_wounds", "healing_word", "charm_person", "faerie_fire"}));
    party.award_experience(300, "shared-xp");
    const auto bard_spells = party.member(id).character.sheet().prepared_spells;
    auto choice = take_level(party, id, "cleric");
    const auto &rules = party.rule_module();
    const auto options = rules.spell_choice_options(
        rules.spell_choice_sheet(party.member(id).character.sheet(), choice),
        SpellChoiceContext::advancement);
    for (const auto &spell : bard_spells)
    {
        check(std::none_of(options.preparation.begin(), options.preparation.end(),
                           [&](const auto &o)
                           {
                               return o.id == spell;
                           }),
              "The Cleric does not prepare the Bard's " + spell);
    }
    party.advance(id, choice);
    check(party.member(id).character.sheet().level_classes ==
              std::vector<std::string>{"bard", "cleric"},
          "Bard 1 / Cleric 1");
}

// Bard 1 / Druid 3: whichever land is chosen, the Druid's preparations leave
// out its circle spells, always prepared. They were offered too, and taking
// one refused the level.
void land_druid()
{
    for (const auto *first : {"bard", "rogue", "warlock"})
    {
        for (std::size_t land = 0;; ++land)
        {
            CampaignParty party(module());
            const auto id = party.add_pc(starting(first));
            party.award_experience(2700, "land-xp");
            party.advance(id, take_level(party, id, "druid"));
            party.advance(id, take_level(party, id, "druid"));
            AdvancementChoice probe;
            probe.character_class = "druid";
            const auto groups = party.advancement_options(id, probe).training;
            const auto lands = std::find_if(groups.begin(), groups.end(),
                                            [](const auto &g)
                                            {
                                                return g.id == "subclass:druid:land";
                                            });
            check(lands != groups.end(), "Druid 3 picks a land");
            if (land == lands->options.size())
            {
                break;
            }
            auto choice = probe;
            choice.training[lands->id] = {lands->options[land].id};
            const auto &rules = party.rule_module();
            auto next = rules.spell_choice_sheet(party.member(id).character.sheet(), choice);
            const auto page = rules.spell_choice_options(next, SpellChoiceContext::advancement);
            choice.spell_learning.emplace();
            choice.spells = page.locked_prepared;
            for (const auto &spell : page.preparation)
            {
                if (choice.spells.size() < page.prepared_count &&
                    std::find(choice.spells.begin(), choice.spells.end(), spell.id) ==
                        choice.spells.end())
                {
                    choice.spells.push_back(spell.id);
                }
            }
            try
            {
                party.advance(id, choice);
            }
            catch (const std::exception &error)
            {
                check(false, std::string(first) + " 1 / Druid 3 of the " + lands->options[land].id +
                                 " land: " + error.what());
            }
        }
    }
}

// Paladin 1 / Sorcerer 2: Lay On Hands and Sorcery Points are each class's
// own pool, full at once, not one shared count.
void own_pools()
{
    CampaignParty party(module());
    const auto id = party.add_pc(starting("paladin"));
    party.award_experience(900, "pool-xp");
    party.advance(id, take_level(party, id, "sorcerer"));
    party.advance(id, take_level(party, id, "sorcerer"));
    const auto info = party.rule_module().recovery_info(party.member(id).character.sheet(),
                                                        party.member(id).vitals);
    const auto pool = [&](std::string_view name) -> std::pair<unsigned, unsigned>
    {
        for (const auto &p : info.resources)
        {
            if (p.id == name)
            {
                return {p.remaining, p.capacity};
            }
        }
        return {0, 0};
    };
    check(pool("lay_on_hands") == std::pair{5u, 5u} && pool("sorcery_points") == std::pair{2u, 2u},
          "Lay On Hands (5) and Sorcery Points (2) are separate, both full");
}

// A level in `klass` taking the Skilled feat, its three skills and the
// level's other choices the first offered.
AdvancementChoice skilled_level(const CampaignParty &party, MemberId id, std::string_view klass)
{
    AdvancementChoice choice;
    choice.character_class = std::string(klass);
    choice.feat = "skilled";
    for (int pass = 0; pass < 2; ++pass)
    {
        for (const auto &group : party.advancement_options(id, choice).training)
        {
            auto &picked = choice.training[group.id];
            picked.clear();
            for (const auto &option : group.options)
            {
                if (picked.size() < group.count)
                {
                    picked.push_back(option.id);
                }
            }
        }
    }
    return choice;
}

// The Skilled skills a sheet holds, each with the level that took it.
std::vector<unsigned> skilled_levels(const CharacterSheet &sheet)
{
    std::vector<unsigned> levels;
    for (const auto &grant : sheet.grants)
    {
        if (grant.source_id == "feat:skilled")
        {
            levels.push_back(grant.level);
        }
    }
    return levels;
}

// Skilled taken at a feat level after the fourth: a Fighter's eighth level,
// and a Fighter 3 / Rogue 4's Rogue feat level, its character level 7. Both
// were offered and then refused for not being level 4.
void skilled_after_level_four()
{
    CampaignParty fighter_party(module());
    const auto fighter_id = fighter_three(fighter_party);
    fighter_party.award_experience(40000, "skilled-xp");
    for (unsigned level = 4; level <= 7; ++level)
    {
        fighter_party.advance(fighter_id, fighter_party.default_advancement(fighter_id));
    }
    fighter_party.advance(fighter_id, skilled_level(fighter_party, fighter_id, "fighter"));
    check(skilled_levels(fighter_party.member(fighter_id).character.sheet()) ==
              std::vector<unsigned>{8, 8, 8},
          "A Fighter 8 takes Skilled's three skills at level 8");
    CampaignParty party(module());
    const auto id = fighter_three(party);
    party.advance(id, rogue_entry(party, id));
    party.award_experience(40000, "skilled-xp");
    party.advance(id, take_level(party, id, "rogue"));
    party.advance(id, take_level(party, id, "rogue"));
    party.advance(id, skilled_level(party, id, "rogue"));
    const auto &sheet = party.member(id).character.sheet();
    check(sheet.level_classes.back() == "rogue" && sheet.level == 7 &&
              skilled_levels(sheet) == std::vector<unsigned>{7, 7, 7},
          "A Fighter 3 / Rogue 4 takes Skilled's three skills at level 7");
    const auto rules = module();
    CampaignParty restored(module());
    restored.restore(decode_campaign(encode_campaign(party, nullptr, "skilled"),
                                     *srd5::character_rules(), *rules, "skilled", nullptr)
                         .party);
    check(skilled_levels(restored.member(id).character.sheet()) == skilled_levels(sheet),
          "A save keeps the later Skilled");
}

// SRD 5.2.1 p. 25: a multiclass character's Hit Point Dice by class, the
// largest first. The sheet once showed every level as the starting class's.
void hit_dice_by_class()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    party.advance(id, take_level(party, id, "wizard"));
    check(srd5::hit_dice(party.member(id).character.sheet()) ==
              std::vector<srd5::HitDice>{{10, 3}, {6, 1}},
          "Fighter 3 / Wizard 1 has 3d10 and 1d6");
}

// Wizard 1 / Ranger 4 taking Magic Initiate (Druid): its level-one spell is
// always prepared, so the Ranger's prepared spells are not offered. Cure
// Wounds was, and the level was refused for preparing it twice.
void ranger_initiate()
{
    CampaignParty party(module());
    const auto id = party.add_pc(starting("wizard"));
    party.award_experience(6500, "probe-xp");
    for (int n = 0; n < 3; ++n)
    {
        auto choice = take_level(party, id, "ranger");
        if (n == 1)
        {
            choice.fighting_style = "defense";
        }
        party.advance(id, choice);
    }
    const auto prepared = party.member(id).character.sheet().prepared_spells;
    const auto choice = take_level(party, id, "ranger", "magic_initiate_druid");
    const auto &rules = party.rule_module();
    const auto options = rules.spell_choice_options(
        rules.spell_choice_sheet(party.member(id).character.sheet(), choice),
        SpellChoiceContext::advancement);
    for (const auto &group : options.learning)
    {
        for (const auto &option : group.options)
        {
            check(std::none_of(prepared.begin(), prepared.end(),
                               [&](const auto &spell)
                               {
                                   return spell == option.id || spell.starts_with(option.id + "@");
                               }),
                  "Magic Initiate does not offer the prepared " + option.id);
        }
    }
    party.advance(id, choice);
}

// A Wizard's level as a Cleric, saved before a later class's starting cantrips
// were offered: the save still loads, without them, while a new level needs them.
void saved_without_cantrips()
{
    CampaignParty party(module());
    const auto id = party.add_pc(starting("wizard"));
    party.award_experience(300, "cantrip-xp");
    const auto before = party.member(id).character;
    party.advance(id, take_level(party, id, "cleric"));
    auto history = party.member(id).character.advancements();
    const auto learned = std::erase_if(*history.back().spell_learning,
                                       [](const auto &group)
                                       {
                                           return group.first.find("cantrip") != std::string::npos;
                                       });
    check(learned == 1, "A new Cleric level learns its cantrips");
    auto refused = before;
    VitalState vitals;
    bool rejected = false;
    try
    {
        (void)refused.advance(party.rule_module(), vitals, history.back());
    }
    catch (const std::exception &)
    {
        rejected = true;
    }
    check(rejected, "A new level without its cantrips is refused");

    Character old(*srd5::character_rules(), before.creation_data(), {});
    old.replay(party.rule_module(), history, {}, {}, {});
    CampaignParty earlier(module());
    const auto old_id = earlier.add_pc(std::move(old));
    const auto rules = module();
    CampaignParty restored(module());
    restored.restore(decode_campaign(encode_campaign(earlier, nullptr, "cantrips"),
                                     *srd5::character_rules(), *rules, "cantrips", nullptr)
                         .party);
    check(restored.member(old_id).character.sheet().level_classes ==
                  std::vector<std::string>{"wizard", "cleric"} &&
              restored.member(old_id).character.advancements() == history,
          "A save whose Cleric level lacks its cantrips loads as it was");

    // The next level offers what the Cleric lacks, whichever class takes it.
    restored.award_experience(2700, "cantrip-xp");
    const auto cleric_cantrips = [&](const Character &character)
    {
        const auto known = party.rule_module().spell_access(character.sheet()).cantrips;
        return std::ranges::count_if(known,
                                     [](const auto &cantrip)
                                     {
                                         return cantrip.source_id.starts_with("class:cleric");
                                     });
    };
    const auto &lacking = restored.member(old_id).character;
    check(cleric_cantrips(lacking) == 0, "The restored Cleric knows no cantrip");
    const auto owed = cleric_cantrips(party.member(id).character);
    for (const std::string klass : {"cleric", "wizard"})
    {
        const auto choice = take_level(restored, old_id, klass);
        auto caught_up = lacking;
        VitalState state = restored.member(old_id).vitals;
        check(caught_up.advance(restored.rule_module(), state, choice) &&
                  cleric_cantrips(caught_up) == owed,
              "A level as a " + klass + " learns the Cleric cantrips the save lacks");
        auto partial = choice;
        std::erase_if(*partial.spell_learning,
                      [](const auto &group)
                      {
                          return group.first.find("cantrip") != std::string::npos;
                      });
        auto refused_level = lacking;
        bool incomplete = false;
        try
        {
            (void)refused_level.advance(restored.rule_module(), state, partial);
        }
        catch (const std::exception &)
        {
            incomplete = true;
        }
        check(incomplete, "A level as a " + klass + " asks for the owed cantrips");
    }
    restored.advance(old_id, restored.default_advancement(old_id));
    check(cleric_cantrips(restored.member(old_id).character) == owed,
          "The ready-made level learns them too");
    CampaignParty again(module());
    again.restore(decode_campaign(encode_campaign(restored, nullptr, "cantrips"),
                                  *srd5::character_rules(), *rules, "cantrips", nullptr)
                      .party);
    check(cleric_cantrips(again.member(old_id).character) == owed, "And a save keeps them");
}

// A save keeps the class of each level.
void saved()
{
    CampaignParty party(module());
    const auto id = fighter_three(party);
    party.advance(id, rogue_entry(party, id));
    const auto rules = module();
    CampaignParty restored(module());
    restored.restore(decode_campaign(encode_campaign(party, nullptr, "multiclass"),
                                     *srd5::character_rules(), *rules, "multiclass", nullptr)
                         .party);
    check(restored.member(id).character.sheet().level_classes ==
              party.member(id).character.sheet().level_classes &&
              restored.member(id).character.sheet().hit_points ==
                  party.member(id).character.sheet().hit_points,
          "A save keeps each level's class");
}
} // namespace

int main()
{
    try
    {
        offered_classes();
        prerequisites();
        fighter_rogue();
        fighter_wizard();
        scholar_without_skills();
        cleric_wizard();
#ifndef PRODUCTION_BUILD
        granted_spells_of_both_classes();
#endif
        shared_list();
        land_druid();
        own_pools();
        skilled_after_level_four();
        hit_dice_by_class();
        ranger_initiate();
        saved_without_cantrips();
        saved();
        std::cout << "Multiclass tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
