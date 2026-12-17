// Pools of Darkness's campaign (docs/PROJECT-REFERENCE.md): its script commands,
// and its opening played on the real files when Pools of Darkness' folder is
// found (installed_games.h).
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/combat_demo.h"
#include "opengold/creature_catalog.h"
#include "opengold/darkness_import.h"
#include "opengold/ecl.h"
#include "opengold/ecl_machine.h"
#include "opengold/game_census.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "opengold/pool_radiance.h"
#include "opengold/por_sound.h"
#include "opengold/map_catalog.h"
#include "original_creation_support.h"
#include "installed_games.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <memory>
#include <ranges>
#include <set>
#include <string>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::por::EclAddress;
using opengold::por::EclMachine;
using opengold::por::EclState;
using opengold::por::ExplorationCommand;
using opengold::por::TourPhase;
using opengold::test::check;

constexpr auto darkness_game = GoldBoxGame::pools_of_darkness;

std::filesystem::path darkness_folder()
{
    return opengold::test::installed_game_folder(darkness_game);
}

// A script of Pools of Darkness whose five entries run body, which is
// followed by EXIT.
std::shared_ptr<const opengold::por::EclProgram> script(std::vector<std::uint8_t> body)
{
    const auto start =
        static_cast<std::uint16_t>(opengold::por::ecl_memory(darkness_game).origin + 5 * 4);
    std::vector<std::uint8_t> record{0, 0};
    for (int entry = 0; entry < 5; ++entry)
    {
        record.insert(record.end(), {0x01, 0x01, static_cast<std::uint8_t>(start & 0xff),
                                     static_cast<std::uint8_t>(start >> 8)});
    }
    record.insert(record.end(), body.begin(), body.end());
    record.push_back(0x00);
    return std::make_shared<const opengold::por::EclProgram>(
        opengold::por::EclProgram::decode(record, "commands", darkness_game));
}

// YES NO (22h) asks and sets only the comparison: yes the equal flag. WAIT KEY
// (1Dh) waits for Enter. CLEAR AND EXIT (23h) clears the text and ends the
// script, though data follow it.
void the_new_commands_run()
{
    const EclAddress said_yes{0x0100};
    // YES NO; IF =; SAVE 7 to 100h.
    const std::vector<std::uint8_t> ask{0x22, 0x16, 0x09, 0x00, 0x07, 0x01, 0x00, 0x01};
    for (const std::size_t choice : {0U, 1U})
    {
        EclMachine machine(script(ask));
        machine.bind_variable(said_yes, 0);
        check(machine.start(4), "The script starts");
        const auto asked = machine.run();
        check(asked.state == EclState::waiting && asked.request &&
                  asked.request->choices == std::vector<std::string>{"YES", "NO"},
              "YES NO asks");
        check(machine.resume(asked.request->id, choice), "The player answers");
        check(machine.run().state == EclState::completed, "The script goes on to its end");
        check(machine.variable(said_yes) == (choice == 0 ? 7 : 0), "Yes compares equal, no not");
    }
    // WAIT KEY; CLEAR AND EXIT; then a byte no command starts with.
    EclMachine machine(script({0x1D, 0x23, 0xFF}));
    check(machine.start(4), "The script starts");
    const auto waiting = machine.run();
    check(waiting.state == EclState::waiting && waiting.request &&
              waiting.request->choices.size() == 1,
          "WAIT KEY waits for Enter");
    check(machine.resume(waiting.request->id, 0), "Enter goes on");
    const auto cleared = machine.run();
    check(cleared.state == EclState::waiting && cleared.request && cleared.request->clear,
          "CLEAR AND EXIT clears the text");
    check(machine.resume(cleared.request->id) && machine.run().state == EclState::completed,
          "and ends the script there");
}

// SUBTRACT stores its result in as many bytes as its destination's operand
// names, as the original's WriteGbvm does: 1 from a byte cell at 0 leaves
// 255 there, from a word cell 65535.
void arithmetic_stores_by_the_destinations_width()
{
    const EclAddress counter{0x0100};
    for (const std::uint8_t tag : {std::uint8_t{1}, std::uint8_t{3}})
    {
        // SUBTRACT 1 from the counter, into the counter.
        EclMachine machine(script({0x05, 0x00, 0x01, tag, 0x00, 0x01, tag, 0x00, 0x01}));
        machine.bind_variable(counter, 0);
        check(machine.start(4) && machine.run().state == EclState::completed,
              "The script subtracts and ends");
        check(machine.variable(counter) == (tag == 1 ? 255 : 65535),
              "A byte cell keeps a byte and a word cell a word");
    }
}

// Palace script 65, its wandering selector at 8B65h: after all eight
// groups have appeared, selecting the next must start a new cycle. This
// isolated script check stops at SETUP MONSTER, without fabricating combat.
void palace_wanderers_start_another_cycle()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; its palace selector is not read.\n";
        return;
    }
    const auto campaign = opengold::load_campaign(folder, darkness_game);
    const auto program = opengold::test::TourAccess::program(campaign, 65);
    const auto original =
        opengold::por::EclCatalog::load(folder, darkness_game).find({"ECL1.DAX", 65});
    check(original && original->raw() == program->raw(),
          "The palace correction preserves the user's original script bytes");
    EclMachine machine(program);
    for (unsigned address = 0; address < 0x800; ++address)
    {
        machine.bind_variable(EclAddress{static_cast<std::uint16_t>(address)}, 0);
    }
    constexpr EclAddress used_groups{0xA9};
    constexpr std::uint32_t selector = 0x8B65;
    const auto setup = program->instruction(0x8BE6).opcode;
    machine.enable_host(setup);
    machine.bind_variable(used_groups, 255);
    machine.seed_random(19);
    for (int encounter = 0; encounter < 32; ++encounter)
    {
        const auto before = machine.variable(used_groups);
        check(machine.start_at_for_inspection(selector), "The palace selector starts");
        const auto selected = machine.run(4000);
        check(selected.state == EclState::waiting && selected.request &&
                  selected.request->instruction && selected.request->instruction->opcode == setup,
              "The palace selects a group instead of looping after all groups were used");
        const auto after = machine.variable(used_groups);
        check(before == 255 ? after != 0 && (after & (after - 1)) == 0
                            : after != before && (after | before) == after,
              "The palace cycles its groups without repeating one within a cycle");
        opengold::por::EclHostReply stop;
        stop.exit = true;
        check(machine.resume_host(selected.request->id, stop), "The selector check ends");
    }
}

