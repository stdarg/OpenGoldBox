#ifndef OPENGOLD_TESTS_TOUR_ACCESS_H
#define OPENGOLD_TESTS_TOUR_ACCESS_H

#include "opengold/overland.h"
#include "opengold/random_treasure.h"
#include "opengold/rolf_tour.h"
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace opengold::test
{
// Test-only access to a town session: sets a script variable, such as a
// council commission's flag, that the test route cannot reach through the
// game, or reseeds the script's dice. The party must be idle between events.
struct TourAccess
{
    static por::Equipment valuable(const por::RolfTourSession &town, Coin kind, unsigned value)
    {
        return por::make_valuable(town, kind, value);
    }

    static void show_encounter_picture(por::RolfTourSession &town, Image picture)
    {
        town.picture_ = std::move(picture);
    }

    static void set_variable(por::RolfTourSession &town, por::EclAddress address,
                             std::uint16_t value)
    {
        town.machine_.bind_variable(address, value);
    }

    // Synthetic combat scripts start after Dark Queen's opening LOAD FILES.
    static void dark_queen_combat_set(por::RolfTourSession &town, unsigned set)
    {
        town.dark_queen_combat_set_ = set;
    }

    static void battle_award(por::RolfTourSession &town, unsigned total, const std::string &reward,
                             const rules::Snapshot &result)
    {
        town.encounters_.award_experience(town, total, reward, &result);
    }

    static unsigned loot_experience(por::RolfTourSession &town, const por::PendingLoot &loot,
                                    const por::PendingLoot *additional = nullptr)
    {
        return town.encounters_.treasure_experience(town, loot, additional);
    }

    // Run the Buck LOAD MONSTER handler with a known installed combat icon.
    static std::vector<rules::Participant>
    load_buck_monsters(por::RolfTourSession &town, std::uint16_t creature, unsigned count)
    {
        const auto current = town.current_script_;
        const auto bank = std::ranges::find_if(town.town_->script_banks,
                                               [](const auto &entry)
                                               {
                                                   return entry.second == 1;
                                               });
        if (bank == town.town_->script_banks.end())
        {
            throw std::logic_error("Missing Buck Rogers script disk one");
        }
        town.current_script_ = bank->first;
        const auto icon = town.town_->buck_rogers_icons.at(1).at(2); // first DAX directory ID
        por::EclRequest request;
        request.instruction = por::EclInstruction{
            0, 0, 0x0b, {{0, creature}, {0, static_cast<std::uint16_t>(count)}, {0, icon}}};
        town.encounters_.forget_staged();
        town.encounters_.stage_buck_rogers_creatures(town, request);
        town.current_script_ = current;
        return town.encounters_.staged_enemies_.empty() ? town.encounters_.staged_allies_
                                                        : town.encounters_.staged_enemies_;
    }

    // Takes the running event as the one that freed Secret's soul (cell 4CD9
    // set to 1 by script 99's SAVE, which a test cannot reach): the cell is
    // set while the party is idle, and this forgets it was set before.
    static void soul_freed_in_event(por::RolfTourSession &town)
    {
        town.won_cell_at_event_start_ = 0;
    }

    // Sets a script string, such as the training hall's class word.
    static void set_string(por::RolfTourSession &town, por::EclAddress address,
                           std::string_view value)
    {
        town.machine_.bind_string(address, value);
    }

    // Whether a training hall asks its script's question again, after Cancel.
    static bool hall_asks_again(const por::RolfTourSession &town)
    {
        return town.hall_service_.visiting() && town.snapshot_.host_choices.empty();
    }

    // A script's PLAY SOUND in the 256-color games (eclvm.pas, EclPlaySound),
    // for a sound no script near a test's party plays.
    static void play_sound(por::RolfTourSession &town, unsigned sound)
    {
        town.vga_.vga_play_sound(town, sound);
    }

    static void offer_shop_stock(por::RolfTourSession &town, std::vector<por::Equipment> stock)
    {
        town.shop_service_.shop_stock() = std::move(stock);
        town.shop_service_.enter_shop(town, 0, {});
    }

    static por::PendingLoot encounter_loot(const por::RolfTourSession &town, unsigned area,
                                           unsigned record, bool destroyed)
    {
        return town.encounter_loot(area, {record}, "disintegrate:loot", true,
                                   {{record, {}, destroyed}});
    }

    // Present a known item through the normal treasure-pile transaction.
    static void offer_loot(por::RolfTourSession &town, por::PendingLoot loot)
    {
        town.treasure_service_.add_loot(std::move(loot));
        town.treasure_service_.pile_loot(town);
        town.treasure_service_.open_treasure(town, 1, {}, {});
    }

    static void defer_loot(por::RolfTourSession &town, por::PendingLoot loot)
    {
        town.treasure_service_.add_loot(std::move(loot));
    }

    static void add_pile_item(por::RolfTourSession &town, por::Equipment item)
    {
        town.treasure_service_.add_to_pile(std::move(item));
    }

    static void set_dialogue(por::RolfTourSession &town, std::string dialogue)
    {
        town.snapshot_.dialogue = std::move(dialogue);
    }

    // A copy of the script machine, to try dice on without touching the session.
    static bool visiting_hall(const por::RolfTourSession &town)
    {
        return town.hall_service_.visiting();
    }

    static por::EclMachine machine(const por::RolfTourSession &town)
    {
        return town.machine_;
    }

    // The record a script reads of the member at `slot`.
    static por::EclHostReply character_reply(const por::RolfTourSession &town, PartySlot slot)
    {
        return town.character_reply(slot);
    }

    // The member the script takes as selected, and choosing it.
    static PartySlot selected_character(const por::RolfTourSession &town)
    {
        return town.selected_character();
    }

    static void select_character(por::RolfTourSession &town, PartySlot slot)
    {
        town.select_character(slot);
    }

    // Reloads the selected character's record from the party, as each event's
    // start does, for a test that changes the party between run_from calls.
    static void reload_selected_record(por::RolfTourSession &town)
    {
        for (const auto &write : town.character_reply(town.selected_character_).writes)
        {
            town.machine_.bind_variable(write.address, write.value);
        }
    }

    // Isolated protocol checks only: executes an actual instruction of the
    // installed script without claiming that its prerequisites were earned.
    static void inspect_instruction(por::RolfTourSession &town, unsigned script,
                                    std::uint32_t address)
    {
        for (const auto &[map, district] : town.town_->districts)
        {
            if (district->loaded_by(script))
            {
                town.change_area(map);
                break;
            }
        }
        town.machine_ = por::EclMachine(town.town_->programs.at(script));
        town.current_script_ = script;
        town.configure_town();
        town.bind_pose(town.snapshot_.pose);
        for (const auto &write : town.character_reply(town.selected_character_).writes)
        {
            town.machine_.bind_variable(write.address, write.value);
        }
        town.snapshot_.script_id = script;
        town.snapshot_.tour_finished = true;
        town.snapshot_.phase = por::TourPhase::running;
        town.event_stage_ = por::EventStage::none;
        town.delayed_request_ = 0;
        town.remaining_delay_ = 0;
        town.transition_ = false;
        town.pending_movement_.reset();
        town.event_checkpoint_.reset();
        if (!town.machine_.start_at_for_inspection(address))
        {
            throw por::EclError("Cannot inspect the requested script instruction");
        }
        town.advance(0);
    }

    // An original item list of the area that loads `map`, as its TREASURE gives it.
    static const std::vector<por::Equipment> &item_list(const por::RolfTourSession &town,
                                                        unsigned map, unsigned list)
    {
        return town.town_->districts.at(map)->treasure.at(list);
    }

    // The items a TREASURE of `count` random items gives, rolled with `roll`,
    // from the game's item types and words as the session's TREASURE builds them.
    static std::vector<por::Equipment> random_treasure(const por::RolfTourSession &town,
                                                       unsigned count, const por::DieRoller &roll)
    {
        return por::random_treasure(
            town.game(), count, roll, town.town_->item_templates, town.town_->item_words,
            town.uses_original_pool_rules() ? por::PoolTreasure::as_curse : por::PoolTreasure::own);
    }

    // The wilderness map the session travels, to plan a journey on.
    static const por::OverlandWorld &overland_world(const por::RolfTourSession &town)
    {
        return *town.town_->overland;
    }

    // The wilderness tiles, plain or as the healed valley shows them.
    static const std::vector<Image> &overland_tiles(const por::RolfTourSession &town, bool healed)
    {
        return healed ? town.town_->healed_overland_tiles : town.town_->overland_tiles;
    }

    // Everything the creatures of New Phlan and its districts carry into a fight.
    static std::vector<por::Equipment> creature_equipment(const por::RolfTourSession &town)
    {
        std::vector<por::Equipment> gear;
        const auto add = [&](const por::PhlanResources &area)
        {
            for (const auto &[record, creature] : area.encounter_creatures)
            {
                gear.insert(gear.end(), creature.equipment.begin(), creature.equipment.end());
            }
        };
        add(*town.town_);
        for (const auto &[map, district] : town.town_->districts)
        {
            add(*district);
        }
        return gear;
    }

    // What a won fight leaves of each creature record whose gear holds an item
    // of one of `types`, in each area that has such a creature.
    static std::vector<por::PendingLoot>
    loot_of_creatures_carrying(const por::RolfTourSession &town,
                               const std::vector<std::uint8_t> &types)
    {
        std::vector<por::PendingLoot> loot;
        for (const auto &[map, district] : town.town_->districts)
        {
            for (const auto &[record, creature] : district->encounter_creatures)
            {
                const bool carries = std::ranges::any_of(
                    creature.equipment,
                    [&](const por::Equipment &item)
                    {
                        return std::ranges::find(types, item.stored.type) != types.end();
                    });
                if (carries)
                {
                    loot.push_back(town.encounter_loot(map, {record}, "test loot", true));
                }
            }
        }
        return loot;
    }

    // The original's closing story, as read from the player's GAME.OVR.
    static const std::vector<std::string> &closing_story(const por::RolfTourSession &town)
    {
        return town.town_->closing_story;
    }

    // The service branch records a temple after its script offers healing.
    static void visit_temple(por::RolfTourSession &town)
    {
        town.remember_temple();
    }

    // Records a square of `map` as one the party has stood on.
    static void mark_visited(por::RolfTourSession &town, unsigned map, unsigned x, unsigned y)
    {
        const auto square = y * 16 + x;
        (map == town.current_area_ ? town.snapshot_.visited : town.visited_areas_[map]).set(square);
        (map == town.current_area_ ? town.snapshot_.seen : town.seen_areas_[map]).set(square);
    }

    // What the campaign's archives hold, with every district's.
    static const por::PhlanResources &resources(const por::RolfTourSession &town)
    {
        return *town.town_;
    }

    // An area script as the session runs it, with data/encounters' changes.
    static std::shared_ptr<const por::EclProgram> program(const por::RolfTourSession &town,
                                                          unsigned script)
    {
        return town.town_->programs.at(script);
    }

    // Isolate the extra save bytes from other changes made while exploring.
    static void discard_saved_door_edges(por::RolfTourSession &town)
    {
        town.doors_.roll_back(town.doors_.entrances(), town.doors_.wand_traps(), {});
    }

    // Stands the idle party on a square of its map, as a save made there would
    // have it: the area event saves start one step from squares that no walk
    // from the map's arrival reaches (behind secret or magically locked doors).
    static void place(por::RolfTourSession &town, por::PartyPose pose)
    {
        town.bind_pose(pose);
    }

    // A Buck Rogers ground-combat tile set's tiles, by its file.
    static std::size_t buck_rogers_tiles(const por::RolfTourSession &town, std::string_view file)
    {
        return town.town_->buck_rogers_tile_sets.at(std::string(file)).size();
    }

    // A district's map as the campaign loaded it.
    static const por::GeoMap &district_map(const por::RolfTourSession &town, unsigned map)
    {
        return *town.town_->districts.at(map)->map;
    }

    // Every script of the campaign, by its number.
    static const std::map<unsigned, std::shared_ptr<const por::EclProgram>> &
    programs(const por::RolfTourSession &town)
    {
        return town.town_->programs;
    }

    // Start an isolated service script indoors using the installed 3D district
    // and the same area-kind value its native LOAD FILES entry publishes.
    static void enter_indoor_map(por::RolfTourSession &town, unsigned map)
    {
        town.change_area(map);
        town.machine_.bind_variable(town.game_cell(por::ecl_in_3d_area), 1);
    }

    // The maps of the session's areas, by the script that loads each first.
    static std::map<unsigned, unsigned> area_scripts(const por::RolfTourSession &town)
    {
        std::map<unsigned, unsigned> scripts;
        for (const auto &[map, district] : town.town_->districts)
        {
            scripts.emplace(map, district->script);
        }
        return scripts;
    }

    // The maps `script` plays on: those it loads, or else one of its disk's,
    // or the root area (0) for a disk without any.
    static std::vector<unsigned> home_maps(const por::RolfTourSession &town, unsigned script)
    {
        if (town.game() == GoldBoxGame::dark_queen_of_krynn)
        {
            // Its scripts load any map; they are numbered from their map's on.
            const auto after = town.town_->districts.upper_bound(script);
            const auto first = town.town_->districts.begin();
            return {after == first ? first->first : std::prev(after)->first};
        }
        std::vector<unsigned> own;
        const auto &bank = town.town_->script_banks.find(script);
        std::optional<unsigned> same_disk;
        for (const auto &[map, district] : town.town_->districts)
        {
            if (district->loaded_by(script))
            {
                own.push_back(map);
            }
            if (!same_disk && bank != town.town_->script_banks.end() &&
                district->bank == bank->second)
            {
                same_disk = map;
            }
        }
        return own.empty() ? std::vector<unsigned>{same_disk.value_or(0)} : own;
    }

    // The party walks into `map` at `pose` as its script's entry has it.
    static void enter(por::RolfTourSession &town, unsigned map, por::PartyPose pose)
    {
        town.enter_script(town.town_->districts.at(map)->script, {map, pose});
    }

    // The party is taken into `script` on `map` at `pose`, as a NEW ECL that
    // no map of its own names would take it (Gateway's ending, script 28).
    static void enter_script(por::RolfTourSession &town, unsigned script, unsigned map,
                             por::PartyPose pose, unsigned previous_script = 0)
    {
        if (previous_script)
        {
            town.current_script_ = previous_script;
        }
        town.enter_script(script, {map, pose});
    }

    // The idle party runs `script` from `address`, an instruction boundary,
    // as an event: a test reaches a command no walk of the maps reaches at
    // the instruction where its setup begins (the ship fights of the solar
    // map's script and of the escape from the Mariposa). The script's entry
    // does not run; the party stays where it stands.
    static void run_from(por::RolfTourSession &town, unsigned script, std::uint32_t address)
    {
        const auto program = town.town_->programs.find(script);
        if (!town.can_leave() || program == town.town_->programs.end())
        {
            throw std::runtime_error("The party cannot run that script now");
        }
        town.machine_.switch_program(program->second);
        town.current_script_ = script;
        town.snapshot_.script_id = script;
        const auto bank = town.town_->script_banks.find(script);
        if (bank != town.town_->script_banks.end())
        {
            town.machine_.bind_variable(town.game_cell(por::ecl_script_bank),
                                        static_cast<std::uint16_t>(bank->second));
        }
        if (!town.machine_.start_at_for_inspection(address))
        {
            throw std::runtime_error("The script has no instruction there");
        }
        town.event_stage_ = por::EventStage::search;
        town.snapshot_.phase = por::TourPhase::running;
        ++town.snapshot_.revision;
        town.advance(0);
    }

    // Run a second event on the same map without EclInit clearing its visit flags.
    static void revisit_instruction(por::RolfTourSession &town, std::uint32_t address)
    {
        if (!town.can_leave() || !town.machine_.start_at_for_inspection(address))
        {
            throw std::runtime_error("Cannot revisit the installed event");
        }
        town.event_stage_ = por::EventStage::search;
        town.snapshot_.phase = por::TourPhase::running;
        ++town.snapshot_.revision;
        town.advance(0);
    }

    // Gives a detached copy its party while its script waits for an answer,
    // as the session it was copied from had it (attach_restored_party takes a
    // party only between events). The party must be in the copied session's state.
    static void rejoin_party(por::RolfTourSession &town, std::shared_ptr<CampaignParty> party)
    {
        town.campaign_ = std::move(party);
    }

    // The idle party stands on `map` with `script` in charge, whose entry has
    // not run: where run_from tries one stretch of a script by itself.
    static void stand_in_script(por::RolfTourSession &town, unsigned script, unsigned map,
                                por::PartyPose pose)
    {
        town.current_script_ = script;
        town.snapshot_.script_id = script;
        town.machine_.switch_program(town.town_->programs.at(script));
        town.arrive({map, pose});
    }

    // Replaces `script`'s program, so that run_from runs a test's own commands
    // with an installed campaign's resources.
    static void run_program(por::RolfTourSession &town,
                            std::shared_ptr<const por::EclProgram> program)
    {
        const auto start = program->entries()[4];
        town.machine_.switch_program(std::move(program));
        if (!town.machine_.start_at_for_inspection(start))
        {
            throw std::runtime_error("The test's program has no instruction there");
        }
        town.event_stage_ = por::EventStage::search;
        town.snapshot_.phase = por::TourPhase::running;
        ++town.snapshot_.revision;
        town.advance(0);
    }

    // Reseeds the script's dice, so a test can try an event on several rolls.
    static void seed_dice(por::RolfTourSession &town, std::uint32_t seed)
    {
        town.machine_.seed_random(seed);
    }
};
} // namespace opengold::test
#endif
