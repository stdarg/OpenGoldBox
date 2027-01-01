#ifndef OPENGOLD_OFFERED_PICKS_H
#define OPENGOLD_OFFERED_PICKS_H

#include "opengold/rules.h"
#include <string>
#include <vector>

// A player's picks can outlive the offer they came from, when a change
// elsewhere takes an option away. These drop such picks and keep the rest in
// their order.
namespace opengold
{
// Removes the picks that `offered` does not list.
void keep_offered(std::vector<std::string> &picks,
                  const std::vector<rules::CreationChoice> &offered);

// The same for each learning group's picks. A group that is no longer offered
// goes altogether; one left without picks stays.
void keep_offered(rules::TrainingChoices &picks,
                  const std::vector<rules::TrainingChoiceGroup> &offered);
} // namespace opengold

#endif
