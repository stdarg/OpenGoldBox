// The bow poses of Pool of Radiance's Goblin Leader with a long bow (#1255):
// the drawing itself and, where the player's own files are (installed_games.h),
// the Slums' two Goblin Leaders in a fight under the original rules.
#include "opengold/bow_pose_art.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character_art.h"
#include "opengold/character_creator.h"
#include "opengold/combat_demo.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "opengold/original_rules.h"
#include "opengold/original_spells.h"
#include "opengold/pool_radiance.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "repository_data.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
using namespace opengold;
using por::TourPhase;
using test::check;
using test::TourAccess;

constexpr auto pool = GoldBoxGame::pool_of_radiance;
constexpr unsigned slums = 20;
constexpr std::uint8_t long_bow = 43, arrow_type = 73; // Pool of Radiance ITEMS
constexpr std::string_view bow_leader = "MON2CHA.DAX:3", sword_leader = "MON2CHA.DAX:12";

using Pixel = std::array<std::uint8_t, 4>;
constexpr Pixel clear{0, 0, 0, 0};

Pixel pixel(const Image &image, std::size_t x, std::size_t y)
{
    const auto at = image.rgba.begin() + static_cast<std::ptrdiff_t>((y * image.width + x) * 4);
    return {at[0], at[1], at[2], at[3]};
}

Pixel ega(std::uint8_t color)
{
    const auto rgb = ega_rgb(color);
    return {rgb[0], rgb[1], rgb[2], 255};
}

Image filled(std::uint16_t size, const Pixel &color)
{
    std::vector<std::uint8_t> bytes;
    for (int n = 0; n < size * size; ++n)
    {
        bytes.insert(bytes.end(), color.begin(), color.end());
    }
    return {size, size, 0, 0, std::move(bytes)};
}

// Arrow, sword and shield lie outside the body, whose pixels the poses keep.
void the_bow_poses_are_drawn_over_the_swordsman()
{
    constexpr Pixel body{1, 2, 3, 255};
    const auto poses = por::draw_goblin_bow(filled(24, body));
    const auto arrow_shaft = ega(11), arrow_head = ega(15), bow = ega(6);
    for (const auto *pose : {&poses.image, &poses.action})
    {
        check(pose->width == 24 && pose->height == 24 && consistent(*pose),
              "A pose is the size of the original's icons");
        check(pixel(*pose, 3, 5) == clear && pixel(*pose, 19, 13) == clear,
              "The sword and the shield are gone");
        check(pixel(*pose, 11, 13) == body, "The body is the swordsman's");
        for (std::size_t x = 0; x < 24; ++x)
        {
            check(pixel(*pose, x, 22) == body && pixel(*pose, x, 23) == body,
                  "The feet stay where the swordsman's stand");
        }
        check(pixel(*pose, 20, 8) == bow && pixel(*pose, 20, 14) == bow, "It holds a bow");
    }
    check(pixel(poses.image, 15, 11) == arrow_shaft && pixel(poses.image, 22, 11) == arrow_head,
          "Ready, an arrow is nocked");
    for (std::size_t y = 0; y < 24; ++y)
    {
        for (std::size_t x = 0; x < 24; ++x)
        {
            check(pixel(poses.action, x, y) != arrow_shaft, "The arrow has left the bow shot");
        }
    }
}

void other_icons_get_no_bow()
{
    check(!por::original_bow_art(filled(24, ega(4))) && !por::original_bow_art(filled(16, ega(4))),
          "Only the goblin swordsman has bow poses");
    bool refused = false;
    try
    {
        (void)por::draw_goblin_bow(filled(16, ega(4)));
    }
    catch (const std::invalid_argument &)
    {
        refused = true;
    }
    check(refused, "The poses need an icon of their size");
}

// A party of human fighters, whose first member may be of another class.
std::shared_ptr<CampaignParty> new_party(const std::filesystem::path &folder, unsigned count = 6,
                                         std::string_view first_class = "fighter")
{
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, pool);
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, pool)), creation);
    for (unsigned n = 0; n < count; ++n)
    {
        test::modify_to_the_highest(
            *party, test::add_original_character(*party, creation,
                                                 {101 + n, "human", n == 0 ? first_class : "fighter",
                                                  "Guard " + std::to_string(n + 1)}));
    }
    return party;
}