// The item words are in GAME.EXE: 125 slots of 21 bytes.
void the_item_words_are_in_the_game_program()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; its item words are not read.\n";
        return;
    }
    std::ifstream program(folder / "GAME.EXE", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(program), {}};
    const auto words = opengold::por::decode_item_words(
        opengold::por::unpack_sound_executable(bytes), darkness_game);
    check(words && words->size() == 126 && (*words)[1] == "Battle Axe" && (*words)[2] == "Hand Axe",
          "GAME.EXE names the item words");
}

// Its item types are numbered as Treasures' are (a long sword 18, the earlier
// games' halberd), so its monsters' items take their names from its words,
// plain ones too.
void the_monsters_items_are_named_by_their_words()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; its monsters' items are not named.\n";
        return;
    }
    const auto catalog = opengold::por::CreatureCatalog::load(folder, darkness_game);
    unsigned long_swords = 0;
    std::string misnamed;
    for (const auto &[id, creature] : catalog.all())
    {
        for (const auto &item : creature.equipment)
        {
            if (item.stored.type == 18)
            {
                ++long_swords;
                if (item.label().find("Long Sword") == std::string::npos)
                {
                    misnamed = item.label();
                }
            }
        }
    }
    check(long_swords > 0 && misnamed.empty(),
          "The monsters' long swords are named long swords: " + std::to_string(long_swords) +
              " found, " + misnamed);
}

std::size_t colours(const opengold::Image &image)
{
    std::set<std::uint32_t> seen;
    for (std::size_t p = 0; p + 3 < image.rgba.size(); p += 4)
    {
        seen.insert(image.rgba[p] << 16 | image.rgba[p + 1] << 8 | image.rgba[p + 2]);
    }
    return seen.size();
}

void the_area_map_is_drawn(opengold::por::RolfTourSession &session);
void the_area_restriction_hides_the_position(opengold::por::RolfTourSession &session);
void the_scripts_start_the_music(opengold::por::RolfTourSession &session);
void the_scripts_play_their_sound_effects(opengold::por::RolfTourSession &session);

// A new game runs script 16: map 16, New Phlan's docks, with wall set 1, the
// party at (15,0) facing west over picture 148, where Rolf, the portmaster,
// offers a tour. Declining it, he walks the party out, and the docks' walls are
// drawn in the wall set's own colors.
void the_opening_reaches_new_phlan()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; its opening is not played.\n";
        return;
    }
    auto session = opengold::load_campaign(folder, darkness_game);
    const auto settle = [&session]
    {
        for (int step = 0; step < 50 && session.snapshot().phase == TourPhase::running; ++step)
        {
            session.advance(1.0);
        }
    };
    const auto diagnostics = [&session]
    {
        return session.snapshot().diagnostic +
               (session.script_diagnostics().empty() ? "" : session.script_diagnostics().front());
    };
    settle();
    const auto &snapshot = session.snapshot();
    check(snapshot.area_id == 16, "New Phlan's docks are loaded: " + diagnostics());
    check(snapshot.dialogue.find("I AM ROLF, PORTMASTER") != std::string::npos &&
              snapshot.choices == std::vector<std::string>{"YES", "NO"},
          "Rolf offers a tour: " + diagnostics());
    check(session.picture().has_value() && session.picture()->width == 88 &&
              colours(*session.picture()) > 16,
          "Picture 148 shows Rolf in 256 colors");
    check(session.choose(snapshot.continue_ticket, 1), "The party declines");
    settle();
    check(session.snapshot().dialogue.find("THEN LET ME ESCORT YOU OUT") != std::string::npos,
          "Rolf walks the party out: " + diagnostics());
    for (int screen = 0; screen < 8 && session.snapshot().phase == TourPhase::awaiting_continue;
         ++screen)
    {
        check(session.choose(session.snapshot().continue_ticket, 0), "The words go on");
        settle();
    }
    check(session.snapshot().phase == TourPhase::completed, "The opening ends: " + diagnostics());
    // Two steps west from (15,0), then the steps of his table, to the gate's
    // street at (11,2) facing south.
    const auto pose = session.snapshot().pose;
    check(pose.x == 11 && pose.y == 2 && pose.facing == opengold::por::MapDirection::south,
          "Rolf leaves the party at (11,2) facing south");
    check(session.snapshot().footsteps > 0, "His steps are heard");
    check(session.script_diagnostics().empty(), "The opening needs nothing unsupported");
    const auto view = session.observe_view();
    // Behind the walls the daytime sky and ground (SKYGRND 1), not the other
    // games' flat sky: its top row holds more than one color.
    std::set<std::uint32_t> sky;
    for (std::size_t p = 0; p < std::size_t{view.width} * 4; p += 4)
    {
        sky.insert(view.rgba[p] << 16 | view.rgba[p + 1] << 8 | view.rgba[p + 2]);
    }
    check(sky.size() > 1, "The sky is Darkness's picture");
    check(colours(view) > 8, "The 3D view shows the docks' walls in 256 colors");
    check(session.explore(ExplorationCommand::turn_left), "The party turns");
    check(session.observe_view().rgba != view.rgba, "Turning shows another view");
    the_scripts_start_the_music(session);
    the_scripts_play_their_sound_effects(session);
    the_area_map_is_drawn(session);
    the_area_restriction_hides_the_position(session);
}

