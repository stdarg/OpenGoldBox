// DOS sequel transfer. The four AD&D record layouts come from installed saves and
// removed characters. Countdown's records are made by its character creator.
#include "installed_games.h"
#include "test_support.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_rules.h"
#include "opengold/campaign_save.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "opengold/original_saved_characters.h"
#include "opengold/winner_bank.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>

namespace
{
using namespace opengold;
using test::check;
namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;
using Folder = std::map<std::string, Bytes>;

struct Link
{
    GoldBoxGame earlier, sequel;
    std::string_view removed, member, items, effects;
    std::size_t count_offset, npc_offset;
};

using enum GoldBoxGame;
constexpr std::array links{
    Link{curse_of_the_azure_bonds, secret_of_the_silver_blades, "GUY", "SAV", "SWG", "FX", 0, 247},
    Link{secret_of_the_silver_blades, pools_of_darkness, "WHO", "SAV", "STF", "SFX", 0x1414, 255},
    Link{gateway_to_the_savage_frontier, treasures_of_the_savage_frontier, "GUY", "SAV", "SWG",
         "FX", 0x3214, 247},
    Link{champions_of_krynn, death_knights_of_krynn, "WHO", "SAV", "STF", "SFX", 0x1414, 231},
    Link{death_knights_of_krynn, dark_queen_of_krynn, "PC", "GAM", "JNK", "EFF", 0xA18, 62},
    Link{countdown_to_doomsday, matrix_cubed, "WHO", "SAV", "STF", "SFX", 0xA0C, 231}};

Bytes read(const fs::path &path)
{
    std::ifstream in(path, std::ios::binary);
    check(in.good(), "Read fixture " + path.string());
    return {std::istreambuf_iterator<char>(in), {}};
}

void write(const fs::path &path, std::span<const std::uint8_t> bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    check(out.good(), "Write fixture " + path.string());
}

Folder snapshot(const fs::path &folder)
{
    Folder result;
    for (const auto &entry : fs::directory_iterator(folder))
    {
        result.emplace(entry.path().filename().string(), read(entry.path()));
    }
    return result;
}

std::string file(std::string_view stem, std::string_view extension)
{
    return std::string(stem) + "." + std::string(extension);
}

struct Character
{
    Bytes record;
    Folder sidecars;
    std::string name;
};

Character character(const fs::path &installation, const Link &link, bool second)
{
    if (link.earlier == countdown_to_doomsday)
    {
        RandomState random{static_cast<unsigned>(second ? 419 : 201)};
        auto c = original::new_buck_rogers_character(original::Race::terran, original::Gender::male,
                                                     original::Profession::rocket_jock,
                                                     link.earlier, random);
        c.name = second ? "Kane" : "Erin";
        c.credits = second ? 837 : 1994;
        const auto stock = load_buck_rogers_stock(installation, link.earlier);
        const auto item = std::ranges::find_if(stock.templates,
                                               [](const auto &i)
                                               {
                                                   return i.type != buck_rogers::Item::no_type;
                                               });
        check(item != stock.templates.end(), "Countdown has an item for the saved pack");
        auto hidden = *item;
        hidden.plus = 7;
        Folder sidecars{{"SFX", {23, 4, 0, 151, 0, 9, 8, 7, 6}},
                        {"HID", buck_rogers::encode_items(std::span{&hidden, 1})}};
        if (!second)
        {
            sidecars.emplace("STF", buck_rogers::encode_items(std::span{&*item, 1}));
        }
        return {buck_rogers::encode_creature(c), std::move(sidecars), c.name};
    }
    const auto stock = original_save_folder(installation);
    const bool gateway = link.earlier == gateway_to_the_savage_frontier;
    const auto stem =
        gateway ? (second ? "FE_THOS" : "ERSWELL") : (second ? "CHRDATA2" : "CHRDATA1");
    auto bytes = read(stock / file(stem, gateway ? link.removed : link.member));
    auto native = por::decode_character(bytes, link.earlier);
    check(native && native->npc_flag < 128, "The installed fixture is a PC");
    Folder sidecars;
    for (const auto extension : {link.items, link.effects, std::string_view("WIZ")})
    {
        const auto path = stock / file(stem, extension);
        if (fs::is_regular_file(path))
        {
            sidecars.emplace(extension, read(path));
        }
    }
    // Give the local sample an unambiguous mixed-case identity; keep its stats and gear.
    const std::string name = second ? "Veteran Two" : "Veteran One";
    bytes[0] = static_cast<std::uint8_t>(name.size());
    std::ranges::copy(name, bytes.begin() + 1);
    return {std::move(bytes), std::move(sidecars), name};
}

void put_character(const fs::path &folder, std::string_view stem, std::string_view extension,
                   const Character &c)
{
    write(folder / file(stem, extension), c.record);
    for (const auto &[ext, data] : c.sidecars)
    {
        write(folder / file(stem, ext), data);
    }
}

CampaignParty make_party(const fs::path &folder, GoldBoxGame game)
{
    return CampaignParty(original::rules_module(load_original_content(folder, game)),
                         original::character_rules(original::default_aging, game));
}

// Numbered Death Knights rows stop at the first hole. Other party headers name each row.
fs::path put_party(const fs::path &folder, const Link &link, const Character &first,
                   const Character &second)
{
    const bool dkk = link.earlier == death_knights_of_krynn;
    Bytes header(link.count_offset + 1 + 8 * 41);
    header[link.count_offset] = dkk ? 5 : 4;
    if (link.earlier == champions_of_krynn)
    {
        header[0x267] = 7;
        header[0x268] = 1;
    }
    std::array<std::string, 4> stems{"SECOND", "MISSING", "FIRST", "ALLY"};
    for (std::size_t i = 0; i < stems.size(); ++i)
    {
        const auto at = link.count_offset + 1 + i * 41;
        header[at] = static_cast<std::uint8_t>(stems[i].size());
        std::ranges::copy(stems[i], header.begin() + static_cast<std::ptrdiff_t>(at + 1));
    }
    put_character(folder, dkk ? "CHRDATA1" : "SECOND", link.member, second);
    put_character(folder, dkk ? "CHRDATA2" : "FIRST", link.member, first);
    auto ally = first;
    ally.record[link.npc_offset] = 128 + 75;
    if (link.earlier == countdown_to_doomsday)
    {
        ally.record[0] = 4;
        std::ranges::copy(std::string_view("Ally"), ally.record.begin() + 1);
    }
    put_character(folder, dkk ? "CHRDATA3" : "ALLY", link.member, ally);
    if (dkk)
    {
        put_character(folder, "CHRDATA5", link.member, first);
    }
    const auto path = folder / (dkk ? "savgama.pty" : "savgama.dat");
    write(path, header);
    return path;
}

void verify(const fs::path &root, const fs::path &source, const fs::path &destination,
            const Link &link)
{
    const auto folder = root / game_folder(link.earlier) / "SAVE";
    fs::create_directories(folder);
    // The installed DOS games that ship whole saves also exercise the untouched format.
    if (link.count_offset)
    {
        for (const auto &saved : original_party_files(original_save_folder(source), link.earlier))
        {
            const auto genuine = read_original_party(saved, source, link.earlier);
            check(genuine.members.size() <= 8, "The intact installed party fits the native roster");
        }
    }
    auto first = character(source, link, false);
    auto second = character(source, link, true);
    put_character(folder, "veteran", link.removed, first);
    auto excluded = first;
    excluded.record[link.earlier == countdown_to_doomsday ? 0xC2 : link.npc_offset] = 128;
    put_character(folder, "EXCLUDED", link.removed, excluded);
    // Stray files of another layout must not enter the removed-character list.
    write(folder / file("UNRELATED", link.removed), Bytes{1, 2});
    if (link.earlier == curse_of_the_azure_bonds)
    {
        write(folder / "veteran.FX", Bytes{255});
        write(folder / "veteran.SWG", Bytes{255});
    }
    const auto party_file = link.count_offset ? put_party(folder, link, first, second) : fs::path{};
    const auto before = snapshot(folder);
    const auto removed = read_removed_characters(folder, source, link.earlier);
    check(removed.size() == 1 && removed[0].record_file.stem() == "veteran",
          "Only the eligible removed record appears");
    auto from = make_party(source, link.earlier);
    auto to = make_party(destination, link.sequel);
    const auto source_id = add_original_saved_character(from, removed[0]);
    const auto &member = from.member(source_id);
    check(member.character.sheet().name == first.name,
          "The removed source character retains its name");
    if (link.earlier != countdown_to_doomsday)
    {
        const auto &raw = removed[0].creature.stored;
        check(raw.experience == member.experience &&
                  std::ranges::equal(raw.wealth, from.state().wealth),
              "The removed character supplies its recorded XP and individual wealth");
    }
    SequelArrival arrival{.earlier = link.earlier,
                          .sequel_folder = destination,
                          .source_wealth = from.state().wealth,
                          .player_characters = 1};
    if (link.earlier == champions_of_krynn)
    {
        to.bank_steel(314);
    }
    const auto added = bring_into_sequel(to, member, arrival);
    if (link.earlier == champions_of_krynn)
    {
        check(to.state().banked_steel == 314,
              "A removed individual cannot overwrite the assembled party's vault");
    }
    check(to.member(added).character.sheet().name == first.name,
          "The removed character arrives in its sequel");
    if (link.earlier == curse_of_the_azure_bonds)
    {
        check(to.state().wealth == Purse{} &&
                  to.member(added).character.inventory().items().empty(),
              "Secret leaves Curse gear, effects and money in the earlier game");
    }
    else
    {
        check(original_party_files(folder, link.earlier) == std::vector{party_file},
              "Only the actual DOS slot appears");
        const auto group = read_original_party(party_file, source, link.earlier);
        const auto buck = link.earlier == countdown_to_doomsday;
        check(group.members.size() == (buck ? 3 : 2),
              "The native loader skips the correct roster entries");
        auto party = make_party(destination, link.sequel);
        const std::array names{second.name, first.name, std::string("Ally")};
        for (std::size_t i = 0; i < group.members.size(); ++i)
        {
            auto individual = make_party(source, link.earlier);
            const auto id = add_original_saved_character(individual, group.members[i]);
            if (!buck)
            {
                const auto &native = group.members[i].creature.stored;
                check(std::ranges::equal(individual.state().wealth, native.wealth),
                      "Each party member supplies its own DOS purse");
            }
            arrival.source_wealth = individual.state().wealth;
            arrival.champions_bank_lots = group.champions_bank_lots;
            const auto joined = bring_into_sequel(party, individual.member(id), arrival);
            check(party.member(joined).character.sheet().name == names[i],
                  "DOS order and identity survive conversion");
            if (link.earlier == death_knights_of_krynn)
            {
                check(group.members[i].creature.stored.raw_spell_block.size() == 220,
                      "Dark Queen receives Death Knights' separate spell bank");
            }
            if (buck)
            {
                const auto r = original::decode_ground_record(party.game_record(joined));
                const auto source_record =
                    buck_rogers::decode_creature(i == 0 ? second.record : first.record);
                check(source_record && r && r->creature.skills == source_record->skills,
                      "Every skill keeps its native value through the Matrix conversion");
                check(r && r->creature.credits == (i == 0 ? 837U : 1994U) &&
                          r->effects == std::vector<original::GroundEffect>{{23, 4, 151, 0}},
                      "Matrix preserves native credits and effect fields");
                check(i == 0 ? (r->items.empty() && r->alternate_items.size() == 1 &&
                                r->alternate_items[0].plus == 7)
                             : (r->items.size() == 1 && r->alternate_items.empty()),
                      "Matrix loads HID only when STF is absent");
                check((party.state().slots[6] == joined) == (i == 2),
                      "The Countdown companion keeps its NPC slot");
            }
        }
        if (link.earlier == champions_of_krynn)
        {
            check(party.state().banked_steel == 26300,
                  "Death Knights transfers the two-byte Champions bank once");
        }
        const auto encoded = encode_campaign(party, nullptr, "DOS import fixture", link.sequel);
        auto restored = make_party(destination, link.sequel);
        const auto loaded = decode_campaign(encoded, *restored.character_rules(),
                                            restored.rule_module(), "DOS import fixture", nullptr);
        restored.restore(loaded.party);
        check(encode_campaign(restored, nullptr, "DOS import fixture", link.sequel) == encoded,
              "The destination saves and restores the converted records byte for byte");
    }
    check(snapshot(folder) == before, "The original DOS saves and sidecars are never modified");
    // A malformed listed member rejects the whole operation, including when an earlier row was
    // valid.
    if (!party_file.empty())
    {
        const auto bad =
            folder /
            file(link.earlier == death_knights_of_krynn ? "CHRDATA2" : "FIRST", link.member);
        write(bad, Bytes{7});
        test::rejects_mentioning(
            [&]
            {
                (void)read_original_party(party_file, source, link.earlier);
            },
            "Invalid DOS party member");
        write(bad, before.at(bad.filename().string()));
        auto invalid = before.at(party_file.filename().string());
        invalid[link.count_offset] = 9;
        write(party_file, invalid);
        test::rejects_mentioning(
            [&]
            {
                (void)read_original_party(party_file, source, link.earlier);
            },
            "header");
        write(party_file, before.at(party_file.filename().string()));
    }
    if (!party_file.empty())
    {
        // Slot B combines a legitimate first member with a wrong-title second member.
        // Use a complete Pool record when available; otherwise use the same invalid length.
        auto mixed = before.at(party_file.filename().string());
        mixed[link.count_offset] = 2;
        const bool dkk = link.earlier == death_knights_of_krynn;
        if (dkk)
        {
            put_character(folder, "CHRDATB1", link.member, second);
        }
        else
        {
            const auto row = link.count_offset + 1 + 41;
            mixed[row] = 5;
            std::ranges::copy(std::string_view("OTHER"),
                              mixed.begin() + static_cast<std::ptrdiff_t>(row + 1));
        }
        const auto pool =
            original_save_folder(test::installed_game_folder(pool_of_radiance)) / "CHRDATA1.SAV";
        write(folder / file(dkk ? "CHRDATB2" : "OTHER", link.member),
              fs::is_regular_file(pool) ? read(pool) : Bytes(285));
        const auto invalid = folder / (dkk ? "SAVGAMB.PTY" : "SAVGAMB.DAT");
        write(invalid, mixed);
        test::rejects_mentioning(
            [&]
            {
                (void)read_original_party(invalid, source, link.earlier);
            },
            "Invalid DOS party member");
    }
    if (link.earlier == death_knights_of_krynn && fs::exists(folder / "veteran.WIZ"))
    {
        fs::remove(folder / "veteran.WIZ");
        const auto optional = read_removed_characters(folder, source, link.earlier);
        check(optional.size() == 1 && optional[0].creature.stored.raw_spell_block.empty(),
              "Death Knights characters with no separate spell bank still import");
        write(folder / "veteran.WIZ", first.sidecars.at("WIZ"));
    }
    // Binary: a Windows line ending would stay on each name the Godot check reads.
    std::ofstream names(root / game_folder(link.earlier) / "names.txt", std::ios::binary);
    names << first.name << '\n' << second.name << '\n';
    if (link.earlier == countdown_to_doomsday)
    {
        names << "Ally\n";
    }
    std::cout << "Verified DOS transfer: " << game_folder(link.earlier) << " -> "
              << game_folder(link.sequel) << '\n';
}

struct TemporaryDirectory
{
    fs::path path;