// Plays each event the party meets, with its first choice, to its end or a fight.
void play_on(por::RolfTourSession &session)
{
    for (int n = 0; n < 400 && !session.can_leave() && !session.pending_encounter(); ++n)
    {
        const auto phase = session.snapshot().phase;
        const auto ticket = session.snapshot().continue_ticket;
        if (phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (phase == TourPhase::combat)
        {
            check(session.start_encounter(), "The monsters' close-up ends");
        }
        else if (phase == TourPhase::treasure)
        {
            check(session.leave_treasure(ticket), "Leave the treasure");
        }
        else
        {
            check(session.choose(ticket, 0), "Go on: " + session.snapshot().diagnostic);
        }
    }
}

// A party in the Slums at `pose`, a step from a room with monsters.
struct Visit
{
    std::shared_ptr<CampaignParty> party;
    por::RolfTourSession town;
};

Visit stand_before(const std::filesystem::path &folder, const por::PartyPose &pose,
                   unsigned count = 6)
{
    Visit visit{new_party(folder, count), load_campaign(folder, pool, {&repository_encounters()})};
    visit.town.campaign_party(visit.party);
    play_on(visit.town);
    TourAccess::enter_script(visit.town, slums, slums, {0, 0, por::MapDirection::north});
    play_on(visit.town);
    TourAccess::place(visit.town, pose);
    return visit;
}

constexpr por::PartyPose before_the_bow_leaders{3, 11, por::MapDirection::north};
constexpr por::PartyPose before_the_sword_leader{9, 1, por::MapDirection::north};

CampaignEncounter fight_ahead(const std::filesystem::path &folder, const por::PartyPose &pose)
{
    auto visit = stand_before(folder, pose);
    check(visit.town.explore(por::ExplorationCommand::forward), "Step into the room");
    play_on(visit.town);
    check(visit.town.pending_encounter().has_value(), "The room's monsters fight");
    return *visit.town.pending_encounter();
}

// Of `from`, the first `count` creatures of `record`, added to `to`.
void add_creatures(CampaignEncounter &to, const CampaignEncounter &from, std::string_view record,
                   std::size_t count)
{
    for (std::size_t n = 0; n < from.enemies.size() && count > 0; ++n)
    {
        if (from.enemies[n].definition != record)
        {
            continue;
        }
        auto enemy = from.enemies[n];
        auto art = from.art[n];
        art.entity = enemy.id = static_cast<rules::EntityId>(1000 + to.enemies.size());
        to.enemies.push_back(std::move(enemy));
        to.art.push_back(std::move(art));
        --count;
    }
    check(count == 0, "The room has the creatures of " + std::string(record));
}

// What a fight showed of the bow leaders.
struct BowUse
{
    unsigned shots{}, swords_drawn{};
};

// Both leaders are staged with the original's sword and shield. Only the one
// whose record holds a bow is ever shown with one: while it is in hand, for
// each of its shots, and no longer once it draws its sword.
BowUse watch_leaders(CombatDemo &fight)
{
    BowUse use;
    std::map<rules::EntityId, rules::WeaponSetShown> last_shown;
    for (int turn = 0; turn < 400 && fight.combat().snapshot().outcome == rules::Outcome::ongoing;
         ++turn)
    {
        const auto commands = fight.combat().legal_commands();
        const auto quick = std::ranges::find(commands, std::string("quick"), &rules::Command::verb);
        check(quick != commands.end() && fight.submit(*quick), "Everyone fights by the computer");
        const auto state = fight.combat().snapshot();
        for (const auto &creature : state.combatants)
        {
            if (creature.side == rules::Side::party)
            {
                continue;
            }
            const auto weapon = por::item_of_original_key(creature.weapon_in_hand);
            const bool holds_bow = weapon && weapon->type == long_bow;
            const bool archer = creature.definition == bow_leader;
            const bool leader = archer || creature.definition == sword_leader;
            if (leader && weapon)
            {
                check(creature.weapon_in_hand_name == (holds_bow ? "Long Bow" : "Short Sword"),
                      creature.name +
                          " names the actual weapon it holds: " + creature.weapon_in_hand_name);
            }
            const auto expected = !archer     ? rules::WeaponSetShown::staged
                                  : holds_bow ? rules::WeaponSetShown::ranged
                                              : rules::WeaponSetShown::melee;
            check(creature.weapon_set_shown == expected && (archer || !holds_bow),
                  creature.name + " shows what it holds: " + creature.weapon_in_hand);
            const auto [shown, first] = last_shown.emplace(creature.id, expected);
            if (!first && shown->second == rules::WeaponSetShown::ranged && !holds_bow)
            {
                ++use.swords_drawn;
            }
            shown->second = expected;
        }
        for (const auto &shot : fight.combat().projectile_cues())
        {
            const auto shooter =
                std::ranges::find(state.combatants, shot.shooter, &rules::CombatantView::id);
            if (shooter->side == rules::Side::opposition)
            {
                check(shooter->definition == bow_leader && shot.missile == rules::Missile::arrow,
                      "Only the bow leaders shoot, and shoot arrows");
                ++use.shots;
            }
        }
    }
    return use;
}

void each_leader_shows_the_weapon_it_holds(const std::filesystem::path &folder)
{
    const auto archers = fight_ahead(folder, before_the_bow_leaders);
    auto both = archers;
    both.enemies.clear();
    both.art.clear();
    add_creatures(both, archers, bow_leader, 6);
    add_creatures(both, fight_ahead(folder, before_the_sword_leader), sword_leader, 1);
    for (const auto &art : both.art)
    {
        check(art.image.rgba == both.art.front().image.rgba && art.action && art.ranged &&
                  !art.original,
              "Without an asset pack both leaders have the original's icon and its bow poses");
    }

    BowUse seen;
    for (std::uint64_t seed = 1; seed <= 40 && (seen.shots == 0 || seen.swords_drawn == 0); ++seed)
    {
        CombatDemo fight(original::rules_module(load_original_content(folder, pool)));
        fight.campaign_party(new_party(folder));
        fight.encounter(both, seed);
        const auto use = watch_leaders(fight);
        seen.shots += use.shots;
        seen.swords_drawn += use.swords_drawn;
    }
    check(seen.shots > 0, "The bow leaders shoot");
    check(seen.swords_drawn > 0, "A bow leader puts its bow away for its sword");
}

// A fighter who starts with a bow and carries a sword and a mace. The saved
// body holds a hammer, so selecting equipment must use each actual pose.
void write_weapon_fixture(const std::filesystem::path &folder, const std::filesystem::path &to)
{
    auto visit = stand_before(folder, before_the_sword_leader, 1);
    auto &party = *visit.party;
    const auto id = party.state().slots[0];
    auto appearance = party.member(id).character.appearance();
    appearance.combat_body = 2;
    party.set_appearance(id, appearance);

    const auto content = load_original_content(folder, pool);
    const auto give = [&](std::uint8_t type, std::uint8_t quantity = 0)
    {
        std::array<std::uint8_t, 63> raw{};
        raw[46] = type;
        raw[55] = 30;
        raw[57] = quantity;
        por::Equipment item;
        item.stored = por::decode_items(raw)->front();
        if (type == arrow_type)
        {
            item.stored.magic_bonus = 1;
            item.stored.stored_name = "Arrows +1";
            item.stored.write_item_fields();
        }
        item.base = content.item_types.at(type);
        party.take_item(id, item);
        return party.member(id).character.inventory().items().back().id;
    };
    const auto bow = give(long_bow);
    give(36); // Long sword.
    give(23); // Mace.
    const auto arrows = give(arrow_type, 12);
    (void)party.equip(id, bow);
    (void)party.equip(id, arrows);

    write_campaign_file(to / "player_weapons.ogs",
                        encode_campaign(party, &visit.town, campaign_asset_identity(folder)));

    const auto art = por::CharacterArt::load(folder);
    for (const auto &[filename, body, pose] :
         {std::tuple{"bow-ready.rgba", 1u, por::IconPose::ready},
          std::tuple{"sword-ready.rgba", 7u, por::IconPose::ready},
          std::tuple{"sword-action.rgba", 7u, por::IconPose::action},
          std::tuple{"mace-ready.rgba", 12u, por::IconPose::ready}})
    {
        const auto image = art.equipped_icon(appearance, body, pose);
        std::ofstream output(to / filename, std::ios::binary);
        output.write(reinterpret_cast<const char *>(image.rgba.data()),
                     static_cast<std::streamsize>(image.rgba.size()));
        check(static_cast<bool>(output), "Write the locally installed frame for the sprite check");
    }
}

// Gives the member a stack of 12 Arrows +1 and returns its inventory ID.
[[nodiscard]] std::uint64_t take_arrows(CampaignParty &party, const original::Content &content,
                                        MemberId id)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = arrow_type;
    raw[57] = 12;
    por::Equipment ammo;
    ammo.stored = por::decode_items(raw)->front();
    ammo.stored.magic_bonus = 1;
    ammo.stored.stored_name = "Arrows +1";
    ammo.stored.write_item_fields();
    ammo.base = content.item_types.at(ammo.stored.type);
    party.take_item(id, ammo);

    return party.member(id).character.inventory().items().back().id;
}

