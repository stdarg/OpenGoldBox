#include "command_verbs.h"
#include "test_support.h"
#include <cstdint>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <string>

namespace
{
using opengold::rules::Command;
using opengold::test::check;

Command command(const std::string &verb)
{
    Command result;
    result.verb = verb;
    return result;
}

void inventory_actions()
{
    for (const auto *verb :
         {"ready", "unready", "weapon_select", "use", "torch", "shoot", "throw_oil", "throw_acid",
          "throw_alchemists_fire", "javelin_lightning", "doff_shield", "wand_item",
          "potion_item_bonus", "cure_wounds_scroll", "bless_scroll_2"})
    {
        check(presentation::is_inventory_action(command(verb)),
              std::string(verb) + " is offered with the items");
    }

    for (const auto *verb : {"melee", "ranged", "cast", "dash", "move", "item", "scroll"})
    {
        check(!presentation::is_inventory_action(command(verb)),
              std::string(verb) + " is not an item command by its verb");
    }

    auto carried = command("melee");
    carried.inventory_id = std::uint64_t{7};
    check(presentation::is_inventory_action(carried),
          "A command that names a carried item is offered with the items");
}

void spell_follow_ups()
{
    for (const auto *verb :
         {"flames", "blast_delay", "aim_done", "abort", "cast_later", "cast_cancel"})
    {
        check(presentation::is_spell_follow_up(command(verb)),
              std::string(verb) + " finishes a spell");
    }

    for (const auto *verb : {"cast", "cast_at", "aim", "spell_cancel"})
    {
        check(!presentation::is_spell_follow_up(command(verb)),
              std::string(verb) + " is not a follow-up");
    }
}

void square_commands()
{
    check(presentation::aims_square("launch"), "A launch is aimed at a square");
    check(presentation::aims_square("land"), "So is a landing");
    check(!presentation::aims_square("move"), "A move is not one of these");
    check(!presentation::aims_square(""), "No verb aims at nothing");
}

void prompted_reactions()
{
    // Spelled out, not read from the table under test: a reaction dropped from
    // the table, or misspelled there, must fail here.
    for (const auto *verb :
         {"shield", "deflect", "redirect", "rebuke", "giant_boon", "stones_endurance",
          "storms_thunder", "retaliate", "uncanny_dodge", "superior_defense", "counterspell"})
    {
        check(presentation::is_prompted_reaction(command(verb)),
              std::string(verb) + " is answered by React");
    }

    check(!presentation::is_prompted_reaction(command("opportunity_attack")),
          "An opportunity attack has its own button");
    check(!presentation::is_prompted_reaction(command("decline")), "Declining is not a reaction");
}
} // namespace

int main()
{
    try
    {
        inventory_actions();
        spell_follow_ups();
        square_commands();
        prompted_reactions();
        std::cout << "Command verb checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
