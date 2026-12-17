#include "opengold/character_creator.h"
#include "opengold/diagnostic_log.h"
#include "opengold/dice.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <numeric>
#include <stdexcept>

namespace opengold
{
using namespace rules;

namespace
{
// The pages of rules that roll in place, as the original's creation asks:
// race and gender (with the name), class, alignment, then the roll, kept or
// rolled again. They have no training or spell choices to make.
constexpr std::array pages_in_place{CreationStep::race,        CreationStep::character_class,
                                    CreationStep::alignment,   CreationStep::attributes,
                                    CreationStep::combat_icon, CreationStep::portrait,
                                    CreationStep::sheet};

bool all_scores_assigned(const CharacterDraft &draft)
{
    return draft.rolled && std::all_of(draft.assignment.begin(), draft.assignment.end(),
                                       [](auto n)
                                       {
                                           return n < 6;
                                       });
}

// A species choice's picks; none when the draft has not made it.
std::vector<std::string> selected_species(const CharacterDraft &draft, const std::string &group)
{
    const auto found = draft.training.find(group);
    return found == draft.training.end() ? std::vector<std::string>{} : found->second;
}
} // namespace

CharacterDraft reincarnation_draft(const Character &former, std::string_view species)
{
    auto draft = former.creation_data();
    const auto versatile = selected_species(draft, "species:human:versatile");
    if (draft.spells && !versatile.empty())
    {
        std::erase_if(draft.spells->learning,
                      [&](const auto &group)
                      {
                          return group.first.starts_with("feat:" + versatile.front() + ":");
                      });
    }
    std::erase_if(draft.training,
                  [](const auto &group)
                  {
                      return group.first.starts_with("species:");
                  });
    draft.race = species;
    std::vector<std::string> kept;
    const auto &grants = former.sheet().grants;
    for (const auto &grant : grants)
    {
        if (grant.source_id.starts_with("species:") && grant.id.starts_with("skill:") &&
            std::any_of(grants.begin(), grants.end(),
                        [&](const auto &other)
                        {
                            return other.id == "expertise:" + grant.id.substr(6);
                        }))
        {
            kept.push_back(grant.id.substr(6));
        }
    }
    if (!kept.empty())
    {
        draft.training["species:" + std::string(species) + ":kept"] = std::move(kept);
    }
    return draft;
}

CharacterCreator::CharacterCreator(std::shared_ptr<const CharacterRules> rules, std::uint64_t seed)
    : rules_(std::move(rules)), random_{seed}, gold_random_{~seed}
{
    if (!rules_)
    {
        throw std::runtime_error("Character creator requires a rules module");
    }
    restart();
}

CharacterCreator::CharacterCreator(std::shared_ptr<const CharacterRules> creation,
                                   const RulesModule &rules, const Character &former,
                                   std::string_view species)
    : rules_(std::move(creation)), former_(former), module_(&rules), random_{0}, gold_random_{0}
{
    if (!rules_)
    {
        throw std::runtime_error("Character creator requires a rules module");
    }
    for (const auto &grant : former.sheet().grants)
    {
        if (!grant.source_id.starts_with("species:"))
        {
            held_.insert(grant.id);
        }
    }
    draft_ = reincarnation_draft(former, species);
    appearance_ = former.appearance();
    fill_species(draft_, CharacterDraft{}, {});
}

std::vector<TrainingChoiceGroup> CharacterCreator::training_options() const
{
    auto groups = rules_->training_options(draft_);
    if (former_)
    {
        for (auto &group : groups)
        {
            if (group.id.starts_with("species:") && !group.id.ends_with(":kept"))
            {
                std::erase_if(group.options,
                              [&](const auto &option)
                              {
                                  return held_.contains("skill:" + option.id) ||
                                         held_.contains("cantrip:" + option.id) ||
                                         held_.contains("spell:" + option.id);
                              });
            }
        }
    }
    return groups;
}

TrainingChoiceGroup CharacterCreator::cantrip_options() const
{
    return former_ ? TrainingChoiceGroup{} : rules_->cantrip_options(draft_);
}

std::string CharacterCreator::initiate_group_prefix() const
{
    const auto versatile = selected_species(draft_, "species:human:versatile");
    return versatile.empty() || !versatile.front().starts_with("magic_initiate_")
               ? std::string{}
               : "feat:" + versatile.front() + ":";
}

SpellChoiceOptions CharacterCreator::spell_choice_options() const
{
    auto options = rules_->spell_choice_options(draft_);
    if (!former_)
    {
        return options;
    }
    SpellChoiceOptions initiate;
    const auto prefix = initiate_group_prefix();
    for (auto &group : options.learning)
    {
        if (!prefix.empty() && group.id.starts_with(prefix))
        {
            std::erase_if(group.options,
                          [&](const auto &option)
                          {
                              return held_.contains("spell:" + option.id) ||
                                     held_.contains("cantrip:" + option.id);
                          });
            group.count = std::min(group.count, static_cast<unsigned>(group.options.size()));
            initiate.learning.push_back(std::move(group));
        }
    }
    return initiate;
}

ReincarnationChoices CharacterCreator::reincarnation_choices() const
{
    if (!former_)
    {
        throw std::runtime_error("Not a reincarnation");
    }
    ReincarnationChoices choices;
    for (const auto &[group, picks] : draft_.training)
    {
        if (group.starts_with("species:") && !group.ends_with(":kept"))
        {
            choices.training[group] = picks;
        }
    }
    const auto prefix = initiate_group_prefix();
    if (draft_.spells && !prefix.empty())
    {
        for (const auto &[group, picks] : draft_.spells->learning)
        {
            if (group.starts_with(prefix))
            {
                choices.initiate_spells[group] = picks;
            }
        }
    }
    return choices;
}

void CharacterCreator::check_reincarnation() const
{
    try
    {
        (void)former_->recreated(*rules_, *module_, draft_);
    }
    catch (const std::exception &)
    {
        throw std::runtime_error(
            "These choices clash with what the character learned later. Choose others.");
    }
}

void CharacterCreator::restart()
{
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character");
    }
    draft_ = {};
    steps_ = {};
    unadjusted_data_.clear();
    stored_roll_.reset();
    set_aside_.clear();
    appearance_ = {};
    step_ = CreationStep::race;
    starting_gold_ = 0;
    starting_platinum_ = 0;
    for (auto field : {CreationField::race, CreationField::gender, CreationField::character_class,
                       CreationField::alignment, CreationField::background})
    {
        const auto options = rules_->choices(field);
        if (options.empty())
        {
            // The original rules have no backgrounds, the Buck Rogers games
            // no alignments.
            if (field == CreationField::background || field == CreationField::alignment)
            {
                continue;
            }
            throw std::runtime_error("Rules module has no character choices");
        }
        // The first the choices before it allow: a dwarf's first class.
        const auto allowed =
            std::ranges::find_if(options,
                                 [&](const auto &option)
                                 {
                                     return rules_->allows(draft_, field, option.id);
                                 });
        if (allowed == options.end())
        {
            throw std::runtime_error("Rules module allows no character choice");
        }
        select(field, allowed->id);
    }
}