// Trains the cleric to the level that casts Spiritual Hammer and prepares the spell.
void prepare_spiritual_hammer(CampaignParty &party, MemberId cleric)
{
    party.add_coins(Coin::gold, 100000);

    for (int level = 1; level < 3; ++level)
    {
        party.award_experience(100000, "test:cleric-" + std::to_string(level), cleric);
        party.train_at_hall_level(cleric, 127U, {});
    }

    check(party.rest(), "The party rests");
    rules::SpellChoices spells;
    spells.prepared = std::vector<std::string>(1, "cleric:spiritual_hammer");
    party.choose_spells(cleric, spells);
}

// Plays the fight until `done`: each time with the command `choose` picks from
// the legal ones, or with "end" when it picks none.
template <class Done, class Choose>
void play_until(CombatDemo &fight, Done done, Choose choose, const std::string &message)
{
    for (unsigned step = 0; step < 50 && !done(); ++step)
    {
        const auto commands = fight.combat().legal_commands();
        auto next = choose(commands);

        if (next == commands.end())
        {
            next = std::ranges::find(commands, "end", &rules::Command::verb);
        }

        check(next != commands.end() && fight.submit(*next), message);
    }
}

constexpr std::size_t original_pack_limit = 16;

// Whether the test tries a split while the fight still holds the hammer.
enum class MidFightSplit
{
    allowed,
    refused,
    skipped
};

