#ifndef OPENGOLDBOX_MESSAGE_ID_H
#define OPENGOLDBOX_MESSAGE_ID_H

// Marks a static source message for the catalog extractor, which looks for
// N_("..."), without translating it. A function rather than a macro, so it has
// a scope and a type (Effective C++ Item 2). Kept apart from localization.h so
// code without Godot can mark its messages too.
constexpr const char *N_(const char *message) noexcept
{
    return message;
}
#endif
