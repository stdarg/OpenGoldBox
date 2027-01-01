#include "opengold/offered_picks.h"
#include "test_support.h"
#include <exception>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace
{
using opengold::keep_offered;
using opengold::rules::CreationChoice;
using opengold::rules::TrainingChoiceGroup;
using opengold::rules::TrainingChoices;
using opengold::test::check;
using Picks = std::vector<std::string>;

std::vector<CreationChoice> options(const Picks &ids)
{
    std::vector<CreationChoice> result;

    for (const auto &id : ids)
    {
        CreationChoice choice;
        choice.id = id;
        choice.label = id;
        result.push_back(std::move(choice));
    }

    return result;
}

TrainingChoiceGroup group(std::string id, unsigned count, const Picks &ids)
{
    TrainingChoiceGroup result;
    result.id = std::move(id);
    result.count = count;
    result.options = options(ids);
    return result;
}

void one_list()
{
    Picks picks{"light", "gone", "mending"};
    keep_offered(picks, options({"mending", "light", "guidance"}));
    check(picks == Picks{"light", "mending"},
          "A withdrawn pick goes and the rest keep their order");

    keep_offered(picks, {});
    check(picks.empty(), "Nothing survives an empty offer");
}

void grouped_picks()
{
    const Picks cantrips{"light", "guidance"};
    const Picks offered_spells(1, "bane");
    TrainingChoices picks;
    picks["cantrips"] = cantrips;
    picks["spells"].assign(1, "bless");
    picks["withdrawn"].assign(1, "light");
    std::vector<TrainingChoiceGroup> offered;
    offered.push_back(group("cantrips", 1, cantrips));
    offered.push_back(group("spells", 1, offered_spells));
    keep_offered(picks, offered);

    // Presence first, and at() after it: operator[] would add the group it asks about.
    check(picks.contains("spells"), "A group left without picks stays");
    // "bless" was picked, and the group now offers only "bane".
    check(picks.at("spells").empty(), "A pick its group no longer offers goes");
    check(!picks.contains("withdrawn"), "A group that is no longer offered goes");
    check(picks.at("cantrips") == cantrips, "The offered count is not enforced here");
}

void no_groups()
{
    // Not one nested braced list, which GCC 16 can misread (cross-platform guide).
    TrainingChoices picks;
    picks["cantrips"].assign(1, "light");
    keep_offered(picks, std::vector<TrainingChoiceGroup>{});
    check(picks.empty(), "Without learning groups there is nothing to keep");
}
} // namespace

int main()
{
    try
    {
        one_list();
        grouped_picks();
        no_groups();
        std::cout << "Offered pick checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