// A script's PLAY SOUND from 80h starts MUSIC.DAX's piece of that number less
// 80h, again from its start when it is the one playing (eclvm.pas,
// EclPlaySound; music.pas, StartMusic); any sound effect stops it, a script's
// or the party's footstep (music.pas, SendSoundCommand; explore.pas, StepForward).
void the_scripts_start_the_music(opengold::por::RolfTourSession &session)
{
    using opengold::test::TourAccess;
    const auto &snapshot = session.snapshot();
    check(!snapshot.music && snapshot.music_starts == 0, "No music plays on New Phlan's streets");
    TourAccess::play_sound(session, 0x82);
    check(snapshot.music == 2U && snapshot.music_starts == 1, "PLAY SOUND 82h starts piece 2");
    TourAccess::play_sound(session, 0x82);
    check(snapshot.music == 2U && snapshot.music_starts == 2, "The same piece starts again");
    TourAccess::play_sound(session, 0x88);
    check(snapshot.music == 8U, "PLAY SOUND 88h starts piece 8 in its place");
    TourAccess::play_sound(session, 1);
    check(snapshot.music == 8U, "Sound 1 is no effect and leaves the music");
    TourAccess::play_sound(session, 5);
    check(!snapshot.music, "A sound effect stops the music");
    TourAccess::play_sound(session, 0x81);
    const auto footsteps = snapshot.footsteps;
    for (int turn = 0; turn < 4 && snapshot.footsteps == footsteps; ++turn)
    {
        (void)session.explore(ExplorationCommand::forward);
        for (int step = 0; step < 50 && snapshot.phase == TourPhase::running; ++step)
        {
            session.advance(1.0);
        }
        (void)session.explore(ExplorationCommand::turn_left);
    }
    check(snapshot.footsteps != footsteps && !snapshot.music, "The party's footstep stops it");
}

// A script's PLAY SOUND of 2 to 12 plays that sound effect, ZOUNDS.DAX's
// record one less (eclvm.pas, EclPlaySound; sounddrv.pas, SoundCommand), the
// footstep (10) as the party's step does; 13 and 14 play nothing.
void the_scripts_play_their_sound_effects(opengold::por::RolfTourSession &session)
{
    using opengold::test::TourAccess;
    const auto &snapshot = session.snapshot();
    const auto sounds = snapshot.script_sounds;
    TourAccess::play_sound(session, 5);
    check(snapshot.script_sound == 5 && snapshot.script_sounds == sounds + 1,
          "PLAY SOUND 5 plays sound 5");
    TourAccess::play_sound(session, 5);
    check(snapshot.script_sounds == sounds + 2, "The same sound plays again");
    TourAccess::play_sound(session, 12);
    check(snapshot.script_sound == 12, "PLAY SOUND 12 plays sound 12");
    const auto footsteps = snapshot.footsteps;
    TourAccess::play_sound(session, 10);
    check(snapshot.footsteps == footsteps + 1 && snapshot.script_sounds == sounds + 3,
          "PLAY SOUND 10 plays the footstep");
    TourAccess::play_sound(session, 0x83);
    TourAccess::play_sound(session, 13);
    check(snapshot.script_sounds == sounds + 3 && !snapshot.music,
          "Sound 13 plays nothing but stops the music");
}

// Outside a dungeon (cell 22h at 0) the view is the area map as the original
// draws it: the tile set's big picture (240 for set 0, cell 3Ah) with the
// party's marker over its square (cells 25h and 26h), one 8-pixel cell each.
// Pools of Darkness's cell 1Ah (areaRestricted) hides the party's coordinates
// and refuses the area map while a script sets it (charhlp.pas,
// PrintPositionAndTime; explore.pas, the Area command).
void the_area_restriction_hides_the_position(opengold::por::RolfTourSession &session)
{
    using opengold::test::TourAccess;
    constexpr EclAddress area_restricted{0x1A};
    const auto before = session.script_variable(area_restricted);
    TourAccess::set_variable(session, area_restricted, 1);
    check(session.position_hidden(), "A restricted area hides the party's position");
    TourAccess::set_variable(session, area_restricted, 0);
    check(!session.position_hidden(), "Elsewhere the position shows");
    TourAccess::set_variable(session, area_restricted, before);
}

void the_area_map_is_drawn(opengold::por::RolfTourSession &session)
{
    using opengold::test::TourAccess;
    TourAccess::set_variable(session, EclAddress{0x22}, 0);
    TourAccess::set_variable(session, EclAddress{0x3A}, 0);
    TourAccess::set_variable(session, EclAddress{0x25}, 26);
    TourAccess::set_variable(session, EclAddress{0x26}, 6);
    const auto map = session.observe_view();
    check(map.width == 304 && map.height == 120 && colours(map) > 16,
          "The area map is picture 240, 38 by 15 squares, in its own colors");
    TourAccess::set_variable(session, EclAddress{0x25}, 25);
    const auto moved = session.observe_view();
    const auto square_differs = [&](unsigned column, unsigned row)
    {
        for (unsigned y = row * 8; y < row * 8 + 8; ++y)
        {
            for (unsigned x = column * 8; x < column * 8 + 8; ++x)
            {
                const auto at = (std::size_t{y} * map.width + x) * 4;
                if (!std::equal(map.rgba.begin() + at, map.rgba.begin() + at + 4,
                                moved.rgba.begin() + at))
                {
                    return true;
                }
            }
        }
        return false;
    };
    check(square_differs(26, 6) && square_differs(25, 6) && !square_differs(10, 10),
          "The marker moves with the party, the rest of the map stays");
}

// Every map of GEO1 is held by a script that loads it (LOAD FILES), so the
// walk (opengold_darkness_walk) walks them all; map 49 is in the file, but no
// script loads it.
void every_map_has_its_script()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; its maps are not counted.\n";
        return;
    }
    const auto session = opengold::load_campaign(folder, darkness_game);
    const auto scripts = opengold::test::TourAccess::area_scripts(session);
    const auto maps = opengold::por::MapCatalog::load(folder);
    std::vector<unsigned> without;
    for (const auto &[id, map] : maps.all())
    {
        if (!scripts.contains(id.record))
        {
            without.push_back(id.record);
        }
    }
    std::string missing;
    for (const auto map : without)
    {
        missing += " " + std::to_string(map);
    }
    check(without == std::vector<unsigned>{49}, "Every map has its script; without one:" + missing);
}

} // namespace

