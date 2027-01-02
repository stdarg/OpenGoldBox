#ifndef OPENGOLD_CHARACTER_H
#define OPENGOLD_CHARACTER_H
#include "opengold/character_art.h"
#include "opengold/character_rules.h"
#include "opengold/inventory.h"
#include "opengold/rules.h"
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace opengold
{
struct SpellChoiceEdit
{
    unsigned level{};
    std::uint64_t rest_session{};
    rules::SpellChoices choices;
    bool operator==(const SpellChoiceEdit &) const = default;
};

struct TrainingChoiceEdit
{
    unsigned level{};
    std::uint64_t rest_session{};
    std::vector<std::string> selections;
    bool operator==(const TrainingChoiceEdit &) const = default;
};

// A skill or Expertise ("skill:stealth") learned at a training hall at a level.
struct HallTraining
{
    unsigned level{};
    std::string grant;
    bool operator==(const HallTraining &) const = default;
};

// A character's history of one kind. Copies share it until one of them changes
// it, because a long game copies the party, histories and all, at every rest.
// What is saved is the copying of characters that do not change: a Character
// changes a history through a second handle, so that a change that throws
// leaves the old one, and each change copies the whole of it.
template <class Entry> class SharedHistory
{
  public:
    SharedHistory() = default;

    explicit SharedHistory(std::vector<Entry> entries)
        : entries_(std::make_shared<std::vector<Entry>>(std::move(entries)))
    {
    }

    // Valid until this history is next changed or assigned. Do not keep it
    // across either.
    [[nodiscard]] const std::vector<Entry> &entries() const noexcept
    {
        static const std::vector<Entry> none;

        return entries_ ? *entries_ : none;
    }

    // The entries to change, copied first when another copy shares them. The
    // copy leaves room for one more, as most changes add one.
    [[nodiscard]] std::vector<Entry> &detach_for_change()
    {
        if (!entries_ || entries_.use_count() > 1)
        {
            auto copy = std::make_shared<std::vector<Entry>>();
            copy->reserve(entries().size() + 1);
            copy->insert(copy->end(), entries().begin(), entries().end());
            entries_ = std::move(copy);
        }

        return *entries_;
    }

  private:
    std::shared_ptr<std::vector<Entry>> entries_;
};

// A finished character owns its data. It does not borrow from the creator,
// rules module, art archives or Godot, and can be copied into a roster later.
class Character
{
  public:
    Character(const rules::CharacterRules &rules, rules::CharacterDraft creation,
              por::CharacterAppearance appearance);

    [[nodiscard]] const rules::CharacterDraft &creation_data() const noexcept
    {
        return creation_;
    }

    [[nodiscard]] const rules::CharacterSheet &sheet() const noexcept
    {
        return sheet_;
    }

    [[nodiscard]] const por::CharacterAppearance &appearance() const noexcept
    {
        return appearance_;
    }

    void appearance(por::CharacterAppearance value);
    // A new name, as a simulacrum takes: creation and the sheet both carry it,
    // so a saved character rebuilds the same.
    void rename(std::string name);
    // This character built on another creation draft, such as the species of
    // a body Reincarnate forms, with its level-ups, rest choices and hall
    // training made again. Throws when one of them no longer fits.
    [[nodiscard]] Character recreated(const rules::CharacterRules &creation,
                                      const rules::RulesModule &rules,
                                      rules::CharacterDraft draft) const;
    // Makes a level-1 character's saved history again: each level's rest
    // choices and hall training, then the next level-up. Throws on one that
    // does not fit.
    void replay(const rules::RulesModule &rules, std::span<const rules::AdvancementChoice> history,
                std::span<const SpellChoiceEdit> spell_edits,
                std::span<const TrainingChoiceEdit> training_edits,
                std::span<const HallTraining> hall_training);

    [[nodiscard]] const Inventory &inventory() const noexcept
    {
        return inventory_;
    }

    // The inventory changes only through these calls rather than through a
    // writable handle, so each change is visible at its call site (Effective
    // C++ Item 28).
    std::uint64_t add_item(NewItem item)
    {
        return inventory_.add(std::move(item));
    }

    void remove_item(std::uint64_t id, std::uint32_t quantity = 1)
    {
        inventory_.remove(id, quantity);
    }

    void replace_inventory(Inventory inventory)
    {
        inventory_ = std::move(inventory);
    }

    void apply_gear_hit_points(const rules::RulesModule &module, rules::VitalState *state,
                               std::span<const std::string> before,
                               std::span<const std::string> after)
    {
        module.apply_gear_hit_points(sheet_, state, before, after);
    }

    bool advance(const rules::AdvancementRules &rules, rules::VitalState &state);
    bool advance(const rules::AdvancementRules &rules, rules::VitalState &state,
                 const rules::AdvancementChoice &choice);
    // A Short Rest's choices (Memorize Spell) change less than a Long Rest's;
    // either replays as a Long Rest's, which allows more.
    void
    choose_spells(const rules::AdvancementRules &, const rules::SpellChoices &,
                  std::uint64_t rest_session,
                  rules::SpellChoiceContext context = rules::SpellChoiceContext::long_rest,
                  rules::ChoiceCompleteness completeness = rules::ChoiceCompleteness::complete);
    void replace_rest_training(const rules::RulesModule &, std::span<const std::string>,
                               std::uint64_t rest_session);
    void train_at_hall(const rules::AdvancementRules &, std::string grant);

    [[nodiscard]] const auto &hall_training() const noexcept
    {
        return hall_training_.entries();
    }

    [[nodiscard]] const auto &training_edits() const noexcept
    {
        return training_edits_.entries();
    }

    [[nodiscard]] const auto &spell_edits() const noexcept
    {
        return spell_edits_.entries();
    }

    [[nodiscard]] const auto &advancements() const noexcept
    {
        return advancements_.entries();
    }

  private:
    rules::CharacterDraft creation_;
    rules::CharacterSheet sheet_;
    por::CharacterAppearance appearance_;
    Inventory inventory_;
    SharedHistory<rules::AdvancementChoice> advancements_;
    SharedHistory<SpellChoiceEdit> spell_edits_;
    SharedHistory<TrainingChoiceEdit> training_edits_;
    SharedHistory<HallTraining> hall_training_;
};
} // namespace opengold
#endif
