#include "opengold/original_content.h"
#include "opengold/authored_items.h"

#include "area_loading.h"
#include "dark_queen_campaign.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_combat.h"
#include "opengold/buck_rogers_rules.h"
#include "opengold/creature_catalog.h"
#include "opengold/formats.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/original_game.h"
#include "opengold/por_sound.h"
#include "opengold/random_treasure.h"
#include "opengold/ua_design.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <vector>

namespace opengold
{
namespace
{
// The game's item types (ITEMS): The Dark Queen keeps them in its library.
std::vector<por::ItemTemplate> read_item_types(const std::filesystem::path &folder,
                                               GoldBoxGame game)
{
    std::vector<std::uint8_t> bytes;
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        bytes = ua::DesignFiles(folder, folder)
                    .file_bytes(item_types_file(game))
                    .value_or(std::vector<std::uint8_t>{});
    }
    else
    {
        std::ifstream items(folder / item_types_file(game), std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(items), {});
    }
    auto types = por::decode_item_templates(bytes, game);
    if (!types)
    {
        throw std::runtime_error("The game's ITEMS file cannot be read");
    }
    return std::move(*types);
}

// Where an item of the type goes when readied, of the places the Class page
// names: its ITEMS row's place from the hand to the ring (combatant.cpp's
// slots), or the game's scrolls (original_scroll_type).
std::optional<original::ItemPlace> kind_place(GoldBoxGame game, unsigned type,
                                              const por::ItemTemplate &base)
{
    using original::ItemPlace;
    if (original::original_scroll_type(game, type, base.worn_location))
    {
        return ItemPlace::scroll;
    }
    static constexpr std::array places{ItemPlace::weapon,    ItemPlace::shield, ItemPlace::body_armor,
                                ItemPlace::gauntlets, ItemPlace::helm,   ItemPlace::girdle,
                                ItemPlace::robe,      ItemPlace::cloak,  ItemPlace::boots,
                                ItemPlace::ring};
    if (base.worn_location >= places.size())
    {
        return std::nullopt;
    }
    return places[base.worn_location];
}

// The name the game shows the item by: before it is identified, its name
// without the words it hides (charhlp.pas, PrintItemString); nothing when
// neither the item nor the game's words name it.
std::string shown_name(const por::Equipment &item, std::span<const std::string> words,
                       bool identified)
{
    const auto &named = identified ? item.decoded_name : item.unidentified_name;
    if (!named.empty())
    {
        return named;
    }
    if (words.empty())
    {
        return {};
    }
    return por::item_name(item.stored, words,
                          identified ? std::uint8_t{0} : item.stored.hidden_name_words);
}

// The name most of the shown items of the type go by, of the mundane ones
// alone when `mundane`; nothing when none is of the type.
std::string most_common_name(std::span<const por::Equipment> shown, unsigned type,
                             std::span<const std::string> words, bool identified, bool mundane)
{
    std::map<std::string, int> counts;
    std::vector<std::string> order;
    for (const auto &item : shown)
    {
        if (item.stored.type != type || (mundane && por::is_magic(item.stored)))
        {
            continue;
        }
        auto name = shown_name(item, words, identified);
        if (!name.empty() && counts[name]++ == 0)
        {
            order.push_back(std::move(name));
        }
    }
    std::string most;
    for (const auto &name : order)
    {
        if (most.empty() || counts[name] > counts[most])
        {
            most = name;
        }
    }
    return most;
}

// The items a game's fixed lists hand out (ITEM1.DAX and on: shop stock and
// script treasure), in the games that keep such lists rather than item
// definitions.
std::vector<por::Equipment> listed_items(const std::filesystem::path &folder,
                                         const por::detail::ItemNaming &naming, GoldBoxGame game)
{
    const por::detail::AreaFiles files(folder, naming.templates, naming.words, game);
    std::vector<por::Equipment> listed;
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        auto name = entry.path().filename().string();
        std::ranges::transform(name, name.begin(),
                               [](unsigned char letter)
                               {
                                   return static_cast<char>(std::toupper(letter));
                               });
        if (!name.starts_with("ITEM") || !name.ends_with(".DAX"))
        {
            continue;
        }
        for (auto &[record, list] : files.item_lists(entry.path().filename().string()))
        {
            std::ranges::move(list, std::back_inserter(listed));
        }
    }
    return listed;
}

// The items the game's monsters carry, which a fight the party wins hands
// out (postcbt.pas).
std::vector<por::Equipment> monster_items(const std::filesystem::path &folder, GoldBoxGame game)
{
    const auto catalog = por::CreatureCatalog::load(folder, game);
    std::vector<por::Equipment> carried;
    for (const auto &[id, creature] : catalog.all())
    {
        std::ranges::copy(creature.equipment, std::back_inserter(carried));
    }
    return carried;
}
} // namespace