// A Secret of the Silver Blades character comes to Pools of Darkness as its
// LoadChar takes one in (saveload.pas, its legacy record): its levels, Hit
// Points, rolled Hit Points, experience and the spells it knew, under Pools
// of Darkness's rules; its items as they were, readied or
// not, but a bundle (type 73) left behind, boots of type 45 made +2 and a
// cloak of type 58 given displacement (effect 89); and its own platinum,
// gems and jewelry, not Pools of Darkness's 200 platinum.
void a_secret_character_comes_across()
{
    const auto darkness = darkness_folder();
    constexpr auto secret_game = GoldBoxGame::secret_of_the_silver_blades;
    const auto secret = opengold::test::installed_game_folder(secret_game);
    if (darkness.empty() || secret.empty())
    {
        std::cout << "Secret's or Pools of Darkness's files are not here; no one comes across.\n";
        return;
    }
    const auto secret_content = opengold::load_original_content(secret, secret_game);
    std::shared_ptr<const opengold::rules::CharacterRules> secret_creation =
        opengold::original::character_rules(opengold::original::default_aging, secret_game);
    opengold::CampaignParty first(opengold::original::rules_module(secret_content),
                                  secret_creation);
    opengold::CharacterCreator creator(secret_creation, 5);
    creator.select(opengold::rules::CreationField::race, "elf");
    creator.select(opengold::rules::CreationField::character_class, "fighter_magic_user");
    creator.name("Veteran");
    opengold::test::walk_original_creation(creator);
    const auto id = first.add_pc(creator.create_character());
    const auto item = [&](std::uint8_t type)
    {
        opengold::por::Equipment equipment;
        equipment.stored.type = type;
        equipment.stored.name_components = {type, 0, 0};
        // Its record's bytes, which its inventory key keeps: type and word.
        equipment.stored.raw[46] = equipment.stored.raw[47] = type;
        equipment.base = secret_content.item_types.at(type);
        return equipment;
    };
    constexpr std::uint8_t dagger = 4, boots = 45, cloak = 58, bundle = 73;
    for (const auto type : {dagger, boots, cloak, bundle})
    {
        first.take_item(id, item(type));
    }
    (void)first.equip(id, first.member(id).character.inventory().items().front().id);
    const auto &veteran = first.member(id);
    // OPENGOLD_SECRET_SAVE_FIXTURE writes the veteran's party, with money, as
    // a Secret save for the party screen's check (darkness_from_secret.cmake).
    if (const char *fixture = std::getenv("OPENGOLD_SECRET_SAVE_FIXTURE"))
    {
        auto wealth = first.state().wealth;
        wealth[static_cast<std::size_t>(opengold::Coin::platinum)] = 1234;
        wealth[static_cast<std::size_t>(opengold::Coin::gems)] = 6;
        wealth[static_cast<std::size_t>(opengold::Coin::jewelry)] = 2;
        first.set_wealth(wealth);
        opengold::write_campaign_file(
            fixture,
            opengold::encode_campaign(first, nullptr, opengold::campaign_asset_identity(secret)));
    }

    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, darkness_game);
    opengold::CampaignParty second(
        opengold::original::rules_module(opengold::load_original_content(darkness, darkness_game)),
        creation);
    const auto arrived =
        second.bring_across(veteran, opengold::secret_items_for_darkness(darkness),
                            opengold::CampaignParty::BroughtMoney{1234, 6, 2},
                            opengold::CampaignParty::ConvertedItems::readied_as_they_were);
    const auto &member = second.member(arrived);
    const auto &sheet = member.character.sheet();
    const auto &before = *veteran.character.sheet().original;
    check(sheet.original->class_levels == before.class_levels &&
              sheet.hit_points == veteran.character.sheet().hit_points &&
              sheet.original->rolled_hit_points == before.rolled_hit_points &&
              member.experience == veteran.experience &&
              opengold::original::game_of(sheet.identity) == darkness_game,
          "Its levels, Hit Points, rolled Hit Points and experience come along");
    const auto knows = [](const opengold::rules::CharacterSheet &s, int number)
    {
        return std::ranges::find(s.original->known_spells, number) !=
               s.original->known_spells.end();
    };
    for (const int number : before.known_spells)
    {
        check(knows(sheet, number), "It knows every spell it knew: " + std::to_string(number));
    }
    check(!before.known_spells.empty(), "The veteran knew spells");
    // The original's LoadChar copies Secret's attack level (byte 230) into
    // the known spells' place of Fire Touch (118, 318 here), so every one
    // brought across knew it (Bugs).
    constexpr int fire_touch = 318;
    check(!knows(sheet, fire_touch), "It does not learn Fire Touch from its attack level");
    const auto &items = member.character.inventory().items();
    check(items.size() == 3 && member.equipped.size() == 1,
          "Its dagger stays readied; its bundle stays behind");
    for (const auto &kept : items)
    {
        const auto &stored = member.item_sources.at(kept.id).stored;
        check(stored.type != boots || stored.magic_bonus == 2, "Its boots become +2");
        check(stored.type != cloak || stored.effect_codes[1] == 89, "Its cloak gives displacement");
    }
    const auto &wealth = second.state().wealth;
    check(wealth[static_cast<std::size_t>(opengold::Coin::platinum)] == 1234 &&
              wealth[static_cast<std::size_t>(opengold::Coin::gems)] == 6 &&
              wealth[static_cast<std::size_t>(opengold::Coin::jewelry)] == 2,
          "It keeps its own platinum, gems and jewelry");
}

// A Darkness session past its opening, with a party of the original rules
// whose members are made of `classes` in turn.
struct DarknessParty
{
    opengold::por::RolfTourSession session;
    opengold::original::Content content;
    std::shared_ptr<opengold::CampaignParty> party;
};

DarknessParty darkness_party(const std::filesystem::path &folder,
                             const std::vector<std::string> &classes)
{
    auto content = opengold::load_original_content(folder, darkness_game);
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, darkness_game);
    auto party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), creation);
    for (std::size_t n = 0; n < classes.size(); ++n)
    {
        opengold::CharacterCreator creator(creation, static_cast<unsigned>(40 + n));
        creator.select(opengold::rules::CreationField::race, "human");
        creator.select(opengold::rules::CreationField::character_class, classes[n]);
        creator.name("member " + std::to_string(n + 1));
        opengold::test::walk_original_creation(creator);
        (void)party->add_pc(creator.create_character());
    }
    auto session = opengold::load_campaign(folder, darkness_game);
    session.campaign_party(party);
    // Rolf's opening, declined, to its end.
    for (int step = 0; step < 200 && session.snapshot().phase != TourPhase::completed; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else
        {
            check(snapshot.phase == TourPhase::awaiting_continue, "The opening only asks");
            (void)session.choose(snapshot.continue_ticket, snapshot.choices.size() - 1);
        }
    }
    check(session.snapshot().phase == TourPhase::completed, "The opening ends");
    return {std::move(session), std::move(content), std::move(party)};
}

