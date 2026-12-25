// The 256-color engine's script commands the session answers where its numbers
// mean other commands in the other games (docs/PROJECT-REFERENCE.md, Scripts).
#include "opengold/rolf_tour.h"
#include "opengold/authored_items.h"
#include "opengold/ecl_party_host.h"
#include "opengold/original_combat.h"
#include "area_loading.h"
#include "dark_queen_campaign.h"
#include "script_damage.h"
#include "opengold/original_game.h"
#include "opengold/original_spells.h"
#include "opengold/original_rules.h"
#include "opengold/directions.h"
#include "opengold/vga_picture.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>

namespace opengold::por
{
namespace
{

// The map number from which LOAD FILES loads no map, and the wall set that
// keeps the current one.
constexpr unsigned first_non_map = 0x7F, keep_walls = 255;
// PLAY SOUND's footstep, its sound effects (2 to 14, of which the driver plays
// 2 to 12) and its music, whose pieces start from 80h.
constexpr unsigned footstep_sound = 10, first_sound_effect = 2, last_sound_effect = 14,
                   last_played_sound_effect = 12, first_music_sound = 0x80;

// The current character's record, from 401h: the bytes of its fields the
// scripts read (docs/PROJECT-REFERENCE.md, Creatures).
constexpr std::uint16_t record_cell = 0x401;
constexpr std::size_t record_size = 510;

namespace field
{
constexpr std::size_t name = 0, abilities = 16, exceptional_strength = 28, race = 173,
                      character_class = 174, age = 176, maximum_hit_points = 178,
                      thief_skills = 315, npc = 327, coins = 331, class_levels = 337, gender = 358,
                      alignment = 359, status = 493, in_play = 494, side = 495, hit_points = 508;
} // namespace field

// Its races' numbers (C_Race): elf 0, half-elf 1, dwarf 2, gnome 3, halfling
// 4, human 5, by the original rules' races (dwarf, elf, gnome, half-elf,
// halfling, half-orc, human). It has no half-orcs: one counts as human.
constexpr std::array<std::uint16_t, 7> race_numbers{2, 0, 3, 1, 4, 5, 5};
// Its statuses: 0 okay, 6 dead.
constexpr std::uint16_t okay = 0, dead = 6;

} // namespace

std::optional<Equipment> VgaHost::vga_item(TourHost &tour, unsigned number, std::uint64_t request)
{
    constexpr unsigned random_scroll = 0xFF;
    if (number != random_scroll)
    {
        const auto found = tour.town_resources().item_definitions.find(number);
        return found == tour.town_resources().item_definitions.end() ? std::nullopt
                                                                     : std::optional{found->second};
    }
    // A scroll of three magic-user spells drawn at random from its 126 (its
    // EclBuildRandomScroll): a scroll's type and words, worth 3,000.
    constexpr std::uint8_t scroll_type = 39;
    constexpr int spell_count = 126, first_new_magic_user_spell = 118;
    ItemRecord scroll;
    scroll.type = scroll_type;
    scroll.name_components = {102, 39, 40};
    scroll.magic_bonus = 1;
    scroll.weight = 1;
    scroll.value = 3000;
    const unsigned native_robe = tour.game() == GoldBoxGame::dark_queen_of_krynn
                                     ? tour.script_machine().host_random(request, 2) + 1
                                     : 0;
    if (native_robe)
    {
        scroll.name_components = {102, 39, static_cast<std::uint8_t>(138 - native_robe)};
        scroll.hidden_name_words = static_cast<std::uint8_t>(1U << (6 - native_robe));
    }
    for (auto &held : scroll.effect_codes)
    {
        while (true)
        {
            const auto roll =
                static_cast<int>(tour.script_machine().host_random(request, spell_count)) + 1;
            if (native_robe)
            {
                if (original::dark_queen_scroll_spell(roll, native_robe))
                {
                    held = static_cast<std::uint8_t>(roll);
                    break;
                }
                continue;
            }
            // Its spells past Secret's, 118 to 126, are all magic-user spells.
            const auto *known =
                opengold::original::spell(opengold::original::canonical_spell(roll, tour.game()));
            if ((known && known->caster_class == opengold::original::SpellClass::magic_user) ||
                roll >= first_new_magic_user_spell)
            {
                held = static_cast<std::uint8_t>(roll);
                break;
            }
        }
    }
    Equipment item;
    if (native_robe)
    {
        scroll.raw[46] = scroll.type;
        std::ranges::copy(scroll.name_components, scroll.raw.begin() + 47);
        scroll.raw[50] = 1;
        scroll.raw[53] = scroll.hidden_name_words;
        scroll.raw[55] = 1;
        scroll.raw[58] = static_cast<std::uint8_t>(scroll.value & 255);
        scroll.raw[59] = static_cast<std::uint8_t>(scroll.value >> 8);
        std::ranges::copy(scroll.effect_codes, scroll.raw.begin() + 60);
        item.decoded_name = item_name(scroll, tour.town_resources().dark_queen->item_words);
        item.unidentified_name = item_name(scroll, tour.town_resources().dark_queen->item_words,
                                           scroll.hidden_name_words);
    }
    if (scroll.type < tour.town_resources().item_templates.size())
    {
        item.base = tour.town_resources().item_templates[scroll.type];
    }
    item.bonuses = equipment_bonuses(scroll, item.base);
    item.stored = std::move(scroll);
    return item;
}

void VgaHost::stage_vga_treasure(TourHost &tour, const EclRequest &request)
{
    if (!tour.campaign())
    {
        throw EclError("Treasure awards require a campaign party");
    }
    // Operands: platinum, gems, jewelry, the number of items, then the items.
    const auto number = [&request](std::size_t n)
    {
        return request.arguments.at(n).number();
    };
    PendingLoot loot;
    constexpr std::size_t platinum = 4;
    for (std::size_t n = 0; n < 3; ++n)
    {
        loot.wealth[platinum + n] = number(n);
    }
    loot.reward_id = tour.treasure_identity(request.instruction->address);
    loot.include_items = false;
    for (std::size_t n = 0; n < number(3); ++n)
    {
        if (auto item = vga_item(tour, number(4 + n), request.id))
        {
            loot.items.push_back(std::move(*item));
        }
    }
    // Myth Drannor's gifts pair blessed bolts with three light crossbows
    // (ECL1:66, 82F0h, 8F1Eh, 90FCh). Move the slaying effect onto the
    // crossbows so the quest retains its counter to the rakshasas.
    constexpr std::uint8_t blessed_bolt = 74;
    if (tour.game() == GoldBoxGame::pools_of_darkness && tour.plays_original_records() &&
        std::ranges::any_of(loot.items,
                            [](const Equipment &item)
                            {
                                return item.stored.type == blessed_bolt;
                            }))
    {
        for (auto &item : loot.items)
        {
            (void)original::bless_crossbow(item.stored, item.base, item.label());
        }
    }
    std::erase_if(loot.items,
                  [&tour](const auto &item)
                  {
                      return original_item::is_ammunition(tour.game(), item.stored);
                  });
    if (tour.plays_original_records() &&
        (tour.game() == GoldBoxGame::pools_of_darkness ||
         tour.game() == GoldBoxGame::treasures_of_the_savage_frontier))
    {
        // EclTreasure pushes each new item onto the list head. The three
        // longword money pools carry across calls until COMBAT or CLEAR MONSTERS.
        std::ranges::reverse(loot.items);
        auto &treasure = tour.treasure_service();
        if (treasure.staged())
        {
            auto prior = treasure.take_staged();
            for (std::size_t n = platinum; n < loot.wealth.size(); ++n)
            {
                loot.wealth[n] += prior.wealth[n];
            }

            std::ranges::move(prior.items, std::back_inserter(loot.items));
        }
    }
    for (std::size_t n = 0; n < loot.items.size(); ++n)
    {
        loot.items[n].index = n;
    }
    tour.treasure_service().stage(std::move(loot));
}

void VgaHost::open_vga_store(TourHost &tour, const EclRequest &request)
{
    // Stores 1 to 11; any other number opens the first (its EclShop).
    auto store = request.arguments.at(0).number();
    if (store < 1 || store > tour.town_resources().stores.size())
    {
        store = 1;
    }
    auto &goods = tour.shop_service().shop_stock();
    goods.clear();
    for (const auto number : tour.town_resources().stores.at(store - 1))
    {
        if (auto item = vga_item(tour, number, request.id))
        {
            // A store's goods are known for what they are.
            item->identify();
            item->index = goods.size();
            goods.push_back(std::move(*item));
        }
    }
    tour.choose_shopper();
    tour.read_character();
    // Both shop.pas games keep priceScale between difficulty (27h) and
    // divRemainder (29h) in the one-based bank 0 overlay (types.pas).
    std::optional<std::uint16_t> scale;
    if (tour.plays_original_records() &&
        (tour.game() == GoldBoxGame::pools_of_darkness ||
         tour.game() == GoldBoxGame::treasures_of_the_savage_frontier))
    {
        scale = static_cast<std::uint16_t>(tour.script_machine().variable(EclAddress{0x28}) & 0xff);
    }
    tour.shop_service().enter_shop(tour, request.id, scale);
}

bool VgaHost::vga_area_map(const TourHost &tour) const
{
    // The Buck Rogers games' wildernesses of Venus and Mars (area kinds A2h
    // and A8h) are such a map, shown as a big picture (mapview.pas).
    if (is_buck_rogers(tour.game()))
    {
        const auto kind = tour.script_machine().variable(EclAddress{0x4BE6}) & 0xFF;
        return kind == 0xA2 || kind == 0xA8;
    }
    if (tour.game() == GoldBoxGame::dark_queen_of_krynn)
    {
        return tour.script_machine().variable(EclAddress{0x24}) == 1;
    }
    return (vga_engine(tour.game()) || krynn_game(tour.game())) &&
           tour.script_machine().variable(tour.game_cell(ecl_in_3d_area)) == 0;
}

void VgaHost::vga_area_step(TourHost &tour)
{
    // Native wilderness scripts move between their two views themselves,
    // or refuse impassable terrain, and suppress the ordinary viewport step.
    if (krynn_game(tour.game()) &&
        tour.script_machine().variable(tour.game_cell(EclAddress{0x6DC9})) >= 255)
    {
        return;
    }
    // The party's square on the area map, 38 columns by 15 rows (its
    // MovePartyWilderness), and the square it left.
    // Champions' and the Buck Rogers games' keep it in their zone 0 (4BC3h).
    const bool champions = krynn_game(tour.game()) || is_buck_rogers(tour.game());
    const auto column = champions ? tour.game_cell(ecl_overland_x) : EclAddress{0x0025};
    const auto row = champions ? tour.game_cell(ecl_overland_y) : EclAddress{0x0026};
    const auto previous_column =
        champions ? tour.game_cell(EclAddress{0x49F0}) : EclAddress{0x0017};
    const auto previous_row = champions ? tour.game_cell(EclAddress{0x49F1}) : EclAddress{0x0018};
    constexpr int columns = 38, rows = 15;
    const auto direction = static_cast<std::size_t>(*tour.pending_movement()) -
                           static_cast<std::size_t>(ExplorationCommand::north);
    const auto from_column = tour.script_machine().variable(column),
               from_row = tour.script_machine().variable(row);
    tour.script_machine().bind_variable(previous_column, from_column);
    tour.script_machine().bind_variable(previous_row, from_row);
    tour.script_machine().bind_variable(
        column, static_cast<std::uint16_t>(
                    std::clamp(from_column + directions::step_x.at(direction), 0, columns - 1)));
    tour.script_machine().bind_variable(
        row, static_cast<std::uint16_t>(
                 std::clamp(from_row + directions::step_y.at(direction), 0, rows - 1)));
    // A step on the area map takes half a day.
    if (tour.campaign())
    {
        tour.pass_time(std::chrono::hours{12});
    }
    tour.synchronize_clock();
    ++tour.screen().revision;
}

EclHostReply VgaHost::vga_spell(TourHost &tour, unsigned spell, EclAddress place, EclAddress member)
{
    constexpr std::uint16_t nobody = 0xFF;
    auto reply = tour.character_reply(tour.selected_character());
    std::uint16_t found = nobody, caster_slot = 0;
    const auto id = opengold::original::spell_id(
        opengold::original::canonical_spell(static_cast<int>(spell), tour.game()));
    if (!id.empty())
    {
        if (const auto caster = tour.campaign()->cast_exploration_spell(id))
        {
            const auto &slots = tour.campaign()->state().slots;
            found = 0;
            caster_slot =
                static_cast<std::uint16_t>(std::ranges::find(slots, *caster) - slots.begin());
        }
    }
    reply.writes.push_back({place, found});
    reply.writes.push_back(
        {member, static_cast<std::uint16_t>(tour.script_member_index(PartySlot{caster_slot}))});
    return reply;
}

void VgaHost::vga_damage(TourHost &tour, const EclRequest &request)
{
    // DAMAGE: attack, dice, sides, bonus, value (its EclDamage). With attack's
    // 80h its low four bits are the save's modifier and value's low three bits
    // the save: 40h hurts the whole party (20h with no save), else value's 80h
    // the current character (its save is value's bits less 1, none at 0), else
    // a random member; a save halves the damage with 10h and avoids it
    // without. Without 80h attack is a number of attacks on random members,
    // each to hit with value.
    constexpr unsigned special = 0x80, whole_party = 0x40, no_save = 0x20, halves = 0x10,
                       chosen = 0x80;
    const auto number = [&request](std::size_t n)
    {
        return request.arguments.at(n).number();
    };
    const auto attack = number(0), value = number(4);
    rules::HazardAttack harm{0, number(1), number(2), static_cast<int>(number(3)), {}};
    harm.automatic = true;
    const bool native = tour.game() == GoldBoxGame::dark_queen_of_krynn;
    harm.original_roll_damage_first = true;
    const bool original_records = tour.plays_original_records();
    harm.original_picks_anyone = original_records;
    const auto listed =
        listed_damage(tour.game(), tour.current_script(), request.instruction->address);
    const bool volley = !(attack & special);
    if (!original_records)
    {
        harm.damage_type = listed.value_or(volley ? unlisted_volley : unlisted_blow).type;
    }
    if (volley)
    {
        harm.automatic = false;
        harm.original_attack = static_cast<int>(value);
        if (!original_records)
        {
            harm.attack_bonus = hidden_archer_attack_bonus;
        }
        tour.screen().dialogue +=
            tour.shoot_arrows(attack, listed ? listed->missile : "blow", harm);
        return;
    }
    const auto save_against = [&](int save)
    {
        harm.original_save = save;
        harm.original_save_modifier = static_cast<int>(attack & 0x0F);
        if (!original_records)
        {
            harm.save_ability = original_save_abilities.at(static_cast<std::size_t>(save));
        }
        harm.save_dc = original_save_dc - harm.original_save_modifier;
        harm.half_on_save = (attack & halves) != 0;
        harm.original_half_on_failure = native && ((attack & whole_party) || !(value & chosen));
    };
    const auto hurt_member = [&](MemberId id)
    {
        const auto result = tour.campaign()->hazard_attack(id, harm);
        // One roll, made before the saves, serves the whole party.
        if ((attack & whole_party) && result)
        {
            harm.dice = 0;
            harm.damage_bonus = result->damage_rolled;
        }
        tour.screen().dialogue +=
            tour.hurt(result ? std::optional<HazardHit>{{id, *result}} : std::nullopt, harm.save_dc,
                      harm.sides);
    };
    if (attack & whole_party)
    {
        if (!(attack & no_save))
        {
            save_against(static_cast<int>(value & 7));
        }
        for (const auto id : tour.campaign()->state().slots)
        {
            if (id)
            {
                hurt_member(id);
            }
        }
        return;
    }
    if (value & chosen)
    {
        if ((value & 7) != 0)
        {
            save_against(static_cast<int>(value & 7) - 1);
        }
        const auto id = tour.campaign()->state().slots.at(tour.selected_character().index);
        if (!id)
        {
            throw EclError("DAMAGE needs a chosen member");
        }
        hurt_member(id);
        return;
    }
    save_against(static_cast<int>(value & 7));
    tour.screen().dialogue +=
        tour.hurt(tour.campaign()->hazard_attack(harm), harm.save_dc, harm.sides);
}

ImageDecodeResult VgaHost::vga_sprite(const TourHost &tour, unsigned id, unsigned distance)
{
    // Its frames are the monster near, at middle distance and far; the
    // original swaps colors 0 and 13 and draws through 13, so 0 shows through.
    constexpr std::uint8_t see_through = 0;
    const auto record =
        decode_dax_record(tour.area_resources().sprite_archive, static_cast<std::uint8_t>(id));
    const auto animation = record ? decode_vga_animation(*record) : std::nullopt;
    if (!animation || distance >= animation->frames.size())
    {
        return {FormatResult::not_found, {}};
    }
    return {FormatResult::ok, vga_rgba(animation->frames[distance].image,
                                       vga_color_table(animation->palette), see_through)};
}

EclHostReply VgaHost::vga_find_npc(const TourHost &tour, const std::string &name,
                                   EclAddress place) const
{
    // The member's place in the party, 80h more when it is out of play, or
    // FFh when no companion has that name (its EclFindNpc).
    constexpr std::uint16_t nobody = 0xFF, out_of_play = 0x80;
    std::uint16_t found = nobody;
    const auto &slots = tour.campaign()->state().slots;
    for (std::size_t n = 0; n < slots.size() && found == nobody; ++n)
    {
        if (!slots[n] || tour.campaign()->member(slots[n]).npc_source.empty())
        {
            continue;
        }
        const auto &member = tour.campaign()->member(slots[n]);
        auto member_name = member.character.sheet().name;
        std::ranges::transform(member_name, member_name.begin(),
                               [](unsigned char c)
                               {
                                   return static_cast<char>(std::toupper(c));
                               });
        if (member_name == name)
        {
            found = static_cast<std::uint16_t>(
                tour.script_member_index(PartySlot{static_cast<unsigned>(n)}) |
                (member.vitals.dead ? out_of_play : 0));
        }
    }
    EclHostReply reply;
    reply.writes = {{place, found}};
    return reply;
}

void VgaHost::add_vga_record(const TourHost &tour, PartySlot slot, EclHostReply &reply) const
{
    std::array<std::uint16_t, record_size> record{};
    const auto id = slot.index < 8 ? tour.campaign()->state().slots[slot.index] : MemberId{};
    if (id)
    {
        const auto &member = tour.campaign()->member(id);
        const auto &sheet = member.character.sheet();
        for (std::size_t n = 0; n < sheet.name.size() && n < 15; ++n)
        {
            record[field::name + n] =
                static_cast<std::uint16_t>(std::toupper(static_cast<unsigned char>(sheet.name[n])));
        }
        // Each ability's permanent and current score, in the original's order.
        using rules::Ability;
        const std::array<Ability, 6> abilities{Ability::strength,     Ability::intelligence,
                                               Ability::wisdom,       Ability::dexterity,
                                               Ability::constitution, Ability::charisma};
        for (std::size_t n = 0; n < abilities.size(); ++n)
        {
            const auto score = static_cast<std::uint16_t>(sheet.scores[abilities[n]]);
            record[field::abilities + 2 * n] = record[field::abilities + 2 * n + 1] = score;
        }
        record[field::maximum_hit_points] = static_cast<std::uint16_t>(sheet.hit_points);
        if (const auto &numbers = sheet.original)
        {
            record[field::exceptional_strength] = record[field::exceptional_strength + 1] =
                static_cast<std::uint16_t>(numbers->exceptional_strength);
            record[field::race] =
                tour.game() == GoldBoxGame::dark_queen_of_krynn
                    ? static_cast<std::uint16_t>(original::record_race(
                          static_cast<original::Race>(numbers->race), tour.game()))
                    : race_numbers.at(static_cast<std::size_t>(numbers->race));
            // Its classes are numbered as the original rules' professions.
            record[field::character_class] = static_cast<std::uint16_t>(numbers->profession);
            record[field::age] = static_cast<std::uint16_t>(numbers->age);
            for (std::size_t n = 0; n < 7; ++n)
            {
                record[field::class_levels + n] =
                    static_cast<std::uint16_t>(numbers->class_levels[n]);
                record[field::thief_skills + n] =
                    static_cast<std::uint16_t>(numbers->thief_skills[n]);
            }
            record[field::thief_skills + 7] = static_cast<std::uint16_t>(numbers->thief_skills[7]);
            record[field::alignment] = static_cast<std::uint16_t>(numbers->alignment);
            if (tour.game() == GoldBoxGame::dark_queen_of_krynn)
            {
                record[field::character_class] =
                    numbers->profession == static_cast<int>(original::Profession::knight)
                        ? 1
                        : static_cast<std::uint16_t>(numbers->profession);
                record[field::class_levels + 1] =
                    static_cast<std::uint16_t>(numbers->class_levels[7]);
                record[0xC8] = static_cast<std::uint16_t>(numbers->knight_order);
                record[0xC9] = static_cast<std::uint16_t>(numbers->deity);
                record[0xCA] = static_cast<std::uint16_t>(numbers->robe_order);
                record[0x137] =
                    static_cast<std::uint16_t>(tour.campaign()->profile(id).movement_feet / 5);
                const auto prepared = tour.campaign()->memorized_spells(id);
                for (std::size_t at = 0; at < prepared.size() && at < 137; ++at)
                {
                    if (const auto number = original::spell_number(prepared[at], tour.game()))
                    {
                        record[0x1E + at] = static_cast<std::uint16_t>(
                            original::native_spell(*number, tour.game()));
                    }
                }
            }
        }
        record[field::gender] = static_cast<std::uint16_t>(
            original::gender_from_id(member.character.creation_data().gender));
        record[field::npc] = member.npc_source.empty() ? 0 : 0x80;
        // Every member shows the party's platinum, gems and jewelry: the party
        // owns them all.
        const auto coins =
            script_coins(tour.campaign()->state().wealth, tour.campaign()->coin_rates());
        constexpr std::size_t platinum = 4;
        for (std::size_t n = 0; n < 3; ++n)
        {
            record[field::coins + 2 * n] = static_cast<std::uint16_t>(coins[platinum + n]);
        }
        record[field::status] = member.vitals.dead ? dead : okay;
        record[field::in_play] = member.vitals.dead ? 0 : 1;
        record[field::side] = tour.turncoat(id) ? 1 : 0;
        record[field::hit_points] = static_cast<std::uint16_t>(member.vitals.hit_points);
    }
    // The record's cells the other games' fields were given are given again
    // here, once each: a reply names a cell only once.
    std::erase_if(reply.writes,
                  [](const EclMemoryWrite &write)
                  {
                      return write.address.location >= record_cell &&
                             write.address.location < record_cell + record_size;
                  });
    for (std::size_t n = 0; n < record.size(); ++n)
    {
        reply.writes.push_back(
            {EclAddress(static_cast<std::uint16_t>(record_cell + n)), record[n]});
    }
}

EclHostReply VgaHost::vga_load_map(TourHost &tour, unsigned map)
{
    EclHostReply reply;
    // Indoors only: the area map keeps its own picture (its EclLoadFiles).
    if (map >= first_non_map || tour.script_machine().variable(tour.game_cell(ecl_in_3d_area)) == 0)
    {
        return reply;
    }
    if (!tour.town_resources().districts.contains(map))
    {
        throw EclError("Resources outside the supported areas (map " + std::to_string(map) + ")");
    }
    tour.change_area(map);
    // A square off the map has no wall and no event (its GetWallType and
    // GetMapEvent): Treasures' overland may load the next map before it moves
    // the party onto it.
    const auto x = tour.script_machine().variable(tour.game_cell(ecl_party_x)),
               y = tour.script_machine().variable(tour.game_cell(ecl_party_y));
    const auto facing = tour.script_machine().variable(tour.game_cell(ecl_party_facing)) % 4;
    const bool on_map = x < tour.loaded_map().width && y < tour.loaded_map().height;
    reply.writes = {
        {tour.game_cell(ecl_wall_ahead),
         static_cast<std::uint16_t>(on_map ? tour.loaded_map().at(x, y).walls[facing] : 0)},
        {tour.game_cell(ecl_cell_event),
         static_cast<std::uint16_t>(on_map ? tour.loaded_map().at(x, y).event_raw : 0)},
        {tour.game_cell(ecl_current_map), static_cast<std::uint16_t>(map)}};
    return reply;
}

void VgaHost::vga_load_wall_slots(TourHost &tour, const std::array<unsigned, 3> &slots)
{
    const auto set = tour.town_resources().wall_sets.find({tour.town_resources().bank, slots});
    if (set == tour.town_resources().wall_sets.end())
    {
        throw EclError("Unknown wall sets " + std::to_string(slots[0]) + ", " +
                       std::to_string(slots[1]) + ", " + std::to_string(slots[2]));
    }
    wall_slots_ = slots;
    tour.loaded_wall_art() = set->second;
    ++tour.screen().revision;
}

EclHostReply VgaHost::vga_load_files(TourHost &tour, unsigned map, unsigned walls)
{
    auto reply = vga_load_map(tour, map);
    if (walls == keep_walls)
    {
        return reply;
    }
    // On Treasures' overland the set is the map's picture (OVER), drawn from
    // above (its LoadWallSet).
    if (treasures_overland(tour))
    {
        treasures_overland_picture_ = walls;
        return reply;
    }
    // The set fills the first slot and empties the others, unless it is there
    // already.
    if (walls != wall_slots_[0])
    {
        vga_load_wall_slots(tour, {walls, detail::no_wall_bank, detail::no_wall_bank});
    }
    return reply;
}

EclHostReply VgaHost::treasures_load_wall_sets(TourHost &tour, unsigned map,
                                               const std::array<unsigned, 3> &sets)
{
    auto reply = vga_load_map(tour, map);
    // On the overland each slot's set loads the map's picture in turn.
    if (treasures_overland(tour))
    {
        for (const auto set : sets)
        {
            if (set != 0 && set != keep_walls)
            {
                treasures_overland_picture_ = set;
            }
        }
        return reply;
    }
    vga_load_wall_slots(tour, sets);
    return reply;
}

bool VgaHost::treasures_overland(const TourHost &tour) const
{
    constexpr EclAddress overland_shown{0x40};
    return tour.game() == GoldBoxGame::treasures_of_the_savage_frontier &&
           tour.script_machine().variable(overland_shown) != 0;
}

bool VgaHost::turn_colors(TourHost &tour, double seconds)
{
    if (!treasures_overland(tour))
    {
        return false;
    }
    const auto picture = tour.town_resources().overland_pictures.find(treasures_overland_picture_);
    if (picture == tour.town_resources().overland_pictures.end() || !picture->second.cycle ||
        picture->second.cycle->delay == 0)
    {
        return false;
    }
    const double step_seconds = picture->second.cycle->delay / 100.0;
    overland_color_seconds_ += seconds;
    if (overland_color_seconds_ < step_seconds)
    {
        return false;
    }
    overland_color_seconds_ = std::fmod(overland_color_seconds_, step_seconds);
    ++overland_color_steps_;
    ++tour.screen().picture_revision;
    return true;
}

Image VgaHost::treasures_overland_view(const TourHost &tour) const
{
    // The window of 11 by 11 squares of the map's picture around the party,
    // kept on the 16 by 16 map, with the party's arrow (its DrawOverMap), in
    // the colors of the OVER record after the cell 42h's number.
    constexpr EclAddress overland_palette{0x42};
    constexpr unsigned cells = 11, cell_pixels = 8, highest_corner = 16 - cells;
    const auto palette = tour.script_machine().variable(overland_palette) + 1U;
    const auto picture = tour.town_resources().overland_pictures.find(treasures_overland_picture_);
    const auto colors = tour.town_resources().overland_colors.find(palette);
    if (picture == tour.town_resources().overland_pictures.end() ||
        colors == tour.town_resources().overland_colors.end())
    {
        throw EclError("Unknown overland picture " + std::to_string(treasures_overland_picture_));
    }
    const auto &cycle = picture->second.cycle;
    const auto map =
        vga_rgba(picture->second.pixels,
                 cycle ? cycled(colors->second, *cycle, overland_color_steps_) : colors->second);
    const auto pose = tour.screen().pose;
    const auto left = std::min(pose.x > 5 ? pose.x - 5 : 0U, highest_corner);
    const auto top = std::min(pose.y > 5 ? pose.y - 5 : 0U, highest_corner);
    Image view;
    view.width = view.height = static_cast<std::uint16_t>(cells * cell_pixels);
    std::vector<std::uint8_t> rgba(std::size_t{view.width} * view.height * 4);
    for (unsigned y = 0; y < view.height; ++y)
    {
        const auto from = (std::size_t{top * cell_pixels + y} * map.width + left * cell_pixels) * 4;
        std::copy_n(map.rgba.begin() + static_cast<std::ptrdiff_t>(from), view.width * 4U,
                    rgba.begin() + static_cast<std::ptrdiff_t>(std::size_t{y} * view.width * 4));
    }
    const auto &arrow = tour.town_resources().overland_arrows.at(index(pose.facing));
    const auto arrow_left = (pose.x - left) * cell_pixels, arrow_top = (pose.y - top) * cell_pixels;
    for (unsigned y = 0; y < arrow.height; ++y)
    {
        for (unsigned x = 0; x < arrow.width; ++x)
        {
            const auto from = (std::size_t{y} * arrow.width + x) * 4;
            if (arrow.rgba[from + 3] != 0)
            {
                const auto to = (std::size_t{arrow_top + y} * view.width + arrow_left + x) * 4;
                std::copy_n(arrow.rgba.begin() + static_cast<std::ptrdiff_t>(from), 4,
                            rgba.begin() + static_cast<std::ptrdiff_t>(to));
            }
        }
    }

    view.rgba = std::move(rgba);
    return view;
}

CampCasting RolfTourSession::read_scroll_outside_combat(MemberId reader, std::uint64_t item,
                                                        MemberId patient, std::string_view action)
{
    return apply_camp_spell(reader, patient, std::string(action), item);
}

CampCasting RolfTourSession::cast_outside_combat(MemberId caster, MemberId patient,
                                                 const std::string &action)
{
    return apply_camp_spell(caster, patient, action, std::nullopt);
}

CampCasting RolfTourSession::apply_camp_spell(MemberId caster, MemberId patient,
                                              const std::string &action,
                                              std::optional<std::uint64_t> scroll)
{
    log_player("member " + std::to_string(caster) + " casts " + action);
    if (!campaign_ || campaign_->in_combat())
    {
        throw std::runtime_error("A spell is cast outside combat");
    }
    if (magic_barred())
    {
        throw std::runtime_error("No one can cast spells in this area");
    }
    constexpr std::string_view hot = "cast:magic_user:fire_shield:hot";
    constexpr std::string_view cold = "cast:magic_user:fire_shield:cold";
    const bool underwater =
        game() == GoldBoxGame::dark_queen_of_krynn && machine_.variable(EclAddress{0x003C}) != 0;
    if (!scroll && action == hot && underwater)
    {
        const auto actions = campaign_->camp_actions(caster);
        if (std::ranges::find(actions, hot, &rules::CampAction::id) == actions.end() ||
            !campaign_->cast_exploration_spell("magic_user:fire_shield", caster))
        {
            throw std::runtime_error("That spell cannot be cast now");
        }
        return {.worked = false};
    }
    const auto selected = selected_character_.index < campaign_->state().slots.size()
                              ? campaign_->state().slots[selected_character_.index]
                              : MemberId{};
    const auto before_hp = selected ? campaign_->member(selected).vitals.hit_points : 0;
    const bool was_animated =
        selected && game() == GoldBoxGame::pool_of_radiance &&
        campaign_->member(selected).vitals.description == original::animated_description;
    const auto casting = scroll
                             ? campaign_->read_scroll(caster, *scroll, patient, action, underwater)
                             : campaign_->use_camp_action(caster, patient, action);
    if (!casting.worked)
    {
        return casting;
    }
    // A journey/camp menu can retain a loaded character record. Keep its HP
    // current after the player's spell, so the next LOAD cannot undo healing.
    if (selected && machine_.pending_request() &&
        campaign_->member(selected).vitals.hit_points != before_hp)
    {
        std::vector<EclMemoryWrite> updates{
            {game_cell(ecl_character_hit_points),
             static_cast<std::uint16_t>(campaign_->member(selected).vitals.hit_points)}};
        if (game() == GoldBoxGame::pool_of_radiance &&
            was_animated !=
                (campaign_->member(selected).vitals.description == original::animated_description))
        {
            const auto reply = party_character_reply(*campaign_, selected_character_);
            for (const auto &write : reply.writes)
            {
                if (write.address == ecl_character_npc || write.address == ecl_character_status ||
                    write.address == ecl_character_allegiance ||
                    write.address == EclAddress{0x6C1B})
                {
                    updates.push_back(write);
                }
            }
        }
        if (!machine_.refresh_host_variables(machine_.pending_request()->id, updates))
        {
            throw EclError("Cannot refresh the selected character after casting");
        }
    }
    constexpr EclAddress last_spell{0x4B};
    constexpr std::uint16_t awaiting_spell = 0xFF;
    constexpr std::string_view cast_prefix = "cast:";
    auto name = std::string_view(action);
    if (scroll)
    {
        const auto start = name.find(cast_prefix);
        if (start == std::string_view::npos)
        {
            return {};
        }

        name.remove_prefix(start);
    }
    const auto canonical = opengold::original::spell_number(
        name == hot || name == cold     ? "magic_user:fire_shield"
        : name.starts_with(cast_prefix) ? name.substr(cast_prefix.size())
                                        : name);
    if (game() != GoldBoxGame::treasures_of_the_savage_frontier || !canonical || !can_leave() ||
        machine_.variable(last_spell) != awaiting_spell)
    {
        return {};
    }
    // The script reads the spell by the game's own number.
    for (int number = 1; number <= 0xFF; ++number)
    {
        if (opengold::original::canonical_spell(number, game()) == *canonical)
        {
            machine_.bind_variable(last_spell, static_cast<std::uint16_t>(number));
            break;
        }
    }
    pending_movement_.reset();
    begin_event(EventTrigger::step);
    advance(0);
    return {};
}

void VgaHost::treasures_program(TourHost &tour, const EclRequest &request, unsigned number)
{
    constexpr unsigned luck_reading = 3, fix = 4;
    if (number == fix)
    {
        // The Fix waits only to tell what it did.
        auto outcome = fix_party(tour,
                                 [&tour, &request](unsigned count)
                                 {
                                     return tour.script_machine().host_random(request.id, count);
                                 });
        if (outcome.interrupted_after)
        {
            outcome.words.push_back({"Your repose is suddenly interrupted!", {}});
        }
        auto reply = tour.character_reply(tour.selected_character());
        for (const auto &write : tour.clock_reply().writes)
        {
            reply.writes.push_back(write);
        }
        if (outcome.words.empty())
        {
            if (!tour.script_machine().resume_host(request.id, reply))
            {
                throw EclError("Fix reply rejected");
            }
            return;
        }
        tour.damage_writes() = reply.writes;
        tour.screen().host_dialogue = outcome.words;
        tour.screen().dialogue.clear();
        for (const auto &word : outcome.words)
        {
            auto line = word.source;
            if (const auto at = line.find("{name}"); at != std::string::npos)
            {
                line.replace(at, 6, word.arguments.front().value);
            }
            tour.screen().dialogue += (tour.screen().dialogue.empty() ? "" : "\n") + line;
        }
    }
    else if (number == luck_reading)
    {
        tour.screen().dialogue = next_luck_reading(tour);
    }
    else
    {
        repair_party(tour);
    }
    tour.await_continue(request.id);
}

std::string VgaHost::next_luck_reading(TourHost &tour)
{
    // The crown's last reading comes once its work is done (the luck state at
    // 1, which Freezefire's fall sets), and then the state is 2; with the
    // fallback cell at FFh the reading is 12; otherwise it tells the first
    // Lucky Paper mission not yet done (cells 127h to 130h at 1 when done),
    // or 11 when all are.
    constexpr EclAddress luck_state{0x25C}, luck_fallback{0x1F8};
    constexpr std::uint16_t first_mission_cell = 0x127, missions = 10;
    unsigned record = 0;
    if (tour.script_machine().variable(luck_state) == 1)
    {
        tour.damage_writes().push_back({luck_state, 2});
    }
    else if (tour.script_machine().variable(luck_fallback) == 0xFF)
    {
        record = 12;
    }
    else
    {
        record = 1;
        while (record <= missions &&
               tour.script_machine().variable(
                   EclAddress{static_cast<std::uint16_t>(first_mission_cell + record - 1)}) == 1)
        {
            ++record;
        }
    }
    const auto found = tour.town_resources().luck_texts.find(record);
    if (found == tour.town_resources().luck_texts.end())
    {
        throw EclError("No luck reading " + std::to_string(record));
    }
    // Its pages, each waiting for a key in the original, in capitals.
    std::string reading;
    for (const char letter : found->second)
    {
        constexpr char page_end = 12;
        if (letter == page_end)
        {
            reading += "\n\n";
        }
        else if (letter != '\r' && letter != '\n')
        {
            reading += static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        }
    }
    return reading;
}

void VgaHost::repair_party(TourHost &tour)
{
    if (tour.campaign()->rule_module().offers_temple_repair())
    {
        tour.campaign()->repair_at_temple();
        return;
    }
    // Every member's feeblemind, blindness, disease and poison cured, the
    // dead but elves resurrected, the stoned made flesh, every drained level
    // restored, and every Hit Point back.
    using rules::TempleService;
    for (const auto id : tour.campaign()->state().slots)
    {
        if (!id)
        {
            continue;
        }
        for (const auto service : {TempleService::cure_feeblemind, TempleService::cure_blindness,
                                   TempleService::cure_disease, TempleService::neutralize_poison,
                                   TempleService::resurrection, TempleService::stone_to_flesh})
        {
            if (tour.campaign()->temple_service_helps(id, service))
            {
                tour.campaign()->temple_service(id, service, 0);
            }
        }
        while (tour.campaign()->temple_service_helps(id, TempleService::restoration))
        {
            tour.campaign()->temple_service(id, TempleService::restoration, 0);
        }
    }
    tour.campaign()->heal_living_members();
}

bool VgaHost::camp_offers_fix(const TourHost &tour) const
{
    // The original's menu hides Rest and Fix only where every rest step is
    // interrupted; OpenGoldBox's camp refuses a rest where none is allowed.
    constexpr std::uint16_t every_step = 1, always = 100;
    const bool fixes = tour.game() == GoldBoxGame::treasures_of_the_savage_frontier ||
                       tour.game() == GoldBoxGame::secret_of_the_silver_blades ||
                       tour.game() == GoldBoxGame::curse_of_the_azure_bonds ||
                       tour.game() == GoldBoxGame::gateway_to_the_savage_frontier ||
                       tour.game() == GoldBoxGame::pools_of_darkness || krynn_game(tour.game());
    return fixes && tour.campaign() && tour.can_leave() &&
           (tour.script_machine().variable(tour.game_cell(ecl_rest_interruption_chance)) < always ||
            tour.script_machine().variable(tour.game_cell(ecl_rest_check_interval)) != every_step);
}

bool RolfTourSession::camp_fix()
{
    if (!camp_offers_fix())
    {
        return false;
    }
    camp_fixing_ = true;
    if (!camp(RestKind::long_rest))
    {
        camp_fixing_ = false;
        return false;
    }
    return true;
}

void EncounterHost::add_script_to_hit(TourHost &tour)
{
    // Pool of Radiance, Curse and the Buck Rogers games keep theirs in
    // PARTY_THAC0_MODIFIER and MONSTER_THAC0_MODIFIER (fxengine.pas,
    // AttackRoll), the cells their fight's end clears.
    const bool pool_cells = tour.game() == GoldBoxGame::pool_of_radiance ||
                            tour.game() == GoldBoxGame::curse_of_the_azure_bonds ||
                            is_buck_rogers(tour.game());
    if ((!pool_cells && tour.game() != GoldBoxGame::pools_of_darkness &&
         tour.game() != GoldBoxGame::dark_queen_of_krynn) ||
        !encounter_)
    {
        return;
    }
    // Each cell holds a signed byte: 250 is 6 worse.
    const auto signed_cell = [&tour](EclAddress cell)
    {
        return static_cast<int>(
            static_cast<std::int8_t>(tour.script_machine().variable(cell) & 0xFF));
    };
    const auto party_cell =
        pool_cells ? tour.game_cell(ecl_party_thac0_modifier) : darkness_party_hit_mod;
    const auto monster_cell =
        pool_cells ? tour.game_cell(ecl_monster_thac0_modifier) : darkness_monster_hit_mod;
    encounter_->party_to_hit += signed_cell(party_cell);
    const int monsters_to_hit = signed_cell(monster_cell);
    for (auto &enemy : encounter_->enemies)
    {
        enemy.original_strength.to_hit += monsters_to_hit;
    }
}

bool VgaHost::magic_barred(const TourHost &tour) const
{
    constexpr EclAddress darkness_anti_magic{0x02};
    if (tour.game() == GoldBoxGame::pool_of_radiance)
    {
        return tour.script_machine().variable(pool_anti_magic) != 0;
    }
    return (tour.game() == GoldBoxGame::pools_of_darkness ||
            tour.game() == GoldBoxGame::dark_queen_of_krynn) &&
           tour.script_machine().variable(darkness_anti_magic) != 0;
}

bool VgaHost::camp_offers_crown(const TourHost &tour) const
{
    constexpr EclAddress crown{0x3F}, luck_state{0x25C};
    constexpr std::uint16_t last_reading_given = 2;
    return tour.game() == GoldBoxGame::treasures_of_the_savage_frontier && tour.campaign() &&
           tour.can_leave() && tour.script_machine().variable(crown) != 0 &&
           tour.script_machine().variable(luck_state) != last_reading_given;
}

unsigned VgaHost::camp_crystals(const TourHost &tour) const
{
    constexpr EclAddress crystals_held{0x3C};
    constexpr unsigned every_crystal = 7;
    return tour.game() == GoldBoxGame::treasures_of_the_savage_frontier
               ? tour.script_machine().variable(crystals_held) & every_crystal
               : 0;
}

// viewchar.pas, ReadLuckyPaper and ShowItemMap: the paper's letters take the
// red, the green and the blue crystal in turn, and one whose crystal the party
// lacks is hidden.
std::optional<ItemPage> VgaHost::item_page(const TourHost &tour, const ItemRecord &item) const
{
    constexpr unsigned first_paper = 50, last_crystal = 4;
    constexpr int lucky_paper = 0x0E, shows_map = 0x10;
    const auto &resources = tour.town_resources();
    const unsigned effect = item.effect_codes[1];
    if (tour.game() != GoldBoxGame::treasures_of_the_savage_frontier || effect == 0)
    {
        return std::nullopt;
    }
    if (item.effect_codes[2] == shows_map)
    {
        const auto map = resources.item_maps.find(effect);
        return map == resources.item_maps.end() ? std::nullopt
                                                : std::optional(ItemPage{{}, map->second});
    }
    const auto text = resources.luck_texts.find(first_paper + effect);
    if (item.effect_codes[2] != lucky_paper || text == resources.luck_texts.end())
    {
        return std::nullopt;
    }
    const unsigned held = camp_crystals(tour);
    unsigned crystal = 1;
    ItemPage page;
    for (const char letter : text->second)
    {
        if (letter == ' ' || letter == '\n')
        {
            page.text += letter;
        }
        else if (letter != '\r')
        {
            page.text += (held & crystal) != 0
                             ? static_cast<char>(std::toupper(static_cast<unsigned char>(letter)))
                             : '@';
            crystal = crystal == last_crystal ? 1 : crystal * 2;
        }
    }
    return page;
}

GatewayCampQuest VgaHost::gateway_camp_quest(const TourHost &tour) const
{
    if (tour.game() != GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return {};
    }
    constexpr EclAddress ring_of_reversal{0x4C21}, statuettes{0x4C27}, mission_complete{0x4D02};
    constexpr unsigned every_statuette = 0x0F;
    const auto &machine = tour.script_machine();
    return {.mission_complete = machine.variable(mission_complete) != 0,
            .ring_of_reversal = machine.variable(ring_of_reversal) != 0,
            .statuettes = machine.variable(statuettes) & every_statuette};
}

bool VgaHost::camp_crown(TourHost &tour)
{
    if (!camp_offers_crown(tour))
    {
        return false;
    }
    tour.log_player("asks the crown for the luck");
    tour.screen().host_dialogue.clear();
    tour.screen().dialogue = next_luck_reading(tour);
    for (const auto &write : std::exchange(tour.damage_writes(), {}))
    {
        tour.script_machine().bind_variable(write.address, write.value);
    }
    ++tour.screen().revision;
    return true;
}

std::optional<unsigned> VgaHost::fix_rest(TourHost &tour, unsigned minutes, const Dice &dice)
{
    if (minutes == 0)
    {
        return std::nullopt;
    }
    const auto interval = tour.script_machine().variable(tour.game_cell(ecl_rest_check_interval)),
               chance =
                   tour.script_machine().variable(tour.game_cell(ecl_rest_interruption_chance));
    const auto interrupted = tour.camp_service().rest_interruption(interval, chance, minutes, dice);
    tour.campaign()->advance_time(std::chrono::minutes{interrupted.value_or(minutes)});
    return interrupted;
}

namespace
{
bool has_fix_spell_record(const rules::CharacterSheet::Original &numbers)
{
    // chargen.pas allocates the block for every class except these three.
    const auto profession = static_cast<original::Profession>(numbers.profession);
    return profession != original::Profession::fighter &&
           profession != original::Profession::thief &&
           profession != original::Profession::fighter_thief;
}

bool fix_finds_curse(TourHost &tour, MemberId id)
{
    // Fix examines the curse effect on the member. A cursed item alone doesn't count.
    const auto &member = tour.campaign()->member(id);
    return tour.campaign()->rule_module().temple_service_helps(
        member.character.sheet(), member.vitals, rules::TempleService::remove_curse);
}

void fix_selected_blindness(TourHost &tour, MemberId patient, unsigned count,
                            VgaHost::FixOutcome &outcome)
{
    using rules::TempleService;
    if (count == 0 ||
        !tour.campaign()->temple_service_helps(patient, TempleService::cure_blindness))
    {
        return;
    }

    // These versions check the patient, then cure the current character, retaining the count.
    const auto selected = tour.campaign()->state().slots.at(tour.selected_character().index);
    if (!selected)
    {
        return;
    }

    if (tour.campaign()->temple_service_helps(selected, TempleService::cure_blindness))
    {
        tour.campaign()->temple_service(selected, TempleService::cure_blindness, 0);
    }

    outcome.words.push_back({"{name} regains sight",
                             {{"name", tour.campaign()->member(selected).character.sheet().name}}});
}

// A member casts in a Fix while it stands: alive, awake and not stone.
bool fix_caster_stands(const CampaignParty &party, MemberId id)
{
    if (!id || !party.member(id).character.sheet().original)
    {
        return false;
    }

    const auto &vitals = party.member(id).vitals;
    return !vitals.dead && vitals.hit_points > 0 &&
           !party.temple_service_helps(id, rules::TempleService::stone_to_flesh);
}

unsigned slot_count(int count)
{
    return static_cast<unsigned>(std::max(count, 0));
}

// A cure's healing: its eight-sided dice, each drawn in turn, and its bonus.
int roll_cure(const VgaHost::Dice &dice, unsigned d8s, int plus)
{
    int total = plus;
    for (unsigned die = 0; die < d8s; ++die)
    {
        total += static_cast<int>(dice(8)) + 1;
    }

    return total;
}

// The healing is spent on the living in the party's order, waking the
// unconscious (HealParty).
void spend_healing(CampaignParty &party, std::span<const MemberId> members, int healing)
{
    for (const auto id : members)
    {
        if (id && !party.temple_service_helps(id, rules::TempleService::stone_to_flesh))
        {
            healing -= party.restore_hit_points(id, healing);
        }
    }
}
} // namespace

VgaHost::FixOutcome VgaHost::fix_party(TourHost &tour, const Dice &dice)
{
    using enum GoldBoxGame;
    const auto game = tour.game();
    if ((game == death_knights_of_krynn && tour.script_machine().variable(EclAddress{0x4be5})) ||
        ((game == pools_of_darkness || game == dark_queen_of_krynn) && magic_barred(tour)))
    {
        return {};
    }
    if (game == secret_of_the_silver_blades || game == death_knights_of_krynn)
    {
        return secret_fix_party(tour, dice);
    }
    if (game == curse_of_the_azure_bonds || game == champions_of_krynn)
    {
        return curse_fix_party(tour, dice);
    }
    if (tour.game() == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        return gateway_fix_party(tour, dice);
    }
    const bool treasures = game == treasures_of_the_savage_frontier;
    using rules::TempleService;
    FixOutcome outcome;
    const auto members = tour.campaign()->state().slots;
    const auto missing_hit_points = [&]
    {
        int missing = 0;
        for (const auto id : members)
        {
            if (id)
            {
                missing += tour.campaign()->hit_point_maximum(id) -
                           std::max(tour.campaign()->member(id).vitals.hit_points, 0);
            }
        }
        return missing;
    };
    // The original's Fix does nothing for a party missing no Hit Points.
    const int missing = missing_hit_points();
    if (missing == 0)
    {
        return outcome;
    }
    const auto knows = [&](MemberId id, std::string_view spell_id)
    {
        const auto number = opengold::original::spell_number(spell_id, tour.game());
        const auto &known = tour.campaign()->member(id).character.sheet().original->known_spells;
        return number && std::ranges::find(known, *number) != known.end();
    };

    // The cures a member's slots allow; the slot arrays count from level 1.
    struct Cures
    {
        unsigned raise_dead = 0, resurrection = 0, neutralize_poison = 0, remove_curse = 0,
                 cure_blindness = 0, stone_to_flesh = 0, heal = 0, restoration = 0;
    } cures;

    // The levels a member has lost and Restoration would give back.
    const auto levels_drained = [&](MemberId id)
    {
        const auto &numbers = *tour.campaign()->member(id).character.sheet().original;
        unsigned drained = 0;
        for (std::size_t at = 0; at < numbers.class_levels.size(); ++at)
        {
            drained += slot_count(numbers.peak_class_levels[at] - numbers.class_levels[at]);
        }
        return drained;
    };

    // The healing the casters can give: an average for each slot of a cure
    // they know, and later a roll for each slot of every cure level.
    int healing = 0;
    unsigned light = 0, serious = 0, critical = 0, heals = 0, longest = 0;
    for (const auto id : members)
    {
        if (!fix_caster_stands(*tour.campaign(), id))
        {
            continue;
        }
        const auto &numbers = *tour.campaign()->member(id).character.sheet().original;
        const auto &cleric = numbers.cleric_slots;
        const auto &mage = numbers.magic_user_slots;
        healing += (knows(id, "cleric:cure_light_wounds") ? cleric[0] * 9 : 0) +
                   (knows(id, "cleric:cure_serious_wounds") ? cleric[3] * 17 : 0) +
                   (knows(id, "cleric:cure_critical_wounds") ? cleric[4] * 27 : 0) +
                   (knows(id, "cleric:heal") ? cleric[5] * 50 : 0);
        cures.neutralize_poison +=
            knows(id, "cleric:neutralize_poison") ? slot_count(cleric[3]) : 0;
        cures.raise_dead += knows(id, "cleric:raise_dead") ? slot_count(cleric[4]) : 0;
        cures.remove_curse +=
            (knows(id, "cleric:remove_curse") ? slot_count(cleric[2]) : 0) +
            (knows(id, "magic_user:remove_curse") ? slot_count(mage[treasures ? 3 : 2]) : 0);
        cures.stone_to_flesh += knows(id, "magic_user:stone_to_flesh") ? slot_count(mage[5]) : 0;
        cures.cure_blindness += knows(id, "cleric:cure_blindness") ? slot_count(cleric[2]) : 0;
        cures.resurrection += knows(id, "cleric:resurrection") ? slot_count(cleric[5]) : 0;
        cures.heal += knows(id, "cleric:heal") ? slot_count(cleric[5]) : 0;
        if (tour.campaign()->member(id).character.sheet().scores[rules::Ability::wisdom] <= 3)
        {
            continue;
        }
        light += slot_count(cleric[0]) + slot_count(numbers.druid_slots[1]);
        serious += slot_count(cleric[3]);
        critical += slot_count(cleric[4]);
        heals += slot_count(cleric[5]);
        // The casting time: a quarter hour for each first-level slot, half an
        // hour for each second-level druid slot, an hour, an hour and a
        // quarter and an hour and a half for each fourth- to sixth-level one.
        longest =
            std::max(longest, slot_count(cleric[0]) * 15 + slot_count(numbers.druid_slots[1]) * 30 +
                                  slot_count(cleric[3]) * 60 + slot_count(cleric[4]) * 75 +
                                  slot_count(cleric[5]) * 90);
    }
    // Healing more than the party needs takes as much less time.
    if (healing > missing)
    {
        longest /= static_cast<unsigned>(healing / missing);
    }
    const auto name_of = [&](MemberId id)
    {
        return tour.campaign()->member(id).character.sheet().name;
    };
    const auto say = [&](std::string source, MemberId id)
    {
        outcome.words.push_back({std::move(source), {{"name", name_of(id)}}});
    };
    // Each cure goes to the members it helps, in the party's order, while
    // its count lasts.
    const auto cure_party = [&]
    {
        for (const auto id : members)
        {
            if (!id)
            {
                continue;
            }
            const auto cure = [&](unsigned &count, TempleService service, std::string words)
            {
                if (count == 0 || !tour.campaign()->temple_service_helps(id, service))
                {
                    return;
                }
                tour.campaign()->temple_service(id, service, 0);
                --count;
                say(std::move(words), id);
            };
            // Restoration gives back a level for each slot; a Heal cures
            // feeblemind, and blindness with it, leaving Cure Blindness's
            // slot for another.
            while (cures.restoration > 0 &&
                   tour.campaign()->temple_service_helps(id, TempleService::restoration))
            {
                tour.campaign()->temple_service(id, TempleService::restoration, 0);
                --cures.restoration;
            }
            const bool feebleminded = cures.heal > 0 && tour.campaign()->temple_service_helps(
                                                            id, TempleService::cure_feeblemind);
            cure(cures.heal, TempleService::cure_feeblemind, "{name} is healed");
            if (!tour.campaign()->stone_to_flesh_blocked(id))
            {
                cure(cures.stone_to_flesh, TempleService::stone_to_flesh,
                     "{name} is changed back to flesh");
            }
            cure(cures.neutralize_poison, TempleService::neutralize_poison, "{name} is detoxified");
            const auto race = static_cast<original::Race>(
                tour.campaign()->member(id).character.sheet().original->race);
            const bool can_raise = treasures || (race != original::Race::elf &&
                                                 race != original::Race::silvanesti_elf &&
                                                 race != original::Race::qualinesti_elf);
            if (can_raise && cures.resurrection > 0)
            {
                if (!treasures && tour.campaign()->member(id).vitals.dead)
                {
                    cures.raise_dead = 0;
                }

                cure(cures.resurrection, TempleService::resurrection,
                     "{name} has been resurrected");
            }
            else if (can_raise)
            {
                cure(cures.raise_dead, TempleService::raise_dead,
                     "{name} has been raised from the dead");
            }
            if (fix_finds_curse(tour, id))
            {
                cure(cures.remove_curse, TempleService::remove_curse,
                     "{name} is relieved of a curse");
            }

            if (!feebleminded && !treasures)
            {
                fix_selected_blindness(tour, id, cures.cure_blindness, outcome);
            }
            else if (!feebleminded)
            {
                cure(cures.cure_blindness, TempleService::cure_blindness, "{name} regains sight");
            }
        }
    };
    outcome.interrupted_after = fix_rest(tour, longest, dice);
    if (outcome.interrupted_after)
    {
        return outcome;
    }
    for (unsigned slot = 0; slot < light; ++slot)
    {
        healing += roll_cure(dice, 1, 0);
    }
    for (unsigned slot = 0; slot < serious; ++slot)
    {
        healing += roll_cure(dice, 2, 0) + 1;
    }
    for (unsigned slot = 0; slot < critical; ++slot)
    {
        healing += roll_cure(dice, 3, 0) + 3;
    }
    for (unsigned slot = 0; slot < heals; ++slot)
    {
        healing += roll_cure(dice, 4, 0) + 3;
    }
    cure_party();
    for (const auto id : members)
    {
        if (!id || tour.campaign()->temple_service_helps(id, TempleService::stone_to_flesh))
        {
            continue;
        }

        // Dark Queen's fx_heal with show=0 refuses native rot recovery (D7h).
        if (game == dark_queen_of_krynn &&
            tour.campaign()
                ->rule_module()
                .script_has_effect(tour.campaign()->profile(id), tour.campaign()->member(id).vitals,
                                   0xd7)
                .value_or(false))
        {
            continue;
        }

        healing -= tour.campaign()->restore_hit_points(id, healing);
    }
    // A second rest for the cures the first left undone, as many of each as
    // are needed and the slots allow.
    unsigned dead_members = 0, stoned = 0, poisoned = 0, blind = 0, cursed = 0, feebleminded = 0,
             drained = 0;
    for (const auto id : members)
    {
        if (!id)
        {
            continue;
        }
        // Dark Queen advances the local pointers for these two needs in fix_needs;
        // neither pointed-to count increases.
        if (game != dark_queen_of_krynn)
        {
            drained += levels_drained(id);
        }

        feebleminded +=
            tour.campaign()->temple_service_helps(id, TempleService::cure_feeblemind) ? 1 : 0;
        if (game != dark_queen_of_krynn &&
            tour.campaign()->temple_service_helps(id, TempleService::raise_dead) &&
            (treasures || tour.campaign()->member(id).character.sheet().race != "elf"))
        {
            ++dead_members;
        }

        stoned += tour.campaign()->temple_service_helps(id, TempleService::stone_to_flesh) &&
                          !tour.campaign()->stone_to_flesh_blocked(id)
                      ? 1
                      : 0;
        poisoned +=
            tour.campaign()->temple_service_helps(id, TempleService::neutralize_poison) ? 1 : 0;
        if (treasures || !tour.campaign()->temple_service_helps(id, TempleService::cure_feeblemind))
        {
            blind +=
                tour.campaign()->temple_service_helps(id, TempleService::cure_blindness) ? 1 : 0;
        }

        cursed += fix_finds_curse(tour, id) ? 1 : 0;
    }
    for (const auto id : members)
    {
        if (!fix_caster_stands(*tour.campaign(), id))
        {
            continue;
        }
        const auto &numbers = *tour.campaign()->member(id).character.sheet().original;
        cures.restoration += slot_count(numbers.cleric_slots[6]);
        cures.resurrection += slot_count(numbers.cleric_slots[6]);
        cures.heal += slot_count(numbers.cleric_slots[5]);
        cures.stone_to_flesh += slot_count(numbers.magic_user_slots[5]);
        cures.raise_dead += slot_count(numbers.cleric_slots[4]);
        cures.neutralize_poison += slot_count(numbers.cleric_slots[3]);
        cures.remove_curse +=
            slot_count(numbers.magic_user_slots[3]) + slot_count(numbers.cleric_slots[2]);
        cures.cure_blindness += slot_count(numbers.cleric_slots[2]);
    }
    const unsigned raising = cures.resurrection > 0
                                 ? std::min(cures.resurrection, dead_members) * 105
                                 : std::min(cures.raise_dead, dead_members) * 75;
    if (!treasures && cures.resurrection == 0)
    {
        cures.raise_dead = 0; // ComputeCureTime / cure_clock clears the count after timing it.
    }

    const unsigned curing =
        raising + std::min(cures.restoration, drained) * 105 +
        std::min(cures.heal, feebleminded) * 90 + std::min(cures.stone_to_flesh, stoned) * 90 +
        std::min(cures.neutralize_poison, poisoned) * 60 +
        std::min(cures.cure_blindness, blind) * 45 + std::min(cures.remove_curse, cursed) * 45;
    outcome.interrupted_after = fix_rest(tour, curing, dice);
    if (!outcome.interrupted_after)
    {
        cure_party();
    }
    return outcome;
}

VgaHost::FixOutcome VgaHost::curse_fix_party(TourHost &tour, const Dice &dice)
{
    const bool champions = tour.game() == GoldBoxGame::champions_of_krynn;
    using rules::TempleService;
    FixOutcome outcome;
    const auto members = tour.campaign()->state().slots;
    // A stoned member's Hit Points are not counted: this Fix cannot heal
    // them. The original counted them (PartyHitPointsMissing).
    int missing = 0;
    for (const auto id : members)
    {
        if (id && (champions ||
                   !tour.campaign()->temple_service_helps(id, TempleService::stone_to_flesh)))
        {
            missing += tour.campaign()->hit_point_maximum(id) -
                       std::max(tour.campaign()->member(id).vitals.hit_points, 0);
        }
    }
    // The original's Fix does nothing for a party missing no Hit Points.
    if (missing == 0)
    {
        return outcome;
    }

    // Each cure memorized by a standing member is rolled into the healing
    // (RollMemorizedCures), and none is spent.
    int healing = 0;
    for (const auto id : members)
    {
        if (!fix_caster_stands(*tour.campaign(), id))
        {
            continue;
        }
        for (const auto &spell : tour.campaign()->memorized_spells(id))
        {
            if (spell == "cleric:cure_light_wounds")
            {
                healing += roll_cure(dice, 1, 0);
            }
            else if (spell == "cleric:cure_serious_wounds")
            {
                healing += roll_cure(dice, 2, 1);
            }
            else if (spell == "cleric:cure_critical_wounds")
            {
                healing += roll_cure(dice, 3, 3);
            }
        }
    }

    // The rest's length (ComputeFixTime): for each standing member, four
    // hours with first-level cleric slots, six with fourth- or fifth-level
    // ones, and a quarter hour, an hour and an hour and a quarter for each
    // slot of them; the longest member's. A party missing fewer Hit Points
    // than the members' minutes rests as many times less. The original
    // counts a member who cannot cast with the one before it, and never
    // clears those minutes (docs/CAMPAIGN-GUIDE.md, Bugs).
    unsigned light = 0, serious = 0, critical = 0, longest = 0, minutes = 0;
    unsigned first = 0, fourth = 0, fifth = 0;
    for (const auto id : members)
    {
        if (!id)
        {
            continue;
        }

        if (fix_caster_stands(*tour.campaign(), id))
        {
            const auto &cleric =
                tour.campaign()->member(id).character.sheet().original->cleric_slots;
            first = slot_count(cleric[0]);
            fourth = slot_count(cleric[3]);
            fifth = slot_count(cleric[4]);
            light += first;
            serious += fourth;
            critical += fifth;
        }
        else if (!champions)
        {
            continue;
        }
        // Champions leaves the previous caster's times in place for a down member.
        unsigned base = 0;
        if (first > 0)
        {
            base = 240;
            minutes += 27;
        }
        if (fourth + fifth > 0)
        {
            base = 360;
            minutes += fifth > 0 ? 78 : 34;
        }
        base += first * 15 + fourth * 60 + fifth * 75;
        longest = std::max(longest, base);
    }
    if (missing < static_cast<int>(minutes))
    {
        longest /= minutes / static_cast<unsigned>(missing);
    }
    outcome.interrupted_after = fix_rest(tour, longest, dice);
    if (outcome.interrupted_after)
    {
        return outcome;
    }
    // One roll for each cure slot (RollCureSlots).
    for (unsigned slot = 0; slot < light; ++slot)
    {
        healing += roll_cure(dice, 1, 0);
    }
    for (unsigned slot = 0; slot < serious; ++slot)
    {
        healing += roll_cure(dice, 2, 1);
    }
    for (unsigned slot = 0; slot < critical; ++slot)
    {
        healing += roll_cure(dice, 3, 3);
    }
    spend_healing(*tour.campaign(), members, healing);
    return outcome;
}

VgaHost::FixOutcome VgaHost::gateway_fix_party(TourHost &tour, const Dice &dice)
{
    using rules::TempleService;
    auto &party = *tour.campaign();
    FixOutcome outcome;
    const auto members = party.state().slots;
    // The Hit Points the living members have lost, but a stoned member's,
    // which this Fix cannot heal. The original counted them
    // (PartyHitPointsMissing), so a stoned member made it rest four times.
    const auto missing_hit_points = [&]
    {
        int missing = 0;
        for (const auto id : members)
        {
            if (id && !party.member(id).vitals.dead &&
                !party.temple_service_helps(id, TempleService::stone_to_flesh))
            {
                missing +=
                    party.hit_point_maximum(id) - std::max(party.member(id).vitals.hit_points, 0);
            }
        }
        return missing;
    };
    const auto knows_cure_disease = [&](MemberId id)
    {
        const auto number = original::spell_number("cleric:cure_disease", tour.game());
        const auto &known = party.member(id).character.sheet().original->known_spells;
        return number && std::ranges::find(known, *number) != known.end();
    };
    // Cure Disease's minutes (CureDiseaseTime): 45 for each sick member,
    // shared among the standing members who know the spell.
    const auto cure_disease_minutes = [&]
    {
        const auto curers = static_cast<unsigned>(
            std::ranges::count_if(members,
                                  [&](MemberId id)
                                  {
                                      return fix_caster_stands(party, id) && knows_cure_disease(id);
                                  }));
        const auto sick = static_cast<unsigned>(std::ranges::count_if(
            members,
            [&](MemberId id)
            {
                return id && party.temple_service_helps(id, TempleService::cure_disease);
            }));
        return curers == 0 || sick == 0 ? 0U : ((sick - 1) / curers + 1) * 45;
    };
    // A day of rest gives every living member a Hit Point back
    // (CheckRestingHeal), counted over the Fix's rests.
    constexpr unsigned day = 24 * 60;
    unsigned rested = 0;
    const auto rest = [&](unsigned minutes)
    {
        outcome.interrupted_after = fix_rest(tour, minutes, dice);
        const auto passed = outcome.interrupted_after.value_or(minutes);
        for (unsigned days = (rested % day + passed) / day; days > 0; --days)
        {
            for (const auto id : members)
            {
                if (id && !party.temple_service_helps(id, TempleService::stone_to_flesh))
                {
                    (void)party.restore_hit_points(id, 1);
                }
            }
        }
        rested += passed;
        return !outcome.interrupted_after;
    };

    // The Fix rests up to four times while the party is still hurt.
    constexpr int most_tries = 4;
    for (int tries = 0; tries < most_tries; ++tries)
    {
        const int missing = missing_hit_points();
        const unsigned curing = cure_disease_minutes();
        if (missing == 0 && (tries > 0 || curing == 0))
        {
            if (tries == 0)
            {
                outcome.words.push_back({"The party has nothing to fix.", {}});
            }
            return outcome;
        }
        // Each cure memorized by a standing member is rolled into the
        // healing (RollMemorizedCures), and none is spent.
        int healing = 0;
        for (const auto id : members)
        {
            if (!fix_caster_stands(party, id))
            {
                continue;
            }
            for (const auto &spell : party.memorized_spells(id))
            {
                healing += spell == "cleric:cure_light_wounds"      ? roll_cure(dice, 1, 0)
                           : spell == "cleric:cure_serious_wounds"  ? roll_cure(dice, 2, 1)
                           : spell == "cleric:cure_critical_wounds" ? roll_cure(dice, 3, 3)
                                                                    : 0;
            }
        }
        // The rest's length (ComputeFixTime), as Curse's, but cut in
        // proportion to the Hit Points missing, with Cure Disease's time
        // added; a day's rest where no member has a cure slot.
        unsigned light = 0, serious = 0, critical = 0, longest = 0, minutes = 0;
        for (const auto id : members)
        {
            if (!fix_caster_stands(party, id))
            {
                continue;
            }
            const auto &cleric = party.member(id).character.sheet().original->cleric_slots;
            const unsigned first = slot_count(cleric[0]), fourth = slot_count(cleric[3]),
                           fifth = slot_count(cleric[4]);
            light += first;
            serious += fourth;
            critical += fifth;
            unsigned base = 0;
            if (first > 0)
            {
                base = 240;
                minutes += 27;
            }
            if (fourth + fifth > 0)
            {
                base = 360;
                minutes += fifth > 0 ? 78 : 34;
            }
            base += first * 15 + fourth * 60 + fifth * 75;
            longest = std::max(longest, base);
        }
        unsigned length = day;
        if (longest > 0)
        {
            if (minutes > 0 && std::cmp_less(missing, minutes))
            {
                longest = longest * static_cast<unsigned>(missing) / minutes;
            }
            length = longest + curing;
        }
        if (!rest(length))
        {
            return outcome;
        }
        // After the rest: a standing member who knows Cure Disease cures
        // every member (CureStatuses), one roll for each cure slot
        // (RollCureSlots), and the healing spent on the living in the
        // party's order (HealParty).
        if (curing > 0)
        {
            for (const auto id : members)
            {
                if (id && party.temple_service_helps(id, TempleService::cure_disease))
                {
                    party.temple_service(id, TempleService::cure_disease, 0);
                }
            }
        }
        for (unsigned slot = 0; slot < light; ++slot)
        {
            healing += roll_cure(dice, 1, 0);
        }
        for (unsigned slot = 0; slot < serious; ++slot)
        {
            healing += roll_cure(dice, 2, 1);
        }
        for (unsigned slot = 0; slot < critical; ++slot)
        {
            healing += roll_cure(dice, 3, 3);
        }
        spend_healing(party, members, healing);
    }
    return outcome;
}

VgaHost::FixOutcome VgaHost::secret_fix_party(TourHost &tour, const Dice &dice)
{
    const bool death_knights = tour.game() == GoldBoxGame::death_knights_of_krynn;
    using rules::TempleService;
    FixOutcome outcome;
    const auto members = tour.campaign()->state().slots;
    int missing = 0;
    for (const auto id : members)
    {
        if (id)
        {
            missing += tour.campaign()->hit_point_maximum(id) -
                       std::max(tour.campaign()->member(id).vitals.hit_points, 0);
        }
    }
    // The original's Fix does nothing for a party missing no Hit Points.
    if (missing == 0)
    {
        return outcome;
    }

    // The cures the Fix can apply, from the spells memorized and, for its
    // second rest, the slots.
    struct Cures
    {
        unsigned heal = 0, stone_to_flesh = 0, neutralize_poison = 0, raise_dead = 0,
                 remove_curse = 0, cure_disease = 0, cure_blindness = 0;
    } cures;

    // Each cure memorized by a standing member is rolled into the healing
    // (RollMemorizedCures), and each status cure counted.
    int healing = 0;
    for (const auto id : members)
    {
        if (!fix_caster_stands(*tour.campaign(), id))
        {
            continue;
        }
        for (const auto &spell : tour.campaign()->memorized_spells(id))
        {
            if (death_knights)
            {
                // CampFixMenu reads the spell byte directly. In particular byte 66
                // counts as Stone to Flesh here, whatever the spell table names it.
                const auto number = original::spell_number(spell, tour.game());
                switch (number ? original::native_spell(*number, tour.game()) : 0)
                {
                case 3:
                case 58:
                    healing += roll_cure(dice, 2, 1);
                    break;
                case 71:
                    healing += roll_cure(dice, 3, 3);
                    break;
                case 53:
                    healing += roll_cure(dice, 4, 5);
                    ++cures.heal;
                    break;
                case 67:
                    ++cures.neutralize_poison;
                    break;
                case 75:
                    ++cures.raise_dead;
                    break;
                case 43:
                case 89:
                    ++cures.remove_curse;
                    break;
                case 66:
                    ++cures.stone_to_flesh;
                    break;
                case 37:
                    ++cures.cure_blindness;
                    break;
                }
                continue;
            }
            if (spell == "cleric:cure_light_wounds" || spell == "druid:cure_light_wounds")
            {
                healing += roll_cure(dice, 1, 0);
            }
            else if (spell == "cleric:cure_serious_wounds")
            {
                healing += roll_cure(dice, 2, 1);
            }
            else if (spell == "cleric:cure_critical_wounds")
            {
                healing += roll_cure(dice, 3, 3);
            }
            else if (spell == "cleric:heal")
            {
                healing += roll_cure(dice, 4, 5);
                ++cures.heal;
            }
            cures.neutralize_poison += spell == "cleric:neutralize_poison" ? 1 : 0;
            cures.raise_dead += spell == "cleric:raise_dead" ? 1 : 0;
            cures.remove_curse +=
                spell == "cleric:remove_curse" || spell == "magic_user:remove_curse" ? 1 : 0;
            cures.stone_to_flesh += spell == "magic_user:stone_to_flesh" ? 1 : 0;
            cures.cure_blindness += spell == "cleric:cure_blindness" ? 1 : 0;
            cures.cure_disease += spell == "cleric:cure_disease" ? 1 : 0;
        }
    }

    // The rest's length (ComputeFixTime): for each standing member of
    // Wisdom above 3, four hours with first-level cures (or second-level
    // druid ones), six with fourth- or fifth-level, eight with sixth-level,
    // and a quarter hour, half an hour, an hour, an hour and a quarter and
    // an hour and a half for each slot of them; the longest member's. A
    // party missing fewer Hit Points than the members' minutes rests as
    // many times less.
    unsigned light = 0, serious = 0, critical = 0, heals = 0, longest = 0, minutes = 0;
    unsigned first = 0, druid = 0, fourth = 0, fifth = 0, sixth = 0;
    for (const auto id : members)
    {
        if (!id)
        {
            continue;
        }

        const auto &sheet = tour.campaign()->member(id).character.sheet();
        if (fix_caster_stands(*tour.campaign(), id) && sheet.scores[rules::Ability::wisdom] > 3 &&
            (!death_knights || has_fix_spell_record(*sheet.original)))
        {
            const auto &cleric = sheet.original->cleric_slots;
            first = slot_count(cleric[0]);
            druid = slot_count(sheet.original->druid_slots[1]);
            fourth = slot_count(cleric[3]);
            fifth = slot_count(cleric[4]);
            sixth = slot_count(cleric[5]);
            light += first + druid;
            serious += fourth;
            critical += fifth;
            heals += sixth;
        }
        else if (!death_knights)
        {
            continue;
        }
        unsigned base = 0;
        if (first > 0)
        {
            base = 240;
            minutes += 27;
        }
        if (druid > 0)
        {
            base = 240;
            minutes += 27;
        }
        if (fourth + fifth > 0)
        {
            base = 360;
            minutes += fifth > 0 ? 78 : 34;
        }
        if (sixth > 0)
        {
            base = 480;
            minutes += 90;
        }
        base += first * 15 + druid * 30 + fourth * 60 + fifth * 75 + sixth * 90;
        longest = std::max(longest, base);
    }
    if (missing < static_cast<int>(minutes))
    {
        longest /= minutes / static_cast<unsigned>(missing);
    }

    const auto name_of = [&](MemberId id)
    {
        return tour.campaign()->member(id).character.sheet().name;
    };
    const auto say = [&](std::string source, MemberId id)
    {
        outcome.words.push_back({std::move(source), {{"name", name_of(id)}}});
    };
    // The cures counted go to the members they help, in the party's order
    // (CureStatusEffects): a Heal to the feebleminded, with their blindness
    // and disease; then Stone to Flesh, Neutralize Poison, Raise Dead and
    // Remove Curse; and to a member no Heal cured, Cure Disease or else Cure
    // Blindness.
    const auto cure_party = [&]
    {
        for (const auto id : members)
        {
            if (!id)
            {
                continue;
            }
            const auto cure = [&](unsigned &count, TempleService service, std::string words)
            {
                if (count == 0 || !tour.campaign()->temple_service_helps(id, service))
                {
                    return false;
                }
                tour.campaign()->temple_service(id, service, 0);
                --count;
                say(std::move(words), id);
                return true;
            };
            const bool healed =
                cure(cures.heal, TempleService::cure_feeblemind, "{name} is healed");
            if (!death_knights && healed &&
                tour.campaign()->temple_service_helps(id, TempleService::cure_disease))
            {
                tour.campaign()->temple_service(id, TempleService::cure_disease, 0);
            }
            cure(cures.stone_to_flesh, TempleService::stone_to_flesh,
                 "{name} is changed back to flesh");
            cure(cures.neutralize_poison, TempleService::neutralize_poison, "{name} is detoxified");
            const auto &race = tour.campaign()->member(id).character.sheet().race;
            if (!death_knights ||
                (race != "silvanesti_elf" && race != "qualinesti_elf" && race != "krynn_half_elf"))
            {
                cure(cures.raise_dead, TempleService::raise_dead,
                     "{name} has been raised from the dead");
            }

            if (fix_finds_curse(tour, id))
            {
                cure(cures.remove_curse, TempleService::remove_curse,
                     "{name} is relieved of a curse");
            }

            if (!healed && death_knights)
            {
                fix_selected_blindness(tour, id, cures.cure_blindness, outcome);
            }
            else if (!healed && !cure(cures.cure_disease, TempleService::cure_disease,
                                      "{name} is cured of disease"))
            {
                cure(cures.cure_blindness, TempleService::cure_blindness, "{name} regains sight");
            }
        }
    };
    outcome.interrupted_after = fix_rest(tour, longest, dice);
    if (outcome.interrupted_after)
    {
        return outcome;
    }
    // One roll for each cure slot (RollCureSlots), a Heal's 4d8+3.
    for (unsigned slot = 0; slot < light; ++slot)
    {
        healing += roll_cure(dice, 1, 0);
    }
    for (unsigned slot = 0; slot < serious; ++slot)
    {
        healing += roll_cure(dice, 2, 1);
    }
    for (unsigned slot = 0; slot < critical; ++slot)
    {
        healing += roll_cure(dice, 3, 3);
    }
    for (unsigned slot = 0; slot < heals; ++slot)
    {
        healing += roll_cure(dice, 4, 3);
    }
    cure_party();
    spend_healing(*tour.campaign(), members, healing);
    // A second rest for the cures left to do, the standing members' slots
    // added to the counts (ComputeCureTime): an hour and a half for each
    // Heal on the feebleminded and each Stone to Flesh, an hour and a
    // quarter for each Raise Dead, an hour for each Neutralize Poison and
    // three quarters for each Cure Disease, Cure Blindness and Remove Curse.
    unsigned dead_members = 0, stoned = 0, poisoned = 0, feebleminded = 0, blind = 0, diseased = 0,
             cursed = 0;
    for (const auto id : members)
    {
        if (!id)
        {
            continue;
        }
        dead_members +=
            tour.campaign()->temple_service_helps(id, TempleService::raise_dead) ? 1 : 0;
        stoned += tour.campaign()->temple_service_helps(id, TempleService::stone_to_flesh) ? 1 : 0;
        cursed += fix_finds_curse(tour, id) ? 1 : 0;
        poisoned +=
            tour.campaign()->temple_service_helps(id, TempleService::neutralize_poison) ? 1 : 0;
        if (tour.campaign()->temple_service_helps(id, TempleService::cure_feeblemind))
        {
            ++feebleminded;
        }
        else
        {
            blind +=
                tour.campaign()->temple_service_helps(id, TempleService::cure_blindness) ? 1 : 0;
            diseased +=
                tour.campaign()->temple_service_helps(id, TempleService::cure_disease) ? 1 : 0;
        }
    }
    for (const auto id : members)
    {
        if (!fix_caster_stands(*tour.campaign(), id))
        {
            continue;
        }
        const auto &numbers = *tour.campaign()->member(id).character.sheet().original;
        cures.heal += slot_count(numbers.cleric_slots[5]);
        cures.stone_to_flesh += slot_count(numbers.magic_user_slots[5]);
        cures.raise_dead += slot_count(numbers.cleric_slots[4]);
        cures.neutralize_poison += slot_count(numbers.cleric_slots[3]);
        cures.remove_curse +=
            slot_count(numbers.magic_user_slots[3]) + slot_count(numbers.cleric_slots[2]);
        cures.cure_blindness += slot_count(numbers.cleric_slots[2]);
        if (!death_knights)
        {
            cures.cure_disease += slot_count(numbers.cleric_slots[2]);
        }
    }
    const unsigned curing =
        std::min(cures.heal, feebleminded) * 90 + std::min(cures.stone_to_flesh, stoned) * 90 +
        std::min(cures.raise_dead, dead_members) * 75 +
        std::min(cures.neutralize_poison, poisoned) * 60 +
        std::min(cures.cure_disease, diseased) * 45 + std::min(cures.cure_blindness, blind) * 45 +
        std::min(cures.remove_curse, cursed) * 45;
    outcome.interrupted_after = fix_rest(tour, curing, dice);
    if (!outcome.interrupted_after)
    {
        cure_party();
    }
    return outcome;
}

void VgaHost::vga_play_sound(TourHost &tour, unsigned sound)
{
    // From 80h a piece of the game's music starts, played again from its
    // start if it is the one playing (eclvm.pas, EclPlaySound; music.pas,
    // StartMusic).
    if (sound >= first_music_sound)
    {
        tour.screen().music = sound - first_music_sound;
        ++tour.screen().music_starts;
        return;
    }
    if (sound < first_sound_effect || sound > last_sound_effect)
    {
        return;
    }
    // The footstep plays as the party's step does; the driver plays the other
    // effects up to 12 (sounddrv.pas, SoundCommand), and 13 and 14 only stop
    // the music.
    if (sound == footstep_sound)
    {
        ++tour.screen().footsteps;
    }
    else if (sound <= last_played_sound_effect)
    {
        tour.screen().script_sound = sound;
        ++tour.screen().script_sounds;
    }
    tour.sound_effect_played();
}

void RolfTourSession::sound_effect_played()
{
    snapshot_.music.reset();
}

namespace
{
// Treasures' romance cells (its gameState): the NPC's number, which a script
// sets as the NPC joins (ECL 17), the two loves, the bands they were in at
// the last camp, and the two names.
constexpr EclAddress romance_npc_number{0x105}, member_love_cell{0x106}, npc_love_cell{0x107},
    npc_band_cell{0x4C}, member_band_cell{0x4D}, member_name_cell{0xE5}, npc_name_cell{0xF5};
// The picture the proposal is made over (PIC 131).
constexpr unsigned proposal_picture = 131;

std::string capitals(std::string text)
{
    std::ranges::transform(text, text.begin(),
                           [](unsigned char c)
                           {
                               return static_cast<char>(std::toupper(c));
                           });
    return text;
}

// A love's band of 25, 0 to 4 (romance.pas, RelationBand).
unsigned love_band(unsigned love)
{
    return std::min(love / 25, 4U);
}

// The scene for the member's and the NPC's bands, 0 for none (0 and 0) and
// for the proposal (4 and 4), which the caller tells apart. The original's
// table told 4 and 3 with 3 and 3's scene (112) where every other pair is
// told alike either way round (113; an obvious bug, fixed).
unsigned romance_entry(unsigned member_band, unsigned npc_band)
{
    static constexpr std::array<std::array<unsigned, 5>, 5> entries{{{0, 101, 102, 103, 104},
                                                                     {101, 105, 106, 107, 108},
                                                                     {102, 106, 109, 110, 111},
                                                                     {103, 107, 110, 112, 113},
                                                                     {104, 108, 111, 113, 0}}};
    return entries.at(member_band).at(npc_band);
}
} // namespace

std::optional<rules::Romance> VgaHost::treasures_romance(const TourHost &tour) const
{
    if (tour.game() != GoldBoxGame::treasures_of_the_savage_frontier || !tour.resources() ||
        tour.script_machine().variable(romance_npc_number) == 0)
    {
        return std::nullopt;
    }
    return rules::Romance{tour.script_machine().string(member_name_cell),
                          tour.script_machine().string(npc_name_cell),
                          static_cast<int>(tour.script_machine().variable(member_love_cell) & 0xFF),
                          static_cast<int>(tour.script_machine().variable(npc_love_cell) & 0xFF)};
}

bool VgaHost::tell_romance(TourHost &tour)
{
    const auto romance = treasures_romance(tour);
    if (!romance || !tour.campaign())
    {
        return false;
    }
    // The members of the pair's names, the last of each (TagRelationshipPair).
    MemberId member{}, npc{};
    for (const auto id : tour.campaign()->state().slots)
    {
        if (!id)
        {
            continue;
        }
        const auto name = capitals(tour.campaign()->member(id).character.sheet().name);
        if (name == capitals(romance->npc))
        {
            npc = id;
        }
        if (name == capitals(romance->member))
        {
            member = id;
        }
    }
    const auto standing = [&tour](MemberId id)
    {
        const auto &vitals = tour.campaign()->member(id).vitals;
        return !vitals.dead && vitals.hit_points > 0;
    };
    if (!member || !npc || !standing(member) || !standing(npc))
    {
        return false;
    }
    const auto member_band = love_band(static_cast<unsigned>(romance->member_love));
    const auto npc_band = love_band(static_cast<unsigned>(romance->npc_love));
    if (member_band == tour.script_machine().variable(member_band_cell) &&
        npc_band == tour.script_machine().variable(npc_band_cell))
    {
        return false;
    }
    tour.script_machine().bind_variable(member_band_cell, static_cast<std::uint16_t>(member_band));
    tour.script_machine().bind_variable(npc_band_cell, static_cast<std::uint16_t>(npc_band));
    using Kind = RomanceStep::Kind;
    RomanceScene scene{{}, member, npc};
    constexpr unsigned top = 4, confession = 104, proposal = 114;
    if (member_band == top && npc_band == top)
    {
        scene.steps.push_back({Kind::proposal, proposal});
    }
    else if (const auto entry = romance_entry(member_band, npc_band))
    {
        scene.steps.push_back({Kind::text, entry});
        // One who loves completely and is not loved leaves the party.
        if (entry == confession)
        {
            scene.steps.push_back({Kind::npc_leaves, 0});
        }
    }
    if (scene.steps.empty())
    {
        return false;
    }
    romance_scene_ = std::move(scene);
    show_romance_step(tour);
    return true;
}

void VgaHost::show_romance_step(TourHost &tour)
{
    using Kind = RomanceStep::Kind;
    auto &scene = *romance_scene_;
    while (!scene.steps.empty())
    {
        const auto step = scene.steps.front();
        if (step.kind == Kind::npc_leaves)
        {
            scene.steps.erase(scene.steps.begin());
            tour.campaign()->remove(scene.npc);
            continue;
        }
        if (step.kind == Kind::refused)
        {
            scene.steps.erase(scene.steps.begin());
            tour.campaign()->keep_lasting_change(scene.member, original::romance_refused());
            continue;
        }
        tour.screen().host_dialogue.clear();
        tour.screen().host_choices.clear();
        tour.screen().dialogue = romance_text(tour, step.entry);
        if (step.kind == Kind::proposal)
        {
            // The pair stands before the party over its picture.
            if (const auto *frames = tour.pic_frames(proposal_picture); frames && !frames->empty())
            {
                tour.shown_picture() = frames->front().image;
                tour.shown_animation() = proposal_picture;
                ++tour.screen().picture_revision;
            }
            tour.screen().choices = {"Accept them", "Refuse them"};
            tour.screen().host_choices = {{"Accept them", {}}, {"Refuse them", {}}};
        }
        else
        {
            tour.screen().choices = {"Continue"};
        }
        tour.screen().phase = TourPhase::awaiting_continue;
        tour.screen().continue_ticket = tour.new_ticket();
        ++tour.screen().revision;
        return;
    }
    // The scene is over: the camp goes on.
    romance_scene_.reset();
    if (tour.shown_animation() == proposal_picture)
    {
        tour.shown_picture().reset();
        tour.shown_animation().reset();
        ++tour.screen().picture_revision;
    }
    tour.screen().dialogue.clear();
    tour.screen().choices.clear();
    tour.screen().host_choices.clear();
    tour.screen().continue_ticket = 0;
    tour.screen().phase = TourPhase::running;
    tour.romance_told();
    ++tour.screen().revision;
}

bool VgaHost::choose_in_romance(TourHost &tour, std::size_t choice)
{
    using Kind = RomanceStep::Kind;
    auto &steps = romance_scene_->steps;
    const auto step = steps.front();
    steps.erase(steps.begin());
    if (step.kind == Kind::proposal)
    {
        constexpr unsigned accepted = 115, parting = 116, anger = 117;
        // Accepted, the couple embraces the party; refused, the NPC leaves
        // and the member never forgives the party, losing 6 Charisma.
        const std::vector<RomanceStep> follows =
            choice == 0 ? std::vector<RomanceStep>{{Kind::text, accepted}}
                        : std::vector<RomanceStep>{{Kind::text, parting},
                                                   {Kind::npc_leaves, 0},
                                                   {Kind::text, anger},
                                                   {Kind::refused, 0}};
        steps.insert(steps.begin(), follows.begin(), follows.end());
    }
    show_romance_step(tour);
    return true;
}

std::string VgaHost::romance_text(TourHost &tour, unsigned entry)
{
    const auto found = tour.town_resources().luck_texts.find(entry);
    if (found == tour.town_resources().luck_texts.end())
    {
        throw EclError("No romance scene " + std::to_string(entry));
    }
    const auto romance = *treasures_romance(tour);
    const auto &scene = *romance_scene_;
    const auto member_name = capitals(romance.member), npc_name = capitals(romance.npc);
    // The one who loves more, and the other (romance.pas, StrongerName).
    const bool member_stronger = romance.member_love > romance.npc_love;
    const auto &slots = tour.campaign()->state().slots;
    const auto in_party = [&slots](MemberId id)
    {
        return id && std::ranges::find(slots, id) != slots.end();
    };
    const auto pronoun = [&](MemberId id)
    {
        const auto gender = in_party(id)
                                ? original::gender_from_id(
                                      tour.campaign()->member(id).character.creation_data().gender)
                                : original::Gender::male;
        return std::string(original::possessive_pronoun(gender));
    };
    // A third member: the first standing one neither of the pair nor named
    // last time; else the one named last, if it stands; else the leader
    // (romance.pas, OtherPartyName).
    const auto bystander = [&]() -> std::string
    {
        const auto stands = [&](MemberId id)
        {
            return in_party(id) && !tour.campaign()->member(id).vitals.dead &&
                   tour.campaign()->member(id).vitals.hit_points > 0;
        };
        for (const auto id : slots)
        {
            if (stands(id) && id != scene.member && id != scene.npc && id != romance_bystander_)
            {
                romance_bystander_ = id;
                return capitals(tour.campaign()->member(id).character.sheet().name);
            }
        }
        if (stands(romance_bystander_) && romance_bystander_ != scene.member)
        {
            return capitals(tour.campaign()->member(romance_bystander_).character.sheet().name);
        }
        const auto leader = std::ranges::find_if(slots,
                                                 [](MemberId id)
                                                 {
                                                     return id != MemberId{};
                                                 });
        return leader == slots.end()
                   ? std::string()
                   : capitals(tour.campaign()->member(*leader).character.sheet().name);
    };
    std::string text;
    for (const char code : found->second)
    {
        switch (code)
        {
        case 2:
            text += member_stronger ? member_name : npc_name;
            break;
        case 3:
            text += member_stronger ? npc_name : member_name;
            break;
        case 4:
            text += npc_name;
            break;
        case 5:
            text += member_name;
            break;
        case 6:
            text += bystander();
            break;
        case 7:
            text += pronoun(member_stronger ? scene.member : scene.npc);
            break;
        case 8:
            text += pronoun(member_stronger ? scene.npc : scene.member);
            break;
        case 12:
            // The original waits for a key and clears its window.
            text += "\n\n";
            break;
        case 13:
            text += ' ';
            break;
        case 10:
        case 26:
            break;
        default:
            text += static_cast<char>(std::toupper(static_cast<unsigned char>(code)));
        }
    }
    // Its lines run on as the window wraps them, a page's spaces at its ends
    // and between words single.
    std::string tidy;
    for (const char c : text)
    {
        if (c == ' ' && (tidy.empty() || tidy.back() == ' ' || tidy.back() == '\n'))
        {
            continue;
        }
        if (c == '\n' && !tidy.empty() && tidy.back() == ' ')
        {
            tidy.pop_back();
        }
        tidy += c;
    }
    while (!tidy.empty() && (tidy.back() == ' ' || tidy.back() == '\n'))
    {
        tidy.pop_back();
    }
    return tidy;
}

} // namespace opengold::por