std::vector<CreationStep> CharacterCreator::pages() const
{
    if (rolls_in_place())
    {
        return in_place_pages();
    }
    std::vector<CreationStep> result;
    for (auto step = CreationStep::race; step <= CreationStep::sheet;
         step = static_cast<CreationStep>(static_cast<unsigned>(step) + 1))
    {
        const bool kept_by_new_body =
            former_ && step >= CreationStep::alignment && step <= CreationStep::training;
        if (kept_by_new_body || (step == CreationStep::spell_choices && !has_spell_choices()))
        {
            continue;
        }
        result.push_back(step);
    }
    return result;
}

bool CharacterCreator::rolls_in_place() const
{
    return rules_->ability_generation() == AbilityGeneration::rolled_in_place;
}

void CharacterCreator::keep_allowed(CharacterDraft &candidate) const
{
    const auto keep = [&](CreationField field)
    {
        auto &chosen = field == CreationField::character_class ? candidate.character_class
                       : field == CreationField::background    ? candidate.background
                                                               : candidate.alignment;
        if (rules_->allows(candidate, field, chosen))
        {
            return false;
        }
        if (field == CreationField::background)
        {
            chosen.clear();
        }
        for (const auto &option : rules_->choices(field))
        {
            if (rules_->allows(candidate, field, option.id))
            {
                chosen = option.id;
                break;
            }
        }
        return true;
    };
    keep(CreationField::character_class);
    keep(CreationField::background);
    if (keep(CreationField::alignment))
    {
        // Dark Queen offers gods for the newly selected alignment.
        keep(CreationField::background);
    }
}

void CharacterCreator::require_editable() const
{
    if (step_ == CreationStep::sheet)
    {
        throw std::runtime_error("Return to editing before changing the character.");
    }
}