// Pools of Darkness's antiMagic (cell 2) bars casting in camp too: "cannot
// cast spells in this area" (camp.pas, CanDoSpellActivity), and the spell
// stays memorized; with the cell cleared the same spell is cast.
void magic_is_barred_in_camp_where_a_script_bars_it()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; no camp is barred.\n";
        return;
    }
    auto [session, content, party] = darkness_party(folder, {"cleric"});
    const auto cleric = party->state().slots[0];
    check(party->rest(), "The cleric rests to choose its spells");
    const auto options = party->spell_choice_options(cleric);
    std::vector<std::string> prepared;
    for (const auto &choice : options.preparation)
    {
        if (choice.id.find("cure_light_wounds") != std::string::npos)
        {
            prepared.push_back(choice.id);
        }
    }
    check(!prepared.empty(), "The cleric can memorize Cure Light Wounds");
    party->choose_spells(cleric, {{}, prepared});
    auto hurt = party->state();
    hurt.roster.front().vitals.hit_points = 1;
    party->restore(hurt);
    const auto cure = [&]
    {
        const auto actions = party->camp_actions(cleric);
        const auto found = std::ranges::find_if(actions,
                                                [](const opengold::rules::CampAction &action)
                                                {
                                                    return action.id.find("cure_light_wounds") !=
                                                           std::string::npos;
                                                });
        return found == actions.end() ? std::string() : found->id;
    };
    check(!cure().empty(), "Cure Light Wounds is memorized");
    constexpr EclAddress anti_magic{0x02};
    opengold::test::TourAccess::set_variable(session, anti_magic, 1);
    check(session.magic_barred(), "The script's cell bars magic");
    bool refused = false;
    try
    {
        session.cast_outside_combat(cleric, cleric, cure());
    }
    catch (const std::exception &error)
    {
        refused = std::string(error.what()).find("cast spells in this area") != std::string::npos;
    }
    check(refused, "No spell is cast in camp while magic is barred");
    check(!cure().empty() && party->member(cleric).vitals.hit_points == 1,
          "The spell stays memorized and nothing is healed");
    opengold::test::TourAccess::set_variable(session, anti_magic, 0);
    check(!session.magic_barred(), "Cleared, the cell bars nothing");
    session.cast_outside_combat(cleric, cleric, cure());
    check(party->member(cleric).vitals.hit_points > 1, "The cleric casts its cure again");
}

// Plays the session's script to its end: each question is answered with the
// next of `answers` (by its label), any other stop goes on, and every fight
// is won by the test, `dead_after` choosing for each fight the members it
// leaves dead. True when the game's win was shown on the way.
bool play_won_script(
    opengold::por::RolfTourSession &session, const opengold::original::Content &content,
    const std::shared_ptr<opengold::CampaignParty> &party, std::vector<std::string> answers,
    const std::function<std::vector<opengold::MemberId>(const opengold::CampaignEncounter &)>
        &dead_after)
{
    bool won_shown = false;
    for (int step = 0; step < 2000; ++step)
    {
        const auto &snapshot = session.snapshot();
        won_shown = won_shown || snapshot.game_won;
        switch (snapshot.phase)
        {
        case TourPhase::running:
            session.advance(1.0);
            break;
        case TourPhase::awaiting_continue:
        {
            const auto &choices = snapshot.choices;
            auto choice = std::size_t{0};
            if (choices.size() > 1)
            {
                check(!answers.empty(),
                      "The script asks only what the test answers: " + snapshot.dialogue);
                choice = static_cast<std::size_t>(std::ranges::find(choices, answers.front()) -
                                                  choices.begin());
                check(choice < choices.size(), "The script offers " + answers.front());
                answers.erase(answers.begin());
            }
            check(session.choose(snapshot.continue_ticket, choice), "The party answers");
            break;
        }
        case TourPhase::treasure:
            check(session.leave_treasure(snapshot.continue_ticket), "The party leaves the pile");
            break;
        case TourPhase::combat:
        {
            if (session.monster_picture())
            {
                check(session.start_encounter(), "The fight begins");
                break;
            }
            const auto &encounter = *session.pending_encounter();
            static constexpr std::array<unsigned, 5> wanderers{59, 6, 2, 8, 59};
            const auto tileset = session.script_variable(opengold::por::EclAddress{0x39});
            check(tileset < wanderers.size() && encounter.summoning_reserves.size() == 10 &&
                      encounter.summoning_reserves.front().definition.ends_with(
                          ":" + std::to_string(wanderers[tileset])),
                  "Pools stages ten original monsters from its current tile-set reserve table");
            const auto dead = dead_after(encounter);
            // The fight is set up as the game sets it up, then left: the
            // party is out of it again once `won` is gone.
            auto result = [&]
            {
                opengold::CombatDemo won(opengold::original::rules_module(content));
                won.campaign_party(party);
                won.encounter(encounter, 7);
                return won.combat().snapshot();
            }();
            result.outcome = opengold::rules::Outcome::victory;
            for (auto &unit : result.combatants)
            {
                if ((unit.side == opengold::rules::Side::opposition && unit.status != "waiting") ||
                    std::ranges::find(dead, unit.id) != dead.end())
                {
                    unit.dead = true;
                    unit.conscious = false;
                    unit.hit_points = 0;
                    unit.status = "dead";
                }
            }
            // The scripted fixture must put the requested casualties into
            // campaign state too. Changing only the display fields leaves
            // their persistent vitals alive and makes recovery checks vacuous.
            auto after = party->state();
            for (auto &unit : result.combatants)
            {
                if (std::ranges::find(dead, unit.id) != dead.end())
                {
                    unit.persistent.hit_points = 0;
                    unit.persistent.dead = true;
                    unit.persistent.description = "Dead.";
                    const auto member =
                        std::ranges::find(after.roster, unit.id, &opengold::PartyMember::id);
                    check(member != after.roster.end(), "The casualty belongs to the party");
                    member->vitals = unit.persistent;
                }
            }
            party->restore(std::move(after));
            check(session.resolve_combat(result), "The test wins the fight");
            break;
        }
        default:
            return won_shown;
        }
    }
    check(false, "The script ends");
    return won_shown;
}

