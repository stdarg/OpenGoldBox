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
        result.push_back({id, id, {}});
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
    TrainingChoices picks{
        {"cantrips", {"light", "guidance"}}, {"spells", {"bless"}}, {"withdrawn", {"light"}}};
    const std::vector<TrainingChoiceGroup> offered{group("cantrips", 1, {"light", "guidance"}),
                                                   group("spells", 1, {"bane"})};
    keep_offered(picks, offered);

    // A cantrip swapped in on this level is known by then, so the level no
    // longer offers it and a pick of it would refuse the level.
    check(picks["spells"].empty(), "A pick its group no longer offers goes");
    check(picks.contains("spells"), "A group left without picks stays");
    check(!picks.contains("withdrawn"), "A group that is no longer offered goes");
    check(picks["cantrips"] == Picks{"light", "guidance"},
          "The offered count is not enforced here");
}

void no_groups()
{
    TrainingChoices picks{{"cantrips", {"light"}}};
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