void CharacterCreator::fill_species(CharacterDraft &candidate, const CharacterDraft &before,
                                    std::string_view touched) const
{
    // A species choice that appears starts with its first options, shown on
    // the race page for the player to change: a new species's choices, or
    // Skilled when Versatile comes back to it. One the player made before it
    // went away comes back with their picks. A choice another field
    // took away (Versatile's feat, when the background gives that feat; a
    // Skilled skill the new background gives) is refilled the same way.
    // A filled choice can bring another (Versatile's Skilled, its skills).
    // What the player left, the choice they just changed among it, stays as
    // they left it, even emptied.
    // A refill skips what another choice took: the background taking a
    // Skilled skill must not refill it with one the class already picked.
    std::set<std::string, std::less<>> offered_before;
    for (const auto &group : rules_->training_options(before))
    {
        offered_before.insert(group.id);
    }
    const auto left_by_player = [&](const std::string &group)
    {
        return group == touched ||
               (offered_before.contains(group) &&
                selected_species(candidate, group) == selected_species(before, group));
    };
    const auto taken_elsewhere = [&](std::string_view group, std::string_view option)
    {
        return std::any_of(candidate.training.begin(), candidate.training.end(),
                           [&](const auto &entry)
                           {
                               return entry.first != group &&
                                      std::find(entry.second.begin(), entry.second.end(), option) !=
                                          entry.second.end();
                           });
    };
    const auto offered = [&]
    {
        auto groups = rules_->training_options(candidate);
        if (former_)
        {
            for (auto &group : groups)
            {
                if (!group.id.ends_with(":kept"))
                {
                    std::erase_if(group.options,
                                  [&](const auto &option)
                                  {
                                      return held_.contains("skill:" + option.id) ||
                                             held_.contains("cantrip:" + option.id) ||
                                             held_.contains("spell:" + option.id);
                                  });
                }
            }
        }
        return groups;
    };
    for (bool filled = true; filled;)
    {
        filled = false;
        for (const auto &group : offered())
        {
            if (!group.id.starts_with("species:") ||
                selected_species(candidate, group.id).size() >= group.count ||
                left_by_player(group.id))
            {
                continue;
            }
            std::vector<std::string> order;
            if (const auto earlier = set_aside_.find(group.id);
                earlier != set_aside_.end() && !offered_before.contains(group.id))
            {
                order = earlier->second;
            }
            for (const auto &option : group.options)
            {
                order.push_back(option.id);
            }
            auto &picks = candidate.training[group.id];
            for (const auto &id : order)
            {
                const bool listed = std::any_of(group.options.begin(), group.options.end(),
                                                [&](const auto &o)
                                                {
                                                    return o.id == id;
                                                });
                if (listed && picks.size() < group.count &&
                    std::find(picks.begin(), picks.end(), id) == picks.end() &&
                    !taken_elsewhere(group.id, id))
                {
                    picks.push_back(id);
                    filled = true;
                }
            }
            if (picks.empty())
            {
                candidate.training.erase(group.id);
            }
        }
    }
}

void CharacterCreator::set_aside_vanished(const CharacterDraft &candidate)
{
    std::set<std::string, std::less<>> offered;
    for (const auto &group : rules_->training_options(candidate))
    {
        offered.insert(group.id);
    }
    for (const auto &[group, picks] : draft_.training)
    {
        if (group.starts_with("species:") && !offered.contains(group))
        {
            set_aside_[group] = picks;
        }
    }
}

void CharacterCreator::select(CreationField field, std::string_view id)
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character");
    }
    const auto choices = rules_->choices(field);
    if (std::none_of(choices.begin(), choices.end(),
                     [&](const auto &c)
                     {
                         return c.id == id;
                     }))
    {
        throw std::runtime_error("Unknown character choice");
    }
    if (field == CreationField::character_class && step_ >= CreationStep::character_class &&
        !rules::class_eligible(*rules_, draft_, id))
    {
        throw std::runtime_error("This class requires " +
                                 rules_->class_requirements(id).description + ".");
    }
    if (!rules_->allows(draft_, field, id))
    {
        throw std::runtime_error("The character's other choices do not allow this one.");
    }
    auto candidate = draft_;
    switch (field)
    {
    case CreationField::race:
        candidate.race = id;
        break;
    case CreationField::gender:
        candidate.gender = id;
        break;
    case CreationField::character_class:
        candidate.character_class = id;
        break;
    case CreationField::alignment:
        candidate.alignment = id;
        break;
    case CreationField::background:
        candidate.background = id;
        candidate.adjustment = 0;
        break;
    }
    if (field == CreationField::character_class &&
        candidate.character_class != draft_.character_class)
    {
        candidate.spells.reset();
        const auto previous = rules_->training_options(draft_),
                   next = rules_->training_options(candidate);
        for (const auto &old : previous)
        {
            if (old.continuity_id.empty())
            {
                continue;
            }
            const auto values = candidate.training.find(old.id);
            const auto group = std::find_if(next.begin(), next.end(),
                                            [&](const auto &g)
                                            {
                                                return g.continuity_id == old.continuity_id;
                                            });
            if (values != candidate.training.end() && group != next.end() && group->id != old.id)
            {
                candidate.training[group->id] = std::move(values->second);
                candidate.training.erase(values);
            }
        }
    }
    keep_allowed(candidate);
    // The original's roll follows from the race and class (the age, the
    // limits, the Hit Dice and the gold), so another of either rolls again.
    if (rolls_in_place() && rules_->choices_require_reroll(draft_, candidate))
    {
        candidate.rules_data.clear();
        candidate.rolled = false;
        starting_gold_ = 0;
        starting_platinum_ = 0;
    }
    // A stored roll belongs to the choices it was rolled for.
    if (!candidate.rolled || candidate.race != draft_.race || candidate.gender != draft_.gender ||
        candidate.character_class != draft_.character_class)
    {
        stored_roll_.reset();
    }
    if (budget_ && (!candidate.rolled || candidate.background != draft_.background ||
                    candidate.adjustment != draft_.adjustment))
    {
        if (!candidate.rolled)
            unadjusted_data_.clear();
        candidate.rules_data = unadjusted_data_;
        steps_ = {};
    }
    if (!candidate.cantrips)
    {
        candidate.cantrips.emplace();
    }
    prune_training(candidate);
    fill_species(candidate, draft_, {});
    prune_spells(candidate);
    set_aside_vanished(candidate);
    draft_ = std::move(candidate);
}