// Spiritual Hammer makes an item that outlasts a fight while its spell lasts.
// The fight's hammer takes a place in the caster's pack of 16, so a stack can
// be split mid-fight only while there is a place besides it.
void a_conjured_hammer_takes_a_place_and_is_kept_once(const std::filesystem::path &folder,
                                                      std::size_t carried, MidFightSplit expected)
{
    const bool splits = expected == MidFightSplit::allowed;
    const auto party = new_party(folder, 6, "cleric");
    const auto cleric = party->state().slots[0];
    prepare_spiritual_hammer(*party, cleric);
    auto content = load_original_content(folder, pool);
    const auto arrows_id = take_arrows(*party, content, cleric);

    const auto pack_size = [&]
    {
        return party->member(cleric).character.inventory().items().size();
    };

    // Bounded, so that arrows that join a stack fail the check below.
    for (std::size_t taken = 0; taken < carried && pack_size() < carried; ++taken)
    {
        (void)take_arrows(*party, content, cleric);
    }

    check(pack_size() == carried, "The cleric carries the pack the case asks for");

    const auto hammers = [&]
    {
        return std::ranges::count_if(party->member(cleric).character.inventory().items(),
                                     [](const auto &item)
                                     {
                                         return item.name == "Spiritual Hammer";
                                     });
    };

    CombatDemo fight(original::rules_module(std::move(content)));
    fight.campaign_party(party);
    fight.encounter(fight_ahead(folder, before_the_sword_leader), 42);

    // What the fight says it has made for the cleric.
    const auto gained = [&]
    {
        const auto view = fight.combat().snapshot();
        const auto found = std::ranges::find(view.combatants, cleric, &rules::CombatantView::id);

        return found != view.combatants.end() ? found->items_gained
                                              : std::vector<rules::GainedItem>{};
    };

    const auto made = [&]
    {
        return !gained().empty();
    };

    const auto clerics_turn = [&]
    {
        return fight.combat().snapshot().actor == cleric;
    };

    // The cleric casts the spell while it is offered and then aims it; everyone
    // else ends the turn.
    const auto cast_and_aim = [&](const std::vector<rules::Command> &commands)
    {
        if (!clerics_turn())
        {
            return commands.end();
        }

        const auto spell = std::ranges::find(commands, "Spiritual Hammer", &rules::Command::label);

        return spell != commands.end() ? spell
                                       : std::ranges::find(commands, "aim", &rules::Command::verb);
    };

    const auto wait = [](const std::vector<rules::Command> &commands)
    {
        return commands.end();
    };

    play_until(fight, made, cast_and_aim, "Play on to the hammer");
    check(made(), "The cleric casts Spiritual Hammer");
    check(hammers() == 0, "The hammer stays the fight's while it goes on");
    play_until(fight, clerics_turn, wait, "Play on to the cleric's turn");
    check(clerics_turn(), "The cleric's turn comes round");
    // The report says whether the hammer is readied too, so it is compared whole.
    const auto before_the_split = gained();

    const auto halve = [&]
    {
        return fight.change_pack(cleric, arrows_id, PackAction::halve);
    };

    if (expected != MidFightSplit::skipped)
    {
        check(party->pack_action_refusal(cleric, arrows_id, PackAction::halve).empty() == splits,
              "The fight's hammer counts against the pack");
    }

    // An allowed split that throws fails the run with its own message.
    if (splits)
    {
        check(halve(), "A stack is split while there is room for it");
    }
    else if (expected == MidFightSplit::refused)
    {
        std::string refusal;

        try
        {
            (void)halve();
        }
        catch (const std::runtime_error &error)
        {
            refusal = error.what();
        }

        check(refusal == "Cannot halve that item.", "A full pack refuses the split");
    }

    check(pack_size() == carried + (splits ? 1 : 0) && gained() == before_the_split,
          "Only an allowed split adds a stack, and the conjured hammer stays as it was");
    const auto expected_pack_size = carried + (splits ? 2 : 1);
    check(fight.sting_victory() && !party->in_combat() && hammers() == 1 &&
              pack_size() == expected_pack_size && pack_size() <= original_pack_limit,
          "The fight moves exactly one hammer into its caster's pack");
    // Check immediately after victory. A pack edit can clear the fight report
    // and hide a hammer being counted twice in the case with one slot left.
    check(party->pack_action_refusal(cleric, arrows_id, PackAction::halve).empty() ==
              (expected_pack_size < original_pack_limit),
          "Only a genuine empty slot allows splitting after the hammer joins the pack");
}

