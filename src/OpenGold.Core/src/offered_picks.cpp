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
    std::erase_if(picks,
                  [&](auto &entry)
                  {
                      const auto group =
                          std::ranges::find(offered, entry.first, &rules::TrainingChoiceGroup::id);

                      if (group == offered.end())
                      {
                          return true;
                      }

                      keep_offered(entry.second, group->options);
                      return false;
                  });
}
} // namespace opengold