void CharacterCreator::cantrip_choice(std::string_view option, bool selected)
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character's cantrips");
    }
    const auto group = rules_->cantrip_options(draft_);
    if (std::none_of(group.options.begin(), group.options.end(),
                     [&](const auto &o)
                     {
                         return o.id == option;
                     }))
    {
        throw std::runtime_error("Unknown cantrip choice");
    }
    auto candidate = draft_;
    if (!candidate.cantrips)
    {
        candidate.cantrips.emplace();
    }
    auto &choices = *candidate.cantrips;
    const auto found = std::find(choices.begin(), choices.end(), option);
    if (selected && found == choices.end())
    {
        if (choices.size() >= group.count)
        {
            throw std::runtime_error("Cantrip selection limit reached");
        }
        choices.emplace_back(option);
    }
    else if (!selected && found != choices.end())
    {
        choices.erase(found);
    }
    draft_ = std::move(candidate);
}

void CharacterCreator::spell_choice(ChoiceToggle toggle)
{
    const auto [group, option, selected] = toggle;
    require_editable();
    const auto options = spell_choice_options();
    auto next = draft_;
    if (!next.spells)
    {
        next.spells.emplace();
    }
    std::vector<std::string> *values{};
    unsigned count{};
    const std::vector<CreationChoice> *available{};
    if (group == "prepared")
    {
        if (!options.may_prepare)
        {
            throw std::runtime_error("Preparation is unavailable");
        }
        if (!next.spells->prepared)
        {
            next.spells->prepared.emplace();
        }
        values = &*next.spells->prepared;
        count = options.prepared_count;
        available = &options.preparation;
    }
    else
    {
        const auto found = std::find_if(options.learning.begin(), options.learning.end(),
                                        [&](const auto &g)
                                        {
                                            return g.id == group;
                                        });
        if (found == options.learning.end())
        {
            throw std::runtime_error("Unknown spell choice group");
        }
        values = &next.spells->learning[std::string(group)];
        count = found->count;
        available = &found->options;
    }
    if (std::none_of(available->begin(), available->end(),
                     [&](const auto &o)
                     {
                         return o.id == option;
                     }))
    {
        throw std::runtime_error("Unknown spell choice");
    }
    const auto found = std::find(values->begin(), values->end(), option);
    if (selected && found == values->end())
    {
        if (values->size() >= count)
        {
            throw std::runtime_error("Spell choice limit reached");
        }
        values->emplace_back(option);
    }
    else if (!selected && found != values->end())
    {
        values->erase(found);
    }
    // A group with nothing picked holds no entry: the group can go away (the
    // class's cantrips can take every one Magic Initiate offered), and the
    // rules refuse picks for a group they no longer offer.
    if (group != "prepared" && values->empty())
    {
        next.spells->learning.erase(std::string(group));
    }
    if (group != "prepared" && next.spells->prepared)
    {
        // A removed book entry cannot remain prepared in a draft.
        const auto before = *next.spells->prepared;
        next.spells->prepared->clear();
        const auto current = rules_->spell_choice_options(next);
        for (const auto &id : before)
        {
            if (std::any_of(current.preparation.begin(), current.preparation.end(),
                            [&](const auto &o)
                            {
                                return o.id == id;
                            }))
            {
                next.spells->prepared->push_back(id);
            }
        }
    }
    (void)rules_->evaluate(next, NameRequirement::optional);
    draft_ = std::move(next);
}

// The Spell Choices step appears for cantrips, spells to learn or spells to
// prepare; while reincarnating, for Versatile Magic Initiate's spells alone.
bool CharacterCreator::has_spell_choices() const
{
    if (!former_ && !rules_->cantrip_options(draft_).options.empty())
    {
        return true;
    }
    const auto options = spell_choice_options();
    return options.may_prepare || !options.learning.empty();
}

bool CharacterCreator::spell_choices_complete() const
{
    const auto options = spell_choice_options();
    if (!options.may_prepare && options.learning.empty())
    {
        return true;
    }
    if (!draft_.spells)
    {
        return false;
    }
    const auto cantrips = rules_->cantrip_options(draft_);
    if (!former_ &&
        (!draft_.cantrips ||
         draft_.cantrips->size() != std::min<std::size_t>(cantrips.count, cantrips.options.size())))
    {
        return false;
    }
    for (const auto &group : options.learning)
    {
        const auto found = draft_.spells->learning.find(group.id);
        if ((found == draft_.spells->learning.end() ? 0 : found->second.size()) !=
            std::min<std::size_t>(group.count, group.options.size()))
        {
            return false;
        }
    }
    return !options.may_prepare ||
           (draft_.spells->prepared &&
            draft_.spells->prepared->size() ==
                std::min<std::size_t>(options.prepared_count, options.preparation.size()));
}

void CharacterCreator::prune_training(CharacterDraft &candidate) const
{
    // Removing a parent selection can invalidate a dependent group. Query the
    // rules again until stable; this only removes choices, never invents them.
    for (;;)
    {
        const auto before = candidate.training;
        const auto groups = rules_->training_options(candidate);
        for (auto it = candidate.training.begin(); it != candidate.training.end();)
        {
            const auto group = std::find_if(groups.begin(), groups.end(),
                                            [&](const auto &g)
                                            {
                                                return g.id == it->first;
                                            });
            if (group == groups.end())
            {
                it = candidate.training.erase(it);
                continue;
            }
            auto &values = it->second;
            std::erase_if(values,
                          [&](const auto &value)
                          {
                              return std::none_of(group->options.begin(), group->options.end(),
                                                  [&](const auto &o)
                                                  {
                                                      return o.id == value;
                                                  });
                          });
            if (values.size() > group->count)
            {
                values.resize(group->count);
            }
            if (values.empty())
            {
                it = candidate.training.erase(it);
            }
            else
            {
                ++it;
            }
        }
        if (before == candidate.training)
        {
            return;
        }
    }
}