original::Content load_original_content(const std::filesystem::path &folder, GoldBoxGame game)
{
    original::Content content;
    content.game = game;
    // A Buck Rogers creature fights as its own record, which each fight brings
    // with it (buck_rogers_combat.h): the game has no bestiary of AD&D numbers.
    // Its items are named by the game's item words.
    if (is_buck_rogers(game))
    {
        auto stock = load_buck_rogers_stock(folder, game);
        content.buck_rogers_item_words = std::move(stock.item_words);
        content.buck_rogers_item_types = std::move(stock.types);
        return content;
    }
    const auto catalog = por::CreatureCatalog::load(folder, game);
    for (const auto &[id, creature] : catalog.all())
    {
        original::MonsterGear gear{.record = creature.stored};
        for (const auto &item : creature.equipment)
        {
            gear.carried.push_back({item.stored, item.base});
            gear.item_names.push_back(item.label());
        }
        std::vector<por::EffectRecord> effects;
        for (const auto &effect : creature.effects)
        {
            effects.push_back(effect.stored);
        }
        content.bestiary.emplace(
            id.key(), original::combatant_from_record(creature.stored, gear.carried, effects));
        content.gear.emplace(id.key(), std::move(gear));
    }
    content.item_types = read_item_types(folder, game);
    return content;
}

std::map<unsigned, por::Equipment> load_item_definitions(const std::filesystem::path &folder,
                                                         GoldBoxGame game)
{
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        return por::load_dark_queen_campaign(folder).resources()->item_definitions;
    }
    auto naming = por::detail::read_item_naming(folder, game);
    const auto &types = naming.templates;
    if (game == GoldBoxGame::champions_of_krynn)
    {
        // The knight's three creation items are constructed by CharGen, not ITEM0.
        std::map<unsigned, por::Equipment> definitions;
        static constexpr std::array<unsigned, 3> kinds{36, 18, 37};
        static constexpr std::array<unsigned, 3> weights{450, 50, 60};
        for (std::size_t at = 0; at < kinds.size(); ++at)
        {
            std::array<std::uint8_t, 63> raw{};
            raw[46] = static_cast<std::uint8_t>(kinds[at]);
            raw[49] = raw[46];
            if (at == 0)
            {
                raw[48] = 47;
            }
            raw[55] = static_cast<std::uint8_t>(weights[at] & 255);
            raw[56] = static_cast<std::uint8_t>(weights[at] >> 8);
            por::Equipment item;
            item.stored = por::decode_items(raw, game)->front();
            item.base = types.at(kinds[at]);
            item.bonuses = por::equipment_bonuses(item.stored, item.base);
            item.decoded_name = por::item_name(item.stored, naming.words);
            item.unidentified_name = item.decoded_name;
            definitions.emplace(kinds[at], std::move(item));
        }
        return definitions;
    }
    const por::detail::AreaFiles files(folder, std::move(naming.templates), std::move(naming.words),
                                       game);
    constexpr auto definitions = "ITEM0.DAX";
    return files.item_definitions(definitions, files.archive(definitions).records.at(0).id);
}

std::vector<original::ItemKind> item_kinds(std::span<const por::ItemTemplate> types,
                                           std::span<const por::Equipment> shown,
                                           std::span<const std::string> words, GoldBoxGame game)
{
    const auto &treasure_types = por::random_treasure_types(game);
    std::vector<original::ItemKind> kinds;
    for (unsigned type = 1; type < types.size(); ++type)
    {
        const auto &base = types[type];
        const auto place = kind_place(game, type, base);
        if (!place || base.class_restrictions == 0)
        {
            continue;
        }
        // A plain item of the kind as the game hands one out, or as its
        // random treasure names one, or else its magic items before they are
        // identified.
        auto name = most_common_name(shown, type, words, false, true);
        if (name.empty() && treasure_types.contains(type) && !words.empty())
        {
            const auto item = por::plain_treasure_item(game, type);
            name = por::item_name(item, words, item.hidden_name_words);
        }
        if (name.empty())
        {
            name = most_common_name(shown, type, words, false, false);
        }
        auto known_name = most_common_name(shown, type, words, true, false);
        if (known_name.empty())
        {
            known_name = name;
        }
        // The Class page names a scroll by the spells it holds; a kind the
        // game never hands out is left out.
        if (name.empty() && *place != original::ItemPlace::scroll)
        {
            continue;
        }
        kinds.push_back({std::move(name), std::move(known_name), static_cast<std::uint8_t>(type),
                         base, *place});
    }
    return kinds;
}

