#ifndef OPENGOLDBOX_PARTY_CARD_H
#define OPENGOLDBOX_PARTY_CARD_H
#include "opengold/campaign_party.h"
#include "opengold/rules.h"
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace presentation
{
// What the tooltip over a member's portrait or card tells (member_tooltip.gd):
// its hit points, then each condition and effect at work on it.
[[nodiscard]] godot::String
member_vitals(const opengold::CampaignParty &party, opengold::MemberId id,
              const opengold::rules::CombatantView *combatant = nullptr);

[[nodiscard]] godot::String member_vitals(int current, int maximum);

// Whether the member's portrait has the level-up badge (level_up_badge.gd):
// it has a level to gain and, in a fight, has not died there.
[[nodiscard]] bool level_up_badge(const opengold::CampaignParty &party, opengold::MemberId id,
                                  const opengold::rules::CombatantView *combatant = nullptr);

// What a member's card shows (party_member_row.gd), the same while exploring
// and in a fight: the name, Armor Class, hit points, race and classes, the
// weapon and armor in use, the names on its status line, the text of its
// tooltip and whether a level waits. In a fight the
// combatant's live numbers replace the member's. The screens add only what
// they alone know: who is selected, leads or acts.
[[nodiscard]] godot::Dictionary
party_card(const opengold::CampaignParty &party, opengold::MemberId id,
           const godot::Ref<godot::Texture2D> &portrait,
           const opengold::rules::CombatantView *combatant = nullptr);
} // namespace presentation
#endif
