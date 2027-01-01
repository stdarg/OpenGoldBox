// Unlimited Adventures: playing a design made with the construction kit
// (docs/PROJECT-REFERENCE.md, Playing a design; docs/CAMPAIGN-GUIDE.md, phase 8 step 1). No
// design ships with the kit, so the tests build one from the kit's own area
// templates (GEO.GLB) and game record (GAME.GLB), as the kit's design menu
// does: two dungeon areas with walls, doors and events of the kinds the
// session plays. The kit is read from its folder (installed_games.h). Run with
// --ua-walk to walk every square of every area and play every event and fight.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character_creator.h"
#include "opengold/coin_purse.h"
#include "opengold/combat_demo.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_spells.h"
#include "opengold/ua_design.h"
#include "opengold/ua_session.h"
#include "original_creation_support.h"
#include "installed_games.h"
#include "test_support.h"

#include <array>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::por::ExplorationCommand;
using opengold::por::MapDirection;
using opengold::por::TourPhase;
using opengold::test::check;
namespace ua = opengold::ua;
using Bytes = std::vector<std::uint8_t>;

// Where an area's chunks' data lie in the kit's 12,962-byte area record:
// FORM, AMOD, then HDR (290 bytes), MAP (576 squares of 6), ENCR (100 events
// of 20) and STRG (the text pool).
constexpr std::size_t header_at = 24, map_at = 322, events_at = 3786, texts_at = 5794;
constexpr std::size_t text_slots = 400;

// Six-bit text: letters 1 to 26, space to '?' as themselves, 0 the end.
Bytes pack_text(std::string_view text)
{
    std::vector<unsigned> codes;
    for (const char c : text)
    {
        codes.push_back(c >= 0x40 ? static_cast<unsigned>(c - 0x40) : static_cast<unsigned>(c));
    }
    codes.push_back(0);
    Bytes packed;
    std::uint32_t bits = 0;
    unsigned held = 0;
    for (const auto code : codes)
    {
        bits = bits << 6 | code;
        held += 6;
        while (held >= 8)
        {
            held -= 8;
            packed.push_back(static_cast<std::uint8_t>(bits >> held));
        }
    }
    if (held > 0)
    {
        packed.push_back(static_cast<std::uint8_t>(bits << (8 - held)));
    }
    return packed;
}

// An area of the test design, made from the kit's template as the area
// editor makes one.
class AreaBuilder
{
  public:
    explicit AreaBuilder(Bytes area) : bytes_(std::move(area))
    {
        rows_ = bytes_[header_at + 2];
        columns_ = bytes_[header_at + 3];
        // Every edge is a blocked wall of the first set's first graphic.
        for (unsigned n = 0; n < columns_; ++n)
        {
            side(n, 0, MapDirection::north, 0xE1);
            side(n, rows_ - 1, MapDirection::south, 0xE1);
        }
        for (unsigned n = 0; n < rows_; ++n)
        {
            side(0, n, MapDirection::west, 0xE1);
            side(columns_ - 1, n, MapDirection::east, 0xE1);
        }
    }

    // Entry point `entry` (1 to 8) at (x, y), facing 0, 2, 4 or 6.
    void entry(unsigned entry, unsigned x, unsigned y, unsigned facing)
    {
        const auto at = header_at + 0xE + 4 * (entry - 1);
        bytes_[at] = static_cast<std::uint8_t>(y);
        bytes_[at + 1] = static_cast<std::uint8_t>(x);
        bytes_[at + 2] = static_cast<std::uint8_t>(facing);
    }

    void wanderer(std::uint8_t monster)
    {
        bytes_[header_at + 0x106] = monster;
    }

    // The area's name, which the header holds at +76h.
    void name(std::string_view text)
    {
        std::ranges::copy(text, bytes_.begin() + static_cast<std::ptrdiff_t>(header_at + 0x76));
        bytes_[header_at + 0x76 + text.size()] = 0;
    }

    void side(unsigned x, unsigned y, MapDirection direction, std::uint8_t wall)
    {
        bytes_[map_at + (y * columns_ + x) * 6 + opengold::por::index(direction)] = wall;
    }

    // A wall seen from both of its squares.
    void wall(unsigned x, unsigned y, MapDirection direction, std::uint8_t wall)
    {
        side(x, y, direction, wall);
        side(static_cast<unsigned>(static_cast<int>(x) + opengold::por::step_x(direction)),
             static_cast<unsigned>(static_cast<int>(y) + opengold::por::step_y(direction)),
             opengold::por::reversed(direction), wall);
    }

    // Event `number` (1 to 100) on square (x, y), its 20 bytes given from
    // byte 0 on (the rest 0).
    void event(unsigned number, std::vector<unsigned> record,
               std::optional<std::pair<unsigned, unsigned>> square = {})
    {
        record.resize(20);
        for (std::size_t n = 0; n < 20; ++n)
        {
            bytes_[events_at + (number - 1) * 20 + n] = static_cast<std::uint8_t>(record[n]);
        }
        if (square)
        {
            bytes_[map_at + (square->second * columns_ + square->first) * 6 + 4] =
                static_cast<std::uint8_t>(number);
        }
    }

    void turning_penalty(std::uint8_t level)
    {
        bytes_[header_at + 0x107] = level;
    }

    // The rest encounter of the squares of zone `zone` (the header's four
    // bytes a zone from +2Eh): event `event`, `chance` in 100 every
    // `minutes` of rest.
    void rest_encounter(unsigned zone, unsigned minutes, unsigned event, unsigned chance)
    {
        const auto at = header_at + 0x2E + 4 * zone;
        bytes_[at] = static_cast<std::uint8_t>(minutes & 0xFF);
        bytes_[at + 1] = static_cast<std::uint8_t>(minutes >> 8);
        bytes_[at + 2] = static_cast<std::uint8_t>(event);
        bytes_[at + 3] = static_cast<std::uint8_t>(chance);
    }

    // Step event `slot` (0 to 7, the header's four bytes a slot from +4Eh):
    // event `event` every `steps` steps taken outside the zones in `zones_off`.
    void step_event(unsigned slot, unsigned steps, unsigned event, unsigned zones_off)
    {
        const auto at = header_at + 0x4E + 4 * slot;
        bytes_[at] = static_cast<std::uint8_t>(steps & 0xFF);
        bytes_[at + 1] = static_cast<std::uint8_t>(steps >> 8);
        bytes_[at + 2] = static_cast<std::uint8_t>(event);
        bytes_[at + 3] = static_cast<std::uint8_t>(zones_off);
    }

    // Whether the overhead map shows the area (bit 0 of the header's +7).
    void overhead_map(bool shown)
    {
        auto &flags = bytes_[header_at + 7];
        flags = static_cast<std::uint8_t>(shown ? flags | 1U : flags & ~1U);
    }

    // Square (x, y) lies in zone `zone` (its bits 2 to 4).
    void zone(unsigned x, unsigned y, unsigned zone)
    {
        auto &bits = bytes_[map_at + (y * columns_ + x) * 6 + 5];
        bits = static_cast<std::uint8_t>((bits & ~0x1CU) | zone << 2);
    }

    // Zone `zone`'s text, its slot a big-endian word of the header's eight
    // from +110h.
    void zone_text(unsigned zone, unsigned slot)
    {
        bytes_[header_at + 0x110 + 2 * zone] = static_cast<std::uint8_t>(slot >> 8);
        bytes_[header_at + 0x111 + 2 * zone] = static_cast<std::uint8_t>(slot & 0xFF);
    }

    [[nodiscard]] unsigned rows() const noexcept
    {
        return rows_;
    }

    [[nodiscard]] unsigned columns() const noexcept
    {
        return columns_;
    }

    // A text of the area's pool; its slot (1-based).
    unsigned text(std::string words)
    {
        texts_.push_back(std::move(words));
        return static_cast<unsigned>(texts_.size());
    }

    [[nodiscard]] Bytes finish() const
    {
        auto bytes = bytes_;
        Bytes packed;
        for (std::size_t slot = 0; slot < text_slots; ++slot)
        {
            Bytes text = slot < texts_.size() ? pack_text(texts_[slot]) : Bytes{};
            bytes[texts_at + 6 + slot] = static_cast<std::uint8_t>(text.size());
            packed.insert(packed.end(), text.begin(), text.end());
        }
        std::copy(packed.begin(), packed.end(), bytes.begin() + texts_at + 6 + text_slots);
        bytes[texts_at + 4] = static_cast<std::uint8_t>(packed.size() & 0xFF);
        bytes[texts_at + 5] = static_cast<std::uint8_t>(packed.size() >> 8);
        return bytes;
    }

  private:
    Bytes bytes_;
    unsigned rows_{}, columns_{};
    std::vector<std::string> texts_;
};

void write(const std::filesystem::path &path, const Bytes &bytes)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    check(file.good(), "The test design's file is written");
}

// Words of an event record: a text slot's two bytes, low first.
unsigned low(unsigned word)
{
    return word & 0xFF;
}

unsigned high(unsigned word)
{
    return word >> 8;
}

// The test design: areas 5 (the hall) and 6 (the cellar), and a game record
// that starts the party in the hall (docs/PROJECT-REFERENCE.md, The test design),
// written into `folder`.
std::filesystem::path build_test_design(const std::filesystem::path &kit,
                                        const std::filesystem::path &folder)
{
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    const ua::DesignFiles templates(kit, {});
    const auto blank = templates.data("GEO", 5);
    check(blank && blank->size() == 12962, "The kit has its dungeon template");

    AreaBuilder hall(*blank);
    hall.name("THE TEST HALL");
    hall.wanderer(0);
    hall.entry(1, 2, 2, 2);
    // The hall is safe to rest in, and its map is shown.
    hall.rest_encounter(0, 0, 0, 0);
    hall.overhead_map(true);
    hall.turning_penalty(2);
    hall.entry(2, 12, 11, 0);
    // A wall down the hall between columns 9 and 10, with a locked door at
    // row 5 and a door for the brass key (key 1) at row 12.
    for (unsigned y = 0; y < 16; ++y)
    {
        const std::uint8_t wall = y == 5 ? 0x23 : y == 12 ? 0x63 : 0xE2;
        hall.wall(9, y, MapDirection::east, wall);
    }
    // A pillar of the second set's walls, and an open doorway of the first.
    for (const auto direction :
         {MapDirection::north, MapDirection::east, MapDirection::south, MapDirection::west})
    {
        hall.wall(5, 8, direction, 0x06);
    }
    hall.wall(3, 12, MapDirection::north, 0x03);
    const auto welcome = hall.text("WELCOME TO THE TEST HALL, ^.");
    const auto key = hall.text("YOU FIND A BRASS KEY.");
    const auto chest = hall.text("OPEN THE CHEST?");
    const auto kobolds = hall.text("KOBOLDS ATTACK!");
    const auto fountain = hall.text("A FOUNTAIN.");
    const auto fountain_menu = hall.text("^DRINK ^LEAVE");
    const auto wiser = hall.text("YOU FEEL WISER.");
    const auto dart = hall.text("A DART TRAP!");
    const auto mayor = hall.text("WILL YOU HELP THE MAYOR?");
    const auto thanks = hall.text("THE MAYOR THANKS YOU.");
    const auto elsewhere = hall.text("YOU ARE ELSEWHERE.");
    const auto stairs = hall.text("GO DOWN THE STAIRS?");
    // 1: text, paused (bit 0 of byte 4), chained (byte 3) to 2.
    hall.event(1, {2, 0, 0, 2, 1, 0, 0, 0, low(welcome), high(welcome)}, {{2, 2}});
    // 2: a special item: quest flag 0 (the brass key) set.
    hall.event(2, {38, 0, 0, 0, low(key), high(key), 0, 0, 0});
    // 3: a yes/no question; yes runs 4, a treasure of 50 platinum and 3 gems.
    hall.event(3, {36, 0, 0, 0, low(chest), high(chest), 0, 0, 4, 0}, {{5, 2}});
    // Its items: ITEM.DAT's 17h, identified, and a random scroll.
    hall.event(4, {3, 0, 0, 0, 50, 0, 0, 0x80, 3, 0, 0, 0, 0x17, 0xFF});
    // 5: once only, three kobolds (MONST 1).
    hall.event(5, {1, 1, 0, 0, low(kobolds), high(kobolds), 0, 100, 3, 1}, {{8, 2}});
    // 6: a menu of two buttons: DRINK runs 7 (500 experience), LEAVE nothing.
    hall.event(6,
               {10, 0, 0, 0, low(fountain), high(fountain), 0, 0, low(fountain_menu),
                high(fountain_menu), 7, 0},
               {{2, 5}});
    hall.event(7, {26, 0, 0, 0, low(wiser), high(wiser), 0, 0, 0xF4, 0x01});
    // 8: a dart for one member at random, 1d4, half on a save.
    hall.event(8, {4, 0, 0, 0, low(dart), high(dart), 0, 0x18, 1, 1, 4, 0, 0, 0x40}, {{5, 5}});
    // 9: a quest's first stage (flag 1 at 0), accepted with Yes: 10 sets flag 2 to 7.
    hall.event(9, {35, 0, 0, 0, low(mayor), high(mayor), 0, 1 << 3, 1, 0, 10, 0}, {{8, 5}});
    hall.event(10, {16, 0, 0, 0, 1, 2, 7});
    // 11: once flag 2 is set (condition 1 on flag 2), the mayor's thanks.
    hall.event(11, {2, (1 << 3) | 1, 2, 0, 0, 0, 0, 0, low(thanks), high(thanks)}, {{4, 10}});
    // 12: a teleporter to (7, 13) facing south, with words on arrival.
    hall.event(12, {34, 0, 0, 0, 0, 0, 0, 0x08, 13, 7, low(elsewhere), high(elsewhere)}, {{2, 8}});
    // 13: a chain to 14, which passes an hour.
    hall.event(13, {23, 0, 0, 0, 0, 0, 0, 0, 14}, {{11, 2}});
    hall.event(14, {27, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0});
    // 15: the stairs: asked, to the cellar's entry point 1.
    hall.event(15, {11, 0, 0, 0, low(stairs), high(stairs), 0, 0x20, 0, 0, 0, 0, 1, 1, 6},
               {{12, 12}});
    // 16: one group of two, goblins (MONST 2) or orcs (3), picked at random.
    hall.event(16, {33, 0, 0, 0, 0, 0, 0, 100, 2, 2, 2, 3}, {{13, 8}});
    // 17: two kobolds out of doors (byte 8's bit 20h), on WILDCOM's field.
    hall.event(17, {1, 0, 0, 0, 0, 0, 0, 100, 0x22, 1}, {{6, 13}});
    // 18: two kobolds against the party and, as group 4, a goblin on its
    // side (byte 0Ah's bit 20h); two squares away (byte 0Eh's bits 60h).
    hall.event(18, {1, 0, 0, 0, 0, 0, 0, 100, 2, 1, 0x20, 0, 0, 0, 0x41, 2}, {{3, 14}});
    // 19: a thug (MONST 84) with his items; 20: one who keeps them (byte
    // 0Ch's bit 80h) where the party cannot die (40h).
    hall.event(19, {1, 0, 0, 0, 0, 0, 0, 100, 1, 84}, {{11, 5}});
    hall.event(20, {1, 0, 0, 0, 0, 0, 0, 100, 1, 84, 0, 0, 0xC0}, {{11, 7}});
    // 21: two kobolds starting north and south of the party (byte 10h's
    // bits 20h and 80h), a square away.
    hall.event(21, {1, 0, 0, 0, 0, 0, 0, 100, 2, 1, 0, 0, 0, 0, 0x20, 0, 0xA0}, {{7, 14}});
    // A wall a square west of it, which cuts the distance short that way.
    hall.wall(2, 14, MapDirection::west, 0xE1);
    // 22: two kobolds where no one may cast (byte 0Eh's bit 80h).
    hall.event(22, {1, 0, 0, 0, 0, 0, 0, 100, 2, 1, 0, 0, 0, 0, 0x80}, {{1, 13}});
    // Two loads of the kit's skeleton, the second with one allied copy.
    hall.event(39, {1, 0, 0, 0, 0, 0, 0, 100, 3, 18, 0x20, 0, 0, 0, 1, 18, 0, 0, 0x40}, {{12, 14}});
    const auto found = hall.text("FOUND BY SEARCHING.");
    const auto missed = hall.text("NO SEARCH.");
    hall.event(23, {2, 0, 0, 24, 1, 0, 0, 0, low(welcome), high(welcome)}, {{10, 14}});
    hall.event(24, {2, 6 << 3, 0, 25, 0, 0, 0, 0, low(found), high(found)}, {{11, 14}});
    hall.event(25, {2, 7 << 3, 0, 0, 0, 0, 0, 0, low(missed), high(missed)});
    hall.event(26, {9, 0, 0, 24, 7, 0, 0, 0}, {{13, 14}});

    const auto trap_seen = hall.text("THE GLYPH IS VISIBLE.");
    const auto trap_hidden = hall.text("THE GLYPH IS HIDDEN.");
    hall.event(34, {2, 12 << 3, 0, 35, 0, 0, 0, 0, low(trap_seen), high(trap_seen)}, {{14, 9}});
    hall.event(35, {2, 13 << 3, 0, 0, 0, 0, 0, 0, low(trap_hidden), high(trap_hidden)});

    hall.event(27, {26, 0, 0, 0, 0, 0, 0, 0, 101}, {{14, 12}});
    hall.event(28, {26, 0, 0, 0, 0, 0, 0, 4, 101}, {{14, 11}});
    hall.event(29, {3, 0, 0, 0, 100}, {{14, 10}});
    write(folder / "GEO005.DAT", hall.finish());

    AreaBuilder cellar(*blank);
    cellar.entry(1, 1, 1, 2);
    const auto damp = cellar.text("THE CELLAR IS DAMP.");
    const auto statue = cellar.text("A STATUE.");
    const auto statue_menu = cellar.text("^TOUCH IT ^PRAY ^LEAVE");
    const auto zap = cellar.text("IT BURNS!");
    // 1: words that need no Return.
    cellar.event(1, {2, 0, 0, 0, 0, 0, 0, 0, low(damp), high(damp)}, {{1, 1}});
    // 2: back up the stairs to the hall's entry point 2.
    cellar.event(2, {11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 5}, {{6, 6}});
    // 3: a list: TOUCH IT burns everyone for 1d2; PRAY gives the selected
    // member 100 experience; LEAVE nothing.
    cellar.event(3,
                 {21, 0, 0, 0, low(statue), high(statue), 0, 0, low(statue_menu), high(statue_menu),
                  4, 5, 0},
                 {{3, 3}});
    cellar.event(4, {4, 0, 0, 0, low(zap), high(zap), 0, 0, 1, 1, 2});
    cellar.event(5, {26, 0, 0, 0, 0, 0, 0, 4, 100});
    // 6: rats break a rest in the cellar, at its first hour.
    const auto rats = cellar.text("RATS SCURRY OVER THE SLEEPERS.");
    cellar.event(6, {2, 0, 0, 0, 0, 0, 0, 0, low(rats), high(rats)});
    cellar.rest_encounter(0, 60, 6, 100);
    cellar.overhead_map(false);
    // 7: a draft every third step taken in the cellar's zone 0 (step event 1).
    const auto draft = cellar.text("A DRAFT CHILLS THE PARTY.");
    cellar.event(7, {2, 0, 0, 0, 0, 0, 0, 0, low(draft), high(draft)});
    cellar.step_event(0, 3, 7, 0);
    // 8 and 9: the adventure's end, its words and then the utilities' end.
    const auto over = cellar.text("THE TEST IS OVER. WELL DONE.");
    cellar.event(8, {2, 0, 0, 9, 0, 0, 0, 0, low(over), high(over)}, {{8, 8}});
    cellar.event(9, {16, 0, 0, 0, 0x10});
    write(folder / "GEO006.DAT", cellar.finish());

    // Area 7, the town: a square of each service and test along row 1.
    AreaBuilder town(*blank);
    town.name("THE TEST TOWN");
    town.entry(1, 1, 3, 2);
    const auto hall_words = town.text("THE TRAINING HALL.");
    const auto tale = town.text("THEY SAY THE MAYOR HIDES GOLD.");
    const auto drinks = town.text("^ALE ^WINE ^SPIRITS");
    const auto blessing = town.text("THE PRIESTS BLESS YOU.");
    const auto market = town.text("THE TOWN SQUARE.");
    const auto guide = town.text("THE GUIDE LEADS YOU.");
    const auto arrived = town.text("HERE YOU ARE.");
    const auto joins = town.text("A WARRIOR JOINS YOU.");
    const auto speaks = town.text("THE WARRIOR NODS.");
    const auto leaves = town.text("THE WARRIOR LEAVES.");
    const auto strangers = town.text("STRANGERS APPROACH.");
    const auto greet = town.text("THE STRANGERS GREET YOU.");
    const auto door = town.text("A STUCK DOOR.");
    const auto gives = town.text("THE DOOR GIVES WAY.");
    const auto toll = town.text("A TOLL OF 5 PLATINUM.");
    const auto paid = town.text("THE TOLL IS PAID.");
    const auto ask = town.text("THE PASSWORD?");
    const auto answer = town.text("SWORDFISH");
    const auto pass = town.text("PASS, FRIEND.");
    const auto wrong = town.text("BEGONE.");
    // 1: a hall training fighters (bit 08h) at rate 10, 1,000 platinum.
    town.event(1, {6, 0, 0, 0, low(hall_words), high(hall_words), 0, 0, 0x08, 10}, {{1, 1}});
    // 2: a tavern with drinks (20h) and a brawl (10h), one tale, the brawl
    // event 3: a kobold.
    town.event(2, {7, 0, 0, 0, 0, 0, 0,           0x30,         low(tale), high(tale),
                   0, 0, 0, 0, 0, 0, low(drinks), high(drinks), 3,         0},
               {{2, 1}});
    town.event(3, {1, 0, 0, 0, 0, 0, 0, 100, 1, 1});
    // 4: a shop at rate 10 selling ITEM.DAT 1 to 3 (row 0, bits 0 to 2).
    town.event(4, {8, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0x07}, {{3, 1}});
    // 5: a temple of level 7 at rate 10 taking donations (08h); a tithe of
    // 100 platinum runs 6.
    town.event(5, {9, 0, 0, 0, 7, 10, 0, 8, 100, 0, 0, 0, 6}, {{4, 1}});
    town.event(6, {34, 0, 0, 0, 0, 0, 0, 0x08, 13, 7, low(blessing), high(blessing)});
    // 7: a vault; 8: an inn.
    town.event(7, {24}, {{5, 1}});
    town.event(8, {29}, {{6, 1}});
    // 9: a small town with every service: temple level 7 (byte 9's top bits)
    // at rate 10 (byte 0Ch), the hall's fighters, the shop at rate 10 selling
    // item 1 (its last mask), a tale for the pub.
    town.event(9, {22,   0,    0,         0,         low(market), high(market), 0,
                   0x3F, 0x08, 0xE0 | 10, low(tale), high(tale),  10,           0,
                   0,    0,    0,         0,         0,           0x01},
               {{7, 1}});
    // 10: a guided tour from (8, 3) facing east (bit 10h, facing 2 in bits 2
    // and 3): forward, turn right, forward; words at steps 0 and 3.
    town.event(10, {12, 0, 0, 0, 3, 8, 3,          0x14,        0x3B,         0,
                    0,  0, 0, 0, 0, 3, low(guide), high(guide), low(arrived), high(arrived)},
               {{8, 1}});
    // 11: the kit's NPC 70h joins at half its Hit Points; 12: its words; 13:
    // it leaves.
    town.event(11, {13, 0, 0, 0, low(joins), high(joins), 0, 0, 0x70, 50}, {{9, 1}});
    town.event(12, {14, 0, 0, 0, 0, 0x70, 0, 0, low(speaks), high(speaks)}, {{10, 1}});
    town.event(13, {32, 0, 0, 0, low(leaves), high(leaves), 0, 0, 0x70}, {{11, 1}});
    // 14: strangers two squares off: Approach closes in, Retreat flees, Fight
    // (3) and Talk (15) only when near; at range 0 they talk.
    town.event(
        14,
        {15, 0, 0,  0, low(strangers), high(strangers), 0, 1, 6, 0x08, 0x0D, 0x1B, 0, 0x1C, 4, 0,
         0,  3, 15, 0},
        {{12, 1}});
    town.event(15, {2, 0, 0, 0, 0, 0, 0, 0, low(greet), high(greet)});
    // 16: who tries Strength (test 2) against 3 (40h), once; success chains
    // to 17, 10 experience.
    town.event(16,
               {18, 0, 0, 0, low(door), high(door), 0, 0x48, 3, 1, 4, 0, 0, low(gives), high(gives),
                0, 17},
               {{13, 1}});
    town.event(17, {26, 0, 0, 0, 0, 0, 0, 0, 10});
    // 18: who pays 5 platinum (currency 3).
    town.event(18,
               {19, 0, 0, 0, low(toll), high(toll), 0, 0x0C, 5, 0, 0, 0, 0, low(paid), high(paid)},
               {{14, 1}});
    // 19: a password, two tries.
    town.event(19, {20,        0,          0,           0,           low(ask),
                    high(ask), 0,          0,           low(answer), high(answer),
                    0,         low(wrong), high(wrong), low(pass),   high(pass),
                    0,         0,          0,           0,           2},
               {{1, 3}});
    // Item 70 costs 2,000 platinum before the highest shop multiplier.
    town.event(24, {8, 0, 0, 0, 0, 10}, {{6, 3}}); // Standard-rate shop services.
    town.event(23, {8, 0, 0, 0, 0, 19, 0, 0, 0x80, 0, 1}, {{5, 3}});
    town.event(22, {9, 0, 0, 0, 4, 12}, {{4, 3}}); // Fourth level, double the usual fee.
    town.event(25, {9, 0, 0, 0, 7, 0}, {{7, 3}});  // Standalone, level seven and free: Repair.
    town.event(20, {9, 0, 0, 0, 5, 0}, {{2, 3}});  // Free cures through fifth level.
    town.event(21, {9, 0, 0, 0, 5, 10}, {{3, 3}}); // Standard price, fifth level.
    // The kit's other doors, east from column 5: a wizard lock (row 5), a
    // false door (7), a secret door (9) and a locked secret door (11).
    town.wall(5, 5, MapDirection::east, 0x43);
    town.wall(5, 7, MapDirection::east, 0xF3);
    town.wall(5, 9, MapDirection::east, 0x13);
    town.wall(5, 11, MapDirection::east, 0x33);
    write(folder / "GEO007.DAT", town.finish());

    // Area 1, the wilds: the kit's overland template, a forest's zone with
    // its text east of the start, and a wall.
    const auto wild_template = templates.data("GEO", 1);
    check(wild_template.has_value(), "The kit has its overland template");
    AreaBuilder wilds(*wild_template);
    wilds.name("THE TEST WILDS");
    wilds.wanderer(84);
    wilds.event(1, {1, 0, 0, 0, 0, 0, 0, 100, 2, 1}, {{9, 9}});
    wilds.entry(1, 5, 5, 2);
    const auto forest = wilds.text("THE FOREST IS DARK.");
    wilds.zone_text(1, forest);
    for (unsigned x = 8; x < 12; ++x)
    {
        wilds.zone(x, 5, 1);
    }
    // A wall south of (5, 5), and one between (5, 6) and (6, 6).
    wilds.side(5, 5, MapDirection::south, 0xE1);
    wilds.wall(6, 6, MapDirection::west, 0xE1);
    write(folder / "GEO001.DAT", wilds.finish());

    const auto settings = templates.data("GAME", 1);
    check(settings && settings->size() == 388, "The kit has its game record");
    auto game = *settings;
    const std::string_view title = "Test Design";
    std::fill_n(game.begin(), 0x20, std::uint8_t{0});
    std::copy(title.begin(), title.end(), game.begin());
    game[0x30] = 5;
    game[0x31] = 1;
    // A new character's start: 20,000 experience, 75 platinum, 2 gems, 1
    // jewel and the first set of equipment.
    const auto put_long = [&game](std::size_t at, std::uint32_t value)
    {
        for (std::size_t n = 0; n < 4; ++n)
        {
            game[at + n] = static_cast<std::uint8_t>(value >> (8 * n));
        }
    };
    put_long(0x20, 20000);
    put_long(0x24, 75);
    put_long(0x28, 2);
    put_long(0x2C, 1);
    game[0x32] = 1;
    write(folder / "GAME001.DAT", game);
    return folder;
}