namespace
{
// Keeps the picks `offered` still lists, at most `count` of them.
void keep_offered(std::vector<std::string> &picks, const std::vector<CreationChoice> &offered,
                  std::size_t count)
{
    std::erase_if(picks,
                  [&](const auto &id)
                  {
                      return std::none_of(offered.begin(), offered.end(),
                                          [&](const auto &o)
                                          {
                                              return o.id == id;
                                          });
                  });
    if (picks.size() > count)
    {
        picks.resize(count);
    }
}
} // namespace

void CharacterCreator::prune_spells(CharacterDraft &candidate) const
{
    // A change elsewhere can take away what a spell pick came from: the
    // Versatile feat leaving Magic Initiate, another background or species,
    // or the Divine Order no longer giving the extra cantrip. Those picks go;
    // the rest stay. Each step leaves the draft valid for the next one's
    // rules query.
    if (!former_ && candidate.cantrips)
    {
        const auto cantrips = rules_->cantrip_options(candidate);
        keep_offered(*candidate.cantrips, cantrips.options, cantrips.count);
    }
    // The spell options come from the scores; while they are unassigned
    // (rolled again) the options are unknown, so the picks wait.
    if (!candidate.spells || !all_scores_assigned(candidate))
    {
        return;
    }
    auto unpicked = candidate;
    unpicked.spells = SpellChoices{};
    const auto offered = rules_->spell_choice_options(unpicked);
    for (auto entry = candidate.spells->learning.begin();
         entry != candidate.spells->learning.end();)
    {
        const auto group = std::find_if(offered.learning.begin(), offered.learning.end(),
                                        [&](const auto &g)
                                        {
                                            return g.id == entry->first;
                                        });
        if (group != offered.learning.end())
        {
            keep_offered(entry->second, group->options, group->count);
        }
        entry = group == offered.learning.end() || entry->second.empty()
                    ? candidate.spells->learning.erase(entry)
                    : std::next(entry);
    }
    if (candidate.spells->prepared)
    {
        const auto current = rules_->spell_choice_options(candidate);
        keep_offered(*candidate.spells->prepared, current.preparation, current.prepared_count);
    }
}

void CharacterCreator::training_choice(ChoiceToggle toggle)
{
    const auto [id, option, selected] = toggle;
    require_editable();
    auto candidate = draft_;
    const auto groups = training_options();
    const auto group = std::find_if(groups.begin(), groups.end(),
                                    [&](const auto &g)
                                    {
                                        return g.id == id;
                                    });
    if (former_ && (!id.starts_with("species:") || id.ends_with(":kept")))
    {
        throw std::runtime_error("A new body changes only the species' choices");
    }
    if (group == groups.end() || std::none_of(group->options.begin(), group->options.end(),
                                              [&](const auto &o)
                                              {
                                                  return o.id == option;
                                              }))
    {
        throw std::runtime_error("Unknown training choice");
    }
    auto &values = candidate.training[std::string(id)];
    const auto found = std::find(values.begin(), values.end(), option);
    if (selected && group->control == TrainingChoiceControl::single_selection)
    {
        if (group->count != 1)
        {
            throw std::runtime_error("Invalid single-selection training group");
        }
        values = {std::string(option)};
    }
    else if (selected && found == values.end())
    {
        if (values.size() >= group->count)
        {
            throw std::runtime_error("Training selection limit reached");
        }
        values.emplace_back(option);
    }
    else if (!selected && found != values.end())
    {
        values.erase(found);
    }
    prune_training(candidate);
    fill_species(candidate, draft_, id);
    prune_spells(candidate);
    set_aside_vanished(candidate);
    draft_ = std::move(candidate);
}

bool CharacterCreator::species_complete() const
{
    for (const auto &group : training_options())
    {
        if (!group.id.starts_with("species:"))
        {
            continue;
        }
        const auto found = draft_.training.find(group.id);
        if (group.count && (found == draft_.training.end() || found->second.size() != group.count))
        {
            return false;
        }
    }
    return true;
}

bool CharacterCreator::has_species_choices() const
{
    const auto groups = training_options();
    return std::any_of(groups.begin(), groups.end(),
                       [](const auto &group)
                       {
                           return group.id.starts_with("species:");
                       });
}

bool CharacterCreator::training_complete() const
{
    for (const auto &group : training_options())
    {
        // A species' choices are made on the race page (species_complete).
        if (group.id.starts_with("species:"))
        {
            continue;
        }
        const auto found = draft_.training.find(group.id);
        if (group.count && (found == draft_.training.end() || found->second.size() != group.count))
        {
            return false;
        }
    }
    return true;
}

