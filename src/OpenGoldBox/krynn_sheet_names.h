#ifndef OPENGOLDBOX_KRYNN_SHEET_NAMES_H
#define OPENGOLDBOX_KRYNN_SHEET_NAMES_H
#include "message_id.h"
#include <array>

// The names a Krynn character's sheet shows, untranslated: the moons' phases
// and, in Dark Queen of Krynn, the knight orders, robes and deities.
namespace presentation
{
inline constexpr std::array krynn_moon_names{N_("New moon"), N_("Waxing moon"), N_("Full moon"),
                                             N_("Waning moon")};
// Stored Native identities, including imported and replayed petitions.
// These are display names, never orders inferred from alignment.
inline constexpr std::array knight_orders{"", N_("Crown"), N_("Sword"), N_("Rose")};
inline constexpr std::array robe_orders{"", N_("White"), N_("Red"), N_("Black")};
// The same numbered deities offered by Original's creation choices.
inline constexpr std::array deities{"",           N_("Paladine"), N_("Majere"),
                                    N_("Kiri-Jolith"), N_("Mishakal"), N_("Sirrion"),
                                    N_("Reorx"),       N_("Shinare")};
} // namespace presentation
#endif
