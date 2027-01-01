#include "opengold/offered_picks.h"

#include <algorithm>

namespace opengold
{
void keep_offered(std::vector<std::string> &picks,
                  const std::vector<rules::CreationChoice> &offered)
{
    std::erase_if(picks,
                  [&](const std::string &id)
                  {
                      return std::ranges::find(offered, id, &rules::CreationChoice::id) ==
                             offered.end();
                  });
}

void keep_offered(rules::TrainingChoices &picks,
                  const std::vector<rules::TrainingChoiceGroup> &offered)
{
    const auto offer_of = [&](const std::string &group_id)
    {
        return std::ranges::find(offered, group_id, &rules::TrainingChoiceGroup::id);
    };

    std::erase_if(picks,
                  [&](const auto &entry)
                  {
                      return offer_of(entry.first) == offered.end();
                  });

    // Every group left has an offer.
    for (auto &[group_id, group_picks] : picks)
    {
        keep_offered(group_picks, offer_of(group_id)->options);
    }
}
} // namespace opengold