// Each check builds its own design, named for it, in the folder it runs in
// (its build's), as the checks and the builds' suites run at once.
std::filesystem::path temporary_design(std::string_view name)
{
    return std::filesystem::current_path() / name;
}

std::optional<std::filesystem::path> kit_folder()
{
    const auto folder =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::unlimited_adventures);
    return ua::is_kit_folder(folder) ? std::optional(folder) : std::nullopt;
}

// A party made under the kit's rules: human members of `classes`, named for
// their class and place (FIGHTER 1).
std::shared_ptr<opengold::CampaignParty>
new_party(const opengold::original::Content &content,
          const std::vector<std::string> &classes = std::vector<std::string>(6, "fighter"),
          std::shared_ptr<const opengold::rules::CharacterRules> creation = {},
          const std::vector<std::string> &races = {})
{
    if (!creation)
    {
        creation = opengold::original::character_rules(opengold::original::default_aging,
                                                       GoldBoxGame::unlimited_adventures);
    }
    auto party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), creation);
    for (unsigned n = 0; n < classes.size(); ++n)
    {
        opengold::CharacterCreator creator(creation, 90 + n);
        creator.select(opengold::rules::CreationField::race, n < races.size() ? races[n] : "human");
        creator.select(opengold::rules::CreationField::character_class, classes[n]);
        std::string name = classes[n] == "magic_user" ? "MAGE" : classes[n];
        std::ranges::transform(name, name.begin(),
                               [](char c)
                               {
                                   return static_cast<char>(std::toupper(c));
                               });
        creator.name(name + " " + std::to_string(n + 1));
        for (const bool roll : {false, false, false, true, false, false})
        {
            if (roll)
            {
                creator.roll();
            }
            creator.next();
        }
        (void)party->add_pc(creator.create_character());
    }
    party->select(opengold::PartySlot{0});
    return party;
}

// A long rest, every caster keeping the spells it had.
void rest(opengold::CampaignParty &party)
{
    (void)party.rest();
    while (party.state().spell_rest)
    {
        party.keep_rest_spells(party.state().spell_rest->members.front());
    }
}

// The fight played to its end, or for that many commands, every turn the
// computer's.
opengold::rules::Snapshot fight(const opengold::CampaignEncounter &encounter,
                                const std::shared_ptr<opengold::CampaignParty> &party,
                                const opengold::original::Content &content, int commands = 3000,
                                opengold::MemberId escapee = {})
{
    opengold::CombatDemo combat(opengold::original::rules_module(content));
    combat.campaign_party(party);
    combat.encounter(encounter, 7);
    for (int command = 0; command < commands &&
                          combat.combat().snapshot().outcome == opengold::rules::Outcome::ongoing;
         ++command)
    {
        const auto &state = combat.combat();
        const auto snapshot = state.snapshot();
        const auto actor = std::ranges::find(snapshot.combatants, snapshot.actor,
                                             &opengold::rules::CombatantView::id);
        const bool member =
            actor != snapshot.combatants.end() && actor->side == opengold::rules::Side::party;
        if (escapee && snapshot.actor == escapee)
        {
            const auto legal = state.legal_commands();
            const auto leave = std::ranges::find(legal, "flee", &opengold::rules::Command::verb);
            if (leave != legal.end() && combat.submit(*leave))
            {
                continue;
            }
        }
        const auto chosen =
            member ? opengold::choose_quick_command(state, false, opengold::Searching::everyone)
                   : opengold::choose_demo_command(state, opengold::Searching::everyone);
        if (!combat.submit(chosen))
        {
            break;
        }
    }
    return combat.combat().snapshot();
}

// Plays what the square's events ask until they end: the answer named in
// `answers` where one fits, else the first choice (the last after a menu
// came back twice), and every fight; a member too laden to take treasure
// hands the taking to the next.
struct Player
{
    ua::UaSession &session;
    std::shared_ptr<opengold::CampaignParty> party;
    const opengold::original::Content &content;
    std::vector<std::string> answers;
    // What is typed where an event asks; "0" once they run out.
    std::vector<std::string> typed;
    std::vector<std::string> said;
    unsigned fights{}, victories{};
    bool decline_inns{};

    void play()
    {
        std::map<std::string, unsigned> shown;
        for (int step = 0; step < 200; ++step)
        {
            const auto &s = session.snapshot();
            if (!s.dialogue.empty() && (said.empty() || said.back() != s.dialogue))
            {
                said.push_back(s.dialogue);
            }
            if (decline_inns && s.inn_rest_offered)
            {
                session.decline_inn_rest();
                continue;
            }
            switch (s.phase)
            {
            case TourPhase::awaiting_continue:
            {
                // A member too laden to take more treasure: the next takes.
                if (s.dialogue.find("is overloaded.") != std::string::npos)
                {
                    select_next_member();
                }
                // A menu is the same when its words and choices are: a list
                // that shrinks as it is taken from is another each time.
                std::string menu = s.dialogue;
                for (const auto &choice : s.choices)
                {
                    menu += '\n' + choice;
                }
                std::size_t pick =
                    ++shown[menu] > 2 && !s.choices.empty() ? s.choices.size() - 1 : 0;
                if (!answers.empty())
                {
                    const auto found = std::ranges::find(s.choices, answers.front());
                    if (found != s.choices.end())
                    {
                        pick = static_cast<std::size_t>(found - s.choices.begin());
                        answers.erase(answers.begin());
                    }
                }
                check(session.choose(s.continue_ticket, pick), "The answer is taken");
                continue;
            }
            case TourPhase::awaiting_input:
            {
                const auto words = typed.empty() ? std::string("0") : typed.front();
                if (!typed.empty())
                {
                    typed.erase(typed.begin());
                }
                check(session.input(s.continue_ticket, words), "The typed answer is taken");
                continue;
            }
            case TourPhase::combat:
            {
                ++fights;
                const auto result = fight(*session.pending_encounter(), party, content);
                victories += result.outcome == opengold::rules::Outcome::victory ? 1 : 0;
                check(session.resolve_combat(result), "The fight's result is taken");
                continue;
            }
            default:
                return;
            }
        }
        check(false, "An event never ends");
    }

    void select_next_member()
    {
        const auto &slots = party->state().slots;
        const auto selected = std::ranges::find(slots, party->selected());
        for (auto at = selected + 1; at != slots.end(); ++at)
        {
            if (*at)
            {
                party->select(opengold::PartySlot{static_cast<unsigned>(at - slots.begin())});
                return;
            }
        }
        party->select(opengold::PartySlot{0});
    }

    [[nodiscard]] bool heard(std::string_view words) const
    {
        return std::ranges::any_of(said,
                                   [&](const std::string &line)
                                   {
                                       return line.find(words) != std::string::npos;
                                   });
    }
};

std::size_t colours(const opengold::Image &image)
{
    std::set<std::uint32_t> seen;
    for (std::size_t p = 0; p + 3 < image.rgba.size(); p += 4)
    {
        seen.insert(image.rgba[p] << 16 | image.rgba[p + 1] << 8 | image.rgba[p + 2]);
    }
    return seen.size();
}

void a_character_follows_the_kits_rules()
{
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging,
                                            GoldBoxGame::unlimited_adventures);
    const auto races = creation->choices(opengold::rules::CreationField::race);
    check(std::ranges::none_of(races,
                               [](const auto &choice)
                               {
                                   return choice.id == "half_orc";
                               }),
          "The kit has no half-orcs");
    const auto classes = creation->choices(opengold::rules::CreationField::character_class);
    check(std::ranges::any_of(classes,
                              [](const auto &choice)
                              {
                                  return choice.id == "paladin";
                              }) &&
              std::ranges::none_of(classes,
                                   [](const auto &choice)
                                   {
                                       return choice.id == "druid";
                                   }),
          "Humans may be paladins; no one is a druid");
    opengold::CharacterCreator creator(creation, 5);
    creator.select(opengold::rules::CreationField::race, "human");
    creator.select(opengold::rules::CreationField::character_class, "fighter");
    creator.name("TESTER");
    for (const bool roll : {false, false, false, true, false, false})
    {
        if (roll)
        {
            creator.roll();
        }
        creator.next();
    }
    const auto sheet = creator.create_character().sheet();
    check(sheet.original && sheet.original->experience == 40001 && sheet.original->platinum == 200,
          "A new character starts with the kit's 40,001 experience and 200 platinum");
    check(sheet.level > 1, "It is trained to the levels its experience reaches");
}

// The kit's tables (docs/PROJECT-REFERENCE.md, A party under the kit's rules): its
// THAC0 and saving throws are Pools of Darkness's, to level 21, with the
// thief's saves where the kit left them empty; its level caps by race are
// Curse's, by Strength or Intelligence.
void the_kits_tables_rule_its_characters()
{
    namespace original = opengold::original;
    using original::ClassSlot;
    using original::Race;
    constexpr auto kit = GoldBoxGame::unlimited_adventures;
    const auto levels = [](ClassSlot slot, int level)
    {
        original::ClassLevels at{};
        at[static_cast<std::size_t>(slot)] = level;
        return at;
    };
    check(original::thac0(levels(ClassSlot::magic_user, 3), kit) == 20 &&
              original::thac0(levels(ClassSlot::magic_user, 3),
                              GoldBoxGame::curse_of_the_azure_bonds) == 20,
          "A magic-user's THAC0 is 20 at level 3, as in Curse");
    check(original::thac0(levels(ClassSlot::fighter, 13), kit) == 8 &&
              original::thac0(levels(ClassSlot::fighter, 30), kit) == 4,
          "A fighter's THAC0 goes on past level 12, to 4 from level 17");
    check(original::saving_throws(levels(ClassSlot::thief, 5), kit) ==
              std::array<int, 5>{12, 11, 12, 15, 13},
          "A thief saves by the thief's row, which the kit left empty");
    check(original::saving_throws(levels(ClassSlot::cleric, 19), kit) ==
              std::array<int, 5>{2, 5, 6, 8, 7},
          "A cleric of level 19 saves as at 20, as in Pools of Darkness");
    opengold::rules::AbilityArray<int> scores{};
    scores[opengold::rules::Ability::strength] = 18;
    scores[opengold::rules::Ability::intelligence] = 17;
    check(original::racial_level_limit(Race::elf, ClassSlot::fighter, scores, kit) == 7 &&
              original::racial_level_limit(Race::elf, ClassSlot::magic_user, scores, kit) == 10 &&
              original::racial_level_limit(Race::half_elf, ClassSlot::cleric, scores, kit) == 5 &&
              original::racial_level_limit(Race::dwarf, ClassSlot::fighter, scores, kit) == 9 &&
              original::racial_level_limit(Race::halfling, ClassSlot::fighter, scores, kit) == 6 &&
              !original::racial_level_limit(Race::human, ClassSlot::fighter, scores, kit),
          "The kit's level caps by race follow Strength and Intelligence");
}

// The kit's races fight with its own innate effects (create.c, race_start):
// a dwarf strikes its foes (26), defends against giants (47) and saves by
// Constitution against magic (97); a gnome strikes its foes (the kit's 7, the
// fight's 18), defends against the big folk (48) and saves as a dwarf; no
// one saves by Constitution against poison (90), and a gnome has no defense
// against giants. A monster the kit makes immune by bit 4 is a gnome's foe.
void the_kits_races_fight_as_the_kit_has_them(const std::filesystem::path &kit)
{
    namespace original = opengold::original;
    const ua::DesignFiles files(kit, {});
    const auto content = ua::load_design_content(files);
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        original::character_rules(original::default_aging, GoldBoxGame::unlimited_adventures);
    opengold::CampaignParty party(original::rules_module(content), creation);
    for (const auto *race : {"dwarf", "gnome"})
    {
        opengold::CharacterCreator creator(creation, 7);
        creator.select(opengold::rules::CreationField::race, race);
        creator.select(opengold::rules::CreationField::character_class, "fighter");
        creator.name(race);
        for (const bool roll : {false, false, false, true, false, false})
        {
            if (roll)
            {
                creator.roll();
            }
            creator.next();
        }
        (void)party.add_pc(creator.create_character());
    }
    const auto ids =
        std::vector<opengold::MemberId>{party.state().slots[0], party.state().slots[1]};
    // The innate effects as the fight takes the member up (its profile).
    const auto codes = [&party, &ids](std::size_t n)
    {
        std::set<int> found;
        const auto profile =
            party.rule_module().character_profile(party.member(ids[n]).character.sheet(), {});
        const auto decoded = original::Combatant::decode(profile.data);
        check(decoded.has_value(), "The member's fighting numbers read back");
        for (const auto &effect : decoded->effects)
        {
            found.insert(effect.code);
        }
        return found;
    };
    const auto dwarf = codes(0), gnome = codes(1);
    // The kit gives a dwarf no save against poison; its manual promises one
    // (the owner, 2026-12-20).
    check(dwarf.contains(26) && dwarf.contains(47) && dwarf.contains(97) && dwarf.contains(90),
          "A dwarf has the kit's 26, 47 and 97, and the save against poison");
    check(gnome.contains(18) && gnome.contains(48) && gnome.contains(97) && !gnome.contains(47) &&
              !gnome.contains(90),
          "A gnome has the kit's 7 (the fight's 18), 48 and 97, and no defense against giants");
    std::vector<std::string> foes;
    for (const auto &[key, monster] : content.bestiary)
    {
        if (monster.kin & original::kin::gnome_foe)
        {
            foes.push_back(key);
        }
    }
    check(!foes.empty(), "The kit makes some monsters a gnome's foe");
}

// Unlimited Adventures' experience carries every class on past level 9 (the
// kit's own table), and a ranger past level 8 learns a magic-user spell as
// its ranger level rises, and only then: the kit's training gave one to a
// ranger past 8 whichever class rose (docs/CAMPAIGN-GUIDE.md, Bugs).
void a_ranger_learns_spells_as_a_ranger()
{
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging,
                                            GoldBoxGame::unlimited_adventures);
    opengold::CampaignParty party(opengold::original::rules_module({}), creation);
    opengold::CharacterCreator creator(creation, 11);
    creator.select(opengold::rules::CreationField::race, "human");
    creator.select(opengold::rules::CreationField::character_class, "ranger");
    creator.name("RANGER");
    for (const bool roll : {false, false, false, true, false, false})
    {
        if (roll)
        {
            creator.roll();
        }
        creator.next();
    }
    const auto id = party.add_pc(creator.create_character());
    constexpr std::size_t ranger_slot = 4;
    const auto ranger_level = [&party, id]
    {
        return party.member(id).character.sheet().original->class_levels[ranger_slot];
    };
    check(ranger_level() == 6, "The kit's 40,001 experience makes a ranger of level 6");
    // The magic-user spells it knows; its druid spells come with its slots.
    const auto known_spells = [&party, id]
    {
        return std::ranges::count_if(party.member(id).character.sheet().original->known_spells,
                                     [](int number)
                                     {
                                         return opengold::original::spell(number)->caster_class ==
                                                opengold::original::SpellClass::magic_user;
                                     });
    };
    // Experience a level at a time, as the rules cap a gain short of two.
    unsigned awards = 0;
    const auto earn = [&party, id, &awards]
    {
        party.award_experience(400000, "ranger-check-" + std::to_string(++awards), id);
    };
    const auto ranger_hall = [&party, id]
    {
        auto choice = party.default_advancement(id);
        choice.training["hall"] = {"ranger"};
        return choice;
    };
    const auto train = [&party, id, &ranger_hall](std::vector<std::string> spells)
    {
        auto choice = ranger_hall();
        choice.spells = std::move(spells);
        party.advance(id, choice);
    };
    const auto offered = [&party, id, &ranger_hall]
    {
        return party.advancement_options(id, ranger_hall()).spells;
    };
    while (ranger_level() < 8)
    {
        earn();
        check(offered().empty(), "A ranger rising to 8 or below learns no magic-user spell");
        train({});
    }
    earn();
    const auto spells = offered();
    check(!spells.empty(), "A ranger rising to 9 learns a first-level magic-user spell");
    const auto known = known_spells();
    train({spells.front().id});
    check(ranger_level() == 9 && known_spells() == known + 1,
          "The ranger's training learns its spell");
    for (int level = 10; level <= 12; ++level)
    {
        earn();
        train({offered().front().id});
    }
    check(ranger_level() == 12 && known_spells() == known + 4,
          "Each ranger level past 8 learns one, and levels go on past 11");
}

// A character made for the design starts as its game record says: its
// experience, money and equipment, not the kit's defaults.
void a_character_starts_as_the_design_says(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_start.dsn")));
    const auto game = ua::decode_game_settings(*files.data("GAME", 1));
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::design_character_rules(opengold::original::default_aging,
                                                   ua::starting_stock(*game));
    opengold::CampaignParty party(opengold::original::rules_module(ua::load_design_content(files)),
                                  creation);
    opengold::CharacterCreator creator(creation, 5);
    creator.select(opengold::rules::CreationField::race, "human");
    creator.select(opengold::rules::CreationField::character_class, "fighter");
    creator.name("STARTER");
    for (const bool roll : {false, false, false, true, false, false})
    {
        if (roll)
        {
            creator.roll();
        }
        creator.next();
    }
    const auto character = creator.create_character();
    const auto &sheet = character.sheet();
    check(sheet.original && sheet.original->experience == 20000 && sheet.original->platinum == 75 &&
              creator.starting_platinum() == 75,
          "A new character starts with the design's experience and platinum");
    const auto id = party.add_pc(character);
    ua::outfit_new_character(party, id, files);
    check(party.state().wealth[5] == 2 && party.state().wealth[6] == 1,
          "It brings the design's gems and jewelry");
    const auto items = ua::load_design_items(files);
    const auto &carried = party.member(id).character.inventory().items();
    check(carried.size() == 2, "A fighter starts with the first set's two items");
    check(ua::starting_items(1, sheet) == std::vector<unsigned>{0x17, 0x29} &&
              ua::design_item(items, 0x17, true).has_value(),
          "The first set is the kit's ITEM.DAT items 17h and 29h");
}

