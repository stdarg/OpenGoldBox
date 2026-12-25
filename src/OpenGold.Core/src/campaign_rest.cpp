#include "opengold/campaign_party.h"
#include "opengold/diagnostic_log.h"
#include "opengold/dice.h"
#include <algorithm>
#include <limits>

namespace opengold
{
namespace
{
constexpr std::uint64_t day_minutes = 24 * 60;
// Native health fits in a word, the most points a healing rest can need.
constexpr unsigned healing_rest_days = std::numeric_limits<std::uint16_t>::max();

rules::RestPolicy policy(const rules::RestRules &rules, RestKind kind)
{
    switch (kind)
    {
    case RestKind::short_rest:
        return rules.short_rest_policy();
    case RestKind::long_rest:
        return rules.long_rest_policy();
    }
    throw std::runtime_error("Invalid rest kind");
}
} // namespace

std::vector<MemberRestInfo> CampaignParty::rest_info(RestKind kind) const
{
    const auto timing = policy(*rules_, kind);
    std::vector<MemberRestInfo> result;
    for (auto id : state_.slots)
    {
        if (id)
        {
            const auto &m = member(id);
            MemberRestInfo info{id, rules_->recovery_info(m.character.sheet(), m.vitals)};
            if (kind == RestKind::long_rest && m.last_rest_minutes)
            {
                const auto elapsed = state_.time_minutes - *m.last_rest_minutes;
                if (elapsed <= timing.wait_after_rest_minutes)
                {
                    const auto needed =
                        static_cast<std::uint64_t>(timing.wait_after_rest_minutes - elapsed) *
                            60000 +
                        m.last_rest_subminute_milliseconds;
                    if (needed > state_.subminute_milliseconds)
                    {
                        info.wait_milliseconds = needed - state_.subminute_milliseconds;
                    }
                }
            }
            if (combat_)
            {
                info.denial = RestDenial::combat;
            }
            else if (state_.short_rest || state_.spell_rest || state_.training_rest)
            {
                info.denial = RestDenial::spending;
            }
            else if (!info.recovery.can_rest)
            {
                info.denial = RestDenial::vitality;
            }
            else if (info.wait_milliseconds)
            {
                info.denial = RestDenial::cooldown;
            }
            result.push_back(std::move(info));
        }
    }
    return result;
}

bool CampaignParty::rest()
{
    return rest(RestKind::long_rest).has_value();
}

namespace
{
// A Wand of Secrets regains 1d3 charges, up to 3 (SECRET-1).
void recharge_wands(PartyMember &member, RandomState &random)
{
    std::vector<std::uint64_t> wands;
    for (const auto &item : member.character.inventory().items())
    {
        if (item.definition_id == "wand_of_secrets")
        {
            wands.push_back(item.id);
        }
    }
    for (const auto wand : wands)
    {
        const auto charges = wand_charges(member, wand);
        if (charges < 3)
        {
            const RollPurpose purpose("a wand's charges after a long rest");
            set_wand_charges(member, wand,
                             std::min(3U, charges + static_cast<unsigned>(roll_die(random, 3))));
        }
    }
}

RestTicket new_ticket(PartyState &state)
{
    if (state.next_rest_session == std::numeric_limits<std::uint64_t>::max())
    {
        throw std::runtime_error("Rest identity exhausted");
    }
    return {state.next_rest_session++, 1};
}
} // namespace

std::optional<RestResult> CampaignParty::rest(RestKind kind)
{
    return rest_for(kind, std::nullopt);
}

std::optional<RestResult> CampaignParty::rest(std::chrono::minutes length, bool automatic_healing)
{
    if (!rules_->rests_any_length())
    {
        throw std::runtime_error("These rules rest only a short or a long rest");
    }
    // The original's rest menu keeps 99 days at most (gametime.pas,
    // ValidateRestTime) and counts in five-minute steps.
    constexpr std::chrono::minutes step{5}, longest{99 * 24 * 60 + 23 * 60 + 55};
    const auto limit =
        automatic_healing ? std::chrono::minutes{healing_rest_days * day_minutes} : longest;
    if (length < step || length > limit)
    {
        throw std::runtime_error("A rest lasts from 5 minutes to 99 days, 23 hours and 55 minutes");
    }
    return rest_for(RestKind::long_rest, length);
}

std::chrono::minutes CampaignParty::preparation(const PartyMember &member,
                                                const rules::SpellChoices &choices) const
{
    std::vector<unsigned> levels;
    for (const auto &[item, marked] : pending_scribing(member))
    {
        levels.push_back(marked.level);
    }
    const auto memorizing =
        rules_->memorizing_levels(member.character.sheet(), member.vitals, choices);
    levels.insert(levels.end(), memorizing.begin(), memorizing.end());
    return rules_->preparation_time(levels);
}

std::chrono::minutes CampaignParty::proposed_rest() const
{
    std::chrono::minutes longest{};
    for (const auto id : state_.slots)
    {
        if (id && !member(id).vitals.dead)
        {
            const auto &sheet = member(id).character.sheet();
            longest = std::max(longest, preparation(member(id), {{}, sheet.prepared_spells}));
        }
    }
    return longest.count() > 0 ? longest : std::chrono::minutes{day_minutes};
}

std::chrono::minutes CampaignParty::proposed_healing_rest() const
{
    unsigned longest = 0;
    for (const auto &info : rest_info(RestKind::long_rest))
    {
        if (info.denial != RestDenial::none)
        {
            continue;
        }
        const auto &m = member(info.id);
        const auto &sheet = m.character.sheet();
        const int maximum = rules_->hit_point_maximum(sheet, m.vitals);
        if (m.vitals.hit_points >= maximum)
        {
            continue;
        }
        const auto after = [&](unsigned days)
        {
            auto projected = m.vitals;
            rules_->recover_days(projected, sheet, days);
            return projected.hit_points;
        };
        const int limit = after(healing_rest_days);
        if (limit <= m.vitals.hit_points)
        {
            continue;
        }
        unsigned first = 1, last = healing_rest_days;
        while (first < last)
        {
            const unsigned middle = first + (last - first) / 2;
            if (after(middle) >= maximum)
            {
                last = middle;
            }
            else
            {
                first = middle + 1;
            }
        }
        longest = std::max(longest, first);
    }
    return std::chrono::minutes{longest * day_minutes};
}

unsigned CampaignParty::cast_inn_healing_spells()
{
    unsigned spells = 0;
    for (const auto &info : rest_info(RestKind::long_rest))
    {
        if (info.denial != RestDenial::none)
        {
            continue;
        }
        const auto caster = info.id;
        for (;;)
        {
            const auto missing_hp = [this](MemberId id)
            {
                if (!id)
                {
                    return 0;
                }
                const auto &patient = member(id);
                const auto &sheet = patient.character.sheet();
                return patient.vitals.dead ? 0
                                           : rules_->hit_point_maximum(sheet, patient.vitals) -
                                                 patient.vitals.hit_points;
            };
            const auto patient = *std::ranges::max_element(state_.slots, {}, missing_hp);
            if (missing_hp(patient) <= 0)
            {
                return spells;
            }
            bool cast = false;
            for (const auto &action : camp_actions(caster))
            {
                if (!action.healing_spell)
                {
                    continue;
                }
                try
                {
                    if (use_camp_action(caster, patient, action.id).worked)
                    {
                        ++spells;
                        cast = true;
                        break;
                    }
                }
                catch (const std::runtime_error &)
                {
                    // The eligible targets depend on the spell. For example,
                    // Prayer of Healing cannot affect those just healed by it.
                }
            }
            if (!cast)
            {
                break;
            }
        }
    }
    return spells;
}

InnRestResult CampaignParty::prepare_inn_rest(const InnRestRequest &request, unsigned minute_of_day)
{
    editable();
    using namespace std::chrono;
    if (state_.short_rest || state_.spell_rest || state_.training_rest)
    {
        throw std::runtime_error("Finish the other rest first.");
    }
    if ((!request.until_healed &&
         (request.duration < minutes{5} || request.duration > hours{24 * 100})) ||
        minute_of_day >= day_minutes || request.wake_minute.value_or(0) >= day_minutes)
    {
        throw std::runtime_error("Choose a valid rest duration and wake time.");
    }
    const auto starting = state_.time_minutes;
    const bool flexible = rules_->rests_any_length();
    if (request.until_healed && !flexible)
    {
        // A fixed stay retains the rules' ordinary cooldown. A full-heal
        // stay may wait for a wounded member's next eligible Long Rest.
        std::uint64_t wait = 0;
        for (const auto &info : rest_info(RestKind::long_rest))
        {
            const auto &resting = member(info.id);
            if (info.denial == RestDenial::cooldown &&
                resting.vitals.hit_points <
                    rules_->hit_point_maximum(resting.character.sheet(), resting.vitals))
            {
                wait = std::max(wait, info.wait_milliseconds);
            }
        }
        advance_time(ceil<minutes>(milliseconds{wait}));
    }
    const auto casts = request.use_healing_spells ? cast_inn_healing_spells() : 0U;
    auto duration = request.until_healed
                        ? (flexible ? proposed_healing_rest()
                                    : minutes{rules_->long_rest_policy().duration_minutes})
                        : request.duration;
    if (flexible)
    {
        // A stay includes the time needed to relearn the current selection.
        for (const auto &info : rest_info(RestKind::long_rest))
        {
            if (info.denial == RestDenial::none)
            {
                const auto &resting = member(info.id);
                duration =
                    std::max(duration,
                             preparation(resting, {{}, resting.character.sheet().prepared_spells}));
            }
        }
    }
    duration = std::max(duration, minutes{5});
    duration += minutes{state_.time_minutes - starting};
    if (request.wake_minute)
    {
        // Find the first requested clock time at or after the planned finish.
        const auto finish = (minute_of_day + duration.count()) % day_minutes;
        duration += minutes{(*request.wake_minute + day_minutes - finish) % day_minutes};
    }
    return {.duration = duration, .healing_spells = casts};
}

InnRestResult CampaignParty::preview_inn_rest(const InnRestRequest &request, unsigned minute_of_day)
{
    auto before = state_;
    try
    {
        const auto plan = prepare_inn_rest(request, minute_of_day);
        state_ = std::move(before);
        return plan;
    }
    catch (...)
    {
        state_ = std::move(before);
        throw;
    }
}

InnRestResult CampaignParty::rest_at_inn(const InnRestRequest &request, unsigned minute_of_day)
{
    auto before = state_;
    const auto previous_rest = last_rest_minutes_;
    try
    {
        auto result = prepare_inn_rest(request, minute_of_day);
        const auto elapsed = std::chrono::minutes{state_.time_minutes - before.time_minutes};
        const auto remaining = result.duration - elapsed;
        result.recovered = rest_for(RestKind::long_rest, remaining).has_value();
        if (!result.recovered)
        {
            advance_time(remaining);
        }
        while (state_.spell_rest)
        {
            const auto id = state_.spell_rest->members.front();
            const auto prepared = member(id).character.sheet().prepared_spells;
            choose_spells(id, {{}, prepared});
        }
        while (state_.training_rest)
        {
            keep_rest_training(state_.training_rest->ticket, state_.training_rest->members.front());
        }
        result.injured = std::ranges::any_of(
            state_.slots,
            [this](MemberId id)
            {
                if (!id)
                {
                    return false;
                }
                const auto &m = member(id);
                return !m.vitals.dead && m.vitals.hit_points < rules_->hit_point_maximum(
                                                                   m.character.sheet(), m.vitals);
            });
        result.duration = std::chrono::minutes{state_.time_minutes - before.time_minutes};
        return result;
    }
    catch (...)
    {
        state_ = std::move(before);
        last_rest_minutes_ = previous_rest;
        throw;
    }
}

std::optional<RestResult> CampaignParty::rest_for(RestKind kind,
                                                  std::optional<std::chrono::minutes> length)
{
    editable();
    std::vector<MemberId> members;
    for (const auto &info : rest_info(kind))
    {
        if (info.denial == RestDenial::none)
        {
            members.push_back(info.id);
        }
    }
    if (members.empty())
    {
        return std::nullopt;
    }
    const auto minutes =
        length ? static_cast<unsigned>(length->count()) : policy(*rules_, kind).duration_minutes;
    auto next = state_;
    // Eligibility was captured before the rest's time passed, so a member who
    // recovers from zero HP meanwhile gains no rest benefits.
    if (kind == RestKind::long_rest && rules_->rests_any_length())
    {
        elapse_rest(next, members, 0, minutes);
    }
    else
    {
        elapse(next, std::chrono::minutes{minutes});
    }
    RestResult result{kind, minutes, {}};
    if (kind == RestKind::short_rest)
    {
        short_rest_benefits(next, members);
        if (next.short_rest)
        {
            result.spending = next.short_rest->ticket;
            result.members = next.short_rest->members;
        }
    }
    else
    {
        result.members =
            long_rest_benefits(next, members, new_ticket(next), result.duration_minutes);
    }
    state_ = std::move(next);
    return result;
}

void CampaignParty::interrupt_rest_at(std::chrono::minutes since_start)
{
    if (!rules_->rests_any_length() || !state_.spell_rest || since_start.count() <= 0 ||
        static_cast<std::uint64_t>(since_start.count()) < state_.spell_rest->rested_minutes)
    {
        throw std::runtime_error("No rest waits for its spells to be interrupted then");
    }
    auto &rest = *state_.spell_rest;
    rest.interrupted_minutes = static_cast<std::uint64_t>(since_start.count());
    // Interrupted as its own time ends, the rest goes on no more: one whose
    // first spell, scribed or memorized, was not done by then gets none.
    // Interrupted later, the rest reaches it only if a member's choice keeps
    // it going.
    if (rest.interrupted_minutes != rest.rested_minutes)
    {
        return;
    }
    std::erase_if(rest.members,
                  [&](MemberId id)
                  {
                      std::vector<unsigned> levels;
                      for (const auto &[item, marked] : pending_scribing(member(id)))
                      {
                          levels.push_back(marked.level);
                      }
                      levels.push_back(1);
                      return rules_->preparation_finishes(levels).front() > since_start;
                  });
    if (rest.members.empty())
    {
        last_rest_minutes_ = state_.spell_rest->rested_minutes;
        state_.spell_rest.reset();
    }
}

std::chrono::minutes CampaignParty::longest_rest_to_memorize() const
{
    if (!state_.spell_rest)
    {
        return {};
    }
    std::chrono::minutes longest{state_.spell_rest->rested_minutes};
    for (const auto id : state_.spell_rest->members)
    {
        const auto &resting = member(id);
        std::vector<unsigned> levels;
        for (const auto &[item, marked] : pending_scribing(resting))
        {
            levels.push_back(marked.level);
        }
        if (const auto &numbers = resting.character.sheet().original)
        {
            for (const auto &slots :
                 {numbers->cleric_slots, numbers->druid_slots, numbers->magic_user_slots})
            {
                for (std::size_t level = 0; level < slots.size(); ++level)
                {
                    levels.insert(levels.end(), static_cast<std::size_t>(std::max(slots[level], 0)),
                                  static_cast<unsigned>(level + 1));
                }
            }
        }
        longest = std::max(longest, rules_->preparation_time(levels));
    }
    return longest;
}

// The member's preparation runs from the rest's start (gametime.pas,
// CampRest, AdvanceSpellPrepBase, AdvanceSpellPrep): its base hours, then its
// scribing (CheckScribeDone) and its memorizing (CheckMemorizeDone) one spell
// at a time. The rest goes on until the last is done, unless interrupted
// first; what is not done then is not had.
rules::SpellChoices CampaignParty::rest_to_memorize(MemberId id, const rules::SpellChoices &choices)
{
    if (!rules_->rests_any_length() || !state_.spell_rest->rested_minutes)
    {
        return choices;
    }
    const auto &resting = member(id);
    const auto scribing = pending_scribing(resting);
    const auto anew = rules_->memorizing_anew(resting.character.sheet(), resting.vitals, choices);
    std::vector<unsigned> levels;
    for (const auto &[item, marked] : scribing)
    {
        levels.push_back(marked.level);
    }
    for (const auto &spell : anew)
    {
        levels.push_back(spell.level);
    }
    const auto finishes = rules_->preparation_finishes(levels);
    const auto &rest = *state_.spell_rest;
    const auto limit = rest.interrupted_minutes ? rest.interrupted_minutes
                                                : std::numeric_limits<std::uint64_t>::max();
    const auto done = [&](std::size_t spell)
    {
        return static_cast<std::uint64_t>(finishes[spell].count()) <= limit;
    };
    auto next = state_;
    const auto rested = rest.rested_minutes;
    const auto needed =
        finishes.empty() ? 0 : std::min(static_cast<std::uint64_t>(finishes.back().count()), limit);
    if (needed > rested)
    {
        const auto more = needed - rested;
        elapse_rest(next, next.slots, rested, more);
        next.spell_rest->rested_minutes += more;
        next.spell_rest->completed_minutes = next.time_minutes;
        next.spell_rest->completed_subminute_milliseconds = next.subminute_milliseconds;
    }
    std::size_t scribed = 0;
    while (scribed < scribing.size() && done(scribed))
    {
        ++scribed;
    }
    scribe_pending(member_in(next, id), scribed);
    auto memorized = choices;
    if (memorized.prepared)
    {
        std::vector<bool> dropped(memorized.prepared->size());
        for (std::size_t spell = 0; spell < anew.size(); ++spell)
        {
            dropped[anew[spell].entry] = !done(scribing.size() + spell);
        }
        std::vector<std::string> kept;
        for (std::size_t entry = 0; entry < dropped.size(); ++entry)
        {
            if (!dropped[entry])
            {
                kept.push_back((*memorized.prepared)[entry]);
            }
        }
        memorized.prepared = std::move(kept);
    }
    state_ = std::move(next);
    return memorized;
}

// Both DOS rest loops advance the effect clock before the day's healing tick.
void CampaignParty::elapse_rest(PartyState &state, std::span<const MemberId> members,
                                std::uint64_t rested, std::uint64_t remaining) const
{
    while (remaining > 0)
    {
        const auto until_healing = day_minutes - rested % day_minutes;
        const auto step = std::min(remaining, until_healing);
        elapse(state, std::chrono::minutes{step});
        rested += step;
        remaining -= step;
        if (step == until_healing)
        {
            for (const auto id : members)
            {
                if (id)
                {
                    auto &member = member_in(state, id);
                    rules_->recover_days(member.vitals, member.character.sheet(), 1);
                }
            }
        }
    }
}

void CampaignParty::short_rest_benefits(PartyState &state,
                                        const std::vector<MemberId> &members) const
{
    if (state.short_rest)
    {
        throw std::runtime_error("Finish Short Rest spending first");
    }
    std::vector<MemberId> eligible;
    for (auto id : members)
    {
        auto &member = member_in(state, id);
        if (!rules_->recovery_info(member.character.sheet(), member.vitals).can_rest)
        {
            continue;
        }
        if (const auto *resources = rules_->rest_resources())
        {
            resources->recover_short_rest(member.vitals, member.character.sheet());
        }
        eligible.push_back(id);
    }
    if (!eligible.empty())
    {
        state.short_rest = ShortRestSession{new_ticket(state), state.time_minutes,
                                            state.subminute_milliseconds, std::move(eligible)};
    }
}

std::vector<MemberId> CampaignParty::long_rest_benefits(PartyState &state,
                                                        const std::vector<MemberId> &members,
                                                        RestTicket ticket,
                                                        std::uint64_t rested_minutes) const
{
    std::vector<MemberId> rested_members;
    for (auto id : members)
    {
        auto &member = member_in(state, id);
        if (!rules_->recovery_info(member.character.sheet(), member.vitals).can_rest)
        {
            continue;
        }
        // Rules that rest any length heal by the rest's whole days, and a
        // caster's spells come back only as it memorizes them (choose_spells),
        // its scribing done with them, their preparation shared.
        const bool any_length = rules_->rests_any_length();
        if (!any_length)
        {
            rules_->recover(member.vitals, member.character.sheet());
        }
        const auto choices = rules_->spell_choice_options(member.character.sheet(),
                                                          rules::SpellChoiceContext::long_rest);
        if (!any_length || (!choices.may_prepare && !choices.may_replace))
        {
            scribe_pending(member);
        }
        recharge_wands(member, state.random_state);
        if (any_length && !choices.may_prepare && !choices.may_replace)
        {
            rules_->end_rest(member.vitals, member.character.sheet());
        }
        if (choices.may_prepare || choices.may_replace)
        {
            if (!state.spell_rest)
            {
                state.spell_rest = ShortRestSession{
                    ticket, state.time_minutes, state.subminute_milliseconds, {}, rested_minutes};
            }
            state.spells_after_short_rest = false;
            state.spell_rest->members.push_back(id);
        }
        if (!rules_->rest_training_options(member.character.sheet(), RestKind::long_rest).empty())
        {
            if (!state.training_rest)
            {
                state.training_rest =
                    ShortRestSession{ticket, state.time_minutes, state.subminute_milliseconds, {}};
            }
            state.training_after_short_rest = false;
            state.training_rest->members.push_back(id);
        }
        rested_members.push_back(id);
        member.last_rest_minutes = state.time_minutes;
        member.last_rest_subminute_milliseconds = state.subminute_milliseconds;
    }
    return rested_members;
}

void CampaignParty::require_rest_ticket(RestTicket ticket) const
{
    outside_combat();
    if (!state_.short_rest || state_.short_rest->ticket != ticket ||
        state_.short_rest->completed_minutes != state_.time_minutes ||
        state_.short_rest->completed_subminute_milliseconds != state_.subminute_milliseconds)
    {
        throw std::runtime_error("Expired Short Rest spending request");
    }
}

std::vector<rules::HitDieResult> CampaignParty::heal_with_hit_dice(RestTicket ticket, MemberId id)
{
    require_rest_ticket(ticket);
    const auto &session = *state_.short_rest;
    if (std::find(session.members.begin(), session.members.end(), id) == session.members.end())
    {
        throw std::runtime_error("Member did not complete this Short Rest");
    }
    if (ticket.revision == std::numeric_limits<std::uint64_t>::max())
    {
        throw std::runtime_error("Rest revision exhausted");
    }
    auto next = state_;
    auto &m = member_in(next, id);
    // Spending until full or out of dice is the only sensible choice, so one
    // request spends them all; a die is never spent at full HP.
    std::vector<rules::HitDieResult> result;
    const auto *resources = rules_->rest_resources();
    while (resources &&
           m.vitals.hit_points < rules_->hit_point_maximum(m.character.sheet(), m.vitals) &&
           rules_->recovery_info(m.character.sheet(), m.vitals).hit_dice > 0)
    {
        result.push_back(
            resources->spend_hit_die(m.vitals, m.character.sheet(), next.random_state));
        if (result.back().healing == 0)
        {
            break; // Healing is blocked; further dice would be wasted.
        }
    }
    if (result.empty())
    {
        throw std::runtime_error("No Hit Dice can heal this character");
    }
    ++next.short_rest->ticket.revision;
    state_ = std::move(next);
    return result;
}

rules::Message CampaignParty::recover_rest_choice(RestTicket ticket, MemberId id,
                                                  std::string_view choice)
{
    require_rest_ticket(ticket);
    const auto &session = *state_.short_rest;
    if (std::find(session.members.begin(), session.members.end(), id) == session.members.end())
    {
        throw std::runtime_error("Member did not complete this Short Rest");
    }
    if (ticket.revision == std::numeric_limits<std::uint64_t>::max())
    {
        throw std::runtime_error("Rest revision exhausted");
    }
    const auto *resources = rules_->rest_resources();
    if (!resources)
    {
        throw std::runtime_error("These rules have no Short Rest choices");
    }
    auto next = state_;
    auto &member = member_in(next, id);
    auto result = resources->recover_rest_choice(member.vitals, member.character.sheet(), choice);
    ++next.short_rest->ticket.revision;
    state_ = std::move(next);
    return result;
}

void CampaignParty::finish_short_rest(RestTicket ticket)
{
    require_rest_ticket(ticket);
    // Choices a Short Rest can change (Memorize Spell's one prepared spell,
    // then the Hunter's Prey) are offered next.
    auto session = std::move(*state_.short_rest);
    state_.short_rest.reset();
    auto spells = session;
    std::erase_if(spells.members,
                  [&](MemberId id)
                  {
                      return !rules_
                                  ->spell_choice_options(member(id).character.sheet(),
                                                         rules::SpellChoiceContext::short_rest)
                                  .may_prepare;
                  });
    if (!spells.members.empty())
    {
        state_.spell_rest = std::move(spells);
        state_.spells_after_short_rest = true;
    }
    std::erase_if(
        session.members,
        [&](MemberId id)
        {
            return rules_->rest_training_options(member(id).character.sheet(), RestKind::short_rest)
                .empty();
        });
    if (session.members.empty())
    {
        return;
    }
    state_.training_rest = std::move(session);
    state_.training_after_short_rest = true;
}
} // namespace opengold
