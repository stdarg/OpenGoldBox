#ifndef OPENGOLD_MESSAGE_H
#define OPENGOLD_MESSAGE_H
#include <string>
#include <vector>

namespace opengold::rules
{
// Presentation data only. Rules emit source templates and typed arguments; the
// host chooses a language. A literal argument (names, numbers, IDs) is never
// looked up in a translation catalog.
struct MessageArgument
{
    std::string name, value;
    bool translate{};

    bool operator==(const MessageArgument &) const = default;
};

struct Message
{
    std::string source;
    std::vector<MessageArgument> arguments;
    // Shown after the rendered text, untranslated: the dice behind a damage
    // total, such as " (2d6: 3 + 5, + 4 = 12)".
    std::string detail;
    // The translation context of a source that one language renders
    // differently in different places: Gateway's vault's "Withdraw" takes
    // money out, where the ship combat's order retreats. Empty for most.
    std::string context;

    bool operator==(const Message &) const = default;
};

// The English of a message: its template with each {name} replaced.
[[nodiscard]] std::string english(const Message &message);
} // namespace opengold::rules
#endif