// The finale's last words (ECL1:75 0x94D1): once Gothmenes falls the cells
// that barred magic and moved the to-hit rolls are cleared, and "a fog of
// pain lifts": the script sets each member it counts to its maximum Hit
// Points and its status to okay, so one Gothmenes' last stand left dead
// stands again, unscathed by a raising's cost. Reset the counter that
// Xoham's fight left at its beholders' number, so recovery includes the
// first member too. On the way, the last stand is fought under the script's bar
// on magic and its to-hit cells: the monsters 6 better, the party 7 worse
// (cells 1 and 2Fh; fxengine.pas, AttackRoll). Every fight's monsters break
// only as cell 1Bh, which the script sets to 100, allows (combatai.pas,
// CheckMorale): never. The party's movement modifier (cell 1Ch, which
// Moander's heart sets; here set by the test) is added to its movement in the
// next fight, whose end clears it (charhlp.pas, RecalcMovement; postcbt.pas).
void the_finale_stands_the_fallen_up()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; the finale is not played.\n";
        return;
    }
    auto [session, content, party] =
        darkness_party(folder, {"fighter", "fighter", "fighter", "fighter", "fighter", "fighter"});
    const auto members = party->state().slots;
    const auto first = members[0];
    const auto last = members[5];
    // The crystal's bearer, whose name the inner palace keeps (cells 303h
    // and 32Bh, ECL1:65 0x96B3), and Gothmenes' summons (cell 254h at FFh),
    // which script 75 begins at. The finale looks for the bearer member by
    // member until it finds the name (0x9817), so the name must be a member's.
    opengold::test::TourAccess::set_string(session, EclAddress{0x303}, "MEMBER 1");
    opengold::test::TourAccess::set_string(session, EclAddress{0x32B}, "MEMBER 1");
    opengold::test::TourAccess::set_variable(session, EclAddress{0x254}, 0xFF);
    opengold::test::TourAccess::set_variable(session, EclAddress{0x1CF}, 0xFF);
    constexpr EclAddress party_move_modifier{0x1C};
    constexpr std::uint16_t six_slower = 250;
    opengold::test::TourAccess::set_variable(session, party_move_modifier, six_slower);
    opengold::test::TourAccess::enter_script(session, 75, 65,
                                             {9, 7, opengold::por::MapDirection::south});
    bool last_stand_seen = false;
    std::vector<int> move_modifiers;
    const bool won = play_won_script(
        session, content, party, {"NO", "NO", "YES", "NO"},
        [&](const opengold::CampaignEncounter &encounter)
        {
            check(encounter.morale == 100, "The finale's monsters never break (cell 1Bh at 100)");
            move_modifiers.push_back(encounter.party_move_modifier);
            if (!encounter.no_magic)
            {
                return std::vector<opengold::MemberId>{};
            }
            last_stand_seen = true;
            check(encounter.party_to_hit == -7 &&
                      std::ranges::all_of(encounter.enemies,
                                          [](const opengold::rules::Participant &p)
                                          {
                                              return p.original_strength.to_hit == 6;
                                          }),
                  "The last stand's monsters are 6 better to hit, the party 7 worse");
            check(session.magic_barred(), "The last stand bars magic");
            return std::vector<opengold::MemberId>{first, last};
        });
    check(last_stand_seen, "Gothmenes makes his last stand");
    check(won, "The game is won");
    check(!session.magic_barred(), "The win lifts the bar on magic");
    check(move_modifiers.size() > 1 && move_modifiers.front() == six_slower &&
              std::ranges::all_of(move_modifiers | std::views::drop(1),
                                  [](int modifier)
                                  {
                                      return modifier == 0;
                                  }),
          "The first fight takes the movement modifier and its end clears it");
    for (const auto id : members)
    {
        if (id)
        {
            const auto &stood = party->member(id);
            check(!stood.vitals.dead &&
                      stood.vitals.hit_points == stood.character.sheet().hit_points,
                  "Every member, including the first, stands again whole after the last stand");
        }
    }
}

// The experience a member of a fresh two-fighter party gains from the award
// in Vala's cave (script 37) that a step from `pose` leads to: the first
// choice taken at each question, its fights won by the test, the gain counted
// from the last stop before the award.
unsigned award_in_valas_cave(const std::filesystem::path &folder, opengold::por::PartyPose pose)
{
    auto [session, content, party] = darkness_party(folder, {"fighter", "fighter"});
    const auto first = party->state().slots[0];
    opengold::test::TourAccess::enter_script(session, 37, 37, pose);
    for (int step = 0; step < 50 && !session.can_leave(); ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
            continue;
        }
        check(snapshot.phase == TourPhase::awaiting_continue &&
                  session.choose(snapshot.continue_ticket, 0),
              "The cave's entry only tells");
    }
    check(session.explore(ExplorationCommand::forward), "The party steps on");
    auto experience_before = party->member(first).experience;
    for (int step = 0; step < 500; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            if (snapshot.dialogue.find("The party gains experience.") != std::string::npos)
            {
                return party->member(first).experience - experience_before;
            }
            experience_before = party->member(first).experience;
            check(session.choose(snapshot.continue_ticket, 0), "The party answers");
        }
        else if (snapshot.phase == TourPhase::combat)
        {
            if (session.monster_picture())
            {
                check(session.start_encounter(), "The fight begins");
                continue;
            }
            auto result = [&]
            {
                opengold::CombatDemo won(opengold::original::rules_module(content));
                won.campaign_party(party);
                won.encounter(*session.pending_encounter(), 7);
                return won.combat().snapshot();
            }();
            result.outcome = opengold::rules::Outcome::victory;
            for (auto &unit : result.combatants)
            {
                if (unit.side == opengold::rules::Side::opposition && unit.status != "waiting")
                {
                    unit.dead = true;
                    unit.conscious = false;
                    unit.hit_points = 0;
                    unit.status = "dead";
                }
            }
            check(session.resolve_combat(result), "The test wins the fight");
            experience_before = party->member(first).experience;
        }
        else if (snapshot.phase == TourPhase::treasure)
        {
            check(session.leave_treasure(snapshot.continue_ticket), "The party leaves the pile");
            experience_before = party->member(first).experience;
        }
        else
        {
            break;
        }
    }
    check(false, "The step leads to an award");
    return 0;
}

