#include "archive_io.h"
#include "opengold/path_text.h"
#include "opengold/authored_items.h"
#include "opengold/creature_catalog.h"
#include "opengold/formats.h"
#include "opengold/por_sound.h"
#include "opengold/death_knights_records.h"
#include "opengold/dark_queen_records.h"
#include "opengold/ua_design.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <utility>

namespace opengold::por
{
namespace
{
std::vector<std::uint8_t> read_file(const std::filesystem::path &path)
{
    if (!std::filesystem::exists(path))
    {
        throw CatalogError("Cannot open " + path_text(path));
    }
    return detail::read_archive_bytes<CatalogError>(
        path, "Asset exceeds size limit: " + path_text(path), "Cannot open " + path_text(path),
        "Cannot read " + path_text(path));
}

using Archive = std::map<std::uint8_t, std::vector<std::uint8_t>>;

Archive read_archive(const std::filesystem::path &path)
{
    const auto decoded = detail::archive_loader().dax(path, read_file);
    if (!*decoded)
    {
        throw CatalogError("Invalid DAX archive: " + path_text(path));
    }
    // The catalog keeps its own copy: the loader's records are shared.
    Archive records;
    for (const auto &record : decoded->records)
    {
        records.emplace(record.id, record.bytes);
    }
    return records;
}

Equipment catalog_equipment(std::size_t index, ItemRecord record, const ItemTemplate &base)
{
    Equipment equipment;
    equipment.index = index;
    equipment.base = base;
    equipment.bonuses = equipment_bonuses(record, base);
    equipment.stored = std::move(record);
    return equipment;
}
} // namespace

EquipmentBonuses equipment_bonuses(const ItemRecord &item, const ItemTemplate &base)
{
    EquipmentBonuses b;
    b.save_bonus = item.save_bonus;
    // Bonus bytes on wands/charged items are not weapon enchantments.
    if (item.type <= 47 || item.type == 73 || (base.melee_flag & 0x80) != 0)
    {
        b.weapon_to_hit = item.magic_bonus;
        b.weapon_damage = item.magic_bonus;
    }
    const int protection = base.protection_raw & 0x7f;
    if ((base.protection_raw & 0x80) != 0)
    {
        if (base.worn_location == 1)
        {
            b.ac_adjustment = -protection - item.magic_bonus;
        }
        else if (protection >= 40)
        {
            // Includes armor substitutes such as bracers as well as body armor.
            b.armor_base_ac = 60 - protection;
            b.ac_adjustment = -item.magic_bonus;
        }
        else if (protection == 0)
        {
            // Protection rings/cloaks/etc. remain separate contributions, not a sum.
            b.ac_adjustment = -item.magic_bonus;
        }
    }
    return b;
}

std::string_view item_type_name(std::uint8_t type)
{
    if (type == 73)
    {
        return "Arrows";
    }
    if (type == 87)
    {
        return "Boulder";
    }
    if (type == authored_item::torch)
    {
        return "Torch";
    }
    if (type == authored_item::acid)
    {
        return "Acid";
    }
    if (type == authored_item::alchemists_fire)
    {
        return "Alchemist's Fire";
    }
    if (authored_item::magic_ink_level(type))
    {
        return "Magic Ink";
    }
    if (type == authored_item::poisoners_kit)
    {
        return "Poisoner's Kit";
    }
    if (type == authored_item::basic_poison)
    {
        return "Basic Poison";
    }
    if (type == authored_item::thieves_tools)
    {
        return "Thieves' Tools";
    }
    if (type == authored_item::magic_lock_picks)
    {
        return "Magic Lock Picks";
    }
    if (type == authored_item::boots_of_elvenkind)
    {
        return "Boots of Elvenkind";
    }
    if (type == authored_item::cloak_of_elvenkind)
    {
        return "Cloak of Elvenkind";
    }
    if (type == authored_item::stone_of_good_luck)
    {
        return "Stone of Good Luck";
    }
    if (type == authored_item::wand_of_secrets)
    {
        return "Wand of Secrets";
    }
    // Type IDs, not names of particular enchanted items. Name components remain exposed.
    static constexpr std::string_view names[] = {"Unarmed",
                                                 "Battle axe",
                                                 "Hand axe",
                                                 "Bardiche",
                                                 "Bec de corbin",
                                                 "Bill-guisarme",
                                                 "Bo stick",
                                                 "Club",
                                                 "Dagger",
                                                 "Dart",
                                                 "Fauchard",
                                                 "Fauchard-fork",
                                                 "Flail",
                                                 "Military fork",
                                                 "Glaive",
                                                 "Glaive-guisarme",
                                                 "Guisarme",
                                                 "Guisarme-voulge",
                                                 "Halberd",
                                                 "Lucern hammer",
                                                 "Hammer",
                                                 "Javelin",
                                                 "Jo stick",
                                                 "Mace",
                                                 "Morning star",
                                                 "Partisan",
                                                 "Military pick",
                                                 "Awl pike",
                                                 "Quarrel",
                                                 "Ranseur",
                                                 "Scimitar",
                                                 "Spear",
                                                 "Spetum",
                                                 "Quarterstaff",
                                                 "Bastard sword",
                                                 "Broad sword",
                                                 "Long sword",
                                                 "Short sword",
                                                 "Two-handed sword",
                                                 "Trident",
                                                 "Voulge",
                                                 "Composite long bow",
                                                 "Composite short bow",
                                                 "Long bow",
                                                 "Short bow",
                                                 "Heavy crossbow",
                                                 "Light crossbow",
                                                 "Sling",
                                                 "Mail",
                                                 "Armor",
                                                 "Leather armor",
                                                 "Padded armor",
                                                 "Studded armor",
                                                 "Ring armor",
                                                 "Scale armor",
                                                 "Chain armor",
                                                 "Splint armor",
                                                 "Banded armor",
                                                 "Plate armor",
                                                 "Shield"};
    return type < std::size(names) ? names[type] : std::string_view{};
}

namespace
{
// A generated worn item's or scroll's base word, for random treasure, whose
// names are not decoded (MAGIC-4, MAGIC-6). Creature gear and fixed lists keep
// their decoded names.
std::string_view worn_type_name(std::uint8_t type)
{
    switch (type)
    {
    case 63:
    case 67:
        return "Gauntlets";
    case 69:
    case 90:
    case 93:
        return "Ring";
    case 76:
        return "Necklace";
    case 77:
        return "Bracers";
    case 92:
        return "Cloak";
    // A generated scroll (MAGIC-6).
    case 61:
    case 62:
        return "Scroll";
    default:
        return {};
    }
}
} // namespace

std::string CreatureId::archive() const
{
    return "MON" + std::to_string(bank) + "CHA.DAX";
}

std::string CreatureId::key() const
{
    return archive() + ":" + std::to_string(record);
}

rules::Footprint combat_footprint(const CharacterRecord &character)
{
    // The ogre leader's record says one square, but its art stands as tall
    // as every other ogre's, and every ogre fills 1 by 2 (FOOT-1).
    if (detail::upper_ascii(character.name).starts_with("OGRE"))
    {
        return {1, 2};
    }

    switch (character.icon_size_raw & 0x7F)
    {
    case 2:
        return {1, 2};
    case 3:
        return {2, 1};
    case 4:
        return {2, 2};
    default:
        return {};
    }
}

AbilityModifiers ability_modifiers(const CharacterRecord &c)
{
    AbilityModifiers result;
    const auto &a = c.abilities;
    // AD&D reference table; applicability to a monster's natural attack is separate.
    if (a.strength >= 3 && a.strength <= 25 && (a.strength != 18 || a.exceptional_strength <= 100))
    {
        int hit = 0, damage = 0;
        if (a.strength == 3)
        {
            hit = -3;
            damage = -1;
        }
        else if (a.strength <= 5)
        {
            hit = -2;
            damage = -1;
        }
        else if (a.strength <= 7)
        {
            hit = -1;
        }
        else if (a.strength <= 15)
        {
            /* no adjustment */
        }
        else if (a.strength == 16)
        {
            damage = 1;
        }
        else if (a.strength == 17)
        {
            hit = 1;
            damage = 1;
        }
        else if (a.strength == 18)
        {
            const auto exceptional = a.exceptional_strength;
            if (exceptional == 0)
            {
                hit = 1;
                damage = 2;
            }
            else if (exceptional <= 50)
            {
                hit = 1;
                damage = 3;
            }
            else if (exceptional <= 75)
            {
                hit = 2;
                damage = 3;
            }
            else if (exceptional <= 90)
            {
                hit = 2;
                damage = 4;
            }
            else if (exceptional <= 99)
            {
                hit = 2;
                damage = 5;
            }
            else
            {
                hit = 3;
                damage = 6;
            }
        }
        else
        {
            static constexpr std::array<int, 7> hits{3, 3, 4, 4, 5, 6, 7};
            hit = hits[a.strength - 19];
            damage = a.strength == 25 ? 14 : a.strength - 12;
        }
        result.strength_to_hit = hit;
        result.strength_damage = damage;
    }
    if (a.dexterity >= 3 && a.dexterity <= 19)
    {
        int missile = 0, ac = 0;
        if (a.dexterity <= 6)
        {
            missile = std::min(0, static_cast<int>(a.dexterity) - 6);
            ac = 7 - a.dexterity;
        }
        else if (a.dexterity == 15)
        {
            ac = -1;
        }
        else if (a.dexterity >= 16)
        {
            missile = std::min(3, a.dexterity - 15);
            ac = -std::min(4, a.dexterity - 14);
        }
        result.dexterity_missile_to_hit = missile;
        result.dexterity_ac_adjustment = ac;
    }
    if (a.constitution >= 3 && a.constitution <= 18)
    {
        const int hp = a.constitution == 3    ? -2
                       : a.constitution <= 6  ? -1
                       : a.constitution <= 14 ? 0
                                              : a.constitution - 14;
        for (std::size_t cls = 0; cls < 8; ++cls)
        {
            result.constitution_hp_per_hit_die_by_class[cls] =
                cls >= 2 && cls <= 4 ? hp : std::min(hp, 2);
        }
        if (c.character_class < 8)
        {
            result.constitution_hp_per_hit_die =
                result.constitution_hp_per_hit_die_by_class[c.character_class];
        }
        else if (c.character_class == 17)
        {
            result.constitution_hp_per_hit_die =
                std::min(hp, 2); // Non-warrior reference only, not monster HP generation.
        }
    }
    if (c.strength_bonus_flag_raw <= 1)
    {
        result.strength_bonus_allowed_hint = c.strength_bonus_flag_raw != 0;
    }
    return result;
}

bool Equipment::identified() const noexcept
{
    for (std::size_t n = 0; n < stored.name_components.size(); ++n)
    {
        if (stored.name_components[n] && (stored.hidden_name_words & (4 >> n)))
        {
            return false;
        }
    }
    return true;
}

void Equipment::identify() noexcept
{
    // Only the low three bits hide name words. Krynn also stores robe-order
    // permissions in this byte.
    stored.hidden_name_words &= 0xF8;
    stored.raw[53] = stored.hidden_name_words;
}

std::string Equipment::label() const
{
    if (!stored.stored_name.empty())
    {
        return stored.stored_name;
    }
    const bool known = identified();
    // Only magic items hide name words, and the party sees that one is magic
    // (the user, 2026-11-05; EQUIP-1).
    constexpr std::string_view unknown_magic = " (unidentified magic)";
    if (!decoded_name.empty() && (known || !unidentified_name.empty()))
    {
        return known ? decoded_name : unidentified_name + std::string(unknown_magic);
    }
    const auto type_name = item_type_name(stored.type).empty() ? worn_type_name(stored.type)
                                                               : item_type_name(stored.type);
    std::string name =
        type_name.empty() ? "Item type " + std::to_string(stored.type) : std::string(type_name);
    // Do not label charges on wands, scrolls, or potions as +N enchantments,
    // nor an enchantment not yet identified.
    if ((bonuses.weapon_to_hit || bonuses.ac_adjustment) && stored.magic_bonus != 0 && known)
    {
        name += (stored.magic_bonus > 0 ? " +" : " ") + std::to_string(stored.magic_bonus);
    }
    return known ? name : name + std::string(unknown_magic);
}

CreatureCatalog CreatureCatalog::load(const std::filesystem::path &directory, GoldBoxGame game)
{
    try
    {
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            const ua::DesignFiles files(directory, directory);
            const auto raw_types = files.file_bytes(item_types_file(game));
            const auto program = files.file_bytes(item_words_program(game));
            const auto library = files.library("MONCHA.GLB");
            if (!raw_types || !program || !library)
            {
                throw CatalogError("Dark Queen needs ITEMS.DAT, DQK.EXE and MONCHA.GLB");
            }
            const auto types = decode_item_templates(*raw_types, game);
            const auto words = decode_item_words(*program, game);
            const auto index = ua::decode_index(*library);
            if (!types || !words || !index)
            {
                throw CatalogError(
                    "Dark Queen's item types, words or creature index cannot be read");
            }
            CreatureCatalog catalog;
            for (const auto &entry : *index)
            {
                auto decoded = dark_queen::decode_creature(library->items[entry.item]);
                if (!decoded || entry.number > 255)
                {
                    throw CatalogError("Invalid Dark Queen creature " +
                                       std::to_string(entry.number));
                }
                Creature creature;
                creature.id = {1, static_cast<std::uint8_t>(entry.number)};
                creature.stored = std::move(decoded->character);
                creature.abilities = ability_modifiers(creature.stored);
                for (std::size_t i = 0; i < decoded->items.size(); ++i)
                {
                    auto &stored = decoded->items[i];
                    if (stored.type == 30 || stored.type == 12 || stored.type == 74)
                    {
                        continue;
                    }
                    if (stored.type >= types->size())
                    {
                        throw CatalogError("Invalid item type in Dark Queen creature " +
                                           std::to_string(entry.number));
                    }
                    const auto &base = types->at(stored.type);
                    auto item = catalog_equipment(i, std::move(stored), base);
                    item.decoded_name = item_name(item.stored, *words);
                    item.unidentified_name =
                        item_name(item.stored, *words, item.stored.hidden_name_words);
                    creature.equipment.push_back(std::move(item));
                }
                for (auto &stored : decoded->effects)
                {
                    // Native IDs are interpreted by the selected rules module.
                    EffectDefinition definition;
                    definition.code = stored.code;
                    definition.name = "Native Dark Queen effect";
                    creature.effects.push_back({std::move(stored), definition});
                }
                catalog.creatures_.emplace(creature.id, std::move(creature));
            }
            if (catalog.creatures_.empty())
            {
                throw CatalogError("Dark Queen has no monster/NPC records");
            }
            return catalog;
        }
        // DOS names are case-insensitive; support copied installations on case-sensitive hosts too.
        std::map<std::string, std::filesystem::path> files;
        for (const auto &entry : std::filesystem::directory_iterator(directory))
        {
            if (!entry.is_regular_file())
            {
                continue;
            }
            const auto name = detail::upper_ascii(path_text(entry.path().filename()));
            if (name != item_types_file(game) && name != item_words_program(game) &&
                !(name.starts_with("MON") && name.ends_with(".DAX")))
            {
                continue;
            }
            if (!files.emplace(name, entry.path()).second)
            {
                throw CatalogError("Ambiguous asset filename: " + name);
            }
        }
        const auto required = [&](const std::string &name) -> const std::filesystem::path &
        {
            const auto file = files.find(name);
            if (file == files.end())
            {
                throw CatalogError("Missing required asset " + name + " in " +
                                   path_text(directory));
            }
            return file->second;
        };
        const auto templates =
            decode_item_templates(read_file(required(std::string(item_types_file(game)))), game);
        if (!templates)
        {
            throw CatalogError("Invalid ITEMS template file");
        }
        std::vector<std::string> item_words;
        const std::string words_program(item_words_program(game));
        if (const auto start = files.find(words_program); start != files.end())
        {
            const auto image = unpack_sound_executable(read_file(start->second));
            auto decoded = decode_item_words(image, game);
            if (!decoded)
            {
                throw CatalogError(words_program + " has no item name table");
            }
            item_words = std::move(*decoded);
        }
        CreatureCatalog catalog;
        const auto disks = game_disks(game);
        for (const auto disk : disks.monsters)
        {
            const auto bank = static_cast<std::uint8_t>(disk);
            const std::string prefix = "MON" + std::to_string(bank);
            auto characters = read_archive(required(prefix + "CHA.DAX"));
            auto items = read_archive(required(prefix + "ITM.DAX"));
            Archive spells;
            if (game == GoldBoxGame::death_knights_of_krynn)
            {
                spells = read_archive(required(prefix + "WIZ.DAX"));
                for (const auto &[id, bytes] : spells)
                {
                    if (!characters.contains(id) || !death_knights::decode_spells(bytes))
                    {
                        throw CatalogError("Invalid or orphaned spell block " + prefix +
                                           "WIZ.DAX:" + std::to_string(id));
                    }
                }
            }
            Archive effects;
            const auto spc_name = prefix + "SPC.DAX";
            const bool has_no_effects = std::find(disks.monsters_without_effects.begin(),
                                                  disks.monsters_without_effects.end(),
                                                  disk) != disks.monsters_without_effects.end();
            if (files.contains(spc_name) || !has_no_effects)
            {
                effects = read_archive(required(spc_name));
            }
            for (const auto &[id, bytes] : items)
            {
                if (!characters.contains(id))
                {
                    throw CatalogError(prefix + "ITM.DAX:" + std::to_string(id) +
                                       " has no matching character");
                }
            }
            for (const auto &[id, bytes] : effects)
            {
                if (!characters.contains(id))
                {
                    throw CatalogError(spc_name + ":" + std::to_string(id) +
                                       " has no matching character");
                }
            }
            for (const auto &[id, bytes] : characters)
            {
                Creature creature;
                creature.id = {bank, id};
                auto character = decode_character(bytes, game);
                if (!character)
                {
                    throw CatalogError("Invalid character " + creature.id.key());
                }
                if (const auto block = spells.find(id); block != spells.end())
                {
                    if (!death_knights::attach_spells(*character, block->second))
                    {
                        throw CatalogError("Invalid spell block for " + creature.id.key());
                    }
                }
                creature.stored = std::move(*character);
                creature.abilities = ability_modifiers(creature.stored);
                if (const auto entry = items.find(id); entry != items.end())
                {
                    auto decoded = decode_items(entry->second, game);
                    if (!decoded)
                    {
                        throw CatalogError("Invalid items " + prefix +
                                           "ITM.DAX:" + std::to_string(id));
                    }
                    for (auto &item : *decoded)
                    {
                        if (item.type >= templates->size())
                        {
                            throw CatalogError("Missing item template " +
                                               std::to_string(item.type) + " for " +
                                               creature.id.key());
                        }
                        const auto &base = templates->at(item.type);
                        auto equipment =
                            catalog_equipment(creature.equipment.size(), std::move(item), base);
                        // A game that names every item by its words names
                        // every monster item so, just as its shops do.
                        const bool by_words = item_type_name(equipment.stored.type).empty() ||
                                              (names_every_item(game) && !item_words.empty());
                        if (by_words && equipment.stored.stored_name.empty())
                        {
                            equipment.decoded_name = item_name(equipment.stored, item_words);
                            equipment.unidentified_name = item_name(
                                equipment.stored, item_words, equipment.stored.hidden_name_words);
                        }
                        creature.equipment.push_back(std::move(equipment));
                    }
                }
                if (creature.equipment.size() != creature.stored.item_count)
                {
                    creature.interpretation_notes.emplace_back(
                        "CHA item count differs from the associated ITM record; all ITM items retained.");
                }
                if (const auto entry = effects.find(id); entry != effects.end())
                {
                    auto decoded = decode_effects(entry->second);
                    if (!decoded)
                    {
                        throw CatalogError("Invalid effects " + spc_name + ":" +
                                           std::to_string(id));
                    }
                    for (auto &effect : *decoded)
                    {
                        const auto definition = describe_effect(effect.code);
                        if (definition.kind == EffectKind::unknown)
                        {
                            creature.interpretation_notes.push_back("Unknown SPC effect " +
                                                                    std::to_string(effect.code));
                        }
                        creature.effects.push_back({std::move(effect), definition});
                    }
                }
                if (!creature.abilities.strength_to_hit ||
                    !creature.abilities.dexterity_ac_adjustment ||
                    !creature.abilities.constitution_hp_per_hit_die_by_class[0])
                {
                    creature.interpretation_notes.emplace_back(
                        "An ability score is outside the supported reference modifier tables.");
                }
                catalog.creatures_.emplace(creature.id, std::move(creature));
            }
        }
        if (catalog.creatures_.empty())
        {
            throw CatalogError("No monster/NPC records found");
        }
        return catalog;
    }
    catch (const std::filesystem::filesystem_error &error)
    {
        throw CatalogError(error.what());
    }
}

std::optional<std::reference_wrapper<const Creature>>
CreatureCatalog::find(CreatureId id) const noexcept
{
    const auto found = creatures_.find(id);
    if (found == creatures_.end())
    {
        return std::nullopt;
    }
    return std::cref(found->second);
}

std::vector<std::reference_wrapper<const Creature>>
CreatureCatalog::find_by_name(std::string_view name) const
{
    const auto wanted = detail::upper_ascii(name);
    std::vector<std::reference_wrapper<const Creature>> found;
    for (const auto &[id, creature] : creatures_)
    {
        if (detail::upper_ascii(creature.stored.name) == wanted)
        {
            found.push_back(std::cref(creature));
        }
    }
    return found;
}
} // namespace opengold::por