void combat_pack_survives_victory(const std::filesystem::path &folder)
{
    auto party = new_party(folder, 1);
    const auto id = party->state().slots[0];
    auto content = load_original_content(folder, pool);
    const auto arrows = take_arrows(*party, content, id);
    CombatDemo fight(original::rules_module(std::move(content)));
    fight.campaign_party(party);
    fight.encounter(fight_ahead(folder, before_the_sword_leader), 42);
    for (unsigned step = 0; step < 50 && fight.combat().snapshot().actor != id; ++step)
    {
        const auto commands = fight.combat().legal_commands();
        const auto next = std::ranges::find(commands, "quick", &rules::Command::verb);
        check(next != commands.end() && fight.submit(*next), "Advance to the fighter's turn");
    }
    const auto quantity = [&]
    {
        const auto item = party->member(id).character.inventory().find(arrows);
        return item ? item->get().quantity : 0u;
    };
    check(fight.change_pack(id, arrows, PackAction::halve) && quantity() == 6,
          "Halving applies to the live combat pack");
    check(fight.change_pack(id, arrows, PackAction::join) && quantity() == 12,
          "Joining conserves combat ammunition");
    check(fight.change_pack(id, arrows, PackAction::halve, 7) && quantity() == 7,
          "A custom split retains the requested number of arrows in combat");
    check(fight.change_pack(id, arrows, PackAction::join) && quantity() == 12,
          "Joining the custom split restores all the arrows");
    check(fight.change_pack(id, arrows, PackAction::drop) && quantity() == 0,
          "Drop removes the entire stack during the fight");
    check(fight.sting_victory() && !party->in_combat() && quantity() == 0,
          "The combat result cannot restore ammunition that was dropped");
}

