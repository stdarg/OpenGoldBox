#ifndef OPENGOLDBOX_PARTY_ROOM_TEXT_H
#define OPENGOLDBOX_PARTY_ROOM_TEXT_H
#include "localization.h"
#include "opengold/campaign_party.h"
#include <algorithm>

namespace i18n
{
// Why a party refuses a newcomer, as a message to translate: eight members
// refuse anyone, six player characters a seventh. Which positions they hold
// does not matter, as in the original games' Add Character menus.
inline const char *party_full_reason(const opengold::CampaignParty &party)
{
    const auto &slots = party.state().slots;
    const bool eight_members = std::ranges::none_of(slots,
                                                    [](opengold::MemberId id)
                                                    {
                                                        return id == opengold::MemberId{};
                                                    });
    return eight_members ? N_("The party already has eight members.")
                         : N_("The party already has six player characters.");
}
} // namespace i18n

#endif