// Pressing on into the door ahead: the kit's "Blocked:" menu and its choices.
std::vector<std::string> door_choices(ua::UaSession &session)
{
    check(session.explore(ExplorationCommand::forward), "A door ahead answers a step");
    const auto &s = session.snapshot();
    check(s.phase == TourPhase::awaiting_continue &&
              s.dialogue.find("Blocked:") != std::string::npos,
          "The door asks what the party does: " + s.dialogue);
    return s.choices;
}

void choose_choice(ua::UaSession &session, std::string_view choice)
{
    const auto &s = session.snapshot();
    const auto found = std::ranges::find(s.choices, choice);
    check(found != s.choices.end(), "The menu offers " + std::string(choice));
    check(session.choose(s.continue_ticket, static_cast<std::size_t>(found - s.choices.begin())),
          "The door's choice is taken");
}

// A design's inventory JOIN constructs the same linked scrolls its item Use reads.
void read_a_bundle_in_a_design(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_bundle.dsn")));
    auto session = ua::UaSession::start(files);
    const auto content = ua::load_design_content(files);
    auto party = new_party(content, {"cleric"});
    session.campaign_party(party);
    const auto member = party->state().slots[0];
    opengold::por::Equipment scroll;
    scroll.stored.type = 40;
    scroll.stored.name_components[0] = 100;
    scroll.stored.effect_codes[0] = static_cast<std::uint8_t>(
        opengold::original::native_spell(1, opengold::GoldBoxGame::unlimited_adventures));
    scroll.stored.write_item_fields();
    scroll.base = content.item_types.at(40);
    for (int n = 0; n < 2; ++n)
    {
        party->take_item(member, scroll);
    }
    const auto id = party->member(member).character.inventory().items().back().id;
    session.join_scrolls(member, id);
    party->equip(member, id, opengold::rules::EquipmentOperation::equip);
    const auto choices = party->scroll_actions(member, id);
    check(choices.size() == 2 && party->read_scroll(member, id, member, choices.back().id) &&
              party->member(member).item_sources.at(id).stored.type == 40,
          "The UA inventory reads a joined party spell and retains the last child in the same row");
    for (int n = 0; n < 10; ++n)
    {
        party->take_item(member, scroll);
    }
    session.join_scrolls(member, id);
    const auto full = party->member(member).item_sources.at(id);
    check(full.bundle_scrolls.size() == 10 &&
              party->member(member).character.inventory().items().size() == 2,
          "UA keeps the tenth child and leaves the eleventh scroll loose");
    for (int n = 0; n < 11; ++n)
    {
        party->take_item(member, full, opengold::ItemAcquisition::native_import);
    }
    const auto loose = party->member(member).character.inventory().items()[1].id;
    bool limited = false;
    try
    {
        session.join_scrolls(member, loose);
    }
    catch (const std::runtime_error &error)
    {
        limited = std::string_view(error.what()) == "Too many bundles";
    }
    check(limited && party->member(member).item_sources.at(loose).stored.type == 40,
          "A loose scroll beyond the UA party's 120 bundled scrolls remains untouched");
}

void the_design_loads_and_plays(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_test.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);
    check(content.bestiary.size() == 127 && content.bestiary.contains(ua::monster_key(1)),
          "The kit's 127 monsters fight under the original rules");
    const auto &kobold = content.bestiary.at(ua::monster_key(1));
    check(kobold.thac0 == 20 && kobold.armor_class == 7 && kobold.max_hit_points == 3,
          "A kobold has THAC0 20, Armor Class 7 and 3 Hit Points");
    auto session = ua::UaSession::start(files);
    check(session.area().number == 5, "The design starts in its start area");
    check(session.snapshot().pose.x == 2 && session.snapshot().pose.y == 2 &&
              session.snapshot().pose.facing == MapDirection::east,
          "The party stands on the start area's first entry point");
    // The 3D view: the hall's walls over its backdrop.
    const auto view = session.observe_view();
    check(view.width == 88 && view.height == 88 && colours(view) > 8, "The 3D view draws walls");
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    check(session.snapshot().dialogue.find("WELCOME TO THE TEST HALL, FIGHTER 1.") !=
              std::string::npos,
          "The start square's words name the selected member: " + session.snapshot().dialogue);
    player.play();
    check(player.heard("YOU FIND A BRASS KEY.") && session.quest_flag(0) == 1,
          "The chained event gives the brass key");
    check(session.explore(ExplorationCommand::turn_left), "The party turns");
    check(session.observe_view().rgba != view.rgba, "Turning shows another view");
    check(session.explore(ExplorationCommand::turn_right), "The party turns back");
    // Walls stop the party: north of the start is the hall's edge.
    session.place(5, 2, 0, MapDirection::north);
    check(!session.explore(ExplorationCommand::forward), "The edge's wall stops a step");
    // The chest: Yes opens it.
    const auto before = party->state().wealth;
    session.place(5, 4, 2, MapDirection::east);
    check(session.explore(ExplorationCommand::forward), "The party steps to the chest");
    // The chest opens on the treasure menu (docs/PROJECT-REFERENCE.md, The treasure
    // menu): Take and Exit, no one having Detect Magic.
    check(session.choose(session.snapshot().continue_ticket, 0), "Yes opens the chest");
    const auto menu = [&session]
    {
        return session.snapshot().choices;
    };
    check(session.snapshot().dialogue.find("The party finds treasure.") != std::string::npos &&
              menu() == std::vector<std::string>{"Take", "Exit"},
          "The treasure menu offers Take and Exit: " + session.snapshot().dialogue);
    check(session.can_select_member(), "The player chooses who takes");
    // Exit with treasure left asks first; Yes goes back for it.
    choose_choice(session, "Exit");
    check(menu() == std::vector<std::string>{"Yes", "No"}, "Leaving treasure behind is asked");
    choose_choice(session, "Yes");
    choose_choice(session, "Take");
    check(session.snapshot().dialogue == "Take:" &&
              menu() == std::vector<std::string>{"Money", "Items", "Exit"},
          "Take asks for the money or the items");
    choose_choice(session, "Money");
    check(party->state().wealth[4] == before[4] && party->state().wealth[3] == before[3] + 500 &&
              party->state().wealth[5] == before[5] + 3,
          "The party's purse takes the chest's 500 gp and 3 gems");
    check(session.continue_dialogue(session.snapshot().continue_ticket) &&
              session.snapshot().dialogue == "Items:" && menu().size() == 3,
          "With the money taken, Take lists the two items");
    // The items carry the kit's names: item 17h identified, the scroll's
    // spells hidden until it is.
    const auto items = ua::load_design_items(files);
    check(items.words.size() == 124 && items.words[1] == "Battle Axe" &&
              items.words[122] == "Gem" && items.words[123] == "Jewelry",
          "The kit's item words are read from its program");
    const auto chest_item = ua::design_item(items, 0x17, true);
    check(chest_item && menu()[0] == chest_item->label() &&
              chest_item->label() == opengold::por::item_name(chest_item->stored, items.words),
          "An item shows the kit's name for it: " + menu()[0]);
    check(menu()[1] == "Mage Scroll (unidentified magic)",
          "The scroll hides its spells: " + menu()[1]);
    // The selected member takes the one chosen.
    party->select(opengold::PartySlot{1});
    choose_choice(session, menu()[1]);
    const auto &second = party->member(party->state().slots[1]).character.inventory().items();
    check(second.size() == 1 && menu().size() == 2, "The selected member takes the scroll");
    party->select(opengold::PartySlot{0});
    choose_choice(session, menu()[0]);
    check(session.snapshot().phase == TourPhase::completed &&
              party->member(party->state().slots[0]).character.inventory().items().size() == 1,
          "With the treasure all taken, the menu closes");
    // A trap's saving throw that halves the damage (defence 1).
    opengold::rules::HazardAttack dart;
    dart.automatic = true;
    dart.dice = 1;
    dart.sides = 1;
    dart.damage_bonus = 9;
    dart.original_save = 0;
    dart.original_save_modifier = 15;
    dart.save_dc = 1;
    dart.half_on_save = true;
    bool halved = false;
    for (int n = 0; n < 20; ++n)
    {
        (void)party->rest();
        const auto hit = party->hazard_attack(party->state().slots[1], dart);
        check(hit && hit->damage == (hit->saved ? 5 : 10), "A save halves a trap's damage");
        halved = halved || hit->saved;
    }
    check(halved, "Some saves are made");
    // The kobolds.
    const auto experience = party->member(party->state().slots[0]).experience;
    session.place(5, 8, 2, MapDirection::east);
    session.look();
    player.play();
    check(player.fights == 1 && player.victories == 1, "The party beats the kobolds");
    check(party->member(party->state().slots[0]).experience > experience,
          "The kobolds' experience is shared");
    session.look();
    player.play();
    check(player.fights == 1, "A once-only fight does not come back");
    // The quest: help the mayor; the thanks follow only then.
    session.place(5, 4, 10, MapDirection::north);
    session.look();
    player.play();
    check(!player.heard("THE MAYOR THANKS YOU."), "No thanks before the quest");
    session.place(5, 8, 5, MapDirection::north);
    player.answers = {"Yes"};
    session.look();
    player.play();
    check(session.quest_flag(1) == 1 && session.quest_flag(2) == 7,
          "The quest moves on and its event sets a flag");
    session.place(5, 4, 10, MapDirection::north);
    session.look();
    player.play();
    check(player.heard("THE MAYOR THANKS YOU."), "The thanks come once the flag is set");
    // The teleporter.
    session.place(5, 2, 8, MapDirection::north);
    session.look();
    player.play();
    check(session.snapshot().pose.x == 7 && session.snapshot().pose.y == 13 &&
              session.snapshot().pose.facing == MapDirection::south &&
              player.heard("YOU ARE ELSEWHERE."),
          "The teleporter moves the party within the area");
    // The key's door opens with the brass key; the locked door stays shut.
    session.place(5, 9, 12, MapDirection::east);
    check(session.can_step(MapDirection::east), "The brass key opens its door");
    session.place(5, 9, 5, MapDirection::east);
    check(!session.can_step(MapDirection::east), "A locked door stays shut");
    // Down the stairs to the cellar, and back.
    session.place(5, 12, 12, MapDirection::north);
    player.answers = {"Yes"};
    session.look();
    player.play();
    check(session.area().number == 6 && session.snapshot().pose.x == 1 &&
              session.snapshot().pose.y == 1,
          "The stairs take the party to the cellar's entry point");
    session.place(6, 6, 6, MapDirection::north);
    session.look();
    player.play();
    check(session.area().number == 5 && session.snapshot().pose.x == 12 &&
              session.snapshot().pose.y == 11,
          "The cellar's stairs take it back to the hall's second entry point");
    check(session.diagnostics().empty(), "Every event of the test design is played");
}

// An overland area (docs/PROJECT-REFERENCE.md, Overland areas): the kit's big
// picture of it with the party's marker on its square, steps in eight
// directions that its edges and walls stop, and its zones' texts.
void the_wilds_show_the_kits_big_picture(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_wilds.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    session.place(1, 5, 5, MapDirection::east);
    check(session.snapshot().overland, "The view steps by the compass out of doors");
    const auto here = session.view_picture();
    check(here && here->width >= 38 * 8 && here->height >= 15 * 8 && colours(*here) > 8,
          "The overland shows the area's big picture");
    session.place(1, 6, 5, MapDirection::east);
    const auto there = session.view_picture();
    // The marker moves with the party: the picture differs where it was and
    // where it is, and nowhere else.
    std::size_t changed_outside = 0, changed_inside = 0;
    for (unsigned y = 0; y < here->height; ++y)
    {
        for (unsigned x = 0; x < here->width; ++x)
        {
            const auto at = (std::size_t{y} * here->width + x) * 4;
            const bool differs =
                !std::equal(here->rgba.begin() + static_cast<std::ptrdiff_t>(at),
                            here->rgba.begin() + static_cast<std::ptrdiff_t>(at + 4),
                            there->rgba.begin() + static_cast<std::ptrdiff_t>(at));
            const bool near_marks =
                y >= 5 * 8 - 8 && y < 6 * 8 + 8 && x >= 5 * 8 - 8 && x < 7 * 8 + 8;
            (near_marks ? changed_inside : changed_outside) += differs ? 1 : 0;
        }
    }
    check(changed_inside > 0 && changed_outside == 0,
          "The party's marker stands on its square, and moves with it");

    // Steps: east, a diagonal, and the time out of doors.
    session.place(1, 5, 5, MapDirection::east);
    const auto clock = party->state().time_minutes;
    check(session.explore(ExplorationCommand::east) && session.snapshot().pose.x == 6 &&
              session.snapshot().pose.y == 5,
          "A step east");
    check(party->state().time_minutes == clock + 12 * 60, "A step out of doors takes 12 hours");
    check(session.explore(ExplorationCommand::northeast) && session.snapshot().pose.x == 7 &&
              session.snapshot().pose.y == 4,
          "A step northeast");
    // A wall south of (5, 5) stops a step that way, and the wall west of
    // (6, 6) one southwest from (6, 5), whose first part reaches it.
    session.place(1, 5, 5, MapDirection::east);
    check(!session.explore(ExplorationCommand::south) && session.snapshot().pose.y == 5,
          "A wall stops a step");
    session.place(1, 6, 5, MapDirection::east);
    check(!session.explore(ExplorationCommand::southwest) && session.snapshot().pose.x == 6,
          "A wall stops a diagonal step past it");
    // The edge.
    session.place(1, 0, 0, MapDirection::north);
    check(session.explore(ExplorationCommand::north) && session.snapshot().pose.y == 0 &&
              session.snapshot().dialogue == "The party cannot go that way.",
          "The map's edge stops a step, saying so");
    // The forest's zone says its text as the party goes in, and as it is
    // turned back from it.
    session.place(1, 7, 5, MapDirection::east);
    check(session.explore(ExplorationCommand::east) &&
              session.snapshot().dialogue == "THE FOREST IS DARK.",
          "A zone's text greets the party: " + session.snapshot().dialogue);
}

// The overhead map of an area larger than 16 by 16 squares (docs/PROJECT-REFERENCE.md,
// Camping and the overhead map): a window of it centred on the party, kept
// within the area, the squares stood on remembered across it and saved.
void a_large_area_maps_around_the_party(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_caves.dsn"));
    // Area 8, the caves: the dungeon template made 24 by 24, a door east of
    // (22, 21).
    auto blank = *ua::DesignFiles(kit, {}).data("GEO", 5);
    blank[header_at + 2] = 24;
    blank[header_at + 3] = 24;
    AreaBuilder caves(blank);
    caves.overhead_map(true);
    caves.wall(22, 21, MapDirection::east, 0x03);
    write(design / "GEO008.DAT", caves.finish());
    const ua::DesignFiles files(kit, design);
    auto session = ua::UaSession::start(files);
    session.place(8, 20, 20, MapDirection::north);
    const auto origin = session.map_origin();
    const auto *map = session.area_map();
    check(map && origin.x == 8 && origin.y == 8,
          "The map's window keeps the party in its middle, within the area");
    check(session.snapshot().visited.test(12 * 16 + 12) && map->at(14, 13).doors[1],
          "The window shows the party's square and the door near it");
    session.place(8, 2, 2, MapDirection::north);
    check(session.map_origin().x == 0 && session.map_origin().y == 0 &&
              session.snapshot().visited.test(2 * 16 + 2) &&
              !session.snapshot().visited.test(12 * 16 + 12),
          "Back near the corner, the window starts at it");
    const auto saved = session.saved_state();
    auto loaded = ua::UaSession::resume(files, saved);
    loaded.place(8, 19, 20, MapDirection::north);
    check(loaded.snapshot().visited.test(12 * 16 + 12) &&
              loaded.snapshot().visited.test(12 * 16 + 11),
          "The squares stood on are remembered and saved");
}

// The kit's doors (docs/PROJECT-REFERENCE.md, Locked doors): a locked door is bashed by
// Strength, picked by a thief or opened by Knock, each of Bash and Pick once
// until the party steps; a wizard lock defies picks, a false door everything,
// and a secret door says so.
void the_kits_doors_open_as_the_kit_opens_them(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_doors.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content, {"fighter", "thief", "magic_user", "magic_user"});
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    const auto mage = party->state().slots[2];
    // A day's rest, the mage memorizing Knock.
    const auto memorize_knock = [&party, mage]
    {
        check(party->rest(), "The party rests a day");
        while (party->state().spell_rest)
        {
            const auto id = party->state().spell_rest->members.front();
            if (id == mage)
            {
                party->choose_spells(mage, {{}, std::vector<std::string>{"magic_user:knock"}});
            }
            else
            {
                party->keep_rest_spells(id);
            }
        }
    };

    // The hall's locked door: a thief in the party may pick it; no one has
    // Knock memorized yet.
    session.place(5, 9, 5, MapDirection::east);
    check(door_choices(session) == std::vector<std::string>{"Bash", "Pick", "Exit"},
          "A locked door offers Bash, Pick and Exit");
    choose_choice(session, "Exit");
    check(session.snapshot().pose.x == 9 && session.snapshot().phase == TourPhase::completed,
          "Exit leaves the party where it stands");
    // Bash until it gives: each failure takes Bash off the menu until the
    // party steps, so the party steps back and on again.
    bool through = false;
    for (int attempt = 0; attempt < 60 && !through; ++attempt)
    {
        session.place(5, 9, 5, MapDirection::east);
        (void)door_choices(session);
        choose_choice(session, "Bash");
        player.play();
        through = session.snapshot().pose.x == 10;
        if (!through)
        {
            check(door_choices(session) == std::vector<std::string>{"Pick", "Exit"},
                  "A failed bash is not offered again until the party steps");
            choose_choice(session, "Exit");
        }
    }
    check(through, "A bash forces the locked door, and the party steps through");
    session.place(5, 9, 5, MapDirection::east);
    check(!session.can_step(MapDirection::east), "A forced door stays locked, as in the kit");

    // The thief picks it, once a step.
    through = false;
    for (int attempt = 0; attempt < 60 && !through; ++attempt)
    {
        session.place(5, 9, 5, MapDirection::east);
        (void)door_choices(session);
        choose_choice(session, "Pick");
        player.play();
        through = session.snapshot().pose.x == 10;
        if (!through)
        {
            check(door_choices(session) == std::vector<std::string>{"Bash", "Exit"},
                  "A failed pick is not offered again until the party steps");
            choose_choice(session, "Exit");
        }
    }
    check(through, "The thief picks the lock");

    // Knock, memorized, opens it and is spent.
    memorize_knock();
    session.place(5, 9, 5, MapDirection::east);
    check(door_choices(session) == std::vector<std::string>{"Bash", "Pick", "Knock", "Exit"},
          "A member with Knock memorized offers it");
    choose_choice(session, "Knock");
    player.play();
    check(session.snapshot().pose.x == 10 && !party->can_try_door(opengold::DoorMethod::knock),
          "Knock opens the door and is spent");

    // A wizard lock: no pick opens it, though the thief may try.
    memorize_knock();
    session.place(7, 5, 5, MapDirection::east);
    (void)door_choices(session);
    choose_choice(session, "Pick");
    check(session.snapshot().pose.x == 5, "A pick never opens a wizard lock");
    check(door_choices(session) == std::vector<std::string>{"Bash", "Knock", "Exit"},
          "The pick was tried");
    choose_choice(session, "Knock");
    player.play();
    check(session.snapshot().pose.x == 6, "Knock opens a wizard lock");

    // A false door gives to nothing, and takes the Knock.
    memorize_knock();
    session.place(7, 5, 7, MapDirection::east);
    (void)door_choices(session);
    choose_choice(session, "Knock");
    check(session.snapshot().pose.x == 5 && !party->can_try_door(opengold::DoorMethod::knock),
          "Knock is spent on a false door, which stays shut");
    for (const std::string_view way : {"Bash", "Pick"})
    {
        (void)door_choices(session);
        choose_choice(session, way);
        check(session.snapshot().pose.x == 5, "A false door never gives");
    }
    check(door_choices(session) == std::vector<std::string>{"Exit"}, "Only Exit is left");
    choose_choice(session, "Exit");

    // A secret door says so as the party goes through; a locked one says so
    // before it asks.
    session.place(7, 5, 9, MapDirection::east);
    check(session.explore(ExplorationCommand::forward) &&
              session.snapshot().dialogue == "A secret door!" &&
              session.snapshot().phase == TourPhase::awaiting_continue,
          "A secret door says so");
    player.play();
    check(session.snapshot().pose.x == 6, "The party goes through the secret door");
    session.place(7, 5, 11, MapDirection::east);
    check(session.explore(ExplorationCommand::forward) &&
              session.snapshot().dialogue == "A secret door!",
          "A locked secret door says so first");
    check(session.continue_dialogue(session.snapshot().continue_ticket) &&
              session.snapshot().dialogue.find("Blocked:") != std::string::npos,
          "Then it asks what the party does");
    choose_choice(session, "Exit");
    check(!session.explore(ExplorationCommand::turn_left) ||
              session.snapshot().phase == TourPhase::completed,
          "The party is free to go on");

    // The treasure menu's Detect: a member with Detect Magic memorized casts
    // it, and the magic items show a star.
    const auto detector = party->state().slots[3];
    check(party->rest(), "The party rests a day");
    while (party->state().spell_rest)
    {
        const auto id = party->state().spell_rest->members.front();
        if (id == mage || id == detector)
        {
            party->choose_spells(id,
                                 {{}, std::vector<std::string>{opengold::original::spell_id(11)}});
        }
        else
        {
            party->keep_rest_spells(id);
        }
    }
    party->select(opengold::PartySlot{0});
    session.place(5, 5, 2, MapDirection::east);
    session.look();
    choose_choice(session, "Yes");
    check(session.snapshot().choices == std::vector<std::string>{"Take", "Exit"},
          "A selected fighter cannot spend the mage's prepared Detect Magic");
    party->select(opengold::PartySlot{3});
    session.party_selection_changed();
    check(session.snapshot().choices == std::vector<std::string>{"Take", "Detect", "Exit"},
          "Selecting the mage refreshes the same treasure menu");
    choose_choice(session, "Detect");
    check(session.snapshot().choices == std::vector<std::string>{"Take", "Exit"} &&
              party->detecting_magic() && party->memorized_spells(mage) ==
                  std::vector<std::string>{opengold::original::spell_id(11)},
          "Only the selected mage spends the spell and gains timed detection");
    choose_choice(session, "Take");
    choose_choice(session, "Items");
    const auto marked = [&session]
    {
        return session.snapshot().choices[1] == "* Mage Scroll (unidentified magic)" &&
               !session.snapshot().choices[0].starts_with("* ");
    };
    check(marked(), "Only the magic scroll shows a star");
    choose_choice(session, "Exit");
    choose_choice(session, "Exit");
    choose_choice(session, "No");
    auto resumed = ua::UaSession::resume(files, session.saved_state());
    auto loaded_party = new_party(content, {"fighter", "thief", "magic_user", "magic_user"});
    loaded_party->restore(party->checkpoint());
    resumed.campaign_party(loaded_party);
    const auto inspect_next_pile = [&]
    {
        resumed.place(5, 5, 2, MapDirection::east);
        resumed.look();
        choose_choice(resumed, "Yes");
        choose_choice(resumed, "Take");
        choose_choice(resumed, "Items");
        return resumed.snapshot().choices[1].starts_with("* ");
    };
    check(inspect_next_pile(), "Another treasure pile reflects the saved caster effect");
    choose_choice(resumed, "Exit");
    choose_choice(resumed, "Exit");
    choose_choice(resumed, "No");
    loaded_party->advance_time(std::chrono::minutes{2 * loaded_party->member(detector).character.sheet().level});
    check(!loaded_party->detecting_magic() && !inspect_next_pile(),
          "When the mage's two minutes per level expire, a new pile loses its marks");
}

