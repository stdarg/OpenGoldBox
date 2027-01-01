#include "command_verbs.h"

#include <algorithm>
#include <string>

namespace presentation
{
using opengold::rules::Command;

bool is_prompted_reaction(const Command &command)
{
    return std::ranges::find(prompted_reactions, command.verb) != prompted_reactions.end();
}

bool is_inventory_action(const Command &command)
{
    const auto &verb = command.verb;
    return command.inventory_id || verb == "ready" || verb == "unready" ||
           verb == "weapon_select" || verb == "use" || verb == "torch" || verb == "shoot" ||
           verb == "throw_oil" || verb == "throw_acid" || verb == "throw_alchemists_fire" ||
           verb == "javelin_lightning" || verb == "doff_shield" || verb.ends_with("_item") ||
           verb.find("_item_") != std::string::npos || verb.find("_scroll") != std::string::npos;
}

bool is_spell_follow_up(const Command &command)
{
    return command.verb == "flames" || command.verb == "blast_delay" ||
           command.verb == "aim_done" || command.verb == "abort" || command.verb == "cast_later" ||
           command.verb == "cast_cancel";
}

bool aims_square(std::string_view verb)
{
    return verb == "launch" || verb == "land";
}
} // namespace presentation