    TemporaryDirectory()
    {
        const auto prefix =
            fs::temp_directory_path() /
            ("opengold-dos-transfer-" +
             std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        // Parallel processes can read the same clock tick. Claim a directory
        // atomically and retry with another name if it already exists.
        for (unsigned suffix = 0;; ++suffix)
        {
            path = prefix;
            path += "-" + std::to_string(suffix);
            if (fs::create_directory(path))
            {
                break;
            }
        }
    }

    ~TemporaryDirectory()
    {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

} // namespace

int main(int argc, char **argv)
{
    try
    {
        std::optional<TemporaryDirectory> temporary;
        const auto root = argc >= 2 ? fs::path(argv[1]) : temporary.emplace().path;
        for (const auto &link : links)
        {
            if (argc == 3 && game_folder(link.earlier) != argv[2])
            {
                continue;
            }
            const auto source = test::installed_game_folder(link.earlier);
            const auto destination = test::installed_game_folder(link.sequel);
            if (source.empty() || destination.empty())
            {
                std::cout << "Skipped: " << game_folder(link.earlier)
                          << " or its sequel is unavailable\n";
                continue;
            }
            const bool gateway = link.earlier == gateway_to_the_savage_frontier;
            if (link.earlier != countdown_to_doomsday &&
                !fs::is_regular_file(
                    original_save_folder(source) /
                    file(gateway ? "ERSWELL" : "CHRDATA1", gateway ? link.removed : link.member)))
            {
                std::cout << "Skipped: " << game_folder(link.earlier)
                          << " sample DOS characters are unavailable\n";
                continue;
            }
            verify(root, source, destination, link);
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
