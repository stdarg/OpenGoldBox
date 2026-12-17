#include "creation_alignment_model.h"
#include "message_id.h"
#include <algorithm>
#include <array>
#include <utility>

namespace presentation::creation_alignment
{
using namespace opengold;
using rules::CharacterDraft;
using rules::CharacterRules;
using rules::CreationField;

namespace
{
struct Meaning
{
    std::string_view id;
    const char *text;
};

// Ordinary prose: what each alignment stands for. Both rule sets use these ids.
constexpr std::array<Meaning, 9> meanings{{
    {"lawful_good",
     N_("A lawful good character believes an ordered, honest society does the most good. They keep their word, respect rightful authority and protect the weak, even at a cost to themselves.")},
    {"lawful_neutral",
     N_("A lawful neutral character puts order first: the law, tradition or a personal code. They keep their word and follow the rules whether the result helps or harms, and take no side between good and evil.")},
    {"lawful_evil",
     N_("A lawful evil character takes what they want within a code: rank, loyalty or the letter of the law. They keep their bargains and use the rules to gain power over others, without mercy for those in the way.")},
    {"neutral_good",
     N_("A neutral good character does the most good they can, with the rules or without them. They help those in need, and work with the law when it serves that end and around it when it does not.")},
    {"neutral",
     N_("A true neutral character keeps a balance and takes no lasting side between law and chaos or good and evil. They judge each case as it comes, or simply look after themselves and their friends.")},
    {"neutral_evil",
     N_("A neutral evil character looks after themselves first and last. They harm others when it pays, and follow laws or break them, keep friends or drop them, as suits their gain.")},
    {"chaotic_good",
     N_("A chaotic good character follows their own conscience rather than the law. They are kind and value freedom, and resist rules and rulers that stand in the way of doing right.")},
    {"chaotic_neutral",
     N_("A chaotic neutral character values their own freedom above all. They follow their whims and distrust authority and tradition, and set out neither to help others nor to harm them.")},
    {"chaotic_evil",
     N_("A chaotic evil character does whatever greed, hatred or the urge to destroy drives them to. They respect no law and no promise, and obey only those strong enough to force them.")},
}};

enum class Moral
{
    good,
    neutral,
    evil
};

Moral moral_of(std::string_view alignment)
{
    return alignment.ends_with("good")   ? Moral::good
           : alignment.ends_with("evil") ? Moral::evil
                                         : Moral::neutral;
}

Fact fact(const char *source, std::vector<rules::MessageArgument> arguments = {},
          std::vector<std::string> listed = {})
{
    return {{source, std::move(arguments), {}, {}}, std::move(listed)};
}

// The label of the choice `id` of `field`; empty when the rules offer none.
std::string label_of(const CharacterRules &rules, CreationField field, std::string_view id)
{
    for (const auto &choice : rules.choices(field))
    {
        if (choice.id == id)
        {
            return choice.label;
        }
    }
    return {};
}

// A human may change class in every Forgotten Realms game after Pool of
// Radiance and in Unlimited Adventures (original_rules.cpp, changes_class).
bool humans_change_class(GoldBoxGame game)
{
    return game != GoldBoxGame::pool_of_radiance && !krynn_game(game);
}

// Dispel Evil is a spell from Curse on (spells.cpp, curse_castable) and
// judges by alignment except in Secret and Gateway, which read a creature's
// flag (combat_session.cpp, dispel_evil_takes). The Krynn games offer no evil.
bool dispel_evil_reads_alignment(GoldBoxGame game)
{
    return game != GoldBoxGame::pool_of_radiance &&
           game != GoldBoxGame::secret_of_the_silver_blades &&
           game != GoldBoxGame::gateway_to_the_savage_frontier && !krynn_game(game);
}

// The limits the creation rules set (CharacterRules::allows), which the
// original rules take from their class tables and the SRD does not have.
void add_class_limits(Page &page, const CharacterRules &rules, RuleSet rule_set,
                      const CharacterDraft &draft, const std::string &alignment_label)
{
    if (rule_set == RuleSet::srd)
    {
        page.effects.push_back(
            fact(N_("Classes: under the SRD rules no class limits alignment, and none loses anything over it.")));
        return;
    }
    const auto class_label = label_of(rules, CreationField::character_class, draft.character_class);
    if (!class_label.empty())
    {
        auto open = open_alignments(rules, draft);
        const char *sentence =
            open.size() == rules.choices(CreationField::alignment).size()
                ? N_("Your class: a {class} can be any alignment in the list.")
            : open.size() == 1 ? N_("Your class: a {class} must be {list}.")
                               : N_("Your class: a {class} can be {list}.");
        page.effects.push_back(fact(sentence, {{"class", class_label, true}}, std::move(open)));
    }
    if (alignment_label.empty())
    {
        return;
    }
    auto closed = classes_closed_to(rules, draft, draft.alignment);
    if (closed.empty())
    {
        page.effects.push_back(
            fact(N_("Other classes: every class open to your race can be {alignment}."),
                 {{"alignment", alignment_label, true}}));
    }
    else
    {
        page.effects.push_back(
            fact(N_("Other classes: of the classes open to your race, these cannot be {alignment}: {list}."),
                 {{"alignment", alignment_label, true}}, std::move(closed)));
    }
}

// Combat under the original rules reads the attacker's and the caster's
// alignment, a party member's as a monster's (combat_session.cpp:
// attack_modifier, Session::aura_protects, Session::saves_with).
void add_original_combat(Page &page, GoldBoxGame game, Moral moral)
{
    switch (moral)
    {
    case Moral::good:
        page.effects.push_back(
            fact(N_("Combat: a good character attacks at -2 any creature under Protection from Good, or within its 10' radius, and that creature saves at +2 against the character's spells. Protection from Evil never hinders a good character.")));
        break;
    case Moral::evil:
        page.effects.push_back(
            fact(N_("Combat: an evil character attacks at -2 any creature under Protection from Evil, or within its 10' radius, and that creature saves at +2 against the character's spells. Protection from Good never hinders an evil character.")));
        break;
    case Moral::neutral:
        page.effects.push_back(
            fact(N_("Combat: Protection from Evil and Protection from Good never hinder a neutral character. They take 2 from the attacks of evil and of good attackers, and add 2 to saving throws against their spells.")));
        break;
    }
    // combat_session.cpp: attack_modifier (effect 204) and the blow of effect 345.
    if (moral == Moral::evil && dispel_evil_reads_alignment(game))
    {
        page.effects.push_back(
            fact(N_("Dispel Evil: an evil character attacks at -7 a creature that bears Dispel Evil, and a blow from that creature removes the character from the fight unless a saving throw is made.")));
    }
}

// The Krynn games (character_rules.cpp: choices, accepts_choice, evaluate,
// experience_of; champions_rules.cpp, death_knights_rules.cpp and
// dark_queen_rules.cpp for what the robe and the deity give).
void add_krynn(Page &page, const CharacterRules &rules, GoldBoxGame game,
               const CharacterDraft &draft, const std::string &alignment_label)
{
    page.effects.push_back(fact(N_("Krynn: evil alignments are not offered in this game.")));
    page.effects.push_back(
        fact(N_("Mages: alignment alone sets a mage's order. A good mage wears the White Robes and a neutral mage the Red Robes. The order sets which spells the mage can learn, the experience each level needs, which items of the orders the mage may use, and which moon's phases strengthen or weaken the mage's spells.")));
    if (alignment_label.empty())
    {
        return;
    }
    auto deities = deities_open_to(rules, draft, draft.alignment);
    if (deities.empty())
    {
        return;
    }
    page.effects.push_back(
        fact(N_("Clerics: a {alignment} cleric of your race may serve {list}. The deity sets the cleric's extra spells and other gifts; choose it on this page. The deity chosen grays the alignments it does not accept."),
             {{"alignment", alignment_label, true}}, std::move(deities)));
    if (game == GoldBoxGame::champions_of_krynn &&
        (draft.character_class == "cleric" || draft.character_class == "cleric_thief"))
    {
        page.effects.push_back(
            fact(N_("Cleric experience: a good cleric starts with 2,000 experience points, a neutral cleric with 1,500.")));
    }
}

// The two kinds of sword Pool of Radiance binds to an alignment
// (item_conversion.cpp, item_power). Under the SRD rules they burn a wielder
// of another kind (campaign_party.cpp, refuse_bound_weapon; srd5 module.cpp,
// can_use_item). Under the original rules only the computer's choice of
// weapon reads the binding (combat_session.cpp, Session::weapon_priority).
void add_bound_swords(Page &page, GoldBoxGame game, RuleSet rule_set)
{
    if (game != GoldBoxGame::pool_of_radiance)
    {
        return;
    }
    page.effects.push_back(fact(
        rule_set == RuleSet::srd
            ? N_("Bound swords: one Long Sword +2 is bound to good and some Long Swords +3 to evil. A character of another alignment who readies one takes Force damage (15 from the first, 5 from the others) and the sword stays in the pack.")
            : N_("Bound swords: one Long Sword +2 is bound to Lawful Good and some Long Swords +3 to Lawful Evil. Under the original rules any character may ready them without harm; only a character the computer fights for refuses a sword bound to another alignment.")));
}

// What the campaign's scripts read of a party member's alignment
// (ecl_party_host.cpp, party_character_reply, field 0xD8; vga_host.cpp,
// field::alignment). Every script of every game was searched for a read.
void add_events(Page &page, GoldBoxGame game, RuleSet rule_set)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        // ECL5:6 0xA545; tests/expedition_tests.cpp.
        page.effects.push_back(
            fact(N_("Events: in one temple, a priest's blessing harms every party member who is not evil, and he then attacks the party. Evil members are unharmed. No other event, shop, temple or training hall reads a character's alignment.")));
        return;
    case GoldBoxGame::curse_of_the_azure_bonds:
        // ECL3:16 0x8B87 and 0x8B97; tests/curse_script_tests.cpp.
        page.effects.push_back(
            fact(N_("Events: in one town, a commander judges the character who speaks for the party. Lawful Good adds 10 to his favour and Chaotic Evil takes 10 from it; too little favour and he treats the party as looters. No other event, shop, temple or training hall reads a character's alignment.")));
        return;
    case GoldBoxGame::dark_queen_of_krynn:
        if (rule_set == RuleSet::original)
        {
            // ECL.GLB script 43, 0xAE6E.
            page.effects.push_back(
                fact(N_("Events: in one story event, alignment only decides which party member speaks; what happens is the same. No other event, shop, temple or training hall reads a character's alignment.")));
            return;
        }
        break;
    default:
        break;
    }
    page.effects.push_back(
        fact(N_("Events: no event, shop, temple or training hall in this game reads a character's alignment.")));
}
} // namespace

