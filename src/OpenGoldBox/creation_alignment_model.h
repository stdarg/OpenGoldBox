#ifndef OPENGOLDBOX_CREATION_ALIGNMENT_MODEL_H
#define OPENGOLDBOX_CREATION_ALIGNMENT_MODEL_H
#include "opengold/character_rules.h"
#include "opengold/gold_box_game.h"
#include "opengold/message.h"
#include <string>
#include <string_view>
#include <vector>

// The Alignment step of character creation: what the highlighted alignment
// means, and every way alignment affects play in the game and rules being
// played. Each effect is one this engine has; the comment on it in
// creation_alignment_model.cpp names the code that gives it. The class and
// deity limits are asked of the creation rules, not listed by hand. Every
// text is an untranslated message, so this builds and is tested without
// Godot; the creation view translates it. Not for Buck Rogers, which asks no
// alignment.
namespace presentation::creation_alignment
{
using opengold::rules::Message;

enum class RuleSet
{
    original,
    srd
};

// One sentence of the page. `listed` holds the choice labels its {list}
// names, which the view translates and joins.
struct Fact
{
    Message text;
    std::vector<std::string> listed;
};

struct Page
{
    // The highlighted alignment's name and meaning; empty sources when none
    // is highlighted.
    Message name, meaning;
    Message effects_title;
    std::vector<Fact> effects;
};

// The labels of the alignments the draft's race and class allow, whatever
// its deity, in the rules' order.
[[nodiscard]] std::vector<std::string> open_alignments(const opengold::rules::CharacterRules &rules,
                                                       const opengold::rules::CharacterDraft &draft);

// The labels of the classes open to the draft's race that may not take the
// alignment.
[[nodiscard]] std::vector<std::string>
classes_closed_to(const opengold::rules::CharacterRules &rules,
                  const opengold::rules::CharacterDraft &draft, std::string_view alignment);

// The labels of the deities a cleric of the draft's race and class may serve
// with the alignment; empty when the draft's class chooses no deity.
[[nodiscard]] std::vector<std::string>
deities_open_to(const opengold::rules::CharacterRules &rules,
                const opengold::rules::CharacterDraft &draft, std::string_view alignment);

// The page for the draft, whose alignment is the one highlighted.
[[nodiscard]] Page page(const opengold::rules::CharacterRules &rules, opengold::GoldBoxGame game,
                        RuleSet rule_set, const opengold::rules::CharacterDraft &draft);
} // namespace presentation::creation_alignment
#endif
