#ifndef OPENGOLD_ORIGINAL_COMBAT_SESSION_H
#define OPENGOLD_ORIGINAL_COMBAT_SESSION_H
#include "opengold/original_combat.h"

#include <memory>
#include <string_view>

namespace opengold::original::detail
{

// A fight under the original rules (combat_session.cpp). A participant fights
// with the numbers its character profile encodes, or its definition's in the
// bestiary.
[[nodiscard]] std::unique_ptr<rules::CombatSession>
create_session(rules::Identity identity, rules::Encounter encounter, std::uint64_t seed,
               const Content &content, bool gazes_played = false);
// A fight saved with CombatSession::save; its items' types are the game's.
// `gazes_played` plays Pools of Darkness's paralyzing and charming gazes.
[[nodiscard]] std::unique_ptr<rules::CombatSession> restore_session(rules::Identity identity,
                                                                    std::string_view checkpoint,
                                                                    const Content &content,
                                                                    bool gazes_played = false);

// What around a saver changes its saving throw: the Prayer it is in (+1 for
// the praying side, -1 against it), whether a Protection from Evil or Good
// wards it against the caster's alignment, and the element (fire 1, cold 2)
// the harm carries.
struct SaveSurroundings
{
    int prayer{};
    bool warded_from_caster{};
    int element{};
    bool spell_uses_spell_save{};
};

// Whether a saving throw of the category `save` (0 to 4) with this natural
// d20 and modifier saves, with the saver's own effects (fxengine.pas,
// RollSavingThrow), in a fight or out of one.
[[nodiscard]] bool makes_saving_throw(const Combatant &saver, GoldBoxGame game, int natural,
                                      int save, int modifier, const SaveSurroundings &around);
// A saving throw's modifier with the saver's own effects added to what
// others give (`modifier`), against harm of these elements (combat_session.cpp).
[[nodiscard]] int saving_throw_modifier(const Combatant &saver, int save, int modifier, int element,
                                        GoldBoxGame game, bool spell_uses_spell_save = false);

} // namespace opengold::original::detail
#endif