// Pixels of an image that are not see-through.
std::size_t opaque(const opengold::Image &image)
{
    std::size_t count = 0;
    for (std::size_t at = 3; at < image.rgba.size(); at += 4)
    {
        count += image.rgba[at] != 0 ? 1 : 0;
    }
    return count;
}

std::size_t terrain_count(const opengold::CampaignEncounter &encounter,
                          opengold::rules::Terrain terrain)
{
    return static_cast<std::size_t>(std::ranges::count(encounter.field.geometry.terrain, terrain));
}

// The fight the hall's square (x, y) starts, the party facing `facing`, at
// `difficulty` played as `plays` says.
opengold::CampaignEncounter
hall_fight(const ua::DesignFiles &files, const opengold::original::Content &content, unsigned x,
           unsigned y, MapDirection facing,
           opengold::Difficulty difficulty = opengold::default_difficulty,
           ua::DesignDifficulty plays = ua::default_design_difficulty,
           std::shared_ptr<opengold::CampaignParty> party = {})
{
    auto session = ua::UaSession::start(files);
    session.difficulty(difficulty, plays);
    if (!party)
    {
        party = new_party(content);
    }
    session.campaign_party(party);
    Player{session, party, content}.play();
    session.place(5, x, y, facing);
    session.look();
    // Return to the event's words.
    while (session.snapshot().phase == TourPhase::awaiting_continue)
    {
        check(session.choose(session.snapshot().continue_ticket, 0), "The words are read");
    }
    check(session.pending_encounter().has_value(),
          "A fight starts at " + std::to_string(x) + "," + std::to_string(y));
    return *session.pending_encounter();
}

void the_kits_fights_look_as_the_kit_draws_them(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_fights.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);

    for (const bool standing_search : {false, true})
    {
        auto search = ua::UaSession::start(files);
        auto searchers = new_party(content);
        search.campaign_party(searchers);
        Player{search, searchers, content}.play();
        search.set_searching(standing_search);
        search.place(5, 10, 14, MapDirection::east);
        const auto clock = searchers->state().time_minutes;
        search.look();
        check(search.snapshot().phase == TourPhase::awaiting_continue, "LOOK waits on the message");
        check(search.continue_dialogue(search.snapshot().continue_ticket), "Return resumes the chain");
        check(search.snapshot().dialogue.find("FOUND BY SEARCHING.") != std::string::npos &&
                  search.snapshot().dialogue.find("NO SEARCH.") == std::string::npos &&
                  searchers->state().time_minutes == clock + 10,
              "LOOK passes Search through the prompt and takes ten minutes once");
        check(search.explore(ExplorationCommand::forward), "The next ordinary step enters the search square");
        check((search.snapshot().dialogue.find("NO SEARCH.") != std::string::npos) == !standing_search,
              "The next step uses the standing search preference");
        search.place(5, 13, 14, MapDirection::east);
        search.look();
        choose_choice(search, "Leave");
        check((search.snapshot().dialogue.find("NO SEARCH.") != std::string::npos) == !standing_search,
              "Leaving the temple clears only the temporary LOOK bit");
    }

    auto detectives = new_party(content, {"cleric", "fighter"});
    auto trap = ua::UaSession::start(files);
    trap.campaign_party(detectives);
    Player{trap, detectives, content}.play();
    trap.place(5, 14, 9, MapDirection::north);
    trap.look();
    check(trap.snapshot().dialogue.find("THE GLYPH IS HIDDEN.") != std::string::npos,
          "A design's negative Find Traps condition runs with no active spell");
    auto state = detectives->state();
    auto &priest = state.roster.front();
    opengold::original::change_conditions(priest.character.sheet(), priest.vitals,
        [](std::vector<opengold::original::Effect> &effects) { effects.push_back({19, 30, 3, false}); });
    detectives->restore(std::move(state));
    trap.look();
    check(trap.snapshot().dialogue.find("THE GLYPH IS VISIBLE.") != std::string::npos &&
              trap.snapshot().dialogue.find("THE GLYPH IS HIDDEN.") == std::string::npos,
          "An active cleric's effect enables the positive Find Traps design condition");
    detectives->advance_time(std::chrono::minutes{20});
    trap.look();
    check(trap.snapshot().dialogue.find("THE GLYPH IS HIDDEN.") != std::string::npos,
          "The design cannot detect a trap with an expired spell");

    // The kobolds in the hall: its walls as DUNGCOM's tiles, their CPIC icons.
    const auto kobolds = hall_fight(files, content, 8, 2, MapDirection::east);
    check(kobolds.turning_tries == 0 && kobolds.turning_penalty == 2,
          "A living group grants no turning attempts and keeps the area penalty");
    const auto skeletons = hall_fight(files, content, 12, 14, MapDirection::north);
    check(
        skeletons.enemies.size() == 3 && skeletons.allies.size() == 1 &&
            skeletons.turning_tries == 2 && skeletons.turning_penalty == 4,
        "Three enemy skeletons and an allied skeleton loaded separately grant two attempts; event and area penalties add");
    check(!kobolds.outdoors && kobolds.field.tiles.size() == 50 * 25 && kobolds.terrain_art.size() == 25,
          "A dungeon fight's field is the kit's 50 by 25 squares of DUNGCOM's 25 tiles");
    check(std::ranges::all_of(kobolds.terrain_art,
                              [](const opengold::Image &tile)
                              {
                                  return tile.width == 24 && tile.height == 24 && colours(tile) > 1;
                              }),
          "Each tile is a 24-pixel square picture");
    check(terrain_count(kobolds, opengold::rules::Terrain::obstacle) > 0 &&
              terrain_count(kobolds, opengold::rules::Terrain::open) > 0,
          "The walls stand on the field");
    // The party's own square, one of the field's open middle squares.
    check(kobolds.field.geometry.at({23, 12}) == opengold::rules::Terrain::open,
          "The party's square is open floor");
    check(kobolds.art.size() == 3 && kobolds.enemies.size() == 3 &&
              kobolds.summoning_reserves.empty(),
          "Each kobold has its icon");
    for (const auto &art : kobolds.art)
    {
        check(
            art.image.width == 24 && art.image.height == 24 && opaque(art.image) > 50 &&
                opaque(art.image) < 24 * 24 && art.action && opaque(*art.action) > 50,
            "A kobold's icon is a square of the kit's, see-through round it, with its action pose");
    }
    // Out of doors: WILDCOM's open ground, trees and stones.
    const auto outdoors = hall_fight(files, content, 6, 13, MapDirection::north);
    check(outdoors.outdoors && outdoors.terrain_art.size() == 38 && outdoors.field.tiles.size() == 50 * 25,
          "An outdoor fight's field is WILDCOM's 38 tiles");
    check(std::ranges::count(outdoors.field.tiles, 37) > 800 &&
              terrain_count(outdoors, opengold::rules::Terrain::obstacle) > 0 &&
              terrain_count(outdoors, opengold::rules::Terrain::difficult) > 0,
          "Most of it is open ground, with trees and brush");
    check(outdoors.enemies.size() == 2, "Two kobolds meet the party outside");
    auto wilderness = ua::UaSession::start(files);
    auto travellers = new_party(content);
    wilderness.campaign_party(travellers);
    Player{wilderness, travellers, content}.play();
    wilderness.place(1, 9, 9, MapDirection::east);
    wilderness.look();
    const auto &overland = wilderness.pending_encounter();
    check(overland && overland->outdoors && overland->terrain_art.size() == 38,
          "An overland fight uses outdoor rules without the dungeon event's override");

    check(overland->summoning_reserves.size() == 10 &&
              std::ranges::all_of(overland->summoning_reserves,
                                  [](const auto &r)
                                  {
                                      return r.definition == ua::monster_key(84) &&
                                             r.footprint.width > 0;
                                  }),
          "The area's own +106h thugs supply all ten reserves independently of the encounter");
    // Group 4 fights for the party; the distance is the event's, unless a
    // wall ahead cuts it short.
    const auto allied = hall_fight(files, content, 3, 14, MapDirection::north);
    check(allied.enemies.size() == 2 && allied.allies.size() == 1 &&
              allied.allies.front().definition == ua::monster_key(2) &&
              allied.allies.front().side == opengold::rules::Side::party &&
              opengold::is_ally(allied.allies.front().id),
          "The goblin of group 4 stands with the party");
    check(allied.art.size() == 3, "The ally has its icon too");
    check(allied.distance == 2, "The monsters stand the event's two squares away");
    check(hall_fight(files, content, 3, 14, MapDirection::west).distance == 1,
          "A wall a square ahead brings them within one");

    // Enemies in two quarters: dealt from the east, south first, then north;
    // on the field one stands above the party, one below.
    const auto flanked = hall_fight(files, content, 7, 14, MapDirection::east);
    check(flanked.enemy_quarters ==
              std::vector<MapDirection>{MapDirection::south, MapDirection::north},
          "The kobolds start in the south and north quarters");
    {
        auto party = new_party(content);
        opengold::CombatDemo combat(opengold::original::rules_module(content));
        combat.campaign_party(party);
        combat.encounter(flanked, 7);
        const auto start = combat.combat().snapshot();
        const auto cell_of = [&](opengold::rules::EntityId id)
        {
            return std::ranges::find(start.combatants, id, &opengold::rules::CombatantView::id)
                ->cell;
        };
        const int party_row = cell_of(party->state().slots[0]).y;
        check(cell_of(1000).y > party_row && cell_of(1001).y < party_row,
              "One kobold stands south of the party, the other north");
    }

    // Every monster of the kit has its icon, a square or more.
    const auto colors =
        ua::dungeon_field(files, *ua::decode_area(*files.data("GEO", 5)), 2, 2).palette;
    const ua::CombatIcons icons(files);
    const auto items = ua::load_design_items(files);
    unsigned armed = 0;
    for (const auto &[key, fighter] : content.bestiary)
    {
        const auto number = static_cast<unsigned>(std::stoul(key.substr(key.rfind(':') + 1)));
        const auto name = "Monster " + std::to_string(number);
        const auto icon = icons.icon(number, colors);
        check(icon && icon->ready.width >= 24 && icon->ready.height >= 24 &&
                  opaque(icon->ready) > 0 && opaque(icon->action) > 0,
              name + " has its combat icon");
        // Large by its icon, or by its record's top size bit, which the kit keeps.
        const auto monster = *ua::decode_monster(*files.data("MONST", number));
        check(fighter.large == ((monster.raw[0x82] & 0x80) != 0 ||
                                icon->footprint.width * icon->footprint.height > 1),
              name + "'s size is its icon's");
        // Its items, readied as the kit readies them: two hands at most, and
        // only by a creature of a class that may use them.
        const auto carried = ua::monster_items(monster, items);
        const bool classless = std::ranges::all_of(monster.levels,
                                                   [](std::uint8_t level)
                                                   {
                                                       return level == 0;
                                                   });
        unsigned hands = 0;
        for (const auto &item : carried)
        {
            if (!item.stored.readied())
            {
                continue;
            }
            check(!classless, name + " has no class to ready an item with");
            hands += item.base.hands;
            // A readied weapon's dice are its blows'.
            if (item.base.worn_location == 0 && item.base.small_medium_damage.count != 0)
            {
                ++armed;
                check(fighter.attacks[0].dice == item.base.small_medium_damage.count &&
                          fighter.attacks[0].sides == item.base.small_medium_damage.sides,
                      name + " strikes with its readied weapon's dice");
            }
        }
        check(hands <= 2, name + " readies what two hands hold");
    }
    check(armed > 20, "Many of the kit's monsters fight with their weapons");
}

// A fighter as its fight fields it: Hit Points, THAC0 and Armor Class.
struct Fielded
{
    int hit_points{}, max_hit_points{}, thac0{}, armor_class{};
};

// Each combatant of `encounter` as its fight begins, by id.
std::map<opengold::rules::EntityId, Fielded>
fielded(const opengold::CampaignEncounter &encounter,
        const std::shared_ptr<opengold::CampaignParty> &party,
        const opengold::original::Content &content)
{
    opengold::CombatDemo combat(opengold::original::rules_module(content));
    combat.campaign_party(party);
    combat.encounter(encounter, 7);
    std::map<opengold::rules::EntityId, Fielded> found;
    for (const auto &view : combat.combat().snapshot().combatants)
    {
        const auto numbers = opengold::original::Combatant::decode(view.persistent.resources);
        check(numbers.has_value(), "A fighter's numbers read back");
        found[view.id] = {view.hit_points, view.max_hit_points, numbers->thac0, view.armor_class};
    }
    return found;
}