// Pools of Darkness's AWARD EXPERIENCE counts its operand in hundreds and
// reads a word operand whole (eclvm.pas, EclAwardExperience; eclmenu.pas,
// GetEclVar): the Worldstone, taken once its hill giants fall (ECL1:37
// 0x886F, a byte of 250), gives each single-class member 25,000, and Vala's
// welcome to her fellow Blades (0x866C, a word of 500) 50,000. Secret's
// award is the operand itself.
void script_awards_count_in_hundreds()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; no award is counted.\n";
        return;
    }
    using opengold::por::MapDirection;
    check(award_in_valas_cave(folder, {9, 1, MapDirection::north}) == 25'000,
          "The Worldstone's award of 250 gives each member 25,000");
    check(award_in_valas_cave(folder, {2, 7, MapDirection::north}) == 50'000,
          "Vala's award of 500, a word, gives each member 50,000");
}

// Plays on through the script's words, each with its only answer, until the
// party may act again or a question waits for its answer.
void play_to_the_next_question(opengold::por::RolfTourSession &session)
{
    for (int step = 0; step < 100; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
            continue;
        }
        if (snapshot.phase != TourPhase::awaiting_continue || snapshot.choices.size() > 1)
        {
            return;
        }
        check(session.choose(snapshot.continue_ticket, 0), "The words go on");
    }
    check(false, "The script comes to a question or an end");
}

void answer(opengold::por::RolfTourSession &session, const std::string &label)
{
    const auto &snapshot = session.snapshot();
    const auto found = std::ranges::find(snapshot.choices, label);
    check(snapshot.phase == TourPhase::awaiting_continue && found != snapshot.choices.end(),
          "The script offers " + label + ": " + snapshot.dialogue);
    check(session.choose(snapshot.continue_ticket,
                         static_cast<std::size_t>(found - snapshot.choices.begin())),
          "The party answers " + label);
}

// In a camp a script's PROGRAM 9 offered, the party rests `chosen` while the
// cleric (its first member) memorizes Cure Light Wounds and the magic-user
// keeps its spells, then the cleric casts the cure on the hurt magic-user.
// Checks that only the chosen time passed and that the camp stays open.
void rest_and_cure_in_camp(opengold::por::RolfTourSession &session, opengold::CampaignParty &party,
                           std::chrono::minutes chosen)
{
    const auto cleric = party.state().slots[0];
    const auto magic_user = party.state().slots[1];
    const auto before = party.state().time_minutes;
    check(session.camp(chosen), "The camp rests as long as the party chooses");
    check(party.state().spell_rest.has_value(), "The rest asks for the casters' spells");
    std::vector<std::string> cures;
    for (const auto &choice : party.spell_choice_options(cleric).preparation)
    {
        if (choice.id.find("cure_light_wounds") != std::string::npos)
        {
            cures.push_back(choice.id);
        }
    }
    check(!cures.empty(), "The cleric can memorize Cure Light Wounds");
    party.choose_spells(cleric, {{}, cures});
    party.keep_rest_spells(magic_user);
    session.advance(0);
    play_to_the_next_question(session);
    check(session.snapshot().camp_offered &&
              party.state().time_minutes - before == static_cast<std::uint64_t>(chosen.count()),
          "The rest takes only the time chosen, and the camp stays open");
    auto hurt = party.state();
    hurt.roster[1].vitals.hit_points = 1;
    party.restore(hurt);
    const auto actions = party.camp_actions(cleric);
    const auto cure =
        std::ranges::find_if(actions,
                             [](const opengold::rules::CampAction &action)
                             {
                                 return action.id.find("cure_light_wounds") != std::string::npos;
                             });
    check(cure != actions.end(), "The rest memorized the cleric's cure");
    session.cast_outside_combat(cleric, magic_user, cure->id);
    check(party.member(magic_user).vitals.hit_points > 1, "The cleric's cure works in camp");
}

// The session as a save made now loads it, into a town freshly loaded from
// the game's files, with `party` restored from it.
opengold::por::RolfTourSession
saved_and_loaded(const std::filesystem::path &folder, opengold::por::RolfTourSession &session,
                 const std::shared_ptr<opengold::CampaignParty> &party)
{
    const auto creation =
        opengold::original::character_rules(opengold::original::default_aging, darkness_game);
    const auto template_town = opengold::load_campaign(folder, darkness_game);
    const auto bytes = opengold::encode_campaign(*party, &session, "camp-fixture", darkness_game);
    auto restored = opengold::decode_campaign(bytes, *creation, party->rule_module(),
                                              "camp-fixture", &template_town);
    party->restore(restored.party);
    auto loaded = std::move(*restored.town);
    loaded.attach_restored_party(party);
    return loaded;
}

// At peaceful Phlan's docks the Challenge Ship's captain warns that the
// voyage is one-way and offers the party a chance to prepare: PROGRAM 9
// (ECL1:24 0x869E) opens the camp, and the script goes on with his question
// (0x86A1) once the party leaves it (eclvm.pas, EclProgram and EnterCamp).
// Only the rest the party chooses takes time, and a save made in the camp
// loads back to it. NO leaves the party in Phlan; YES sails for the island,
// script 39.
void the_captain_offers_a_camp_before_the_voyage()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; the captain offers no camp.\n";
        return;
    }
    using opengold::por::MapDirection;
    using opengold::por::PartyPose;
    auto [session, content, party] = darkness_party(folder, {"cleric", "magic_user"});
    // Peaceful Phlan's entry (ECL1:24 0x8014) sends a party whose cell 2EEh
    // is zero to the Phlan of the war, script 16.
    opengold::test::TourAccess::set_variable(session, EclAddress{0x2EE}, 1);
    opengold::test::TourAccess::enter_script(session, 24, 16, {13, 1, MapDirection::north});
    play_to_the_next_question(session);
    // Rolf waits on the dock (13,0); his Challenge Ship takes the party two
    // squares east, to the captain.
    check(session.explore(ExplorationCommand::forward), "The party steps onto the dock");
    play_to_the_next_question(session);
    answer(session, "CHALLENGE SHIP");
    play_to_the_next_question(session);
    check(session.snapshot().phase == TourPhase::completed && session.snapshot().camp_offered &&
              session.snapshot().pose == PartyPose{15, 0, MapDirection::east},
          "The captain's invitation opens the camp beside his ship");
    const auto offered = session.detached_copy();
    const auto at_offer = party->checkpoint();
    const auto asks_to_sail = [&]
    {
        const auto &snapshot = session.snapshot();
        return snapshot.phase == TourPhase::awaiting_continue &&
               snapshot.dialogue.find("WILL YOU SAIL WITH ME") != std::string::npos &&
               snapshot.choices == std::vector<std::string>{"YES", "NO"};
    };

    session.decline_camp();
    play_to_the_next_question(session);
    check(asks_to_sail() && party->state().time_minutes == at_offer.time_minutes,
          "Leaving the camp at once takes no time and the captain asks");
    answer(session, "NO");
    play_to_the_next_question(session);
    // Rolf walks the party back to the passenger dock.
    check(session.can_leave() && session.snapshot().script_id == 24 &&
              session.snapshot().area_id == 16 &&
              session.snapshot().pose == PartyPose{13, 0, MapDirection::west},
          "Declining keeps the party in Phlan");

    session = offered.detached_copy();
    party->restore(at_offer);
    session.attach_restored_party(party);
    session = saved_and_loaded(folder, session, party);
    check(session.snapshot().camp_offered &&
              session.snapshot().pose == PartyPose{15, 0, MapDirection::east},
          "A save made in the captain's camp loads back to the camp");
    rest_and_cure_in_camp(session, *party, std::chrono::hours{8});
    session = saved_and_loaded(folder, session, party);
    check(session.snapshot().camp_offered, "A save made after a rest there keeps the camp");
    const auto rested = party->checkpoint();
    session.decline_camp();
    play_to_the_next_question(session);
    check(asks_to_sail() && party->state().time_minutes == rested.time_minutes,
          "Leaving the loaded camp after the rest asks the same question");
    answer(session, "YES");
    play_to_the_next_question(session);
    check(session.snapshot().script_id == 39, "Accepting sails for the island's script, record 39");
}

