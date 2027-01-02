#ifndef OPENGOLD_TESTS_SCRIPT_CATALOG_STAGE_H
#define OPENGOLD_TESTS_SCRIPT_CATALOG_STAGE_H

// An installed campaign on which script_catalog_tests plays every script: the
// party, the answers it gives, the ends of its fights, and what each run of a
// script left behind.

#include "installed_games.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/buck_rogers_rules.h"
#include "opengold/buck_rogers_ship_fight.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/combat_demo.h"
#include "opengold/ecl.h"
#include "opengold/ecl_machine.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "original_creation_support.h"
#include "repository_data.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace opengold::test
{

// ---- What a run leaves behind ----

// A 64-bit FNV-1a hash, the same on every platform.
class Hash
{
  public:
    void add(std::uint64_t value)
    {
        for (int byte = 0; byte < 8; ++byte)
        {
            mix(static_cast<std::uint8_t>(value >> (8 * byte)));
        }
    }

    void add(std::string_view text)
    {
        for (const char character : text)
        {
            mix(static_cast<std::uint8_t>(character));
        }
        mix(0);
    }

    [[nodiscard]] std::uint64_t value() const noexcept
    {
        return value_;
    }

  private:
    std::uint64_t value_{0xCBF29CE484222325U};

    void mix(std::uint8_t byte)
    {
        value_ = (value_ ^ byte) * 0x100000001B3U;
    }
};

// ---- The campaign and its party ----

struct Checkpoint
{
    por::RolfTourSession session;
    PartyState party;
};

// Buck Rogers' team, one of each career, with its starting gear.
inline void add_buck_rogers_team(CampaignParty &party, const rules::CharacterRules &creation,
                                 const std::filesystem::path &folder, GoldBoxGame game)
{
    using original::Profession;
    using original::Race;
    const auto stock = load_buck_rogers_stock(folder, game);
    RandomState random{2026};
    // Matrix Cubed takes no rogue here: its team is the one its tests make.
    const auto third = game == GoldBoxGame::matrix_cubed ? Profession::warrior : Profession::rogue;
    const std::vector<std::pair<Race, Profession>> team{{Race::terran, Profession::rocket_jock},
                                                        {Race::desert_runner, Profession::warrior},
                                                        {Race::martian, third},
                                                        {Race::tinker, Profession::engineer},
                                                        {Race::venusian, Profession::medic},
                                                        {Race::mercurian, Profession::warrior}};
    for (const auto &[race, career] : team)
    {
        auto creature =
            original::new_buck_rogers_character(race, original::Gender::male, career, game, random);
        creature.name = "Member " + std::to_string(party.state().roster.size() + 1);
        const original::GroundRecord record{creature, {}, stock.types};
        const auto id = party.add_pc(
            Character(creation, buck_rogers_draft(record), por::CharacterAppearance{}));
        outfit_buck_rogers_character(party, id, stock);
    }
}

inline void add_gold_box_party(CampaignParty &party,
                               const std::shared_ptr<const rules::CharacterRules> &creation,
                               GoldBoxGame game)
{
    // Pool of Radiance has neither rangers nor paladins, Krynn its knights.
    const bool pool = game == GoldBoxGame::pool_of_radiance;
    const std::array<std::string, 6> classes{"fighter",
                                             "cleric",
                                             "thief",
                                             "magic_user",
                                             pool ? "fighter" : "ranger",
                                             pool               ? "cleric"
                                             : krynn_game(game) ? "knight"
                                                                : "paladin"};
    std::uint32_t seed = 90;
    for (const auto &character_class : classes)
    {
        CharacterCreator creator(creation, seed++);
        creator.select(rules::CreationField::race, krynn_game(game) ? "krynn_human" : "human");
        creator.select(rules::CreationField::character_class, character_class);
        creator.name("Member " + std::to_string(party.state().roster.size() + 1));
        walk_original_creation(creator);
        modify_to_the_highest(party, party.add_pc(creator.create_character()));
    }
    party.add_coins(Coin::gold, 5000);
}

struct Stage
{
    GoldBoxGame game{};
    original::Content content;
    std::shared_ptr<CampaignParty> party;
    std::optional<por::RolfTourSession> session;

    [[nodiscard]] Checkpoint checkpoint() const
    {
        return {session->detached_copy(), party->checkpoint()};
    }

    void restore(const Checkpoint &checkpoint)
    {
        party->restore(checkpoint.party);
        session.emplace(checkpoint.session.detached_copy());
        TourAccess::rejoin_party(*session, party);
    }

    [[nodiscard]] unsigned script() const
    {
        return session->snapshot().script_id;
    }

    [[nodiscard]] unsigned map() const
    {
        return session->snapshot().area_id;
    }
};

// A new campaign whose opening has begun.
inline Stage new_stage(const std::filesystem::path &folder, GoldBoxGame game)
{
    Stage stage;
    stage.game = game;
    stage.content = load_original_content(folder, game);
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    stage.party = std::make_shared<CampaignParty>(original::rules_module(stage.content), creation);
    if (is_buck_rogers(game))
    {
        add_buck_rogers_team(*stage.party, *creation, folder, game);
    }
    else
    {
        add_gold_box_party(*stage.party, creation, game);
    }
    CampaignData data;
    if (game == GoldBoxGame::pool_of_radiance)
    {
        data.encounters = &repository_encounters();
    }
    stage.session.emplace(load_campaign(folder, game, data));
    stage.session->campaign_party(stage.party);
    return stage;
}

// ---- Where a script plays ----

inline constexpr por::PartyPose mid_map{8, 8, por::MapDirection::north};

// The cells the way to a map sets, for a script entered without it.
inline void set_up_arrival(Stage &stage, unsigned script, unsigned map)
{
    const auto set = [&stage](std::uint16_t cell, unsigned value)
    {
        TourAccess::set_variable(*stage.session, por::EclAddress{cell},
                                 static_cast<std::uint16_t>(value));
    };
    switch (stage.game)
    {
    case GoldBoxGame::pool_of_radiance:
        set(0x6DE1, 255); // No portrait's head is up.
        break;
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::death_knights_of_krynn:
    {
        // The journeys' two scripts play on the wilderness map, others in a dungeon.
        const bool journey = script == 16 || script == 17;
        set(por::game_address(por::ecl_in_3d_area, stage.game).location, journey ? 0 : 1);
        break;
    }
    case GoldBoxGame::gateway_to_the_savage_frontier:
        set(0x4C24, 22); // The overland map to load: Yartar's.
        break;
    case GoldBoxGame::treasures_of_the_savage_frontier:
    {
        // The overland map to load, and the party's facing, column and row.
        constexpr unsigned first_overland = 51;
        set(0x2EE, std::max(map, first_overland));
        set(0x2EB, 0);
        set(0x2EC, 8);
        set(0x2ED, 8);
        break;
    }
    default:
        break;
    }
}

// The cells the first event of a Buck Rogers campaign finds set, and the ship's
// picture its journeys choose.
inline void set_up_team_scenes(Stage &stage)
{
    const auto set = [&stage](std::uint16_t cell, std::uint16_t value)
    {
        TourAccess::set_variable(*stage.session, por::EclAddress{cell}, value);
    };
    constexpr std::uint16_t first_scratch = 0x7A00, last_scratch = 0x7AFF;
    for (std::uint16_t cell = first_scratch; cell <= last_scratch; ++cell)
    {
        set(cell, 0);
    }
    const bool countdown = stage.game == GoldBoxGame::countdown_to_doomsday;
    set(countdown ? 0x4C2F : 0x4C45, countdown ? 65 : 99);
}

// ---- Playing an event ----

// The fight `encounter`, over with `outcome`: every enemy dead, every member
// down, or the party gone.
inline rules::Snapshot fight_end(const original::Content &content,
                                 const std::shared_ptr<CampaignParty> &party,
                                 const CampaignEncounter &encounter, rules::Outcome outcome)
{
    constexpr std::uint64_t seed = 7;
    CombatDemo combat(original::rules_module(content));
    combat.campaign_party(party);
    combat.encounter(encounter, seed);
    auto result = combat.combat().snapshot();
    result.outcome = outcome;
    for (auto &unit : result.combatants)
    {
        const bool enemy = unit.side == rules::Side::opposition;
        if (outcome == rules::Outcome::fled)
        {
            unit.fled = !enemy;
        }
        else if (enemy == (outcome == rules::Outcome::victory))
        {
            unit.dead = enemy;
            unit.conscious = false;
            unit.hit_points = 0;
            unit.status = enemy ? "dead" : "unconscious";
        }
    }
    return result;
}

enum class RunEnd
{
    stopped,   // The event ended, or the party is lost or has won.
    cut_short, // The bound on answers ended the run.
    refused    // The engine could not play it; Player::refusal says why.
};

// Plays one event to its end. Derived classes choose the answers.
class Player
{
  public:
    explicit Player(Stage &stage) : stage_(stage)
    {
    }

    virtual ~Player() = default;
    Player(const Player &) = delete;
    Player &operator=(const Player &) = delete;

    // Cut short after so many answers, or so many advances: a script may wait
    // in a loop of DELAYs for a cell that only the way to it sets.
    [[nodiscard]] RunEnd play(unsigned most_answers, unsigned most_advances);

    [[nodiscard]] const std::string &refusal() const noexcept
    {
        return refusal_;
    }

    // The instructions run so far, by script.
    [[nodiscard]] const std::set<std::pair<unsigned, std::uint32_t>> &executed() const noexcept
    {
        return executed_;
    }

    // Marks the instructions the session's machine ran last.
    void note_executed()
    {
        const auto machine = TourAccess::machine(*stage_.session);
        for (const auto address : machine.trace())
        {
            found_new_ |= executed_.emplace(stage_.script(), address).second;
        }
    }

  protected:
    Stage &stage_;
    unsigned answers_{};
    // The idle advances after which a script goes round for ever: no installed
    // script computes this long.
    unsigned endless_{20};
    bool found_new_{};

    // Which of `options` answers to give now.
    [[nodiscard]] virtual std::size_t choose(std::size_t options) = 0;

    virtual void fight_begins(const CampaignEncounter &)
    {
    }

    virtual void treasure_lies(const std::vector<por::Equipment> &, unsigned)
    {
    }

    // The session waits, in this phase, for an answer or a service's end.
    virtual void waits(por::TourPhase)
    {
    }

  private:
    std::string refusal_;
    std::set<std::pair<unsigned, std::uint32_t>> executed_;
    unsigned advances_{}, idle_advances_{};

    RunEnd refuse(std::string why)
    {
        refusal_ = std::move(why);
        return RunEnd::refused;
    }

    // One step of the event: its end, or none while it goes on.
    [[nodiscard]] std::optional<RunEnd> step();
    [[nodiscard]] std::optional<RunEnd> run_script();
    [[nodiscard]] std::optional<RunEnd> answer_menu();
    [[nodiscard]] std::optional<RunEnd> fight();
    [[nodiscard]] std::optional<RunEnd> fight_ships();
};

inline RunEnd Player::play(unsigned most_answers, unsigned most_advances)
{
    refusal_.clear();
    idle_advances_ = 0;
    advances_ = 0;
    const auto refused_before = stage_.session->script_diagnostics().size();
    while (true)
    {
        if (stage_.session->script_diagnostics().size() > refused_before)
        {
            return refuse(stage_.session->script_diagnostics().back());
        }
        if (answers_ > most_answers || advances_ > most_advances)
        {
            return RunEnd::cut_short;
        }
        try
        {
            if (const auto end = step())
            {
                return *end;
            }
        }
        catch (const std::exception &error)
        {
            return refuse(error.what());
        }
        note_executed();
    }
}

inline std::optional<RunEnd> Player::step()
{
    auto &session = *stage_.session;
    const auto &now = session.snapshot();
    const auto ticket = now.continue_ticket;
    if (now.inn_rest_offered)
    {
        ++answers_;
        session.decline_inn_rest();
        return std::nullopt;
    }
    if (now.phase == por::TourPhase::running)
    {
        return run_script();
    }
    idle_advances_ = 0;
    waits(now.phase);
    switch (now.phase)
    {
    case por::TourPhase::awaiting_continue:
        return answer_menu();
    case por::TourPhase::awaiting_input:
    {
        ++answers_;
        if (session.input(ticket, now.number_input ? "1" : "A"))
        {
            return std::nullopt;
        }
        constexpr std::string_view gold_step = "Enter a gold amount in multiples of ";
        if (now.number_input && now.diagnostic.starts_with(gold_step))
        {
            const auto amount = now.diagnostic.substr(gold_step.size());
            if (session.input(ticket, amount.substr(0, amount.find(' '))))
            {
                return std::nullopt;
            }
        }
        return refuse("The script rejected its test input");
    }
    case por::TourPhase::treasure:
        treasure_lies(session.treasure_pile(), session.treasure_money());
        if (!session.leave_treasure(ticket))
        {
            return refuse("The treasure cannot be left");
        }
        return std::nullopt;
    case por::TourPhase::shopping:
        if (!session.leave_shop(ticket))
        {
            return refuse("The shop cannot be left");
        }
        return std::nullopt;
    case por::TourPhase::training:
        session.finish_buck_rogers_training();
        return std::nullopt;
    case por::TourPhase::ship_combat:
        return fight_ships();
    case por::TourPhase::combat:
        return fight();
    case por::TourPhase::faulted:
        return refuse(now.diagnostic);
    default:
        return RunEnd::stopped;
    }
}

inline std::optional<RunEnd> Player::run_script()
{
    if (const auto &resting = stage_.party->state().spell_rest)
    {
        const auto members = resting->members;
        for (const auto member : members)
        {
            stage_.party->choose_spells(member, {});
        }
    }
    constexpr double longest_delay = 1.0;
    stage_.session->advance(longest_delay);
    ++advances_;
    // Each advance that asks for nothing ran a whole budget of instructions.
    if (TourAccess::machine(*stage_.session).state() == por::EclState::running &&
        ++idle_advances_ > endless_)
    {
        return refuse("The script never ends");
    }
    return std::nullopt;
}

inline std::optional<RunEnd> Player::answer_menu()
{
    auto &session = *stage_.session;
    const auto options = session.snapshot().choices.size();
    if (options == 0)
    {
        return refuse("A menu without choices");
    }
    // A service's menu is left by its last choice. A training picker can
    // repeat the hall question before it resumes the pending host command.
    const bool host_menu = !session.snapshot().host_choices.empty();
    const bool repeated_hall_question = !host_menu && TourAccess::visiting_hall(session);
    const bool script_asks = !host_menu && !repeated_hall_question;
    const auto answer = script_asks ? choose(options) : options - 1;

    if (!repeated_hall_question)
    {
        ++answers_;
    }

    if (!session.choose(session.snapshot().continue_ticket, answer))
    {
        return refuse("The menu refuses its choice " + std::to_string(answer));
    }
    return std::nullopt;
}

inline std::optional<RunEnd> Player::fight()
{
    auto &session = *stage_.session;
    if (session.monster_picture())
    {
        if (!session.start_encounter())
        {
            return refuse("The encounter does not start");
        }
        return std::nullopt;
    }
    if (!session.pending_encounter())
    {
        return refuse("A fight without an encounter");
    }
    fight_begins(*session.pending_encounter());
    static constexpr std::array outcomes{rules::Outcome::victory, rules::Outcome::defeat,
                                         rules::Outcome::fled};
    const auto outcome = outcomes.at(choose(outcomes.size()));
    ++answers_;
    if (!session.resolve_combat(
            fight_end(stage_.content, stage_.party, *session.pending_encounter(), outcome)))
    {
        return refuse("The fight's end is refused");
    }
    return std::nullopt;
}

// Won by taking whatever aggressive order there is, or lost by standing down.
inline std::optional<RunEnd> Player::fight_ships()
{
    using original::ShipAction;
    const bool wants_to_win = choose(2) == 0;
    ++answers_;
    auto &fight = por::ship_fight(*stage_.session, {});
    constexpr unsigned longest_fight = 5000;
    for (unsigned order_count = 0; order_count < longest_fight && !fight.over(); ++order_count)
    {
        if (fight.awaits_dodge())
        {
            fight.answer_dodge(true);
            continue;
        }
        if (fight.awaits_round())
        {
            fight.play_round();
            continue;
        }
        const auto orders = fight.legal_orders();
        original::ShipOrder next{.action = ShipAction::quit};
        static constexpr std::array preferred{
            ShipAction::board, ShipAction::command, ShipAction::close,    ShipAction::target,
            ShipAction::fire,  ShipAction::load,    ShipAction::jury_rig, ShipAction::aid};
        for (const auto action : preferred)
        {
            const auto offered = std::ranges::find(orders, action, &original::ShipOrder::action);
            if (wants_to_win && offered != orders.end())
            {
                next = *offered;
                break;
            }
        }
        fight.submit(next);
    }
    if (!fight.over() ||
        !stage_.session->finish_ship_combat(stage_.session->snapshot().continue_ticket))
    {
        return refuse("The ship fight does not end");
    }
    return std::nullopt;
}

} // namespace opengold::test

#endif
