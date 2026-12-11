#ifndef OPENGOLD_SAVE_VERSION_H
#define OPENGOLD_SAVE_VERSION_H
#include <optional>
#include <string>
#include <string_view>

namespace opengold
{
// The save version this build writes, for every game
// (docs/CAMPAIGN-GUIDE.md). Any change to what a save holds raises it and commits the
// new layout as docs/save-schema/v<version>.txt (campaign_save_schema).
inline constexpr unsigned save_version = 63;
// The refusal of a save without a supported reader: {saved} is the
// save's version and {version} save_version. Hosts translate it.
inline constexpr std::string_view save_version_message =
    "This save is version {saved}. OpenGoldBox cannot load it. The current save version is {version}.";
// The version a refusal of another save version names (save_version_message
// in English), or none when `message` is not that refusal.
[[nodiscard]] std::optional<std::string> refused_save_version(std::string_view message);
} // namespace opengold
#endif