std::vector<std::string> open_alignments(const CharacterRules &rules, const CharacterDraft &draft)
{
    // The class's own limits: a deity already chosen narrows them further.
    auto without_deity = draft;
    without_deity.background.clear();
    std::vector<std::string> open;
    for (const auto &choice : rules.choices(CreationField::alignment))
    {
        if (rules.allows(without_deity, CreationField::alignment, choice.id))
        {
            open.push_back(choice.label);
        }
    }
    return open;
}

std::vector<std::string> classes_closed_to(const CharacterRules &rules, const CharacterDraft &draft,
                                           std::string_view alignment)
{
    std::vector<std::string> closed;
    for (const auto &choice : rules.choices(CreationField::character_class))
    {
        if (choice.id == draft.character_class ||
            !rules.allows(draft, CreationField::character_class, choice.id))
        {
            continue;
        }
        auto other = draft;
        other.character_class = choice.id;
        // A deity chosen for this class says nothing of another class.
        other.background.clear();
        other.alignment.clear();
        if (!rules.allows(other, CreationField::alignment, alignment))
        {
            closed.push_back(choice.label);
        }
    }
    return closed;
}

std::vector<std::string> deities_open_to(const CharacterRules &rules, const CharacterDraft &draft,
                                         std::string_view alignment)
{
    std::vector<std::string> open;
    for (const auto &choice : rules.choices(CreationField::background))
    {
        // Some games limit the alignment by the deity and others the deity
        // by the alignment, so both are asked.
        auto with_deity = draft;
        with_deity.background = choice.id;
        with_deity.alignment.clear();
        auto with_alignment = draft;
        with_alignment.alignment = alignment;
        with_alignment.background.clear();
        if (rules.allows(with_deity, CreationField::alignment, alignment) &&
            rules.allows(with_alignment, CreationField::background, choice.id))
        {
            open.push_back(choice.label);
        }
    }
    return open;
}