// The party skips a fight report it has kept. Changing a pack in the fight makes
// that report stale, so the same one must be kept again.
void a_pack_change_forgets_the_kept_report(const std::filesystem::path &folder)
{
    const auto party = new_party(folder, 1);
    const auto id = party->state().slots[0];
    auto content = load_original_content(folder, pool);
    std::array<std::uint8_t, 63> raw{};
    raw[46] = arrow_type;
    raw[57] = 12;
    por::Equipment ammo;
    ammo.stored = por::decode_items(raw)->front();
    ammo.stored.magic_bonus = 1;
    ammo.stored.stored_name = "Arrows +1";
    ammo.stored.write_item_fields();
    ammo.base = content.item_types.at(ammo.stored.type);
    party->take_item(id, ammo);
    const auto arrows = party->member(id).character.inventory().items().back().id;

    const auto module = original::rules_module(std::move(content));
    auto participants = party->participants();
    participants.front().cell = {1, 1};
    auto enemy = fight_ahead(folder, before_the_sword_leader).enemies.front();
    enemy.id = 1000;
    enemy.cell = {6, 3};
    participants.push_back(std::move(enemy));
    rules::Battlefield ground{.width = 8, .height = 5};
    ground.terrain.resize(40);
    // Named first: GCC 16 misreports vectors built inside a temporary aggregate.
    const rules::Encounter encounter{.battlefield = ground, .participants = participants};
    const auto combat = module->create(encounter, 42);
    party->begin_combat();

    for (unsigned step = 0; step < 50 && combat->snapshot().actor != id; ++step)
    {
        const auto commands = combat->legal_commands();
        const auto next = std::ranges::find(commands, "quick", &rules::Command::verb);
        check(next != commands.end() && combat->submit(*next), "Advance to the fighter's turn");
    }

    const auto quantity = [&]
    {
        return party->member(id).character.inventory().find(arrows)->get().quantity;
    };

    check(party->change_combat_pack(*combat, id, arrows, PackAction::halve) && quantity() == 6,
          "The arrows are halved in the fight");
    auto report = combat->snapshot();
    const auto hero = std::ranges::find(report.combatants, id, &rules::CombatantView::id);
    const std::pair<std::uint64_t, unsigned> six_uses{arrows, 6};
    hero->item_uses_left.assign(1, six_uses);
    party->apply_combat(report);
    check(party->change_combat_pack(*combat, id, arrows, PackAction::join) && quantity() == 12,
          "The arrows are joined again");
    party->apply_combat(report);
    check(quantity() == 6, "The same report is kept again after the pack changed");
}