// The Moonsea towns' free inn (ECL1:27 0x80D4) opens the camp too, and the
// town's menu comes back from 0x80D7 once the party leaves it. A company of
// adventurers' camp in the wilderness (ECL1:25 0x8A8B) opens it and, with
// the map pane on (cell 24h, as the wilderness's entry sets it), ends the
// script after it; off the map pane it goes on to its EXIT. Elminster's
// REST in Limbo (ECL1:18 0x8565) still rests a night without a camp.
void the_inn_and_the_adventurers_open_the_camp()
{
    const auto folder = darkness_folder();
    if (folder.empty())
    {
        std::cout << "Pools of Darkness's files are not here; no inn opens a camp.\n";
        return;
    }
    auto [session, content, party] = darkness_party(folder, {"cleric", "magic_user"});
    constexpr EclAddress in_3d_area{0x22}, map_pane{0x24};
    // A town is entered from the wilderness's subroutine 0x8BA2, which turns
    // the map pane off and the 3D view on before NEW ECL 27.
    opengold::test::TourAccess::set_variable(session, in_3d_area, 1);
    opengold::test::TourAccess::set_variable(session, map_pane, 0);
    const auto in_town = session.detached_copy();
    const auto party_in_town = party->checkpoint();
    const auto back_in_town = [&]
    {
        session = in_town.detached_copy();
        party->restore(party_in_town);
        session.attach_restored_party(party);
    };
    const auto town_menu_after_the_inn = [&]
    {
        const auto &snapshot = session.snapshot();
        const auto machine = opengold::test::TourAccess::machine(session);
        const auto &trace = machine.trace();
        return snapshot.phase == TourPhase::awaiting_continue &&
               std::ranges::find(snapshot.choices, "INN") != snapshot.choices.end() &&
               !trace.empty() && trace.front() == 0x80D7;
    };
    const auto at_the_inn = [&]
    {
        opengold::test::TourAccess::run_from(session, 27, 0x8057);
        play_to_the_next_question(session);
        answer(session, "INN");
        play_to_the_next_question(session);
        check(session.snapshot().phase == TourPhase::completed && session.snapshot().camp_offered,
              "The inn's free room opens the camp");
    };
    at_the_inn();
    const auto before = party->state().time_minutes;
    session.decline_camp();
    play_to_the_next_question(session);
    check(town_menu_after_the_inn() && party->state().time_minutes == before,
          "Leaving the inn's camp at once takes no time and the town's menu returns");

    back_in_town();
    at_the_inn();
    rest_and_cure_in_camp(session, *party, std::chrono::hours{10});
    session = saved_and_loaded(folder, session, party);
    check(session.snapshot().camp_offered, "A save made in the inn's camp loads back to it");
    session.decline_camp();
    play_to_the_next_question(session);
    check(town_menu_after_the_inn(), "Leaving the inn's camp after a rest returns to the town");

    for (const bool pane_on : {true, false})
    {
        back_in_town();
        opengold::test::TourAccess::set_variable(session, map_pane, pane_on ? 1 : 0);
        opengold::test::TourAccess::run_from(session, 25, 0x8A48);
        play_to_the_next_question(session);
        answer(session, "YES");
        play_to_the_next_question(session);
        check(session.snapshot().phase == TourPhase::completed && session.snapshot().camp_offered,
              "The adventurers' hospitality opens the camp");
        const auto runs = session.snapshot().event_runs;
        session.decline_camp();
        play_to_the_next_question(session);
        const auto machine = opengold::test::TourAccess::machine(session);
        const auto &trace = machine.trace();
        check(session.can_leave() && (pane_on ? session.snapshot().event_runs == runs
                                              : !trace.empty() && trace.front() == 0x8A8E),
              pane_on ? "With the map pane on, the camp ends the adventurers' script"
                      : "Off the map pane, leaving the camp goes on to the script's EXIT");
    }

    back_in_town();
    const auto before_limbo = party->state().time_minutes;
    opengold::test::TourAccess::run_from(session, 18, 0x8565);
    play_to_the_next_question(session);
    check(!session.snapshot().camp_offered && party->state().time_minutes > before_limbo,
          "Elminster's REST rests a night without opening the camp");
}

int main()
{
    try
    {
        the_new_commands_run();
        arithmetic_stores_by_the_destinations_width();
        palace_wanderers_start_another_cycle();
        the_item_words_are_in_the_game_program();
        the_monsters_items_are_named_by_their_words();
        the_opening_reaches_new_phlan();
        every_map_has_its_script();
        a_secret_character_comes_across();
        magic_is_barred_in_camp_where_a_script_bars_it();
        the_finale_stands_the_fallen_up();
        script_awards_count_in_hundreds();
        the_captain_offers_a_camp_before_the_voyage();
        the_inn_and_the_adventurers_open_the_camp();
        std::cout << "Pools of Darkness passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
