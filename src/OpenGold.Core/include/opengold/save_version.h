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
//
// To add a field to a save:
//   1. Raise this, once no other open work takes the same number.
//   2. campaign_save.cpp: visit the field in its type's field(), which writes
//      and reads it both. When reading, take it only if source_version has it
//      and otherwise give it the value an older save means.
//   3. A record kept as text (a rules module's state) needs a new tag instead,
//      listed in its saved_record_formats, and its old tag still read.
//   4. Run opengold_save_tests: it fails and writes the new layout, which is
//      committed as docs/save-schema/v<version>.txt.
//   5. Keep a save the version before wrote in tests/fixtures, and test that it
//      loads and that the new field survives a save and a load.
inline constexpr unsigned save_version = 66;
// The refusal of a save without a supported reader: {saved} is the
// save's version and {version} save_version. Hosts translate it.
inline constexpr std::string_view save_version_message =
    "This save is version {saved}. OpenGoldBox cannot load it. The current save version is {version}.";
// The version a refusal of another save version names (save_version_message
// in English), or none when `message` is not that refusal.
[[nodiscard]] std::optional<std::string> refused_save_version(std::string_view message);
} // namespace opengold
#endif
