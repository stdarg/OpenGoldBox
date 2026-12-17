#ifndef OPENGOLDBOX_CREATION_SHEET_H
#define OPENGOLDBOX_CREATION_SHEET_H
#include "opengold/character.h"
#include "opengold/rules.h"
#include <godot_cpp/variant/dictionary.hpp>

namespace presentation
{
// The Character sheet step's classic sheet (creation_sheet_model.h), in the
// player's language, as creation_sheet.gd draws it.
[[nodiscard]] godot::Dictionary creation_sheet_data(const opengold::rules::RulesModule &rules,
                                                    const opengold::Character &character);
} // namespace presentation
#endif