void CharacterCreator::target_class(std::string_view id, bool selected)
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character");
    }
    (void)rules_->class_requirements(id);
    const auto found = std::find(draft_.target_classes.begin(), draft_.target_classes.end(), id);
    if (selected && found == draft_.target_classes.end())
    {
        draft_.target_classes.emplace_back(id);
    }
    else if (!selected && found != draft_.target_classes.end())
    {
        draft_.target_classes.erase(found);
    }
}

void CharacterCreator::select_adjustment(unsigned index)
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character");
    }
    if (index >= rules_->adjustments(draft_.background).size())
    {
        throw std::runtime_error("Invalid score adjustment");
    }
    if (draft_.adjustment != index)
        reset_points();
    draft_.adjustment = index;
}

void CharacterCreator::enable_attribute_points(Difficulty difficulty)
{
    if (former_ || draft_.rolled)
        throw std::logic_error("Choose the difficulty before rolling");
    switch (difficulty)
    {
    case Difficulty::easy:
        budget_ = 6;
        break;
    case Difficulty::normal:
        budget_ = 3;
        break;
    case Difficulty::hard:
        budget_ = 0;
        break;
    case Difficulty::nightmare:
        budget_ = -3;
        break;
    case Difficulty::infernal:
        budget_ = -6;
        break;
    }
}

int CharacterCreator::points_left_after(const AbilityArray<int> &steps) const
{
    const auto costs = rules_->point_costs(unadjusted_roll(), steps);
    return point_budget() - std::accumulate(costs.begin(), costs.end(), 0);
}

int CharacterCreator::points_left() const
{
    return points_left_after(steps_);
}

int CharacterCreator::points_on(Ability ability) const
{
    return rules_->point_costs(unadjusted_roll(), steps_)[ability];
}

int CharacterCreator::step_cost(Ability ability, ModifyStep step) const
{
    auto next = steps_;
    next[ability] += step == ModifyStep::raise ? 1 : -1;
    const auto roll = unadjusted_roll();
    if (!budget_ || !scores_assigned() || !rules_->allocate_points(roll, next))
        return 0;
    return std::abs(rules_->point_costs(roll, next)[ability] -
                    rules_->point_costs(roll, steps_)[ability]);
}

void CharacterCreator::reset_points()
{
    if (budget_)
    {
        steps_ = {};
        draft_.rules_data = unadjusted_data_;
    }
}

CharacterDraft CharacterCreator::unadjusted_roll() const
{
    auto roll = draft_;
    if (budget_)
        roll.rules_data = unadjusted_data_;
    return roll;
}

std::optional<CharacterDraft> CharacterCreator::preview_point(Ability ability,
                                                              ModifyStep step) const
{
    if (!budget_ || step_ != CreationStep::attributes || !scores_assigned() ||
        ability_index(ability) >= steps_.size())
        return std::nullopt;
    const bool up = step == ModifyStep::raise;
    auto next = steps_;
    next[ability] += up ? 1 : -1;
    // A deduction budget only lowers scores, and no further than it asks;
    // raising one there undoes its own deduction and never lifts it above the
    // roll. Elsewhere a raise needs every point it costs.
    const bool allowed = up ? (*budget_ < 0 ? steps_[ability] < 0 : points_left_after(next) >= 0)
                            : (*budget_ >= 0 || points_left_after(next) <= 0);
    if (!allowed)
        return std::nullopt;
    return rules_->allocate_points(unadjusted_roll(), next);
}

void CharacterCreator::adjust_point(Ability ability, ModifyStep step)
{
    require_editable();
    auto updated = preview_point(ability, step);
    if (!updated)
        throw std::invalid_argument("Unavailable attribute adjustment");
    steps_[ability] += step == ModifyStep::raise ? 1 : -1;
    draft_ = std::move(*updated);
}

void CharacterCreator::store_roll()
{
    if (!rolls_in_place() || !draft_.rolled)
        throw std::logic_error("Roll the character before storing its roll");
    stored_roll_ = StoredRoll{draft_.rules_data, unadjusted_data_, steps_, starting_gold_,
                              starting_platinum_};
}

void CharacterCreator::restore_roll()
{
    require_editable();
    if (!stored_roll_)
        throw std::logic_error("No roll is stored");
    draft_.rules_data = stored_roll_->rules_data;
    unadjusted_data_ = stored_roll_->unadjusted_data;
    steps_ = stored_roll_->steps;
    starting_gold_ = stored_roll_->starting_gold;
    starting_platinum_ = stored_roll_->starting_platinum;
}

bool CharacterCreator::allocation_complete() const
{
    if (!scores_assigned())
        return false;
    // Unspent points are forfeit. A deduction may be left only when no
    // score can go any lower.
    if (!budget_ || points_left() >= 0)
        return true;
    return std::none_of(all_abilities.begin(), all_abilities.end(),
                        [&](Ability a)
                        {
                            return preview_point(a, ModifyStep::lower).has_value();
                        });
}