// How a design plays the game's difficulty (docs/PROJECT-REFERENCE.md, Fights): the
// kit's five levels (the party's side +2 to -2 to hit, a monster's Hit
// Points x (level + 1) / 4), OpenGoldBox's table for the monsters (to-hit,
// Hit Points and Armor Class), or both (the kit's Hit Points and the
// party's to-hit, the table's to-hit and Armor Class), at Easy, Normal and
// Infernal, in the hall's fight of two kobolds and a goblin on the party's
// side, as the original rules' fight fields them.
void a_design_plays_the_difficulty(const std::filesystem::path &kit)
{
    using opengold::Difficulty;
    using ua::DesignDifficulty;
    const auto design = build_test_design(kit, temporary_design("opengold_ua_difficulty.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);
    const auto &kobold = content.bestiary.at(ua::monster_key(1));
    check(kobold.max_hit_points == 3 && kobold.thac0 == 20 && kobold.armor_class == 7,
          "A kobold has 3 Hit Points, THAC0 20 and Armor Class 7");
    // Each fight a party of its own, the same each time.
    const auto fight_at = [&](Difficulty difficulty, DesignDifficulty plays)
    {
        auto party = new_party(content);
        const auto encounter =
            hall_fight(files, content, 3, 14, MapDirection::north, difficulty, plays, party);
        check(encounter.enemies.size() == 2 && encounter.allies.size() == 1,
              "Two kobolds meet the party, a goblin on its side");
        check(party->state().slots[0] == new_party(content)->state().slots[0],
              "Each party's first member has the same id");
        return std::pair{encounter, fielded(encounter, party, content)};
    };
    const auto [normal_fight, normal] = fight_at(Difficulty::normal, DesignDifficulty::design);
    const auto member = new_party(content)->state().slots[0];
    const auto ally = normal_fight.allies.front().id;

    struct Expected
    {
        Difficulty difficulty;
        DesignDifficulty plays;
        int kobold_hit_points, kobold_thac0, kobold_armor_class, party_to_hit;
    };

    // Easy is the kit's level 1, Normal 3, Infernal 5.
    static constexpr std::array<Expected, 9> table{{
        {Difficulty::easy, DesignDifficulty::design, 3 * 2 / 4, 20, 7, 2},
        {Difficulty::normal, DesignDifficulty::design, 3, 20, 7, 0},
        {Difficulty::infernal, DesignDifficulty::design, 3 * 6 / 4, 20, 7, -2},
        {Difficulty::easy, DesignDifficulty::table, 3 * 75 / 100, 22, 9, 0},
        {Difficulty::normal, DesignDifficulty::table, 3, 20, 7, 0},
        {Difficulty::infernal, DesignDifficulty::table, 3 * 2, 17, 4, 0},
        {Difficulty::easy, DesignDifficulty::both, 3 * 2 / 4, 22, 9, 2},
        {Difficulty::normal, DesignDifficulty::both, 3, 20, 7, 0},
        {Difficulty::infernal, DesignDifficulty::both, 3 * 6 / 4, 17, 4, -2},
    }};
    for (const auto &expected : table)
    {
        const auto name =
            std::string(opengold::difficulty_names[static_cast<std::size_t>(expected.difficulty)]) +
            " played as " + std::to_string(static_cast<int>(expected.plays));
        const auto [encounter, fighters] = fight_at(expected.difficulty, expected.plays);
        for (const auto &enemy : encounter.enemies)
        {
            const auto &fighter = fighters.at(enemy.id);
            check(fighter.max_hit_points == expected.kobold_hit_points &&
                      fighter.hit_points == expected.kobold_hit_points,
                  name + ": a kobold's Hit Points are " +
                      std::to_string(expected.kobold_hit_points) + ", not " +
                      std::to_string(fighter.max_hit_points));
            check(fighter.thac0 == expected.kobold_thac0 &&
                      fighter.armor_class == expected.kobold_armor_class,
                  name + ": a kobold's THAC0 is " + std::to_string(expected.kobold_thac0) +
                      " and its Armor Class " + std::to_string(expected.kobold_armor_class) +
                      ", not " + std::to_string(fighter.thac0) + " and " +
                      std::to_string(fighter.armor_class));
        }
        // The party's side, its members and the goblin, hits as much easier
        // as the kit's level says; its Armor Class and Hit Points stay.
        for (const auto id : {member, ally})
        {
            const auto &fighter = fighters.at(id);
            check(fighter.thac0 == normal.at(id).thac0 - expected.party_to_hit &&
                      fighter.armor_class == normal.at(id).armor_class &&
                      fighter.max_hit_points == normal.at(id).max_hit_points,
                  name + ": the party's side is " + std::to_string(expected.party_to_hit) +
                      " to hit, its Armor Class and Hit Points as they were");
        }
    }
    const auto between = [](Difficulty difficulty, DesignDifficulty plays)
    {
        return ua::design_strength(difficulty, plays);
    };
    check(between(Difficulty::hard, DesignDifficulty::table).foes.hit_points_percent == 125 &&
              between(Difficulty::hard, DesignDifficulty::design).party_to_hit == -1 &&
              between(Difficulty::hard, DesignDifficulty::design).foes.hit_points_percent == 125,
          "Hard plays the table's 125% and the kit's level 4");
    check(between(Difficulty::nightmare, DesignDifficulty::both).foes.to_hit == 2 &&
              between(Difficulty::nightmare, DesignDifficulty::both).foes.hit_points_percent ==
                  150 &&
              between(Difficulty::nightmare, DesignDifficulty::both).party_to_hit == -2,
          "Nightmare plays the table's +2 and the kit's level 5");
}

std::size_t items_carried(const opengold::CampaignParty &party)
{
    std::size_t count = 0;
    for (const auto id : party.state().slots)
    {
        count += id ? party.member(id).character.inventory().items().size() : 0;
    }
    return count;
}

unsigned record_word(const ua::Monster &monster, std::size_t at)
{
    return monster.raw[at] | monster.raw[at + 1] << 8;
}

void the_kits_fights_end_as_the_kit_ends_them(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_spoils.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();

    {
        auto events = ua::UaSession::start(files);
        auto heroes = new_party(content, {"fighter", "fighter_magic_user", "fighter", "fighter"},
                                {}, {"human", "elf", "human", "human"});
        events.campaign_party(heroes);
        Player{events, heroes, content}.play();
        auto state = heroes->state();
        const auto slots = state.slots;
        const auto before = [&](unsigned n) { return state.roster[n].experience; };
        state.roster[2].vitals.hit_points = 0;
        state.roster[3].vitals.hit_points = 0;
        state.roster[3].vitals.description = std::string(opengold::original::stoned_description);
        heroes->restore(state);
        events.place(5, 14, 12, MapDirection::east);
        events.look();
        check(heroes->member(slots[0]).experience == before(0) + 101 &&
                  heroes->member(slots[1]).experience == before(1) + 50 &&
                  heroes->member(slots[2]).experience == before(2) &&
                  heroes->member(slots[3]).experience == before(3),
              "A Gain Experience event rewards active members, divided by each member's class count");
        heroes->select(opengold::PartySlot{2});
        events.place(5, 14, 11, MapDirection::east);
        events.look();
        check(heroes->member(slots[2]).experience == before(2),
              "Choosing an unconscious hero cannot award scripted experience");
        events.place(5, 14, 10, MapDirection::east);
        events.look();
        const auto xp = heroes->member(slots[0]).experience;
        const auto share = heroes->rule_module().experience_share(heroes->member(slots[0]).character.sheet(), 100);
        check(xp == before(0) + 101 + share && heroes->member(slots[3]).experience == before(3),
              "A standalone 100-platinum pile pays its two active recipients before collection");
        choose_choice(events, "Exit");
        choose_choice(events, "No");
        check(heroes->member(slots[0]).experience == xp, "Leaving the pile neither revokes nor doubles XP");
    }

    {
        auto battle = ua::UaSession::start(files);
        auto heroes = new_party(content, {"fighter", "fighter"});
        battle.campaign_party(heroes);
        Player{battle, heroes, content}.play();
        battle.place(5, 8, 2, MapDirection::east);
        battle.look();
        while (battle.snapshot().phase == TourPhase::awaiting_continue)
        {
            check(battle.continue_dialogue(battle.snapshot().continue_ticket), "Read the kobold encounter");
        }
        auto encounter = battle.pending_encounter().value();
        // Put the fugitive at the edge so its first turn can step off the field.
        encounter.field.geometry = {8, 8, std::vector<opengold::rules::Terrain>(64, opengold::rules::Terrain::open)};
        encounter.field.tiles.assign(64, 0);
        encounter.positions = {{0, 0}, {3, 4}, {5, 3}, {5, 4}, {5, 5}};
        const auto runner = heroes->state().slots[0], fighter = heroes->state().slots[1];
        const auto before_runner = heroes->member(runner).experience;
        const auto before_fighter = heroes->member(fighter).experience;
        const auto won = fight(encounter, heroes, content, 3000, runner);
        const auto fled = std::ranges::find(won.combatants, runner, &opengold::rules::CombatantView::id);
        check(won.outcome == opengold::rules::Outcome::victory && fled != won.combatants.end() && fled->fled,
              "One fighter escapes and the other wins the native kobold encounter");
        const auto kobold = *ua::decode_monster(*files.data("MONST", 1));
        const unsigned total = 3 * (record_word(kobold, 0x54) + record_word(kobold, 0x4C) * 2 +
                                     record_word(kobold, 0x4E) * 250 + record_word(kobold, 0x50) * 2200);
        check(battle.resolve_combat(won) && heroes->member(runner).experience == before_runner &&
                  heroes->member(fighter).experience == before_fighter +
                      heroes->rule_module().experience_share(heroes->member(fighter).character.sheet(), total),
              "Only the remaining fighter shares the victory and its treasure");
    }

    for (const bool lethal : {true, false})
    {
        auto retreat = ua::UaSession::start(files);
        auto heroes = new_party(content, {"cleric", "fighter", "cleric", "fighter"});
        retreat.campaign_party(heroes);
        Player{retreat, heroes, content}.play();
        const auto slots = heroes->state().slots;
        const auto start_xp = heroes->member(slots[0]).experience;
        const std::vector preparations{opengold::original::spell_id(3)};
        heroes->set_spell_plan(slots[0], preparations);
        heroes->set_spell_plan(slots[2], preparations);
        heroes->make_leader(slots[2]);
        heroes->select(opengold::PartySlot{1});
        retreat.place(5, 11, lethal ? 5 : 7, MapDirection::north);
        retreat.look();
        while (retreat.snapshot().phase == TourPhase::awaiting_continue)
        {
            check(retreat.continue_dialogue(retreat.snapshot().continue_ticket), "Read the combat event");
        }
        opengold::rules::Snapshot result;
        result.outcome = opengold::rules::Outcome::fled;
        result.combatants = {{.id = slots[0], .fled = true}, {.id = slots[1]}, {.id = slots[2], .dead = true}};
        check(retreat.resolve_combat(result), "The escape resolves");
        const auto &remaining = heroes->state().roster;
        check(remaining.size() == 2 && remaining[0].id == slots[0] && remaining[1].id == slots[3] &&
                  heroes->selected() == slots[0] && heroes->leader() == slots[0] &&
                  heroes->member(slots[0]).experience == start_xp,
              "Escape preserves the fugitive and undeployed reserve and abandons both casualties");
        check(heroes->spell_plan(slots[0]) == preparations &&
                  !heroes->state().spell_plans.contains(slots[2]),
              "Escape keeps the fugitive's spell plan and drops the abandoned cleric's plan");
        const auto saved = retreat.saved_state();
        check(ua::UaSession::resume(files, saved).saved_state() == saved,
              "The settled escape is saveable");
    }

    // The kobolds' experience and their money's worth (2 a platinum, 250 a
    // gem, 2,200 a jewel), shared among the members standing; a fighter of
    // Strength 16 or more gains 10% more.
    const auto kobold = *ua::decode_monster(*files.data("MONST", 1));
    const unsigned worth = 3 * (record_word(kobold, 0x54) + record_word(kobold, 0x4C) * 2 +
                                record_word(kobold, 0x4E) * 250 + record_word(kobold, 0x50) * 2200);
    const auto first = party->state().slots[0];
    const auto before = party->member(first).experience;
    session.place(5, 8, 2, MapDirection::east);
    session.look();
    player.play();
    check(player.victories == 1, "The party beats the kobolds");
    const auto standing = static_cast<unsigned>(
        std::ranges::count_if(party->state().slots,
                              [&](opengold::MemberId id)
                              {
                                  return id && party->member(id).vitals.hit_points > 0;
                              }));
    const unsigned share = worth / standing;
    const auto strength =
        party->member(first).character.sheet().scores[opengold::rules::Ability::strength];
    check(party->member(first).experience - before == (strength > 15 ? share + share / 10 : share),
          "Each member standing gains its share of the kobolds' worth, as the kit gives it");

    // The thug's items go to the party; the second thug keeps his.
    const auto thug = *ua::decode_monster(*files.data("MONST", 84));
    const auto his_items =
        static_cast<std::size_t>(std::ranges::count_if(std::span(thug.raw).subspan(0x18E, 16),
                                                       [](std::uint8_t number)
                                                       {
                                                           return number != 0;
                                                       }));
    check(his_items > 0, "The kit's thug carries items");
    // Keep the actual won encounter and vary a single reserve in the result passed to
    // postcmbt. The combat-session fixtures exercise the preceding gate and its turn.
    const auto reserve_spoils = [&](std::optional<opengold::rules::Side> entered)
    {
        auto excursion = ua::UaSession::start(files);
        auto travellers = new_party(content);
        excursion.campaign_party(travellers);
        Player{excursion, travellers, content}.play();
        excursion.place(1, 9, 9, MapDirection::east);
        excursion.look();
        const auto encounter = excursion.pending_encounter().value();
        const auto reserve_id = encounter.summoning_reserves.front().id;
        const auto members = travellers->state().roster.size();
        auto result = fight(encounter, travellers, content);
        check(result.outcome == opengold::rules::Outcome::victory,
              "The party earns the overland encounter's victory with its reserves still waiting");
        auto reserve =
            std::ranges::find(result.combatants, reserve_id, &opengold::rules::CombatantView::id);
        check(reserve != result.combatants.end() && reserve->status == "waiting",
              "The reserve is a battle-local native MONST record");
        if (entered)
        {
            reserve->side = *entered;
            reserve->status = "dead";
            reserve->hit_points = 0;
            reserve->fled = false;
            reserve->conscious = false;
            reserve->dead = true;
        }
        const auto first_traveller = travellers->state().slots[0];
        const auto before_xp = travellers->member(first_traveller).experience;
        const auto before_gear = items_carried(*travellers);
        check(excursion.resolve_combat(result),
              "The campaign adjudicates the supplied reserve state");
        Player{excursion, travellers, content}.play();
        check(travellers->state().roster.size() == members,
              "The original roster survives the end of the summoner's fight");
        return std::pair{travellers->member(first_traveller).experience - before_xp,
                         items_carried(*travellers) - before_gear};
    };
    const auto waiting = reserve_spoils(std::nullopt);
    const auto ally = reserve_spoils(opengold::rules::Side::party);
    const auto opposing = reserve_spoils(opengold::rules::Side::opposition);
    check(ally == waiting && opposing.first > waiting.first &&
              opposing.second == waiting.second + his_items,
          "Only a defeated enemy reserve pays the native XP and the complete thug inventory");
    const auto collect_after_battle = [&](unsigned y, bool disintegrated = false)
    {
        session.place(5, 11, y, MapDirection::east);
        session.look();
        while (session.snapshot().phase == TourPhase::awaiting_continue)
        {
            check(session.continue_dialogue(session.snapshot().continue_ticket), "Read the combat event");
        }
        auto result = fight(*session.pending_encounter(), party, content);
        if (disintegrated)
        {
            for (auto &unit : result.combatants)
            {
                if (unit.side == opengold::rules::Side::opposition)
                {
                    unit.equipment_destroyed = true;
                }
            }
        }
        check(result.outcome == opengold::rules::Outcome::victory && session.resolve_combat(result),
              "The party defeats the thug");
        // Thrown gear can be spent in the fight. Count only the subsequent loot.
        const auto carried = items_carried(*party);
        player.play();
        return items_carried(*party) - carried;
    };
    check(collect_after_battle(5) == his_items, "The party takes every item dropped by the thug");
    check(collect_after_battle(5, true) == 0,
          "A disintegrated thug leaves no design items or scrolls");
    check(collect_after_battle(7) == 0, "A monster that keeps its treasure leaves none");

    // Where the party cannot die, a lost fight leaves the fallen with 1 Hit
    // Point and the adventure goes on.
    session.place(5, 11, 7, MapDirection::east);
    session.look();
    while (session.snapshot().phase == TourPhase::awaiting_continue)
    {
        check(session.choose(session.snapshot().continue_ticket, 0), "The words are read");
    }
    check(session.pending_encounter().has_value(), "The second thug attacks again");
    opengold::rules::HazardAttack blow;
    blow.automatic = true;
    blow.damage_bonus = party->member(first).vitals.hit_points;
    (void)party->hazard_attack(first, blow);
    check(party->member(first).vitals.hit_points <= 0 && !party->member(first).vitals.dead,
          "A member is down");
    opengold::rules::Snapshot lost;
    lost.outcome = opengold::rules::Outcome::defeat;
    check(session.resolve_combat(lost), "The lost fight's result is taken");
    check(party->member(first).vitals.hit_points == 1 &&
              session.snapshot().phase != TourPhase::defeated,
          "The fallen get up with 1 Hit Point and the adventure goes on");

    auto defeated = ua::UaSession::start(files);
    auto others = new_party(content);
    defeated.campaign_party(others);
    Player losing{defeated, others, content};
    losing.play();
    defeated.place(5, 8, 2, MapDirection::east);
    defeated.look();
    while (defeated.snapshot().phase == TourPhase::awaiting_continue)
    {
        check(defeated.choose(defeated.snapshot().continue_ticket, 0), "The words are read");
    }
    check(defeated.resolve_combat(lost) && defeated.snapshot().phase == TourPhase::defeated,
          "A lost fight ends an adventure where the party can die");
    bool refused = false;
    try
    {
        (void)defeated.saved_state();
    }
    catch (const std::logic_error &)
    {
        refused = true;
    }
    check(refused, "A defeated adventure cannot be saved as a victory");
}

void the_kits_wight_drains_and_two_restorations_recover_live_progress(
    const std::filesystem::path &kit)
{
    using namespace opengold;
    using rules::TempleService;
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_wight.dsn")));
    const auto content = ua::load_design_content(files);
    unsigned number = 1;
    for (; number <= 127; ++number)
    {
        const auto monster = ua::decode_monster(*files.data("MONST", number));
        if (monster && monster->name == "WIGHT")
        {
            break;
        }
    }
    check(number <= 127, "Find the installed kit's wight");
    auto wight = content.bestiary.at(ua::monster_key(number));
    check(std::ranges::find(wight.effects, 85, &original::Effect::code) != wight.effects.end(),
          "The installed wight carries a native one-level drain");
    // Keep the actual touch and restrict ordinary damage for both strikes.
    wight.attacks[0] = {2, 1, 1, 0};
    wight.attacks[1] = {};
    wight.thac0 = -40;
    wight.movement = 0;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::design_character_rules(original::default_aging, {10000, 3000});
    auto party = new_party(content, {"fighter"}, creation);
    party->set_wealth({0, 0, 0, 0, 3000, 0, 0});
    const auto pc = party->state().slots[0];
    const auto before = party->member(pc).character.sheet();
    check(before.original->class_levels[2] == 4 && party->member(pc).experience == 10000,
          "Start the actual design fighter at level four with ten thousand XP");
    const auto touch = [&](const std::shared_ptr<CampaignParty> &heroes, MemberId id)
    {
        CombatDemo combat(original::rules_module(content));
        combat.campaign_party(heroes);
        CampaignEncounter encounter;
        encounter.field.geometry.width = encounter.field.geometry.height = 8;
        encounter.field.geometry.terrain.assign(64, rules::Terrain::open);
        encounter.positions = {{3, 3}, {4, 3}};
        encounter.enemies.push_back({1000,
                                     "test:kit-wight",
                                     "WIGHT",
                                     rules::Side::opposition,
                                     {4, 3},
                                     wight.encode(),
                                     std::nullopt});
        const auto old = heroes->member(id).character.sheet().level;
        combat.encounter(std::move(encounter), 47);
        for (int action = 0; action < 120 && heroes->member(id).character.sheet().level == old;
             ++action)
        {
            const auto state = combat.combat().snapshot();
            const auto legal = combat.combat().legal_commands();
            const auto next =
                std::ranges::find_if(legal,
                                     [&](const rules::Command &c)
                                     {
                                         return state.actor == 1000
                                                    ? c.verb == "melee" && c.target == id
                                                    : c.verb == "end";
                                     });
            check(next != legal.end() && combat.submit(*next),
                  "Apply the installed wight's touch through ordinary combat");
        }
        check(heroes->member(id).character.sheet().level == old - 1,
              "The touch drains exactly one level");
        const auto checkpoint = combat.combat().save();
        check(original::rules_module(content)->restore(checkpoint)->save() == checkpoint,
              "The kit combat checkpoint preserves the native drain receipt");
    };
    const auto reload = [&]
    {
        const std::string assets = "Kit drain";
        const DesignSave design{files.design().string(), ua::UaSession::start(files).saved_state()};
        const auto bytes =
            encode_campaign(*party, nullptr, assets, GoldBoxGame::unlimited_adventures, &design);
        auto saved = decode_campaign(bytes, *creation, party->rule_module(), assets, nullptr);
        party->restore(std::move(saved.party));
        check(encode_campaign(*party, nullptr, assets, GoldBoxGame::unlimited_adventures,
                              &design) == bytes,
              "The saved kit party replays exact drain and restoration history");
    };
    touch(party, pc);
    reload();
    check(party->member(pc).experience == 6001 &&
              party->hall_training(pc, TrainingHall::fighters).denial == TrainingDenial::experience,
          "The fighter falls to the midpoint of 4001 and 8001 XP, below hall eligibility: " +
              std::to_string(party->member(pc).experience) + " XP; hall denial " +
              std::to_string(
                  static_cast<int>(party->hall_training(pc, TrainingHall::fighters).denial)));
    touch(party, pc);
    check(party->member(pc).experience == 3001,
          "The second drain takes the midpoint of levels two and three");
    reload();
    const auto paid = party->purse_gold();
    party->temple_service(pc, TempleService::restoration, 15000);
    check(party->member(pc).experience == 4001 && party->purse_gold() == paid - 15000 &&
              party->member(pc).character.sheet().original->class_levels[2] == 3,
          "The first 1500-platinum Restoration reaches the third-level threshold");
    party->award_experience(300, "test:UA-XP-between-restorations", pc);
    reload();
    party->temple_service(pc, TempleService::restoration, 15000);
    check(
        party->member(pc).experience == 10000 && party->purse_gold() == paid - 30000 &&
            party->member(pc).character.sheet().hit_points == before.hit_points &&
            party->member(pc).character.sheet().original->class_levels ==
                before.original->class_levels &&
            !party->temple_service_helps(pc, TempleService::restoration),
        "The second payment restores the saved XP, level and HP and leaves no further eligible loss");
    reload();
    const std::shared_ptr<const rules::CharacterRules> dual_creation =
        original::design_character_rules(original::default_aging, {17500, 0});
    auto multiclass = new_party(content, {"fighter_thief"}, dual_creation, {"half_elf"});
    const auto dual = multiclass->state().slots[0];
    const auto levels = multiclass->member(dual).character.sheet().original->class_levels;
    check(levels[2] == 4 && levels[6] == 4, "Both classes start level four on the split award");
    touch(multiclass, dual);
    const auto after = multiclass->member(dual).character.sheet().original->class_levels;
    check(after[2] == 4 && after[6] == 3 && multiclass->member(dual).experience == 3751,
          "With a level tie the kit drains the lower-threshold thief first");
    const std::shared_ptr<const rules::CharacterRules> priest_creation =
        original::design_character_rules(original::default_aging, {5000, 0});
    auto priests = new_party(content, {"cleric"}, priest_creation);
    const auto priest = priests->state().slots[0];
    const auto &priest_before = *priests->member(priest).character.sheet().original;
    check(priest_before.class_levels[0] == 3, "The caster begins at cleric level three");
    const auto level_two = std::ranges::find_if(
        priest_before.known_spells,
        [](int spell_number)
        {
            const auto *spell = original::spell(spell_number, GoldBoxGame::unlimited_adventures);
            return spell && spell->caster_class == original::SpellClass::cleric &&
                   spell->level == 2;
        });
    check(level_two != priest_before.known_spells.end(), "The priest knows a second-level prayer");
    const int number_two = *level_two;
    const auto prayer = original::spell_id(number_two);
    check(priests->rest() && priests->state().spell_rest.has_value(),
          "Rest before choosing the prayer");
    priests->choose_spells(priest, {{}, std::vector<std::string>{prayer}});
    check(std::ranges::find(priests->member(priest).character.sheet().prepared_spells, prayer) !=
              priests->member(priest).character.sheet().prepared_spells.end(),
          "The priest memorizes it");
    touch(priests, priest);
    const auto &after_priest = priests->member(priest);
    const auto body = original::Combatant::decode(after_priest.vitals.resources);
    check(body && after_priest.character.sheet().original->cleric_slots[1] == 0 &&
              std::ranges::find(after_priest.character.sheet().prepared_spells, prayer) ==
                  after_priest.character.sheet().prepared_spells.end() &&
              std::ranges::find(body->spells, number_two) == body->spells.end(),
          "The lost spell slot clears the prepared prayer in combat and on the sheet");
}

// Drains a fighter's level, as a fight's level drain leaves it: the lasting
// change the campaign keeps, which a Restoration gives back.
void drain_a_fighter_level(opengold::CampaignParty &party, opengold::MemberId id)
{
    namespace original = opengold::original;
    const auto &module = party.rule_module();
    const auto before = party.member(id).character.sheet();
    auto drained = *original::Combatant::decode(module.character_profile(before, {}).data);
    drained.class_levels[static_cast<std::size_t>(original::ClassSlot::fighter)] -= 1;
    drained.max_hit_points -= before.hit_points / 10;
    const opengold::rules::VitalState after{drained.max_hit_points, false, drained.encode(), {}};
    const auto drain = module.lasting_changes(before, after);
    check(drain.size() == 1, "The drain is a lasting change");
    auto state = party.checkpoint();
    for (auto &member : state.roster)
    {
        if (member.id == id)
        {
            check(member.character.advance(module, member.vitals, drain.front()),
                  "The fighter takes the drain");
        }
    }
    party.restore(std::move(state));
}

// The town's services and tests, each played as the test design sets them.
void the_town_serves_the_party(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_town.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content, std::vector<std::string>(6, "fighter"), {}, {"human", "elf"});
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    const auto first = party->state().slots[0];
    const auto visit = [&](unsigned x, unsigned y, std::vector<std::string> answers,
                           std::vector<std::string> typed = {})
    {
        session.place(7, x, y, MapDirection::north);
        player.answers = std::move(answers);
        player.typed = std::move(typed);
        player.said.clear();
        session.look();
        player.play();
    };
    // The hall trains a fighter with the experience for a level, for 1,000
    // platinum.
    party->grant_script_experience(300000, first);
    party->add_coins(opengold::Coin::platinum, 2000);
    const auto level = party->member(first).character.sheet().level;
    const auto money = opengold::gold_value(party->state().wealth, party->coin_rates());
    visit(1, 1, {"Yes", "FIGHTER 1"});
    check(player.heard("Congratulations... FIGHTER 1 has trained.") &&
              party->member(first).character.sheet().level == level + 1,
          "The hall trains a level");
    check(opengold::gold_value(party->state().wealth, party->coin_rates()) ==
              money - 1000 * party->coin_rates().worth[4] / party->coin_rates().worth[3],
          "Training costs 1,000 platinum");
    session.place(7, 2, 1, MapDirection::north);
    check(!session.in_tavern(), "The tavern view is hidden until its event opens");
    session.look();
    check(session.in_tavern(), "Opening the tavern menu shows the tavern view");
    player.answers = {"Talk", "Leave"};
    player.said.clear();
    player.play();
    check(player.heard("THEY SAY THE MAYOR HIDES GOLD.") && !session.in_tavern(),
          "The tavern tells its tale and leaving restores the exploration view");
    visit(2, 1, {"Fight"});
    check(player.fights == 1, "The brawl is the tavern's fight");
    // Count each item in a stack when checking purchases.
    const auto pieces = [&party, first]
    {
        unsigned count = 0;
        for (const auto &item : party->member(first).character.inventory().items())
        {
            count += item.quantity;
        }
        return count;
    };
    const auto carried = pieces();
    visit(3, 1, {"Buy"});
    check(pieces() > carried && player.heard("FIGHTER 1 buys"), "The shop sells an item");
    {
        // An independent lightweight record fills each slot, so the kit's
        // actual shop cannot merge its selected stock with the filler.
        const auto before = party->checkpoint();
        opengold::por::Equipment filler = party->member(first).item_sources.begin()->second;
        filler.stored.weight = 0;
        filler.stored.stack_size = 0;
        filler.stored.name_components[0] = 241;
        filler.stored.write_item_fields();
        const auto clear_pack = [&]
        {
            auto state = party->checkpoint();
            auto &buyer = *std::ranges::find(state.roster, first, &opengold::PartyMember::id);
            buyer.character.replace_inventory({});
            buyer.equipped.clear();
            buyer.item_sources.clear();
            party->restore(std::move(state));
        };
        clear_pack();
        while (party->member(first).character.inventory().items().size() < 15)
        {
            party->take_item(first, filler);
        }
        visit(3, 1, {"Buy"});
        check(party->member(first).character.inventory().items().size() == 16,
              "The kit's actual shop fills its sixteenth inventory record");
        clear_pack();
        for (unsigned i = 0; i < 16; ++i)
        {
            party->take_item(first, filler);
        }
        const auto held = party->state().wealth;
        party->select(opengold::PartySlot{0});
        session.place(7, 3, 1, MapDirection::north);
        session.look();
        choose_choice(session, "Buy");
        check(std::ranges::none_of(session.snapshot().choices,
                                   [](const auto &choice)
                                   {
                                       return choice.find("Arrow") != std::string::npos;
                                   }),
              "The kit's shop omits arrows from the listed wares");
        const auto first_offer = session.snapshot().choices.front();
        choose_choice(session, first_offer);
        check(session.snapshot().dialogue.find("overloaded") != std::string::npos &&
                  party->state().wealth == held &&
                  party->member(first).character.inventory().items().size() == 16,
              "Refused UA stock leaves the full pack and platinum untouched: " + first_offer +
                  " / " + session.snapshot().dialogue);
        player.answers = {"Back"};
        player.play();
        party->restore(before);
    }
    {
        const auto entering = party->checkpoint();
        party->set_wealth({0, 0, 0, 0, 199999, 0, 0});
        session.place(7, 5, 3, MapDirection::north);
        session.look();
        choose_choice(session, "Buy");
        const auto quote = session.snapshot().choices.front();
        check(quote.ends_with(" / 2000000 gp"), "UA displays the full shop quote: " + quote);
        const auto before = pieces();
        choose_choice(session, quote);
        check(session.snapshot().dialogue.find("Not enough money.") != std::string::npos &&
                  party->purse_gold() == 1999990 && pieces() == before,
              "The full checkout requires exactly 2,000,000 gp");
        player.answers = {"Exit"};
        player.play();
        party->add_coins(opengold::Coin::platinum, 1);
        visit(5, 3, {"Buy", quote, "Exit"});
        check(player.heard("FIGHTER 1 buys") && party->purse_gold() == 0 && pieces() > before,
              "An accepted 2,000,000 gp quote charges exactly that amount");
        party->restore(entering);
    }
    {
        const auto entering = party->checkpoint();
        auto empty = entering;
        empty.roster.front().character.replace_inventory({});
        empty.roster.front().equipped.clear();
        empty.roster.front().item_sources.clear();
        party->restore(std::move(empty));
        const auto items = ua::load_design_items(files);
        const auto offer = [&](std::string_view service, std::uint64_t item)
        {
            session.place(7, 6, 3, MapDirection::north);
            session.look();
            choose_choice(session, service);
            choose_choice(session, party->member(first).character.inventory().find(item)->get().name);
        };
        const auto finish = [&]
        {
            player.answers = {"Exit"};
            player.said.clear();
            player.play();
        };
        const auto take = [&](const opengold::por::Equipment &equipment)
        {
            party->take_item(first, equipment);
            return party->member(first).character.inventory().items().back().id;
        };
        const auto valuable = *ua::design_item(items, 58, false);
        const auto id = take(valuable);
        const auto purse = [&](unsigned platinum)
        {
            party->set_wealth({0, 0, 0, 0, platinum, 0, 0});
        };
        purse(20);
        offer("Identify", id);
        choose_choice(session, "No");
        finish();
        check(party->purse_gold() == 200 && !party->member(first).item_sources.at(id).identified(),
              "Declining identification leaves the unknown item and 20 platinum");
        purse(19);
        offer("Identify", id);
        choose_choice(session, "Yes");
        finish();
        check(player.heard("Not enough money.") && party->purse_gold() == 190,
              "Nineteen platinum cannot buy identification");
        purse(20);
        offer("Identify", id);
        choose_choice(session, "Yes");
        finish();
        check(player.heard("The item is identified.") && party->purse_gold() == 0 &&
              party->member(first).item_sources.at(id).identified(),
              "Accepted identification consumes exactly 20 platinum");
        auto old_party = party->checkpoint();
        auto &old_holder = old_party.roster.front();
        auto &old_item = old_holder.item_sources.at(id).stored;
        old_item.raw = {};
        auto old_inventory = old_holder.character.inventory();
        old_inventory.redefine(id, opengold::por::original_item_key(old_item));
        old_holder.character.replace_inventory(std::move(old_inventory));
        party->restore(old_party);
        const opengold::DesignSave design{files.design().string(), session.saved_state()};
        const auto old_save = opengold::encode_campaign(*party, nullptr, "ua-shop",
                                    GoldBoxGame::unlimited_adventures, &design);
        const auto creation = opengold::original::character_rules(opengold::original::default_aging,
                                                                  GoldBoxGame::unlimited_adventures);
        party->restore(opengold::decode_campaign(old_save, *creation, party->rule_module(),
                                                 "ua-shop", nullptr).party);
        const auto &restored = party->member(first).item_sources.at(id);
        check(restored.stored.raw[46] == valuable.stored.type &&
              restored.stored.raw[50] == valuable.stored.magic_bonus,
              "Existing UA inventories recover the actual equipment type and magic bonus");
        purse(20);
        offer("Identify", id);
        choose_choice(session, "Yes");
        finish();
        check(player.heard("nothing new") && !player.heard("Not enough money.") &&
              party->purse_gold() == 0, "A paid repeat identification has its own outcome");
        auto bundle = *ua::design_item(items, 1, true);
        bundle.stored.type = 0x49;
        bundle.stored.raw[46] = 0x49;
        const auto bundle_id = take(bundle);
        purse(20);
        offer("Identify", bundle_id);
        finish();
        check(player.heard("bundle first") && party->purse_gold() == 200,
              "The shop refuses an intact bundle without quoting or charging");

        offer("Sell", id);
        check(session.snapshot().dialogue.find("2500 gp") != std::string::npos,
              "Sale quotes half the native 500 platinum value");
        choose_choice(session, "No");
        finish();
        check(party->member(first).character.inventory().find(id) && party->purse_gold() == 200,
              "Declining the quoted sale preserves the item and purse");
        party->equip(first, id, opengold::rules::EquipmentOperation::equip);
        session.place(7, 6, 3, MapDirection::north);
        session.look();
        choose_choice(session, "Sell");
        const auto readied = party->member(first).character.inventory().find(id)->get().name;
        check(std::ranges::find(session.snapshot().choices, readied) == session.snapshot().choices.end(),
              "A readied item cannot be offered for sale");
        choose_choice(session, "Exit");
        finish();
        party->unequip(first, id);
        auto npc = party->checkpoint();
        npc.roster.front().npc_source = "kit:npc";
        std::swap(npc.slots[0], npc.slots[6]);
        npc.selected_slot = opengold::PartySlot{6};
        party->restore(npc);
        session.place(7, 6, 3, MapDirection::north);
        session.look();
        choose_choice(session, "Sell");
        check(session.snapshot().choices == std::vector<std::string>{"Exit"},
              "An active NPC cannot sell gear");
        choose_choice(session, "Exit");
        finish();
        npc.roster.front().vitals.hit_points = 0;
        party->restore(npc);
        offer("Sell", id);
        const auto sale_ticket = session.snapshot().continue_ticket;
        choose_choice(session, "Yes");
        check(!session.choose(sale_ticket, 0), "An accepted sale ticket cannot pay twice");
        finish();
        check(!party->member(first).character.inventory().find(id) && party->purse_gold() == 2700,
              "A disabled NPC can sell an unreadied item for its quoted price");
        offer("Sell", bundle_id);
        check(session.snapshot().dialogue.find("dispose") != std::string::npos,
              "Zero-value goods have a disposal choice");
        choose_choice(session, "No");
        finish();
        check(party->member(first).character.inventory().find(bundle_id).has_value(),
              "Declining disposal retains the item");
        offer("Sell", bundle_id);
        choose_choice(session, "Yes");
        finish();
        check(!party->member(first).character.inventory().find(bundle_id) &&
              party->purse_gold() == 2700, "Accepted disposal pays no coins");
        party->restore(entering);
    }
    {
        const auto healthy = party->checkpoint();
        auto wounded = healthy;
        const auto maximum = party->member(first).character.sheet().hit_points;
        wounded.roster.front().vitals.hit_points = maximum - 1;
        party->restore(std::move(wounded));
        party->set_wealth({0, 0, 0, 0, 150, 0, 0});
        visit(4, 1, {"Donate", "Heal", "Cure Light Wounds / 200 gp", "FIGHTER 1", "Yes", "Leave"},
              {"1000"});
        check(player.heard("Thank you for your generous donation.") &&
                  player.heard("FIGHTER 1 is cured.") && player.heard("THE PRIESTS BLESS YOU.") &&
                  party->purse_gold() == 300 && party->member(first).vitals.hit_points == maximum &&
                  session.snapshot().pose.x == 7 && session.snapshot().pose.y == 13,
              "A qualifying tithe leaves time to buy healing before the authored teleport");
        visit(4, 1, {"Donate", "Leave"}, {"0"});
        check(!player.heard("THE PRIESTS BLESS YOU.") && party->purse_gold() == 300,
              "A canceled donation cannot retrigger the teleport");
        visit(4, 1, {"Donate", "Leave"}, {"1000"});
        check(player.heard("Not enough money.") && !player.heard("THE PRIESTS BLESS YOU.") &&
                  party->purse_gold() == 300, "An unaffordable donation earns no threshold credit");
        party->set_wealth({0, 0, 0, 0, 100, 0, 0});
        visit(4, 1, {"Donate", "Leave"}, {"999"});
        check(!player.heard("THE PRIESTS BLESS YOU.") && party->purse_gold() == 1 &&
                  session.snapshot().pose.x == 4 && session.snapshot().pose.y == 1,
              "Leaving one gold piece below the threshold retains the counter without teleporting");
        visit(4, 1, {"Donate", "Donate", "Leave"}, {"1", "0"});
        check(player.heard("THE PRIESTS BLESS YOU.") && party->purse_gold() == 0 &&
                  session.snapshot().pose.x == 7 && session.snapshot().pose.y == 13,
              "The next real donation completes the threshold; a later zero does not clear it");
        party->restore(healthy);
    }
    // The temple's Restoration (temple.c, restore_levels): its level 7
    // offers it, for 1,500 platinum at rate 10, and it gives the drained
    // level back.
    const auto level_before_drain = party->member(first).character.sheet().level;
    drain_a_fighter_level(*party, first);
    check(party->member(first).character.sheet().level == level_before_drain - 1,
          "The fighter is drained a level");
    party->add_coins(opengold::Coin::platinum, 1500);
    const auto before_restoration =
        opengold::gold_value(party->state().wealth, party->coin_rates());
    visit(4, 1, {"Heal", "Restoration / 15000 gp", "FIGHTER 1", "No", "Leave"});
    check(player.heard("Restoration costs 15000 gp. Pay for the cure?") &&
              party->purse_gold() == before_restoration &&
              party->member(first).character.sheet().level == level_before_drain - 1,
          "Declining an eligible paid cure preserves the purse and the patient's condition");
    visit(4, 1, {"Heal", "Restoration / 15000 gp", "FIGHTER 1", "Yes", "Leave"});
    check(player.heard("FIGHTER 1 is cured.") &&
              party->member(first).character.sheet().level == level_before_drain,
          "The temple's Restoration gives the drained level back");
    // 1 platinum is 10 gold in a design (the user's answer, 2026-11-14).
    check(opengold::gold_value(party->state().wealth, party->coin_rates()) ==
              before_restoration - 15'000,
          "Restoration costs 1,500 platinum");
    // The kit calls its fifth- and seventh-level spells from the temple.
    // Their race/Constitution gates and their permanent costs are distinct.
    {
        using namespace opengold;
        using rules::Ability;
        const auto healthy = party->checkpoint();
        const auto &module = party->rule_module();
        const auto die = [&](MemberId id)
        {
            auto state = party->checkpoint();
            auto &patient = *std::ranges::find(state.roster, id, &PartyMember::id);
            patient.vitals.dead = true;
            patient.vitals.hit_points = 0;
            party->restore(std::move(state));
        };
        const auto visit_for = [&](std::string service, std::string name, bool confirm)
        {
            std::vector<std::string> answers{"Heal", service, name};
            if (confirm)
            {
                answers.push_back("Yes");
            }
            answers.push_back("Leave");
            const bool fifth_level = service.starts_with("Raise Dead");
            visit(fifth_level ? 3 : 4, fifth_level ? 3 : 1, std::move(answers));
        };
        const auto elf = healthy.slots[1];
        for (const auto &service : {"Raise Dead / 11000 gp", "Resurrection / 20000 gp"})
        {
            die(elf);
            party->set_wealth({0, 0, 0, 0, 2000, 0, 0});
            visit_for(service, "FIGHTER 2", false);
            check(party->member(elf).vitals.dead && party->state().wealth[4] == 2000,
                  "The temple cannot raise a full elf");
        }
        const auto reload = [&]
        {
            const DesignSave design{files.design().string(), session.saved_state()};
            const auto bytes = encode_campaign(*party, nullptr, "Kit temple",
                                               GoldBoxGame::unlimited_adventures, &design);
            auto saved =
                decode_campaign(bytes, *party->character_rules(), module, "Kit temple", nullptr);
            party->restore(std::move(saved.party));
        };
        const auto sheet = party->member(first).character.sheet();
        {
            auto fighter = sheet;
            fighter.original->class_levels = {};
            fighter.original->class_levels[2] = 5;
            fighter.original->rolled_hit_points = 20;
            fighter.base[Ability::constitution] = fighter.scores[Ability::constitution] = 16;
            fighter.hit_points = 30;
            rules::VitalState vitals{1};
            auto historical = fighter;
            rules::AdvancementChoice old_raise;
            old_raise.rules_data = "raised spell";
            check(module.advance_character(historical, vitals, old_raise) &&
                      historical.base[Ability::constitution] == 15 && historical.hit_points == 30,
                  "A saved earlier raising retains the maximum HP recorded under the old rules");
            const auto receipt = module.revival_changes(fighter, rules::Revival::temple, vitals);
            check(receipt.size() == 1 && module.advance_character(fighter, vitals, receipt.front()) &&
                      fighter.base[Ability::constitution] == 15 && fighter.hit_points == 25,
                  "A raised fighter loses exactly five maximum HP when the CON bonus drops by one");
        }
        for (const bool dead : {true, false})
        {
            auto state = healthy;
            auto &vitals = state.roster.front().vitals;
            vitals.hit_points = dead ? 0 : 3;
            vitals.dead = dead;
            const std::array<original::Effect, 4> conditions{{{55}, {22}, {15}, {36}}};
            vitals.resources = original::rested_state(conditions);
            party->restore(std::move(state));
            const unsigned fee = dead ? 200 : 400;
            party->set_wealth({0, 0, 0, 0, fee - 1, 0, 0});
            const std::vector<std::string> answers{
                "Heal", "Neutralize Poison / " + std::to_string(fee * 10) + " gp", "FIGHTER 1",
                "Yes", "Leave"};
            visit(4, dead ? 1 : 3, answers);
            check(party->member(first).vitals.resources == original::rested_state(conditions) &&
                      party->state().wealth[4] == fee - 1, "Unaffordable poison treatment leaves the patient alone");
            party->add_coins(Coin::platinum, 1);
            visit(4, dead ? 1 : 3, answers);
            reload();
            const auto &patient = party->member(first);
            check(!patient.vitals.dead && patient.vitals.hit_points == (dead ? 1 : 3) &&
                      patient.character.sheet().base == sheet.base && party->purse_gold() == 0 &&
                      original::carried_state(patient.vitals.resources, GoldBoxGame::unlimited_adventures).conditions ==
                          std::vector<original::Effect>{{36}},
                  "The kit cures living and dead poisoned patients for the design's fee, without a raising penalty");
        }
        party->restore(healthy);
        die(first);
        party->set_wealth({0, 0, 0, 0, 1999, 0, 0});
        visit_for("Resurrection / 20000 gp", "FIGHTER 1", true);
        check(party->member(first).vitals.dead && party->state().wealth[4] == 1999 &&
                  player.heard("Not enough money."),
              "The temple refuses an underpaid Resurrection");
        party->add_coins(Coin::platinum, 1);
        visit_for("Resurrection / 20000 gp", "FIGHTER 1", true);
        reload();
        const auto &raised = party->member(first);
        check(!raised.vitals.dead && raised.vitals.hit_points == sheet.hit_points &&
                  raised.character.sheet().hit_points == sheet.hit_points &&
                  raised.character.sheet().base[Ability::constitution] ==
                      sheet.base[Ability::constitution] &&
                  party->purse_gold() == 0,
              "Resurrection keeps every HP and Constitution after reloading");

        while (party->member(first).character.sheet().base[Ability::constitution] > 1)
        {
            const auto &before = party->member(first).character.sheet();
            party->keep_lasting_change(first,
                                       module.revival_changes(before, rules::Revival::spell).at(0));
        }
        die(first);
        party->set_wealth({0, 0, 0, 0, 1100, 0, 0});
        visit_for("Raise Dead / 11000 gp", "FIGHTER 1", true);
        reload();
        const auto &raised_again = party->member(first);
        check(!raised_again.vitals.dead && raised_again.vitals.hit_points == 1 &&
                  raised_again.character.sheet().base[Ability::constitution] == 0 &&
                  raised_again.character.sheet().hit_points == std::max(1, sheet.original->rolled_hit_points) &&
                  party->purse_gold() == 0,
              "Raise Dead takes the last point of Constitution and returns the patient at one HP");
        die(first);
        party->set_wealth({0, 0, 0, 0, 2000, 0, 0});
        for (const auto &service : {"Raise Dead / 11000 gp", "Resurrection / 20000 gp"})
        {
            visit_for(service, "FIGHTER 1", false);
            check(party->member(first).vitals.dead && party->state().wealth[4] == 2000,
                  "Neither service raises a patient at zero base Constitution");
        }
        party->restore(healthy);
        die(first);
        visit(2, 3, {"Heal", "Raise Dead / 0 gp", "FIGHTER 1", "Leave"});
        check(!party->member(first).vitals.dead && party->state().wealth == healthy.wealth &&
                  !player.heard("Pay for the cure?"),
              "A free service cures immediately and returns to the temple menu");
        party->restore(healthy);
    }
    {
        const auto healthy = party->checkpoint();
        auto patients = healthy;
        patients.roster[0].vitals = {1,
                                     false,
                                     opengold::original::rested_state(
                                         std::array{opengold::original::Effect{33, 0, 1, false}}),
                                     {}};
        patients.roster[1].vitals = {0, true,
                                     opengold::original::rested_state(
                                         std::array{opengold::original::Effect{55, 0, 1, false}}),
                                     "Poisoned"};
        party->restore(std::move(patients));
        visit(7, 3, {"Repair", "Repair", "Leave"});
        check(party->member(first).vitals.hit_points ==
                      party->member(first).character.sheet().hit_points &&
                  !party->member(party->state().slots[1]).vitals.dead &&
                  party->member(party->state().slots[1]).vitals.hit_points ==
                      party->member(party->state().slots[1]).character.sheet().hit_points &&
                  party->state().wealth == healthy.wealth,
              "A free level-seven kit temple Repairs the whole party, including a poisoned elf");
        for (const auto &where : {std::pair{2U, 3U}, std::pair{4U, 1U}})
        {
            session.place(7, where.first, where.second, MapDirection::north);
            session.look();
            const auto choices = session.snapshot().choices;
            check(!choices.empty() && std::ranges::find(choices, "Repair") == choices.end(),
                  "A lower-level or charging kit temple does not offer Repair");
            player.answers = {"Leave"};
            player.play();
        }
        party->restore(healthy);
    }
    party->add_coins(opengold::Coin::gold, 1);
    const auto purse = party->state().wealth;
    visit(5, 1, {"Money", "Exit"});
    check(party->state().wealth == opengold::Purse{}, "The vault keeps gold and legacy coins");
    visit(5, 1, {"Take", "Exit"});
    check(party->state().wealth == purse, "The vault gives it back");
    // Appraise at the shop: a gem sold for its value in platinum, a jewel
    // kept as an item worth twice it.
    party->add_coins(opengold::Coin::gems, 2);
    party->add_coins(opengold::Coin::jewelry, 1);
    const auto before_appraisal = party->state().wealth;
    const auto unappraised = pieces();
    visit(3, 1, {"Appraise", "Gems", "Sell", "Jewelry", "Keep", "Exit", "Exit"});
    const auto &appraised = party->state().wealth;
    check(player.heard("You have a fine collection of:") && player.heard("The gem is valued at") &&
              player.heard("The jewel is valued at"),
          "The shop appraises a gem and a jewel");
    check(appraised[5] == before_appraisal[5] - 1 && appraised[6] == before_appraisal[6] - 1 &&
              appraised[3] >= before_appraisal[3] + 50,
          "The gem is sold and the jewel kept");
    const auto kept_jewel = [&party, first]
    {
        const auto &member = party->member(first);
        for (const auto &item : member.character.inventory().items())
        {
            if (item.name == "Jewelry")
            {
                return member.item_sources.at(item.id).stored.value;
            }
        }
        return std::uint16_t{0};
    };
    check(pieces() == unappraised + 1 && kept_jewel() >= 100, "The kept jewel is an item");
    // The vault keeps an item, in a saved game too, and gives it back.
    visit(5, 1, {"Items", "Jewelry", "Exit"});
    check(player.heard("Your Jewelry will be left in the vault.") && pieces() == unappraised &&
              kept_jewel() == 0,
          "The vault keeps an item");
    auto resumed = ua::UaSession::resume(files, session.saved_state());
    resumed.campaign_party(party);
    Player returning{resumed, party, content};
    resumed.place(7, 5, 1, MapDirection::north);
    returning.answers = {"Take", "Items", "Jewelry", "Exit"};
    resumed.look();
    returning.play();
    check(pieces() == unappraised + 1 && kept_jewel() >= 100,
          "A saved game's vault gives the item back");
    visit(6, 1, {});
    check(session.snapshot().inn_rest_offered && !session.can_leave(),
          "A design's inn pauses its event for the lodging dialog");
    const auto before_inn = party->state().time_minutes;
    session.decline_inn_rest();
    check(session.can_leave() && party->state().time_minutes == before_inn,
          "Cancel closes the inn service without advancing time");
    visit(6, 1, {});
    const auto arriving = party->state().time_minutes;
    check(session.start_inn_rest({.duration = std::chrono::hours{8}}) &&
              party->state().time_minutes == arriving + 8 * 60 &&
              !session.snapshot().inn_rest_offered && session.can_leave(),
          "A completed stay rests and returns to the design's event flow");
    visit(7, 1, {"Pub", "Talk", "Leave", "Leave"});
    check(player.heard("THE TOWN SQUARE.") && player.heard("The party enters a tavern.") &&
              player.heard("THEY SAY THE MAYOR HIDES GOLD."),
          "The small town has a pub");
    visit(8, 1, {});
    check(session.snapshot().pose.x == 9 && session.snapshot().pose.y == 4 &&
              session.snapshot().pose.facing == MapDirection::south &&
              player.heard("THE GUIDE LEADS YOU.") && player.heard("HERE YOU ARE."),
          "The guide leads the party along its path");
    visit(9, 1, {});
    check(player.heard("A WARRIOR JOINS YOU.") && party->state().slots[6], "An NPC joins");
    visit(10, 1, {});
    check(player.heard("THE WARRIOR NODS."), "The NPC's words are heard with it in the party");
    visit(11, 1, {});
    check(player.heard("THE WARRIOR LEAVES.") && !party->state().slots[6], "The NPC leaves");
    visit(10, 1, {});
    check(!player.heard("THE WARRIOR NODS."), "Its words are not heard without it");
    visit(12, 1, {"Approach", "Talk"});
    check(player.heard("THE STRANGERS GREET YOU."), "Approached, the strangers talk");
    const auto experience = party->member(first).experience;
    visit(13, 1, {"FIGHTER 1"});
    check(player.heard("THE DOOR GIVES WAY.") && party->member(first).experience > experience,
          "A strong member opens the door, and its success chains on");
    const auto toll = party->state().wealth;
    visit(14, 1, {"FIGHTER 1"});
    check(player.heard("THE TOLL IS PAID.") && party->state().wealth != toll, "The toll is paid");
    visit(1, 3, {}, {"swordfish"});
    check(player.heard("PASS, FRIEND."), "The password is taken in any case");
    visit(1, 3, {}, {"FISH", "TUNA"});
    check(player.heard("Wrong, try again.") && player.heard("BEGONE."), "Two wrong answers fail");
    check(session.diagnostics().empty(), "Every event of the town is played");

    // The same authored, fighter-only hall offers a qualifying human a free
    // change to another class independently of its list of classes taught.
    party = new_party(content, {"fighter"});
    const auto dual = party->state().slots[0];
    opengold::test::modify_to_the_highest(*party, dual);
    session.campaign_party(party);
    player.party = party;
    const auto before_change = party->state().wealth;
    visit(1, 1,
          {"Yes", "FIGHTER 1: change class", "Back", "FIGHTER 1: change class", "Cleric", "Exit"});
    check(
        player.answers.empty() && player.heard("FIGHTER 1 is now a 1st level Cleric.") &&
            party->member(dual).character.sheet().character_class == "Cleric" &&
            party->member(dual).experience == 0 && party->state().wealth == before_change,
        "The player can cancel and return to change class in the kit's training hall without paying");
}

// The game's exploration view plays a design through ExplorationSession, as
// it plays a DAX campaign (docs/PROJECT-REFERENCE.md, The seam).
void the_view_plays_it_through_the_seam(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_seam.dsn")));
    const auto content = ua::load_design_content(files);
    auto design = std::make_unique<ua::UaSession>(ua::UaSession::start(files));
    opengold::ExplorationSession &session = *design;
    // Return to every text, as the view's Continue gives it.
    const auto read_on = [&session]
    {
        while (session.snapshot().phase == TourPhase::awaiting_continue)
        {
            check(session.choose(session.snapshot().continue_ticket, 0),
                  "Return goes on from words");
        }
    };
    check(ua::is_design_folder(files.design()) && !ua::is_design_folder(kit),
          "A design's folder is named NAME.DSN");
    check(session.dax() == nullptr, "A design has none of a DAX campaign's features");
    check(session.snapshot().tour_finished, "A design has no guided opening");
    check(session.area_name() == "THE TEST HALL",
          "The area's name is the designer's: " + session.area_name());
    const auto view = session.view_picture();
    check(view && view->width == 88, "The window shows the dungeon's 3D view");
    check(session.can_leave(), "Nothing waits before the party arrives");
    const auto party = new_party(content);
    session.campaign_party(party);
    check(!session.can_leave() && session.snapshot().phase == TourPhase::awaiting_continue,
          "The welcome waits for Return");
    read_on();
    // A fight the view cannot set up stops the adventure, saying why.
    design->place(5, 8, 2, MapDirection::east);
    design->look();
    read_on();
    check(session.snapshot().phase == TourPhase::combat && session.pending_encounter(),
          "The kobolds attack");
    check(session.reject_combat("No battlefield") &&
              session.snapshot().phase == TourPhase::faulted &&
              session.snapshot().diagnostic == "No battlefield" && !session.pending_encounter(),
          "A refused fight stops the adventure with its reason");
    // Restart: the design from its start, its welcome again.
    session.restart();
    session.campaign_party(party);
    check(session.snapshot().pose.x == 2 && session.snapshot().pose.y == 2 &&
              session.snapshot().dialogue.find("WELCOME TO THE TEST HALL") != std::string::npos,
          "Restart begins the design again");
    read_on();
    // The hall's overhead map: its walls, its doors, and where the party has been.
    const auto *map = session.area_map();
    check(map && map->at(2, 0).walls[0] && map->at(9, 5).doors[1] && !map->at(9, 5).walls[1] &&
              session.snapshot().seen.test(2 * 16 + 2),
          "The hall's overhead map shows its edge, its locked door and the start");
    design->place(6, 2, 2, MapDirection::north);
    check(session.area_map() == nullptr, "The cellar's designer hid its map");
    // An overland area shows its big picture through the seam.
    design->place(1, 0, 0, MapDirection::north);
    check(session.view_picture() && session.view_picture()->width == 304,
          "An overland area shows its big picture");
}

// The kit's monster effects as the fight's (docs/PROJECT-REFERENCE.md, Monsters'
// effects), a "no magic" fight, and the cellar's step event.
void the_kits_monsters_and_events_play_as_the_kit_has_them(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(
        kit, build_test_design(kit, temporary_design("opengold_ua_effects.dsn")));
    const auto items = ua::load_design_items(files);
    const auto effects = [&](unsigned number)
    {
        const auto monster = *ua::decode_monster(*files.data("MONST", number));
        std::vector<int> codes;
        for (const auto &effect : ua::monster_combatant(monster, items, {1, 1}).effects)
        {
            codes.push_back(effect.code);
        }
        return codes;
    };
    const auto has = [](const std::vector<int> &codes, int code)
    {
        return std::ranges::find(codes, code) != codes.end();
    };
    // The skeleton:half damage from edged weapons (Pool's 115), no fear
    // (Secret's 492) and no cold (Curse's 310).
    const auto skeleton = effects(18);
    check(has(skeleton, 115) && has(skeleton, 492) && has(skeleton, 310),
          "The kit's skeleton fights with its effects");
    // The troll's return and regeneration are Pool of Radiance's own.
    const auto troll = effects(9);
    check(has(troll, 100) && has(troll, 101), "The kit's troll returns and regenerates");
    // The effects only the kit has, past its own numbers, on the monsters that
    // carry them (opengold_original_combat_tests plays each).
    const std::vector<std::pair<unsigned, int>> own{
        {71, 40},  {53, 76},  {71, 80},  {110, 81}, {38, 90},  {47, 99},  {57, 125},
        {26, 126}, {21, 137}, {24, 168}, {52, 186}, {52, 193}, {43, 195}, {56, 219},
        {22, 103}, {70, 60},  {16, 88},  {20, 224}, {55, 108}, {45, 117}, {24, 170}};
    for (const auto &[number, code] : own)
    {
        check(has(effects(number), code + opengold::original::kit_effect_offset),
              "Monster " + std::to_string(number) + " carries the kit's " + std::to_string(code));
    }
    // The rakshasa and rakshasa rukh die of a quarrel of slaying (the kit's
    // 82) as Pools of Darkness's rakshasa of a blessed bolt (552).
    check(has(effects(71), 552) && has(effects(110), 552),
          "The kit's rakshasas die of a quarrel of slaying");
    // Monsters 37 and 41 breathe lightning as Pools of Darkness's blue dragon
    // does (the kit's 91, its 561).
    check(has(effects(37), 561) && has(effects(41), 561),
          "The kit's lightning breathers breathe as Pools of Darkness's blue dragon");
    // Its monster types (+BFh) are the fight's kin: a goblin a dwarf's foe
    // and a ranger's, an ogre a giant and one a gnome defends against.
    namespace kin = opengold::original::kin;
    const auto numbers = [&](unsigned number)
    {
        return ua::monster_combatant(*ua::decode_monster(*files.data("MONST", number)), items,
                                     {1, 1});
    };
    const auto goblin = numbers(2), ogre = numbers(8);
    const auto ranger_foe = opengold::original::trait::ranger_foe;
    const auto spell_traits = [&](unsigned number)
    {
        const auto monster = *ua::decode_monster(*files.data("MONST", number));
        namespace trait = opengold::original::trait;
        const auto type = monster.raw[0xBF], immunity = monster.raw[0xC0];
        return (type & 2 ? trait::mammal : 0) | (type & 0x40 ? trait::hold_animal : 0) |
               (immunity & 2 ? trait::mind_spell_target : 0) |
               (immunity & 8 ? trait::immune_to_death_magic : 0);
    };
    check(goblin.kin == (kin::dwarf_foe | kin::gnome_foe) &&
              goblin.traits == (ranger_foe | spell_traits(2)),
          "The kit's goblin is a dwarf's foe, a gnome's and a ranger's");
    check(
        ogre.kin == (kin::giant | kin::bugbear) &&
            ogre.traits == (ranger_foe | spell_traits(8) | opengold::original::trait::giant_bane |
                            opengold::original::trait::animal_invisibility_mask),
        "The kit's ogre retains its combat traits and the native type mask tested by Invisibility to Animals");
    // The black pudding and the gorgon against the party, in the game's fight.
    const auto content = ua::load_design_content(files);
    const auto against = [&](unsigned number, const std::string &name, int commands)
    {
        auto encounter = hall_fight(files, content, 8, 2, MapDirection::east);
        for (auto &enemy : encounter.enemies)
        {
            enemy.definition = ua::monster_key(number);
            enemy.name = name;
        }
        return fight(encounter, new_party(content), content, commands);
    };
    const auto pudding_fight = against(52, "BLACK PUDDING", 400);
    const auto blows_on = [](const opengold::rules::Snapshot &state, std::string_view name)
    {
        std::vector<std::string> damage;
        for (const auto &entry : state.log_entries)
        {
            const auto &arguments = entry.message.arguments;
            if (entry.message.source == "{attacker} hits {name} for {damage}." &&
                arguments[1].value.starts_with(name))
            {
                damage.push_back(arguments[2].value);
            }
        }
        return damage;
    };
    const auto on_pudding = blows_on(pudding_fight, "BLACK PUDDING");
    check(!on_pudding.empty() && std::ranges::all_of(on_pudding,
                                                     [](const std::string &damage)
                                                     {
                                                         return damage == "0";
                                                     }),
          "The party's blows do the kit's black pudding no harm");
    const auto gorgon_fight = against(43, "GORGON", 400);
    check(std::ranges::any_of(gorgon_fight.log_entries,
                              [](const opengold::rules::LogEntry &entry)
                              {
                                  return entry.message.source == "{name} is stoned.";
                              }),
          "The kit's gorgon breathes the party to stone");
    // Its spellcasters' memorized spells (+C6h), by the kit's numbers, which
    // are Pools of Darkness's: the magic-user of level 15 has Fireball, Cone
    // of Cold, Iron Skin and Delayed Blast Fireball; the cleric of level 20
    // Heal, Harm and Destruction.
    const auto memorized = [&](unsigned number)
    {
        return numbers(number).spells;
    };
    const auto mage = memorized(94), priest = memorized(99);
    check(has(mage, 47) && has(mage, 192) && has(mage, 319) && has(mage, 315) && mage.size() == 28,
          "The kit's high magic-user memorizes its spells");
    check(has(priest, 236) && has(priest, 256) && has(priest, 304) && !has(priest, 36),
          "The kit's high cleric memorizes Heal, Harm and Destruction");
    check(memorized(1).empty(), "A kobold has no spells");
    const auto mage_fight = against(86, "MAGE", 400);
    check(std::ranges::any_of(mage_fight.log_entries,
                              [](const opengold::rules::LogEntry &entry)
                              {
                                  return entry.message.source == "{name} casts {spell}." &&
                                         entry.message.arguments[0].value.starts_with("MAGE");
                              }),
          "The kit's magic-users cast their spells at the party");
    // The no-magic fight.
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    session.place(5, 1, 13, MapDirection::north);
    session.look();
    check(session.pending_encounter() && session.pending_encounter()->no_magic,
          "The fight's event bars magic");
    player.play();
    session.place(5, 8, 2, MapDirection::east);
    session.look();
    while (session.snapshot().phase == TourPhase::awaiting_continue)
    {
        check(session.choose(session.snapshot().continue_ticket, 0), "Return goes on");
    }
    check(session.pending_encounter() && !session.pending_encounter()->no_magic,
          "Other fights allow it");
    player.play();
    // The cellar's draft: every third step.
    session.place(6, 1, 4, MapDirection::east);
    player.said.clear();
    for (int step = 0; step < 3; ++step)
    {
        check(!player.heard("A DRAFT CHILLS THE PARTY."), "The draft waits for its third step");
        check(session.explore(ExplorationCommand::forward), "The party walks the cellar");
        player.play();
    }
    check(player.heard("A DRAFT CHILLS THE PARTY."), "The third step brings the draft");
    // A step takes the kit's minute, ten searching (move.c, move_forward),
    // until the game's settings say otherwise.
    const auto milliseconds = [&party]
    {
        return party->state().time_minutes * 60000 + party->state().subminute_milliseconds;
    };
    const opengold::por::StepTimes chosen{std::chrono::seconds{6}, std::chrono::minutes{20}};
    for (const auto &[set, searching, takes_ms] :
         {std::tuple{false, false, 60000ULL}, std::tuple{false, true, 600000ULL},
          std::tuple{true, false, 6000ULL}, std::tuple{true, true, 1200000ULL}})
    {
        if (set)
        {
            session.step_times(chosen);
        }
        session.set_searching(searching);
        session.place(6, 1, 4, MapDirection::east);
        const auto before = milliseconds();
        check(session.explore(ExplorationCommand::forward), "The party walks the cellar");
        check(milliseconds() - before == takes_ms, "A step takes " + std::to_string(takes_ms) +
                                                       " ms, not " +
                                                       std::to_string(milliseconds() - before));
        player.play();
    }
    session.set_searching(false);
}

// The kit's items' special effects while readied (docs/PROJECT-REFERENCE.md, Items'
// special effects): each of ITEM.DAT's that gives an effect gives the fight's
// that does as the kit's does, and only while readied; gauntlets of ogre
// power make Strength 18/00 and a girdle of giant strength 23.
void the_kits_items_work_when_readied(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(
        kit, build_test_design(kit, temporary_design("opengold_ua_readied.dsn")));
    const auto items = ua::load_design_items(files);
    namespace original = opengold::original;
    const auto wielding = [&](unsigned number, bool readied)
    {
        auto item = *ua::design_item(items, number, true);
        item.stored.readied_raw = readied ? 1 : 0;
        opengold::por::CharacterRecord record;
        record.game = GoldBoxGame::unlimited_adventures;
        record.current_abilities.strength = 12;
        const std::vector<original::CarriedItem> carried{{item.stored, item.base}};
        return original::combatant_from_record(record, carried);
    };
    const auto gives = [&](unsigned number, int code)
    {
        const auto &effects = wielding(number, true).effects;
        return std::ranges::find(effects, code, &original::Effect::code) != effects.end() &&
               wielding(number, false).effects.empty();
    };
    constexpr int own = original::kit_effect_offset;
    const std::vector<std::pair<unsigned, int>> given{
        {214, 115 + own}, {213, 75 + own}, {235, 237},     {237, 45}, {48, 89},
        {231, 335},       {230, 10},       {224, 36},      {234, 56}, {207, 478},
        {232, 61 + own},  {203, 74 + own}, {205, 76 + own}};
    for (const auto &[number, code] : given)
    {
        check(gives(number, code),
              "Item " + std::to_string(number) + " readied gives " + std::to_string(code));
    }
    // The kit's effect 72 turns a gaze back on the gazer (effects.c,
    // fx_stone_gaze), as a mirror does.
    const auto mirror =
        std::ranges::find_if(items.items,
                             [](const ua::ItemRecord &record)
                             {
                                 return record.effects[1] == 72 && record.effects[2] == 0x80;
                             });
    check(mirror != items.items.end(), "The kit has an item that turns gazes back");
    const auto mirror_number = static_cast<unsigned>(mirror - items.items.begin()) + 1;
    check(wielding(mirror_number, true).mirror && !wielding(mirror_number, false).mirror,
          "Readied, it turns gazes back");
    // Ordinary shots are implicit. The kit's enchanted arrows fit the bow.
    const auto bow = std::ranges::find_if(
        items.items,
        [&items](const ua::ItemRecord &record)
        {
            return record.type < items.types.size() &&
                   items.types[record.type].has(opengold::por::item_property::fires_arrows);
        });
    check(bow != items.items.end(), "The kit has a bow");
    auto bow_item =
        *ua::design_item(items, static_cast<unsigned>(bow - items.items.begin()) + 1, true);
    auto arrows = *ua::design_item(items, 1, true);
    bow_item.stored.readied_raw = arrows.stored.readied_raw = 1;
    opengold::por::CharacterRecord archer;
    archer.game = GoldBoxGame::unlimited_adventures;
    std::vector<original::CarriedItem> quiver{{bow_item.stored, bow_item.base},
                                              {arrows.stored, arrows.base}};
    const auto shooting = original::combatant_from_record(archer, quiver);
    check(shooting.missile && shooting.missile->loaded && shooting.missile->needs_no_ammunition &&
              shooting.missile->quantity == 0,
          "A bow uses implicit ordinary shots even with a legacy arrow stack readied");
    quiver.back().item.magic_bonus = 2;
    const auto enchanted = original::combatant_from_record(archer, quiver);
    check(enchanted.missile && enchanted.missile->loaded &&
              !enchanted.missile->needs_no_ammunition && enchanted.missile->quantity == 20 &&
              enchanted.striker && enchanted.striker->plus == 2,
          "A bow uses the kit's compatible enchanted arrow stack");
    // A crossbow fires the kit's quarrels of slaying (its type 4Ah), which
    // slay the creatures the kit's effect 82 marks (effects.c, fx_slain_by_type).
    const auto first_of = [&items](auto wanted)
    {
        const auto found = std::ranges::find_if(items.items, wanted);
        check(found != items.items.end(), "The kit has the item");
        auto item =
            *ua::design_item(items, static_cast<unsigned>(found - items.items.begin()) + 1, true);
        item.stored.readied_raw = 1;
        return item;
    };
    const auto crossbow = first_of(
        [&items](const ua::ItemRecord &record)
        {
            return record.type < items.types.size() &&
                   items.types[record.type].has(opengold::por::item_property::fires_quarrels);
        });
    const auto slaying = first_of(
        [](const ua::ItemRecord &record)
        {
            return record.type == 0x4A;
        });
    const std::vector<original::CarriedItem> bolts{{crossbow.stored, crossbow.base},
                                                   {slaying.stored, slaying.base}};
    const auto slayer = original::combatant_from_record(archer, bolts);
    check(slayer.missile && slayer.missile->loaded && slayer.striker &&
              slayer.striker->blessed_bolt,
          "A crossbow shoots the kit's quarrels of slaying");
    const auto gauntlets = wielding(233, true), girdle = wielding(204, true);
    check(gauntlets.strength == 18 && gauntlets.exceptional_strength == 100 &&
              girdle.strength == 23 && wielding(233, false).strength == 12,
          "Gauntlets give Strength 18/00 and the girdle 23, while readied");
}

// Camping (docs/PROJECT-REFERENCE.md, Camping): a rest where no encounter waits heals
// as the rules rest; the cellar's rats break one at its first hour, and their
// event runs.
void the_party_camps(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_camp.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    opengold::ExplorationSession &exploring = session;
    session.place(5, 4, 9, MapDirection::north);
    auto state = party->checkpoint();
    for (auto &member : state.roster)
    {
        member.vitals.hit_points = 1;
    }
    party->restore(std::move(state));
    const auto before = party->state().time_minutes;
    check(exploring.camp(opengold::RestKind::long_rest), "The party camps in the hall");
    const auto rest_minutes = party->rule_module().long_rest_policy().duration_minutes;
    check(session.snapshot().phase == TourPhase::completed &&
              session.snapshot().dialogue == "The party rests." &&
              party->state().time_minutes == before + rest_minutes,
          "An unbroken rest takes the rules' time: " + session.snapshot().dialogue);
    const auto &first = party->member(party->state().slots[0]);
    check(first.vitals.hit_points > 1, "The rest heals");
    while (party->state().spell_rest)
    {
        party->keep_rest_spells(party->state().spell_rest->members.front());
    }
    // The cellar's rats.
    session.place(6, 2, 2, MapDirection::north);
    const auto resting = party->state().time_minutes;
    check(exploring.camp(opengold::RestKind::long_rest) &&
              session.snapshot().phase == TourPhase::awaiting_continue &&
              session.snapshot().dialogue == "The party's repose is interrupted!" &&
              party->state().time_minutes == resting + 60,
          "The rats break the rest at its first hour: " + session.snapshot().dialogue);
    check(!exploring.camp(opengold::RestKind::long_rest), "No camp while words wait");
    player.said.clear();
    player.play();
    check(player.heard("RATS SCURRY OVER THE SLEEPERS.") &&
              session.snapshot().phase == TourPhase::completed,
          "The rest encounter's event runs");

    // The kit's camp menu: Rest for a time the player sets (a day first, the
    // rules' time to memorize), here a day and five hours.
    session.place(5, 4, 9, MapDirection::north);
    check(exploring.camp_menu() &&
              session.snapshot().choices ==
                  std::vector<std::string>{"Rest", "Alter", "Fix", "Exit"} &&
              session.can_select_member(),
          "Camp opens the kit's camp menu");
    choose_choice(session, "Rest");
    check(session.snapshot().dialogue.find("Rest time: 1 days, 0 hours, 0 minutes.") !=
              std::string::npos,
          "The rest menu offers a day: " + session.snapshot().dialogue);
    for (int hour = 0; hour < 5; ++hour)
    {
        choose_choice(session, "Add");
    }
    choose_choice(session, "Minutes");
    choose_choice(session, "Add");
    choose_choice(session, "Subtract");
    check(session.snapshot().dialogue.find("Rest time: 1 days, 5 hours, 0 minutes.") !=
              std::string::npos,
          "Add and Subtract set the time: " + session.snapshot().dialogue);
    const auto before_menu_rest = party->state().time_minutes;
    choose_choice(session, "Rest");
    check(party->state().time_minutes == before_menu_rest + 29 * 60 &&
              session.snapshot().dialogue == "The party rests.",
          "The party rests the time set");
    while (party->state().spell_rest)
    {
        party->keep_rest_spells(party->state().spell_rest->members.front());
    }

    // Alter: the selected member moves down the order, and is dropped.
    const auto first_id = party->state().slots[0];
    check(exploring.camp_menu(), "Camp again");
    choose_choice(session, "Alter");
    choose_choice(session, "Order");
    choose_choice(session, "Down");
    check(party->state().slots[1] == first_id, "Down moves the selected member down the order");
    choose_choice(session, "Exit");
    const auto members = std::ranges::count_if(party->state().slots,
                                               [](opengold::MemberId id)
                                               {
                                                   return id != 0;
                                               });
    check(std::ranges::any_of(session.snapshot().host_choices,
                              [](const auto &choice)
                              {
                                  return choice.source == "Drop" && choice.context == "party roster";
                              }),
          "The party menu distinguishes removing a member from dropping an item");
    choose_choice(session, "Drop");
    choose_choice(session, "Yes");
    check(std::ranges::count_if(party->state().slots,
                                [](opengold::MemberId id)
                                {
                                    return id != 0;
                                }) == members - 1 &&
              std::ranges::find(party->state().slots, first_id) == party->state().slots.end(),
          "Drop takes the selected member out of the party");
    choose_choice(session, "Exit");

    // Fix: fighters have no healing spells.
    choose_choice(session, "Fix");
    check(session.snapshot().dialogue == "No one can fix the party now.",
          "Fix needs a healer: " + session.snapshot().dialogue);
    player.play();
}

// Fix (docs/PROJECT-REFERENCE.md, Camping): a cleric's memorized Cure Light Wounds
// heal the most wounded while the party rests the casting's time.
void a_cleric_fixes_the_party(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_fix.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content, {"fighter", "cleric"});
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    const auto cleric = party->state().slots[1];
    check(party->rest(), "The party rests a day");
    while (party->state().spell_rest)
    {
        const auto id = party->state().spell_rest->members.front();
        if (id == cleric)
        {
            // Two Cure Light Wounds (a second of a spell is named "#2").
            const auto cure = opengold::original::spell_id(3);
            party->choose_spells(cleric, {{}, std::vector<std::string>{cure, cure + "#2"}});
        }
        else
        {
            party->keep_rest_spells(id);
        }
    }
    session.place(5, 4, 9, MapDirection::north);
    auto state = party->checkpoint();
    state.roster[0].vitals.hit_points = 1;
    party->restore(std::move(state));
    const auto before = party->state().time_minutes;
    check(session.camp_menu(), "Camp");
    choose_choice(session, "Fix");
    check(session.snapshot().dialogue == "The party is fixed." &&
              party->member(party->state().slots[0]).vitals.hit_points > 1 &&
              party->state().time_minutes > before,
          "The cleric's cures heal the wounded fighter while the party rests: " +
              session.snapshot().dialogue);

    // The camp's Rest offers the time the cleric's cures cast take to
    // memorize again (camp.c, study_rest), not a day, and rests it whole:
    // the camp waits for the spells, then the rest is over.
    const auto preparation = party->proposed_rest();
    check(preparation > std::chrono::hours{4} && preparation < std::chrono::hours{6},
          "Memorizing the cures cast takes four hours and a quarter or a half");
    check(session.choose(session.snapshot().continue_ticket, 0) &&
              session.snapshot().choices ==
                  std::vector<std::string>{"Rest", "Alter", "Fix", "Exit"},
          "The camp menu comes back after the Fix");
    choose_choice(session, "Rest");
    check(session.snapshot().dialogue.find("Rest time: 0 days, 4 hours, " +
                                           std::to_string(preparation.count() % 60) +
                                           " minutes.") != std::string::npos,
          "The rest menu offers the preparation: " + session.snapshot().dialogue);
    const auto resting = party->state().time_minutes;
    choose_choice(session, "Rest");
    check(party->state().spell_rest && !session.can_leave() &&
              party->state().time_minutes == resting + preparation.count(),
          "The rest lasts the preparation, and the camp waits for the spells");
    session.advance(0);
    check(!session.can_leave(), "It waits while the spells are not chosen");
    while (party->state().spell_rest)
    {
        const auto id = party->state().spell_rest->members.front();
        if (id == cleric)
        {
            const auto cure = opengold::original::spell_id(3);
            party->choose_spells(cleric, {{}, std::vector<std::string>{cure, cure + "#2"}});
        }
        else
        {
            party->keep_rest_spells(id);
        }
    }
    session.advance(0);
    check(session.can_leave() && session.snapshot().dialogue == "The party rests." &&
              party->state().time_minutes == resting + preparation.count(),
          "The cures memorized within it, the rest is over: " + session.snapshot().dialogue);
    player.play();
}