std::vector<original::ItemKind> load_item_kinds(const std::filesystem::path &folder,
                                                GoldBoxGame game)
{
    // Champions keeps no list of its items' definitions, but its creation
    // makes its knights' three (load_item_definitions).
    const bool keeps_definitions = game == GoldBoxGame::pools_of_darkness ||
                                   game == GoldBoxGame::treasures_of_the_savage_frontier ||
                                   game == GoldBoxGame::death_knights_of_krynn ||
                                   game == GoldBoxGame::dark_queen_of_krynn;
    std::vector<por::Equipment> shown;
    if (keeps_definitions || game == GoldBoxGame::champions_of_krynn)
    {
        for (auto &[number, item] : load_item_definitions(folder, game))
        {
            shown.push_back(std::move(item));
        }
    }
    std::ranges::move(monster_items(folder, game), std::back_inserter(shown));
    // The Dark Queen names every item among its definitions and its
    // monsters' gear; its words are in its library, which they have read.
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        return item_kinds(read_item_types(folder, game), shown, {}, game);
    }
    const auto naming = por::detail::read_item_naming(folder, game);
    if (!keeps_definitions)
    {
        std::ranges::move(listed_items(folder, naming, game), std::back_inserter(shown));
    }
    return item_kinds(naming.templates, shown, naming.words, game);
}

std::optional<por::Equipment>
starting_equipment_item(const original::StartingItem &wanted,
                        const std::map<unsigned, por::Equipment> &definitions, GoldBoxGame game)
{
    const auto found = definitions.find(wanted.definition);
    if (found == definitions.end())
    {
        return std::nullopt;
    }
    auto item = found->second;
    // The character knows its equipment: no name word stays hidden.
    constexpr std::uint8_t hidden_words = 0x07;
    item.stored.hidden_name_words &= static_cast<std::uint8_t>(~hidden_words);
    if (wanted.count)
    {
        item.stored.stack_size = static_cast<std::uint8_t>(*wanted.count);
    }
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        item.stored.raw[53] = item.stored.hidden_name_words;
        item.stored.raw[57] = item.stored.stack_size;
    }
    return item;
}

void outfit_original_character(CampaignParty &party, MemberId id,
                               const std::map<unsigned, por::Equipment> &definitions)
{
    const auto &sheet = party.member(id).character.sheet();
    if (!sheet.original)
    {
        return;
    }
    const auto game = original::game_of(sheet.identity);
    const auto starting = original::starting_items(sheet);
    for (const auto &wanted : starting)
    {
        const auto item = starting_equipment_item(wanted, definitions, game);
        if (!item || original_item::excludes_ammunition(
                         game, item->stored, party.rule_module().plays_original_records()))
        {
            continue;
        }
        party.take_item(id, *item);
        if (!wanted.readied)
        {
            continue;
        }
        const auto taken = party.member(id).character.inventory().items().back().id;
        try
        {
            (void)party.equip(id, taken);
        }
        catch (const std::runtime_error &)
        {
            // The rules refuse it to the character's class, or its hands are
            // full: it stays in the pack.
        }
    }
}

BuckRogersStock load_buck_rogers_stock(const std::filesystem::path &folder, GoldBoxGame game)
{
    const auto read = [&](std::string_view name)
    {
        return por::detail::read_archive(por::detail::resolve_archive(folder, name));
    };
    const auto archive = decode_dax_archive(read("ITEM0.DAX"));
    const auto first = archive ? std::ranges::find(archive.records, std::uint8_t{1}, &DaxRecord::id)
                               : archive.records.end();
    auto templates = first == archive.records.end()
                         ? std::nullopt
                         : buck_rogers::decode_item_templates(first->bytes);
    auto types = buck_rogers::decode_item_types(read("ITEMS"));
    auto words =
        por::decode_item_words(por::unpack_sound_executable(read(item_words_program(game))), game);
    if (!templates || !types || !words)
    {
        throw std::runtime_error("The game's ITEM0.DAX, ITEMS or item words cannot be read");
    }
    return {std::move(*templates), std::move(*types), std::move(*words)};
}

std::string buck_rogers_item_name(const buck_rogers::Item &item, std::span<const std::string> words)
{
    return original::item_name(item, words);
}

void outfit_buck_rogers_character(CampaignParty &party, MemberId id, const BuckRogersStock &stock)
{
    auto record = original::buck_rogers_record_of(party.game_record(id));
    if (!record)
    {
        return;
    }
    record->items = original::buck_rogers_starting_items(stock.templates);
    record->types = stock.types;
    party.keep_game_record(id, original::encode_ground_record(*record));
}

} // namespace opengold