#ifndef PRODUCTION_BUILD
// The Admin Panel's tools during a fight: the member goes on with the numbers
// it would begin a fight with after the change, its turn goes on, and the party
// keeps the change.
void a_fight_takes_a_member_the_testing_tools_changed(const std::filesystem::path &folder)
{
    const auto party = new_party(folder, 2, "magic_user");
    const auto mage = party->state().slots[0];
    const auto fighter = party->state().slots[1];
    const auto content = load_original_content(folder, pool);
    CombatDemo fight(original::rules_module(load_original_content(folder, pool)));
    fight.campaign_party(party);
    fight.encounter(fight_ahead(folder, before_the_sword_leader), 42);

    const auto view_of = [&](MemberId member)
    {
        const auto state = fight.combat().snapshot();
        return *std::ranges::find(state.combatants, member, &rules::CombatantView::id);
    };

    const auto wait_for_turn = [&](MemberId member)
    {
        play_until(
            fight,
            [&]
            {
                return fight.combat().snapshot().actor == member;
            },
            [](const std::vector<rules::Command> &commands)
            {
                return commands.end();
            },
            "Play on to the member's turn");
        check(fight.combat().snapshot().actor == member, "The member's turn comes");
    };

    const auto offered = [&](std::string_view verb, std::string_view label)
    {
        const auto commands = fight.combat().legal_commands();

        const auto found =
            std::ranges::find_if(commands,
                                 [&](const rules::Command &command)
                                 {
                                     return command.verb == verb && command.label == label;
                                 });

        return found == commands.end() ? std::nullopt : std::optional{*found};
    };

    wait_for_turn(fighter);
    const auto before = fight.combat().snapshot();
    const auto first = view_of(fighter);
    int levels_taken = 0;

    while (party->sting_training(fighter).denial == TrainingDenial::none)
    {
        const auto hurt = view_of(fighter);

        fight.change_member_for_testing(fighter,
                                        [&]
                                        {
                                            party->train_by_sting(fighter, {});
                                        });

        ++levels_taken;
        const auto raised = view_of(fighter);
        check(raised.max_hit_points > hurt.max_hit_points &&
                  raised.hit_points - hurt.hit_points ==
                      raised.max_hit_points - hurt.max_hit_points,
              "A level's Hit Points are the fighter's at once");
        const auto live = original::Combatant::decode(raised.persistent.resources, pool);
        const auto fielded = party->participants();
        const auto anew = original::Combatant::decode(
            std::ranges::find(fielded, fighter, &rules::Participant::id)->character_profile, pool);
        check(live && anew && live->thac0 == anew->thac0 &&
                  live->saving_throws == anew->saving_throws && live->level == anew->level &&
                  live->class_levels == anew->class_levels && live->attacks == anew->attacks &&
                  live->attack_level == anew->attack_level &&
                  live->max_hit_points == anew->max_hit_points,
              "The fighter goes on with the numbers a new fight would give it");
    }

    check(levels_taken > 1 && party->member(fighter).character.sheet().level == levels_taken + 1,
          "The fighter rises to the end of its table in one fight");

    std::uint64_t arrows = 0;

    fight.change_member_for_testing(fighter,
                                    [&]
                                    {
                                        arrows = take_arrows(*party, content, fighter);
                                    });

    const auto ready = fight.combat().legal_commands();

    check(std::ranges::any_of(ready,
                              [&](const rules::Command &command)
                              {
                                  return command.verb == "ready" && command.inventory_id == arrows;
                              }),
          "An item given in the fight can be readied on the same turn");

    const auto after = fight.combat().snapshot();
    check(after.actor == before.actor && after.round == before.round &&
              std::ranges::equal(after.combatants, before.combatants, {}, &rules::CombatantView::id,
                                 &rules::CombatantView::id) &&
              view_of(fighter).initiative == first.initiative &&
              view_of(fighter).movement_feet == first.movement_feet,
          "The turn, its order and its movement go on as they were");

    fight.change_member_for_testing(
        mage,
        [&]
        {
            auto state = party->checkpoint();
            auto &member = state.roster.front();
            check(original::enable_all_test_spells(member.character.sheet(), member.vitals) > 0,
                  "The magic-user has a class spell list");
            member.vitals.spells_always_ready = true;
            party->restore(std::move(state));
        });

    const auto granted = party->memorized_spells(mage);
    check(!granted.empty() && party->memorized_spells(fighter).empty(),
          "A grant to one member leaves the others their own spells");

    for (unsigned turn = 0; turn < 2; ++turn)
    {
        wait_for_turn(mage);
        const auto cast = offered("cast", "Mirror Image");
        check(cast && fight.submit(*cast),
              "A level 1 magic-user casts the level 2 spell it was granted each turn");
        check(party->member(mage).vitals.spells_always_ready &&
                  party->memorized_spells(mage) == granted,
              "The cast uses nothing of the lasting grant up");
    }

    const auto kept = party->checkpoint();
    bool refused = false;
    try
    {
        fight.change_member_for_testing(fighter,
                                        [&]
                                        {
                                            (void)take_arrows(*party, content, fighter);
                                            throw std::runtime_error("refused");
                                        });
    }
    catch (const std::runtime_error &)
    {
        refused = true;
    }

    check(refused && party->in_combat() &&
              party->member(fighter).character.inventory().items().size() ==
                  kept.roster.back().character.inventory().items().size(),
          "A change that is refused leaves the party as it was, in its fight");

    wait_for_turn(fighter);
    check(fight.sting_victory(), "The original fight ends from the fighter's turn");

    if (fight.asking_to_continue())
    {
        fight.answer_continue(false);
    }

    check(!party->in_combat() &&
              party->member(fighter).character.sheet().level == levels_taken + 1 &&
              party->member(fighter).character.inventory().find(arrows) &&
              party->memorized_spells(mage) == granted,
          "The party goes on exploring with what the fight's changes gave it");
    check(party->rest() && party->memorized_spells(mage) == granted,
          "A rest leaves the lasting grant as it was");
}
#endif

