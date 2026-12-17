// The Alignment step's text on the creation screen (creation_alignment_model.h).
#include "application_settings.h"
#include "character_creation_view.h"
#include "creation_alignment_model.h"
#include "game_lifecycle.h"
#include "localization.h"

using namespace godot;
using namespace presentation::creation_alignment;

namespace
{
// A fact with the names it lists translated and joined into its {list}.
String shown(const Fact &fact)
{
    auto message = fact.text;
    if (!fact.listed.empty())
    {
        String list;
        for (const auto &name : fact.listed)
        {
            list += (list.is_empty() ? String() : String(", ")) + i18n::text(name);
        }
        message.arguments.push_back({"list", std::string(list.utf8().get_data()), false});
    }
    return i18n::render(message);
}
} // namespace

String CharacterCreationView::alignment_page_text() const
{
    const auto shown_page =
        page(creator_->rules(), application_settings(*this).chosen_game(),
             rolls_in_place() ? RuleSet::original : RuleSet::srd, creator_->draft());
    String text;
    if (!shown_page.name.source.empty())
    {
        text += "[theme_title]" + i18n::render(shown_page.name) + "[/theme_title]\n" +
                i18n::render(shown_page.meaning) + "\n\n";
    }
    text += "[theme_title]" + i18n::render(shown_page.effects_title) + "[/theme_title]";
    for (const auto &fact : shown_page.effects)
    {
        text += "\n\n" + shown(fact);
    }
    return text;
}