void CharacterCreator::roll()
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character's scores");
    }
    steps_ = {};
    unadjusted_data_.clear();
    reset_points();
    const RollPurpose purpose("ability scores and starting gold");
    if (rolls_in_place())
    {
        rules_->roll_in_place(draft_, random_);
        if (budget_)
            unadjusted_data_ = draft_.rules_data;
        const auto rolled = rules_->evaluate(draft_, rules::NameRequirement::optional);
        starting_gold_ = rolled.original ? static_cast<std::uint16_t>(rolled.original->gold) : 0;
        starting_platinum_ =
            rolled.original ? static_cast<std::uint16_t>(rolled.original->platinum) : 0;
        return;
    }
    draft_.rolls = rules_->roll(random_);
    draft_.rolled = true;
    draft_.assignment = {6, 6, 6, 6, 6, 6}; // Every rolled result starts unassigned.
    starting_gold_ = 0;
    for (int die = 0; die < 3; ++die)
    {
        starting_gold_ += static_cast<std::uint16_t>(roll_die(gold_random_, 6) * 10);
    }
}

void CharacterCreator::modify(const rules::CharacterDraft &modified)
{
    require_editable();
    if (!rules_->modify_while_made())
    {
        throw std::logic_error("These rules offer Modify on the party screen only");
    }
    if (!rolls_in_place() || !draft_.rolled)
    {
        throw std::runtime_error("Roll the character first.");
    }
    const auto experience = rules_->evaluate(draft_, rules::NameRequirement::optional).original;
    if (!experience || !rules_->modifiable(draft_, static_cast<unsigned>(experience->experience)))
    {
        throw std::runtime_error("This character cannot be modified");
    }
    if (modified.race != draft_.race || modified.gender != draft_.gender ||
        modified.character_class != draft_.character_class ||
        modified.alignment != draft_.alignment)
    {
        throw std::invalid_argument("Modify changes only the scores and Hit Points");
    }
    draft_.rules_data = modified.rules_data;
}

void CharacterCreator::change_record(std::string rules_data)
{
    require_editable();
    if (!rolls_in_place() || !draft_.rolled || !rules_->in_place_pages(draft_).skills)
    {
        throw std::logic_error("These rules keep no record for creation's pages to change");
    }
    auto candidate = draft_;
    candidate.rules_data = std::move(rules_data);
    (void)rules_->evaluate(candidate, rules::NameRequirement::optional);
    draft_ = std::move(candidate);
}

bool CharacterCreator::scores_assigned() const
{
    return rolls_in_place() ? draft_.rolled : all_scores_assigned(draft_);
}

void CharacterCreator::assign_roll(unsigned roll, rules::Ability ability)
{
    require_editable();
    // The game converts a box index from the UI, so an ability can still be out of range.
    if (rolls_in_place() || !draft_.rolled || roll >= 6 || rules::ability_index(ability) >= 6)
    {
        throw std::runtime_error("Invalid roll assignment");
    }
    if (draft_.assignment[ability] != roll)
        reset_points();
    const auto source = std::find(draft_.assignment.begin(), draft_.assignment.end(), roll);
    if (source != draft_.assignment.end())
    {
        std::swap(*source, draft_.assignment[ability]);
    }
    else
    {
        draft_.assignment[ability] = roll; // A displaced result returns to the unassigned rolls.
    }
}

void CharacterCreator::swap_scores(rules::Ability first, rules::Ability second)
{
    require_editable();
    // As in assign_roll, an ability converted from a UI index may be out of range.
    if (rolls_in_place() || !draft_.rolled || rules::ability_index(first) >= 6 ||
        rules::ability_index(second) >= 6)
    {
        throw std::runtime_error("Invalid score swap");
    }
    if (first != second)
        reset_points();
    std::swap(draft_.assignment[first], draft_.assignment[second]);
}

void CharacterCreator::name(std::string text)
{
    require_editable();
    if (former_)
    {
        throw std::runtime_error("A new body keeps the character's name");
    }
    const auto first = text.find_first_not_of(" \t\r\n"), last = text.find_last_not_of(" \t\r\n");
    draft_ = rules_->renamed(
        draft_, first == std::string::npos ? "" : text.substr(first, last - first + 1));
}

void CharacterCreator::appearance(por::CharacterAppearance value)
{
    por::validate_character_appearance(value);
    appearance_ = std::move(value);
}

CharacterSheet CharacterCreator::sheet() const
{
    // The name is entered on the first page, so only that page may lack one.
    return rules_->evaluate(draft_, step_ == CreationStep::race ? rules::NameRequirement::optional
                                                                : rules::NameRequirement::required);
}

Character CharacterCreator::create_character() const
{
    if (step_ != CreationStep::sheet)
    {
        throw std::runtime_error("Finish character creation before exporting the character");
    }
    if (former_)
    {
        check_reincarnation();
        auto body = former_->recreated(*rules_, *module_, draft_);
        body.appearance(appearance_);
        return body;
    }
    if (!training_complete())
    {
        throw std::runtime_error("Complete the required training choices.");
    }
    if (!rules::class_eligible(*rules_, draft_, draft_.character_class))
    {
        throw std::runtime_error("Starting class prerequisites are not met.");
    }
    return Character(*rules_, draft_, appearance_);
}