// Saving and loading (docs/PROJECT-REFERENCE.md, Saving and loading a game): a game
// saved mid-design loads into a session that plays on as the first does.
void a_game_saves_and_loads(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_save.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);
    auto first = ua::UaSession::start(files);
    auto party = new_party(content);
    first.campaign_party(party);
    Player player{first, party, content};
    player.play();
    // The kobolds beaten, once only, and the mayor's quest taken.
    first.place(5, 8, 2, MapDirection::east);
    first.look();
    player.play();
    first.place(5, 8, 5, MapDirection::north);
    player.answers = {"Yes"};
    first.look();
    player.play();
    // Nothing is saved while an event waits: the chest asks.
    first.place(5, 4, 2, MapDirection::east);
    check(first.explore(ExplorationCommand::forward) &&
              first.snapshot().phase == TourPhase::awaiting_continue,
          "The chest asks");
    bool refused = false;
    try
    {
        (void)first.saved_state();
    }
    catch (const std::logic_error &)
    {
        refused = true;
    }
    check(refused, "A design is not saved while an event waits");
    player.answers = {"Yes"};
    player.play();
    first.place(5, 4, 9, MapDirection::north);
    check(first.explore(ExplorationCommand::turn_right), "The party turns");
    const opengold::DesignSave saved_design{design.string(), first.saved_state()};
    // A version 4 vault stored just platinum, gems and jewelry. Keep all
    // of its contents and translate the accumulated tithe into gold.
    auto legacy = saved_design.state;
    legacy.replace(0, ua::UaSession::saved_state_format.size(), "UA-STATE 4");
    std::size_t ledger = 0;
    for (unsigned line = 0; line < 4; ++line)
    {
        ledger = legacy.find('\n', ledger) + 1;
    }
    legacy.replace(ledger, legacy.find('\n', ledger) - ledger, "11 5 2 3 0 0");
    auto migrated = ua::UaSession::resume(files, legacy);
    check(migrated.saved_state().find("\n110 0 0 0 0 5 2 3 0 0\n") != std::string::npos,
          "A legacy save keeps every vault coin and the value of the running donation total");
    // Version 3 used an older incompatible design layout.
    auto older_state = saved_design.state;
    older_state.replace(0, ua::UaSession::saved_state_format.size(), "UA-STATE 3");
    bool older_refused = false;
    try
    {
        (void)ua::UaSession::resume(files, older_state);
    }
    catch (const std::runtime_error &)
    {
        older_refused = true;
    }
    check(saved_design.state.starts_with(ua::UaSession::saved_state_format) && older_refused,
          "An older design state is refused");
    // A save names the kit's items it was made with, as a DAX save its archives.
    const auto assets = opengold::campaign_asset_identity(kit);
    check(assets.starts_with("UA:ITEMS.DAT:"), "The kit's items identify its saves: " + assets);
    const auto bytes = opengold::encode_campaign(*party, nullptr, assets,
                                                 GoldBoxGame::unlimited_adventures, &saved_design);
    check(opengold::saved_campaign_rules(bytes).design_folder == design.string(),
          "The save's header names its design's folder");
    auto loaded = opengold::decode_campaign(bytes, *party->character_rules(), party->rule_module(),
                                            assets, nullptr);
    check(loaded.game == GoldBoxGame::unlimited_adventures && loaded.design && !loaded.town &&
              loaded.design->folder == design.string(),
          "The save loads as the design's");
    auto second_party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), party->character_rules());
    second_party->restore(std::move(loaded.party));
    auto second = ua::UaSession::resume(files, loaded.design->state);
    second.campaign_party(second_party);
    check(second.saved_state() == first.saved_state(), "The loaded design is the saved one");
    check(second.snapshot().pose == first.snapshot().pose && second.area().number == 5 &&
              second.snapshot().phase == TourPhase::completed && second.snapshot().dialogue.empty(),
          "The party stands where it was saved, and no event runs again");
    for (unsigned flag = 0; flag < 256; ++flag)
    {
        check(second.quest_flag(flag) == first.quest_flag(flag), "The quest flags are kept");
    }
    check(second_party->state().time_minutes == party->state().time_minutes &&
              second_party->state().wealth == party->state().wealth,
          "The party's clock and money are kept");
    // Both play on alike: the kobolds stay beaten, the mayor thanks the party,
    // and the same steps meet the same events.
    Player again{second, second_party, content};
    for (auto *session : {&first, &second})
    {
        session->place(5, 8, 2, MapDirection::east);
        session->look();
    }
    player.play();
    again.play();
    check(player.fights == 1 && again.fights == 0,
          "A once-only fight done before the save stays done");
    const std::vector<ExplorationCommand> walk{
        ExplorationCommand::turn_left,  ExplorationCommand::forward, ExplorationCommand::forward,
        ExplorationCommand::turn_right, ExplorationCommand::forward, ExplorationCommand::look};
    for (auto *session : {&first, &second})
    {
        session->place(5, 4, 10, MapDirection::north);
        session->look();
    }
    player.said.clear();
    player.play();
    again.play();
    check(again.heard("THE MAYOR THANKS YOU.") && player.said == again.said,
          "The mayor thanks the loaded party for the quest taken before the save");
    for (const auto command : walk)
    {
        player.said.clear();
        again.said.clear();
        check(first.explore(command) == second.explore(command), "A step goes alike");
        player.play();
        again.play();
        check(first.snapshot().pose == second.snapshot().pose && player.said == again.said,
              "The loaded design plays on as the saved one");
    }
    // A state this build cannot read is refused, not half-loaded.
    bool unreadable = false;
    try
    {
        (void)ua::UaSession::resume(files, "UA-STATE 4\n99 0 0 0\n");
    }
    catch (const std::runtime_error &)
    {
        unreadable = true;
    }
    check(unreadable, "A saved state of an area the design lacks is refused");
}