Page page(const CharacterRules &rules, GoldBoxGame game, RuleSet rule_set,
          const CharacterDraft &draft)
{
    Page result;
    const auto alignment_label = label_of(rules, CreationField::alignment, draft.alignment);
    const auto meaning = std::ranges::find(meanings, draft.alignment, &Meaning::id);
    if (!alignment_label.empty() && meaning != meanings.end())
    {
        result.name = {"{alignment}", {{"alignment", alignment_label, true}}, {}, {}};
        result.meaning = {meaning->text, {}, {}, {}};
    }
    result.effects_title = {rule_set == RuleSet::srd
                                ? N_("How alignment affects play in {game}, SRD rules")
                                : N_("How alignment affects play in {game}, original rules"),
                            {{"game", std::string(game_title(game)), true}},
                            {},
                            {}};
    add_class_limits(result, rules, rule_set, draft, alignment_label);
    if (rule_set == RuleSet::original)
    {
        if (krynn_game(game))
        {
            add_krynn(result, rules, game, draft, alignment_label);
        }
        if (humans_change_class(game))
        {
            result.effects.push_back(
                fact(N_("Changing class: a human who later changes class may only take a class that allows the character's alignment.")));
        }
        if (!alignment_label.empty())
        {
            add_original_combat(result, game, moral_of(draft.alignment));
        }
    }
    else
    {
        // session_zones.cpp (def(*caster).evil), character_definition.cpp.
        result.effects.push_back(
            fact(N_("Spells: Spirit Guardians cast by an evil character deal Necrotic damage; cast by any other character they deal Radiant damage. No other spell or attack reads alignment.")));
    }
    add_bound_swords(result, game, rule_set);
    add_events(result, game, rule_set);
    // No code writes a character's alignment after creation, and Modify
    // Character refuses to (campaign_party.cpp).
    result.effects.push_back(
        fact(N_("Changes: alignment is fixed at creation. Nothing in the game changes it, and no class loses its powers over it.")));
    result.effects.push_back(fact(N_("Alignment has no other effect in this game.")));
    return result;
}
} // namespace presentation::creation_alignment