// For the screen's check (goblin_bow.cmake): the party before each room.
void write_fixtures(const std::filesystem::path &folder, const std::filesystem::path &to)
{
    std::filesystem::create_directories(to);
    write_weapon_fixture(folder, to);
    for (const auto &[name, pose] : {std::pair{"bow_leaders.ogs", before_the_bow_leaders},
                                     std::pair{"sword_leader.ogs", before_the_sword_leader}})
    {
        const auto visit = stand_before(folder, pose);
        write_campaign_file(
            to / name, encode_campaign(*visit.party, &visit.town, campaign_asset_identity(folder)));
    }

    // The same guards a blow from falling, for the record opened in a fight,
    // and the first of them with a level to gain.
    const auto visit = stand_before(folder, before_the_sword_leader);
    auto wounded = visit.party->checkpoint();
    for (auto &member : wounded.roster)
    {
        member.vitals.hit_points = 1;
    }

    wounded.roster.front().experience = 10'000;
    visit.party->restore(std::move(wounded));
    write_campaign_file(to / "wounded.ogs", encode_campaign(*visit.party, &visit.town,
                                                            campaign_asset_identity(folder)));
}
} // namespace

int main()
{
    try
    {
        the_bow_poses_are_drawn_over_the_swordsman();
        other_icons_get_no_bow();
        const auto folder = test::installed_game_folder(pool);
        if (folder.empty())
        {
            std::cout << "Pool of Radiance's files are not here; the Slums' Goblin Leaders are "
                         "not checked.\n";
        }
        else if (const char *fixtures = std::getenv("OPENGOLD_GOBLIN_BOW_FIXTURES"))
        {
            write_fixtures(folder, fixtures);
        }
        else
        {
            each_leader_shows_the_weapon_it_holds(folder);
            combat_pack_survives_victory(folder);
            a_conjured_hammer_takes_a_place_and_is_kept_once(folder, original_pack_limit - 2,
                                                             MidFightSplit::allowed);
            a_conjured_hammer_takes_a_place_and_is_kept_once(folder, original_pack_limit - 1,
                                                             MidFightSplit::refused);
            a_conjured_hammer_takes_a_place_and_is_kept_once(folder, original_pack_limit - 2,
                                                             MidFightSplit::skipped);
            a_pack_change_forgets_the_kept_report(folder);
#ifndef PRODUCTION_BUILD
            a_fight_takes_a_member_the_testing_tools_changed(folder);
#endif
        }
        std::cout << "Goblin bow checks passed.\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