// A genuine designer end preserves the complete at-win party, including an
// NPC when one is present. The campaign codec already owns character history.
Bytes a_winning_save_round_trips(const ua::DesignFiles &files,
                                 const opengold::original::Content &content,
                                 const ua::UaSession &session,
                                 const std::shared_ptr<opengold::CampaignParty> &party)
{
    check(session.snapshot().game_won, "Only an actual won adventure supplies a winning save");
    const opengold::DesignSave design{files.design().string(), session.saved_state()};
    const auto assets = opengold::campaign_asset_identity(files.kit());
    const auto bytes = opengold::encode_campaign(*party, nullptr, assets,
                                                 GoldBoxGame::unlimited_adventures, &design);
    auto loaded = opengold::decode_campaign(bytes, *party->character_rules(), party->rule_module(),
                                            assets, nullptr);
    check(loaded.design.has_value(), "A winning save keeps its design");
    auto restored = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), party->character_rules());
    restored->restore(std::move(loaded.party));
    auto resumed = ua::UaSession::resume(files, loaded.design->state);
    resumed.campaign_party(restored);
    check(resumed.snapshot().game_won && resumed.snapshot().phase == TourPhase::completed &&
              resumed.snapshot().dialogue.find("You have won.") != std::string::npos &&
              !resumed.explore(ExplorationCommand::forward),
          "A loaded winning adventure stays won and cannot be explored");
    check(restored->state().slots == party->state().slots &&
              restored->state().roster.size() == party->state().roster.size(),
          "A winning save retains every active and reserve member");
    for (const auto &member : party->state().roster)
    {
        const auto &again = restored->member(member.id);
        check(again.npc_source == member.npc_source && again.vitals == member.vitals &&
                  again.experience == member.experience && again.equipped == member.equipped &&
                  std::ranges::equal(again.character.inventory().items(),
                                     member.character.inventory().items()),
              "A winning member keeps its identity, health, experience and equipment");
    }
    const opengold::DesignSave saved_again{files.design().string(), resumed.saved_state()};
    check(opengold::encode_campaign(*restored, nullptr, assets, GoldBoxGame::unlimited_adventures,
                                    &saved_again) == bytes,
          "A complete winning campaign resaves byte-identically");
    return {bytes.begin(), bytes.end()};
}

