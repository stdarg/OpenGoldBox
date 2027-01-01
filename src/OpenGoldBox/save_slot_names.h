#ifndef OPENGOLDBOX_SAVE_SLOT_NAMES_H
#define OPENGOLDBOX_SAVE_SLOT_NAMES_H

#include <string>
#include <string_view>

// A save's file name holds the name the player gave it as hexadecimal, so that
// any name can be a file name on every system.
namespace presentation
{
// Two lowercase hexadecimal digits for each byte of `name`.
[[nodiscard]] std::string encoded_save_name(std::string_view name);

// The name `stem` encodes; empty when it is not one that encoded_save_name()
// could have written.
[[nodiscard]] std::string decoded_save_name(std::string_view stem);
} // namespace presentation

#endif