void CharacterCreator::next()
{
    if (budget_ && step_ == CreationStep::attributes && !allocation_complete())
        throw std::runtime_error("Complete the attribute adjustments.");
    if (step_ == CreationStep::sheet)
    {
        return;
    }
    // Reincarnate's pages: the species, any Magic Initiate spells, the combat
    // icon, the portrait, the sheet.
    if (former_)
    {
        if (step_ == CreationStep::race && !species_complete())
        {
            throw std::runtime_error("Make the species' choices.");
        }
        if (step_ == CreationStep::spell_choices && !spell_choices_complete())
        {
            throw std::runtime_error("Complete available spell choices.");
        }
        if (step_ == CreationStep::race && has_spell_choices())
        {
            if (!draft_.spells)
            {
                draft_.spells = SpellChoices{};
            }
            step_ = CreationStep::spell_choices;
            return;
        }
        if (step_ == CreationStep::race || step_ == CreationStep::spell_choices)
        {
            check_reincarnation();
            step_ = CreationStep::combat_icon;
            return;
        }
        step_ = static_cast<CreationStep>(static_cast<unsigned>(step_) + 1);
        return;
    }
    if (rolls_in_place())
    {
        next_in_place();
        return;
    }
    if (step_ >= CreationStep::spell_choices && !spell_choices_complete())
    {
        throw std::runtime_error("Complete available spell choices.");
    }
    if (step_ >= CreationStep::training && !training_complete())
    {
        throw std::runtime_error("Complete the required training choices.");
    }
    // The name is entered on the first page; the rules check it fully once
    // the scores they also need are rolled.
    if (draft_.name.empty())
    {
        throw std::runtime_error("Enter a name for your character.");
    }
    if (step_ >= CreationStep::attributes)
    {
        (void)rules_->evaluate(draft_, rules::NameRequirement::required);
    }
    if (step_ >= CreationStep::character_class &&
        !rules::class_eligible(*rules_, draft_, draft_.character_class))
    {
        throw std::runtime_error("Choose a qualified starting class. Requires " +
                                 rules_->class_requirements(draft_.character_class).description +
                                 ".");
    }
    step_ = static_cast<CreationStep>(static_cast<unsigned>(step_) + 1);
    if (step_ == CreationStep::spell_choices && !has_spell_choices())
    {
        step_ = CreationStep::combat_icon;
    }
    if (step_ == CreationStep::spell_choices && !draft_.spells)
    {
        draft_.spells = SpellChoices{};
    }
}

void CharacterCreator::back()
{
    if (former_ && (step_ == CreationStep::combat_icon || step_ == CreationStep::spell_choices))
    {
        step_ = step_ == CreationStep::combat_icon && has_spell_choices()
                    ? CreationStep::spell_choices
                    : CreationStep::race;
        return;
    }
    if (rolls_in_place())
    {
        back_in_place();
        return;
    }
    if (step_ != CreationStep::race)
    {
        step_ = static_cast<CreationStep>(static_cast<unsigned>(step_) - 1);
    }
    if (step_ == CreationStep::spell_choices && !has_spell_choices())
    {
        step_ = CreationStep::training;
    }
}

std::vector<CreationStep> CharacterCreator::in_place_pages() const
{
    std::vector<CreationStep> pages(pages_in_place.begin(), pages_in_place.end());
    const auto asked = rules_->in_place_pages(draft_);
    if (!asked.alignment)
    {
        std::erase(pages, CreationStep::alignment);
    }
    if (!asked.portrait)
    {
        std::erase(pages, CreationStep::portrait);
    }
    // After the roll, as the Buck Rogers games ask them: a Warrior's
    // specializations, then the skills.
    const auto after_roll = [&]
    {
        return std::ranges::find(pages, CreationStep::attributes) + 1;
    };
    if (asked.skills)
    {
        pages.insert(after_roll(), CreationStep::skills);
    }
    if (asked.specializations > 0)
    {
        pages.insert(after_roll(), CreationStep::specialization);
    }
    // A rolled character's choices (Treasures' magic-user's spells) follow
    // the roll.
    if (!training_options().empty())
    {
        pages.insert(after_roll(), CreationStep::training);
    }
    return pages;
}

void CharacterCreator::next_in_place()
{
    if (draft_.name.empty())
    {
        throw std::runtime_error("Enter a name for your character.");
    }
    const auto pages = in_place_pages();
    const auto page = std::ranges::find(pages, step_);
    // From the roll on, the character must be rolled and whole.
    if (page >= std::ranges::find(pages, CreationStep::attributes))
    {
        if (!draft_.rolled)
        {
            throw std::runtime_error("Roll the character first.");
        }
        (void)rules_->evaluate(draft_, rules::NameRequirement::required);
    }
    if (step_ == CreationStep::training && !training_complete())
    {
        throw std::runtime_error("Complete available spell choices.");
    }
    if (const auto asked = rules_->in_place_pages(draft_);
        step_ == CreationStep::specialization &&
        asked.chosen_specializations < asked.specializations)
    {
        throw std::runtime_error("Choose the weapon specializations.");
    }
    step_ = *std::next(page);
}

void CharacterCreator::back_in_place()
{
    const auto pages = in_place_pages();
    const auto page = std::ranges::find(pages, step_);
    if (page != pages.begin())
    {
        step_ = *std::prev(page);
    }
}
} // namespace opengold