void a_won_game_keeps_its_npc(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(
        kit, build_test_design(kit, temporary_design("opengold_ua_winners.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();
    session.place(7, 9, 1, MapDirection::east);
    session.look();
    player.play();
    check(party->state().slots[6] && !party->member(party->state().slots[6]).npc_source.empty(),
          "The design's real NPC joins before the ending");
    session.place(6, 8, 8, MapDirection::east);
    session.look();
    player.play();
    (void)a_winning_save_round_trips(files, content, session, party);
}

// The kit's NPC event (kind 13) adds its NPC while the party has fewer than
// eight members, whatever they are, and otherwise adds no one, and the event
// ends (evcmds.c event_npc, saveload.c mon_add; #909): with both NPC
// positions taken the NPC joins last in the party's order and is selected,
// as mon_add appends it and makes it the current character (#914).
void the_npc_event_joins_any_party_below_eight(const std::filesystem::path &kit)
{
    for (const bool eight : {false, true})
    {
        const ua::DesignFiles files(
            kit, build_test_design(kit, temporary_design("opengold_ua_npc_cap.dsn")));
        const auto content = ua::load_design_content(files);
        auto session = ua::UaSession::start(files);
        auto party = new_party(content);
        session.campaign_party(party);
        Player player{session, party, content};
        player.play();
        const auto model = party->state().slots[0];
        for (const auto *source : {"check:first-npc", "check:second-npc"})
        {
            (void)party->recruit(source, party->member(model).character, 50);
        }
        if (!eight)
        {
            party->remove(party->state().slots[2]);
        }
        const auto before = party->state().slots;
        const auto selected = party->selected();
        session.place(7, 9, 1, MapDirection::east);
        session.look();
        player.play();
        check(session.snapshot().phase != TourPhase::faulted, "The NPC event ends");
        const auto joined = std::ranges::find_if(
            party->state().roster,
            [](const opengold::PartyMember &member)
            {
                return !member.npc_source.empty() && !member.npc_source.starts_with("check:");
            });
        if (eight)
        {
            check(party->state().slots == before && joined == party->state().roster.end() &&
                      party->selected() == selected,
                  "A party of eight takes no NPC and keeps its selected member");
            continue;
        }
        check(joined != party->state().roster.end() && party->state().slots[7] == joined->id &&
                  party->selected() == joined->id,
              "The NPC joins last in the party's order and is selected");
        // mon_add sets the NPC flag and keeps the record's morale bits.
        const auto number = static_cast<unsigned>(
            std::stoul(joined->npc_source.substr(std::string_view("UA:MONST:").size())));
        const auto monster = *ua::decode_monster(*files.data("MONST", number));
        check(joined->morale == (monster.raw[0x93] & 0x7FU) * 2,
              "The NPC keeps its record's morale");
    }
}

// The steps from the party's square to (x, y) in its area, through open
// steps, shortest first; empty when it stands there or none leads there.
std::vector<MapDirection> route_to(const ua::UaSession &session, unsigned x, unsigned y)
{
    auto probe = session;
    const auto area = session.area().number;
    const unsigned columns = session.area().area.columns, rows = session.area().area.rows;
    const auto start = session.snapshot().pose;
    std::map<std::pair<unsigned, unsigned>, std::pair<std::pair<unsigned, unsigned>, MapDirection>>
        came_from;
    std::vector<std::pair<unsigned, unsigned>> frontier{{start.x, start.y}};
    came_from[{start.x, start.y}] = {{start.x, start.y}, MapDirection::north};
    for (std::size_t next = 0; next < frontier.size(); ++next)
    {
        const auto [sx, sy] = frontier[next];
        if (sx == x && sy == y)
        {
            break;
        }
        for (const auto direction :
             {MapDirection::north, MapDirection::east, MapDirection::south, MapDirection::west})
        {
            probe.place(area, sx, sy, direction);
            if (!probe.can_step(direction))
            {
                continue;
            }
            const auto nx = (static_cast<int>(sx) + opengold::por::step_x(direction) +
                             static_cast<int>(columns)) %
                            static_cast<int>(columns);
            const auto ny =
                (static_cast<int>(sy) + opengold::por::step_y(direction) + static_cast<int>(rows)) %
                static_cast<int>(rows);
            const std::pair square{static_cast<unsigned>(nx), static_cast<unsigned>(ny)};
            if (came_from.emplace(square, std::pair{frontier[next], direction}).second)
            {
                frontier.push_back(square);
            }
        }
    }
    std::vector<MapDirection> steps;
    for (std::pair at{x, y}; came_from.contains(at) && at != std::pair{start.x, start.y};
         at = came_from[at].first)
    {
        steps.insert(steps.begin(), came_from[at].second);
    }
    return steps;
}

// The route (docs/PROJECT-REFERENCE.md, The end): the design played from its start to
// its end by steps alone, as a player walks it, every event met answered and
// every fight fought: through the hall (the brass key's door), down its
// stairs, and across the cellar to the end, which wins the game.
bool the_design_plays_to_its_end(const std::filesystem::path &kit)
{
    const ua::DesignFiles files(kit,
                                build_test_design(kit, temporary_design("opengold_ua_route.dsn")));
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    const auto game = ua::decode_game_settings(*files.data("GAME", 1));
    check(game.has_value(), "The winning route's design specifies its starting resources");
    auto party = new_party(content, std::vector<std::string>(6, "fighter"),
                           opengold::original::design_character_rules(
                               opengold::original::default_aging, ua::starting_stock(*game)));
    // Its player raises each member to its highest on Modify, as the Forgotten
    // Realms routes' players do.
    for (const auto id : party->state().slots)
    {
        if (id)
        {
            opengold::test::modify_to_the_highest(*party, id);
            ua::outfit_new_character(*party, id, files);
            check(party->member(id).experience == 20000 &&
                      party->member(id).character.inventory().items().size() == 2,
                  "The route starts with the design's earned-rule resources and equipment");
        }
    }
    session.campaign_party(party);
    Player player{session, party, content};
    player.play();

    struct Beat
    {
        unsigned area, x, y;
    };

    // The stairs down, then the cellar's end.
    const std::vector<Beat> beats{{5, 12, 12}, {6, 8, 8}};
    std::size_t beat = 0;
    bool resumed = false;
    for (int step = 0; step < 400 && beat < beats.size() && !session.snapshot().game_won; ++step)
    {
        const auto &goal = beats[beat];
        if (session.area().number != goal.area)
        {
            std::cout << "The route left area " << goal.area << " for " << session.area().number
                      << '\n';
            return false;
        }
        const auto steps = route_to(session, goal.x, goal.y);
        if (steps.empty())
        {
            // On the beat's square: the stairs ask, and Yes goes down.
            player.answers = {"Yes"};
            session.look();
            player.play();
            ++beat;
            continue;
        }
        while (session.snapshot().pose.facing != steps.front())
        {
            check(session.explore(ExplorationCommand::turn_right), "The party turns");
        }
        player.answers = {"Yes"};
        check(session.explore(ExplorationCommand::forward), "The route's step is open");
        player.play();
        if (session.snapshot().phase == TourPhase::defeated)
        {
            std::cout << "The party was lost on the route\n";
            return false;
        }
        if (session.area().number != goal.area && beat + 1 < beats.size() &&
            session.area().number == beats[beat + 1].area)
        {
            // Continue the winning run from an actual campaign save at the
            // stairs, preserving its earned rewards, doors and party state.
            const opengold::DesignSave design{files.design().string(), session.saved_state()};
            const auto assets = opengold::campaign_asset_identity(kit);
            const auto bytes = opengold::encode_campaign(
                *party, nullptr, assets, GoldBoxGame::unlimited_adventures, &design);
            auto loaded = opengold::decode_campaign(bytes, *party->character_rules(),
                                                    party->rule_module(), assets, nullptr);
            check(loaded.design && loaded.design->state == design.state,
                  "The winning route's saved design state is preserved");
            party->restore(std::move(loaded.party));
            session = ua::UaSession::resume(files, loaded.design->state);
            session.campaign_party(party);
            resumed = true;
            ++beat;
        }
    }
    check(resumed, "The winning route resumes its save before the ending");
    check(player.fights > 0 && player.fights == player.victories,
          "The winning route wins every fight through combat commands");
    check(session.snapshot().game_won && player.heard("THE TEST IS OVER. WELL DONE.") &&
              session.snapshot().dialogue.find("You have won.") != std::string::npos,
          "The design's end wins the game: " + session.snapshot().dialogue);
    check(!session.explore(ExplorationCommand::forward), "The adventure is over");
    const auto winners = a_winning_save_round_trips(files, content, session, party);
    if (const char *save = std::getenv("OPENGOLD_ROUTE_SAVE"))
    {
        write(save, winners);
    }
    std::cout << "The route played the design to its end: " << player.fights << " fights ("
              << player.victories << " won).\n";
    return true;
}

// The walk (plan phase 8, step 1): every square of every area of the design,
// stood on facing each way, its view drawn, its event played, and every
// open step from it taken.
bool walk_every_square(const std::filesystem::path &kit)
{
    const auto design = build_test_design(kit, temporary_design("opengold_ua_walk.dsn"));
    const ua::DesignFiles files(kit, design);
    const auto content = ua::load_design_content(files);
    auto session = ua::UaSession::start(files);
    auto party = new_party(content);
    session.campaign_party(party);
    Player player{session, party, content};
    player.decline_inns = true;
    player.play();
    std::vector<unsigned> areas;
    for (const auto &entry : std::filesystem::directory_iterator(design))
    {
        const auto name = entry.path().filename().string();
        if (name.starts_with("GEO") && name.ends_with(".DAT"))
        {
            areas.push_back(static_cast<unsigned>(std::stoul(name.substr(3, 3))));
        }
    }
    std::ranges::sort(areas);
    unsigned squares = 0, steps = 0;
    for (const auto area : areas)
    {
        session.place(area, 0, 0, MapDirection::north);
        const unsigned rows = session.area().area.rows, columns = session.area().area.columns;
        for (unsigned y = 0; y < rows; ++y)
        {
            for (unsigned x = 0; x < columns; ++x)
            {
                ++squares;
                for (const auto facing : {MapDirection::north, MapDirection::east,
                                          MapDirection::south, MapDirection::west})
                {
                    session.place(area, x, y, facing);
                    const auto picture = session.view_picture();
                    check(picture && colours(*picture) > 2, "The view draws");
                    if (facing == MapDirection::north)
                    {
                        session.look();
                        player.play();
                        session.place(area, x, y, facing);
                    }
                    if (session.can_step(facing))
                    {
                        ++steps;
                        check(session.explore(ExplorationCommand::forward),
                              "An open step is taken");
                        player.play();
                    }
                    if (session.snapshot().phase == TourPhase::defeated)
                    {
                        std::cout << "The party was lost at area " << area << ", " << x << "," << y
                                  << '\n';
                        return false;
                    }
                    rest(*party);
                }
            }
        }
    }
    std::cout << "Walked " << squares << " squares of " << areas.size() << " areas, took " << steps
              << " steps, played " << player.fights << " fights (" << player.victories
              << " won).\n";
    for (const auto &need : session.diagnostics())
    {
        std::cout << "  needs: " << need << '\n';
    }
    return session.diagnostics().empty() && player.fights > 0;
}

} // namespace

int main(int argc, char **argv)
{
    try
    {
        a_character_follows_the_kits_rules();
        a_ranger_learns_spells_as_a_ranger();
        the_kits_tables_rule_its_characters();
        const auto kit = kit_folder();
        if (!kit)
        {
            std::cout << "Skipped: the kit's files are not here.\n";
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--ua-walk")
        {
            return walk_every_square(*kit) ? 0 : 1;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--ua-route")
        {
            return the_design_plays_to_its_end(*kit) ? 0 : 1;
        }
        the_kits_races_fight_as_the_kit_has_them(*kit);
        the_wilds_show_the_kits_big_picture(*kit);
        a_large_area_maps_around_the_party(*kit);
        the_kits_doors_open_as_the_kit_opens_them(*kit);
        a_character_starts_as_the_design_says(*kit);
        the_design_loads_and_plays(*kit);
        read_a_bundle_in_a_design(*kit);
        the_kits_fights_look_as_the_kit_draws_them(*kit);
        the_kits_fights_end_as_the_kit_ends_them(*kit);
        a_design_plays_the_difficulty(*kit);
        the_kits_wight_drains_and_two_restorations_recover_live_progress(*kit);
        the_town_serves_the_party(*kit);
        the_view_plays_it_through_the_seam(*kit);
        a_game_saves_and_loads(*kit);
        a_won_game_keeps_its_npc(*kit);
        the_npc_event_joins_any_party_below_eight(*kit);
        the_kits_items_work_when_readied(*kit);
        the_party_camps(*kit);
        a_cleric_fixes_the_party(*kit);
        the_kits_monsters_and_events_play_as_the_kit_has_them(*kit);
        // The game's startup check plays the test design from the menu (a
        // CTest fixture): it is written where the check looks for it.
        if (const char *fixture = std::getenv("OPENGOLD_UA_DESIGN_FIXTURE"))
        {
            build_test_design(*kit, fixture);
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Unlimited Adventures' design plays.\n";
    return 0;
}
