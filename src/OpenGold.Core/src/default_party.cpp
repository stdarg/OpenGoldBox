#include "opengold/default_party.h"

#include "opengold/authored_items.h"
#include "json_document.h"
#include "opengold/buck_rogers_creation.h"
#include "opengold/diagnostic_log.h"
#include "opengold/dice.h"
#include "opengold/original_game.h"
#include "opengold/pool_radiance.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace opengold
{
namespace
{
using detail::Json;

// Reads one file, naming it, the member and the field in each error.
class PartyReader
{
  public:
    explicit PartyReader(std::filesystem::path file) : file_(std::move(file))
    {
    }

    [[noreturn]] void reject(std::string_view where, std::string_view problem) const
    {
        throw std::runtime_error(file_.filename().string() + ": " + std::string(where) + ": " +
                                 std::string(problem));
    }

    template <typename T>
    const T &field(const Json &object, std::string_view key, std::string_view where) const
    {
        const auto *found = object.find(key);
        const auto *value = found ? std::get_if<T>(&found->value) : nullptr;
        if (!value)
        {
            reject(where, "missing or invalid " + std::string(key));
        }
        return *value;
    }

    [[nodiscard]] const std::string &text(const Json &object, std::string_view key,
                                          std::string_view where) const
    {
        const auto &value = field<std::string>(object, key, where);
        if (value.empty())
        {
            reject(where, "empty " + std::string(key));
        }
        return value;
    }

    [[nodiscard]] int whole(const Json &value, std::string_view where, int low, int high) const
    {
        const auto *number = std::get_if<double>(&value.value);
        if (!number || *number != std::floor(*number) || *number < low || *number > high)
        {
            reject(where, "a whole number from " + std::to_string(low) + " to " +
                              std::to_string(high) + " is needed");
        }
        return static_cast<int>(*number);
    }

    [[nodiscard]] int whole_field(const Json &object, std::string_view key, std::string_view where,
                                  int low, int high) const
    {
        const auto *found = object.find(key);
        if (!found)
        {
            reject(where, "missing " + std::string(key));
        }
        return whole(*found, std::string(where) + ", " + std::string(key), low, high);
    }

    // An object member, kept as the Json that holds it.
    [[nodiscard]] const Json &object(const Json &parent, std::string_view key,
                                     std::string_view where) const
    {
        const auto *found = parent.find(key);
        if (!found || !std::holds_alternative<Json::Object>(found->value))
        {
            reject(where, "missing or invalid " + std::string(key));
        }
        return *found;
    }

    [[nodiscard]] std::array<int, 6> six(const Json &values, std::string_view where, int low,
                                         int high) const
    {
        const auto *array = std::get_if<Json::Array>(&values.value);
        if (!array || array->size() != 6)
        {
            reject(where, "six numbers are needed");
        }
        std::array<int, 6> result{};
        for (std::size_t n = 0; n < array->size(); ++n)
        {
            result[n] = whole((*array)[n], where, low, high);
        }
        return result;
    }

    [[nodiscard]] std::array<int, 6> six_field(const Json &object, std::string_view key,
                                               std::string_view where, int low, int high) const
    {
        const auto *found = object.find(key);
        if (!found)
        {
            reject(where, "missing " + std::string(key));
        }
        return six(*found, std::string(where) + ", " + std::string(key), low, high);
    }

    [[nodiscard]] rules::Ability ability(const Json &object, std::string_view key,
                                         std::string_view where) const
    {
        static constexpr std::array<std::string_view, 6> names{
            "strength", "dexterity", "constitution", "intelligence", "wisdom", "charisma"};
        const auto &name = text(object, key, where);
        const auto found = std::ranges::find(names, name);
        if (found == names.end())
        {
            reject(where, std::string(key) + " names no ability: " + name);
        }
        return rules::all_abilities[static_cast<std::size_t>(found - names.begin())];
    }

    // The items listed under `key`: under the original rules item types of
    // the game, under the SRD equipment keys.
    [[nodiscard]] std::vector<DefaultItem> items(const Json &object, std::string_view key,
                                                 std::string_view where, bool typed) const
    {
        std::vector<DefaultItem> result;
        for (const auto &entry : field<Json::Array>(object, key, where))
        {
            DefaultItem item;
            item.name = text(entry, "name", where);
            const auto item_where = std::string(where) + ", item " + item.name;
            if (typed)
            {
                item.type = whole_field(entry, "type", item_where, 0, 255);
            }
            else
            {
                item.key = text(entry, "key", item_where);
            }
            if (entry.find("quantity"))
            {
                item.quantity =
                    static_cast<unsigned>(whole_field(entry, "quantity", item_where, 1, 255));
            }
            if (const auto *readied = entry.find("readied"))
            {
                const auto *flag = std::get_if<bool>(&readied->value);
                if (!flag)
                {
                    reject(item_where, "readied is true or false");
                }
                item.readied = *flag;
            }
            result.push_back(std::move(item));
        }
        return result;
    }

    [[nodiscard]] std::vector<std::string> spells(const Json &entry, std::string_view key,
                                                  std::string_view where) const
    {
        std::vector<std::string> result;
        for (const auto &spell : field<Json::Array>(entry, key, where))
        {
            const auto *id = std::get_if<std::string>(&spell.value);
            if (!id || id->empty())
            {
                reject(where, "a spell is named by its id");
            }
            result.push_back(*id);
        }
        return result;
    }

    [[nodiscard]] por::CharacterAppearance appearance(const Json &member,
                                                      std::string_view where) const
    {
        por::CharacterAppearance look;
        const auto &portrait = object(member, "portrait", where);
        look.portrait_head = static_cast<unsigned>(whole_field(portrait, "head", where, 0, 255));
        look.portrait_body = static_cast<unsigned>(whole_field(portrait, "body", where, 1, 255));
        const auto &icon = object(member, "combat_icon", where);
        look.combat_head = static_cast<unsigned>(whole_field(icon, "head", where, 0, 13));
        look.combat_body = static_cast<unsigned>(whole_field(icon, "body", where, 0, 31));
        const auto &colors = field<Json::Array>(icon, "colors", where);
        if (colors.size() != 2)
        {
            reject(where, "colors needs Color-1 and Color-2");
        }
        for (std::size_t bank = 0; bank < 2; ++bank)
        {
            const auto shades = six(colors[bank], std::string(where) + ", colors", 0, 15);
            std::ranges::copy(shades, look.colors[bank].begin());
        }
        return look;
    }

    // The skill screen's points, by skill.
    [[nodiscard]] std::vector<DefaultSkillPoints> skill_points(const Json &entry,
                                                               std::string_view where) const
    {
        std::vector<DefaultSkillPoints> result;
        for (const auto &spent : field<Json::Array>(entry, "skills", where))
        {
            DefaultSkillPoints points;
            points.skill = text(spent, "skill", where);
            points.points =
                whole_field(spent, "points", std::string(where) + ", " + points.skill, 1, 255);
            result.push_back(std::move(points));
        }
        return result;
    }

    // A Buck Rogers character's choices, which its Tech score marks.
    [[nodiscard]] DefaultBuckRogersChoices buck_rogers(const Json &entry,
                                                       std::string_view where) const
    {
        DefaultBuckRogersChoices result;
        result.tech = whole_field(entry, "tech", where, 1, 25);
        result.body_icon = static_cast<unsigned>(whole_field(entry, "body_icon", where, 0, 35));
        if (entry.find("skills"))
        {
            result.skills = skill_points(entry, where);
        }
        if (entry.find("specializations"))
        {
            result.specializations = items(entry, "specializations", where, true);
        }
        return result;
    }

    [[nodiscard]] DefaultPartyMember::Original original(const Json &entry,
                                                        std::string_view where) const
    {
        DefaultPartyMember::Original result;
        result.race = text(entry, "race", where);
        result.character_class = text(entry, "class", where);
        if (entry.find("alignment"))
        {
            result.alignment = text(entry, "alignment", where);
        }
        if (entry.find("deity"))
        {
            result.deity = text(entry, "deity", where);
        }
        // A race's adjustment can raise a Buck Rogers score to 21.
        const auto scores = six_field(entry, "scores", where, 1, 21);
        std::ranges::copy(scores, result.scores.begin());
        result.items = items(entry, "items", where, true);
        if (entry.find("learned"))
        {
            result.learned = spells(entry, "learned", where);
        }
        result.spells = spells(entry, "spells", where);
        if (entry.find("tech"))
        {
            result.buck_rogers = buck_rogers(entry, where);
        }
        return result;
    }

    [[nodiscard]] DefaultPartyMember::Srd srd(const Json &entry, const std::string &name,
                                              std::string_view where) const
    {
        DefaultPartyMember::Srd result;
        auto &character = result.character;
        character.name = name;
        character.race = text(entry, "race", where);
        character.character_class = text(entry, "class", where);
        character.alignment = text(entry, "alignment", where);
        character.background = text(entry, "background", where);
        character.rolled = six_field(entry, "rolled", where, 3, 18);
        const auto &increase = object(entry, "background_increase", where);
        character.plus_two = ability(increase, "plus_two", where);
        character.plus_one = ability(increase, "plus_one", where);
        if (character.plus_two == character.plus_one)
        {
            reject(where, "the background raises two different abilities");
        }
        result.items = items(entry, "items", where, false);
        character.spells = spells(entry, "spells", where);
        return result;
    }

  private:
    std::filesystem::path file_;
};

// Rules that roll in place are the original's; the SRD's assign totals.
[[nodiscard]] bool rolls_in_place(const rules::CharacterRules &creation)
{
    return creation.ability_generation() == rules::AbilityGeneration::rolled_in_place;
}

// The look a member has under these rules: short folk stand short, as the
// character pool's do (character_pool.cpp).
[[nodiscard]] por::CharacterAppearance look_under(const por::CharacterAppearance &look,
                                                  std::string_view race, bool original)
{
    auto result = look;
    const bool short_folk =
        race == "gnome" || (original && (race == "dwarf" || race == "halfling"));
    result.icon_size = short_folk ? por::IconSize::small : por::IconSize::regular;
    return result;
}

// An item of the game's own types, given for nothing, with the name it shows.
[[nodiscard]] por::Equipment original_item(const DefaultItem &item)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = static_cast<std::uint8_t>(item.type);
    por::Equipment equipment;
    equipment.stored = por::decode_items(raw)->front();
    equipment.stored.stack_size = static_cast<std::uint8_t>(item.quantity);
    equipment.stored.stored_name = item.name;
    return equipment;
}

// The spells a creation lets the character choose (Treasures' magic-user's
// page after the roll), taken from `learned`: each of the page's groups gets
// as many as it asks for, as creation needs before the character is made.
void choose_learned_spells(const rules::CharacterRules &creation, rules::CharacterDraft &draft,
                           const std::vector<std::string> &learned)
{
    std::size_t used = 0;
    for (const auto &group : creation.training_options(draft))
    {
        auto &picks = draft.training[group.id];
        for (const auto &id : learned)
        {
            if (std::ranges::find(group.options, id, &rules::CreationChoice::id) !=
                group.options.end())
            {
                picks.push_back(id);
            }
        }
        if (picks.size() != group.count)
        {
            throw std::runtime_error(group.label + ": " + std::to_string(group.count) +
                                     " are chosen, the file lists " + std::to_string(picks.size()));
        }
        used += picks.size();
    }
    if (used != learned.size())
    {
        throw std::runtime_error("its creation offers not every learned spell listed");
    }
}

// Whether the draft's choices allow any of a field's options: a Krynn
// cleric's god, an alignment outside the Buck Rogers games.
[[nodiscard]] bool asks(const rules::CharacterRules &creation, const rules::CharacterDraft &draft,
                        rules::CreationField field)
{
    return std::ranges::any_of(creation.choices(field),
                               [&](const rules::CreationChoice &choice)
                               {
                                   return creation.allows(draft, field, choice.id);
                               });
}

// The class, the god and the alignment, in the order creation's pages limit
// them: the class limits the god, and both limit the alignment. A choice the
// pages ask for must be made, and one they do not ask for must not.
void check_choices(const rules::CharacterRules &creation, const rules::CharacterDraft &draft)
{
    for (const auto field : {rules::CreationField::character_class,
                             rules::CreationField::background, rules::CreationField::alignment})
    {
        const auto &id = field == rules::CreationField::character_class ? draft.character_class
                         : field == rules::CreationField::background    ? draft.background
                                                                        : draft.alignment;
        if (id.empty())
        {
            if (field != rules::CreationField::character_class && !asks(creation, draft, field))
            {
                continue;
            }
            throw std::runtime_error(
                field == rules::CreationField::character_class ? "its creation asks for a class"
                : field == rules::CreationField::background ? "its creation asks for a god"
                                                            : "its creation asks for an alignment");
        }
        if (!creation.allows(draft, field, id))
        {
            throw std::runtime_error("these rules do not allow " + id);
        }
    }
}

// The seven scores in the record's order, Tech last.
[[nodiscard]] original::BuckRogersScores
buck_rogers_scores(const DefaultPartyMember::Original &chosen)
{
    original::BuckRogersScores scores{};
    std::ranges::copy(chosen.scores, scores.begin());
    scores.back() = chosen.buck_rogers->tech;
    return scores;
}

// Modify Character, as the party menu offers it to a new character: each
// score stepped to the file's, which must lie within Modify's range.
void modify_buck_rogers_scores(buck_rogers::Creature &creature,
                               const original::BuckRogersDraftChoices &picked,
                               const original::BuckRogersScores &scores)
{
    static constexpr std::array<std::string_view, original::buck_rogers_ability_count> names{
        "Strength", "Dexterity", "Constitution", "Intelligence", "Wisdom", "Charisma", "Tech"};
    for (std::size_t n = 0; n < scores.size(); ++n)
    {
        const auto ability = static_cast<original::BuckRogersAbility>(n);
        const auto range = original::buck_rogers_modify_range(picked.race, picked.career, ability);
        if (scores[n] < range.lowest || scores[n] > range.highest)
        {
            throw std::runtime_error(std::string(names[n]) + " may be from " +
                                     std::to_string(range.lowest) + " to " +
                                     std::to_string(range.highest));
        }
        while (creature.abilities[n] != scores[n])
        {
            original::modify_buck_rogers_ability(creature, ability,
                                                 creature.abilities[n] < scores[n]
                                                     ? rules::ModifyStep::raise
                                                     : rules::ModifyStep::lower);
        }
    }
    original::keep_buck_rogers_modify(creature);
}

[[nodiscard]] original::Skill skill_named(std::string_view name)
{
    for (unsigned number = 1; number <= original::skill_count; ++number)
    {
        const auto skill = original::skill_numbered(number);
        if (original::skill_definition(skill).name == name)
        {
            return skill;
        }
    }
    throw std::runtime_error("no skill is named " + std::string(name));
}

// Why the skill screen refuses a point, for whoever edits the file.
[[nodiscard]] std::string_view refusal_reason(original::SkillRefusal refusal)
{
    using original::SkillRefusal;
    switch (refusal)
    {
    case SkillRefusal::none:
        return "";
    case SkillRefusal::not_listed:
        return "its career's lists do not offer it";
    case SkillRefusal::no_points:
        return "no points are left";
    case SkillRefusal::prerequisites_unmet:
        return "its prerequisites are unmet";
    case SkillRefusal::at_level_maximum:
        return "it is at its most";
    case SkillRefusal::at_general_maximum:
        return "it is at a general skill's most";
    case SkillRefusal::no_new_skills:
        return "no more general skills may be learned";
    }
    return "";
}

// The skill screen (SkillSpending::at_creation): every point the screen
// gives is spent, as the file lists them.
void spend_skill_points(buck_rogers::Creature &creature, GoldBoxGame game,
                        const std::vector<DefaultSkillPoints> &skills)
{
    auto spending = original::SkillSpending::at_creation(creature, game);
    for (const auto &spent : skills)
    {
        const auto skill = skill_named(spent.skill);
        for (int point = 0; point < spent.points; ++point)
        {
            if (const auto refusal = spending.add(skill); refusal != original::SkillRefusal::none)
            {
                throw std::runtime_error("the skill screen refuses point " +
                                         std::to_string(point + 1) + " in " + spent.skill + ": " +
                                         std::string(refusal_reason(refusal)));
            }
        }
    }
    const int unspent = spending.career_points() + spending.general_points();
    if (unspent)
    {
        throw std::runtime_error("the skill screen leaves " + std::to_string(unspent) +
                                 " points unspent");
    }
    spending.apply_to(creature);
}

// A new Warrior's specializations: as many as creation asks for.
void specialize(buck_rogers::Creature &creature, const original::BuckRogersDraftChoices &picked,
                GoldBoxGame game, const std::vector<DefaultItem> &weapons)
{
    const auto owed = original::creation_specializations(picked.career, game);
    if (std::cmp_not_equal(weapons.size(), owed))
    {
        throw std::runtime_error("its creation asks for " + std::to_string(owed) +
                                 " specializations, the file lists " +
                                 std::to_string(weapons.size()));
    }
    for (const auto &weapon : weapons)
    {
        if (!original::specialize(creature, static_cast<std::uint8_t>(weapon.type)))
        {
            throw std::runtime_error("no more specializations in " + weapon.name);
        }
    }
}

// The pages a Buck Rogers character's roll is followed by, in the draft's
// record: Modify Character's scores (the party menu's, for a character still
// at its starting experience), the body icon, a Warrior's specializations and
// the skill screen.
void make_buck_rogers_choices(rules::CharacterDraft &draft,
                              const DefaultPartyMember::Original &chosen, GoldBoxGame game)
{
    auto record = original::buck_rogers_record_of(draft.rules_data);
    if (!record)
    {
        throw std::runtime_error("its roll holds no record");
    }
    auto &creature = record->creature;
    const auto picked = original::buck_rogers_draft_choices(draft, game);
    modify_buck_rogers_scores(creature, picked, buck_rogers_scores(chosen));
    creature.icon = static_cast<std::uint8_t>(chosen.buck_rogers->body_icon);
    specialize(creature, picked, game, chosen.buck_rogers->specializations);
    spend_skill_points(creature, game, chosen.buck_rogers->skills);
    draft.rules_data = original::buck_rogers_draft(*record).rules_data;
}

// The original's member: chosen as creation chooses, rolled with its place in
// the party as the seed, and its rolls made the file's.
MemberId add_original_member(CampaignParty &party, const DefaultPartyMember &member,
                             std::uint64_t seed)
{
    const auto &creation = *party.character_rules();
    const auto game = original::game_of(creation.identity());
    const auto &chosen = member.original;
    if (is_buck_rogers(game) != chosen.buck_rogers.has_value())
    {
        throw std::runtime_error(is_buck_rogers(game)
                                     ? "a Buck Rogers character needs its Tech and body icon"
                                     : "only a Buck Rogers character has Tech and a body icon");
    }
    rules::CharacterDraft draft;
    draft.name = member.name;
    draft.race = chosen.race;
    draft.gender = member.gender;
    draft.character_class = chosen.character_class;
    draft.alignment = chosen.alignment;
    draft.background = chosen.deity;
    check_choices(creation, draft);
    RandomState random{seed};
    creation.roll_in_place(draft, random);
    if (chosen.buck_rogers)
    {
        make_buck_rogers_choices(draft, chosen, game);
    }
    else
    {
        creation.set_rolled_scores(draft, chosen.scores);
    }
    choose_learned_spells(creation, draft, chosen.learned);
    const auto id = party.add_pc(Character(
        creation, draft,
        look_under(member.appearance.value_or(por::CharacterAppearance{}), chosen.race, true)));
    // What a created character joins with (CharacterCreator::starting_gold).
    const auto &numbers = *party.member(id).character.sheet().original;
    party.add_coins(Coin::gold, static_cast<std::uint32_t>(numbers.gold), id);
    party.add_coins(Coin::platinum, static_cast<std::uint32_t>(numbers.platinum), id);
    for (const auto &item : chosen.items)
    {
        const auto equipment = original_item(item);
        if (original_item::excludes_ammunition(game, equipment.stored,
                                               party.rule_module().plays_original_records()))
        {
            continue; // Default party files from older installations can still list ammunition.
        }
        party.purchase(id, equipment); // It has no value: it costs nothing.
        if (item.readied)
        {
            (void)party.equip(id, party.member(id).character.inventory().items().back().id);
        }
    }
    return id;
}

// The SRD's member: a level-1 companion with its items, and the 3d6 x 10 gold
// pieces a created character brings.
MemberId add_srd_member(CampaignParty &party, const DefaultPartyMember &member)
{
    if (!member.srd)
    {
        throw std::runtime_error("this game's default party has no SRD character yet");
    }
    const auto &srd = *member.srd;
    auto character = build_companion(srd.character, *party.character_rules(), party.rule_module());
    character.appearance(look_under(member.appearance.value_or(por::CharacterAppearance{}),
                                    srd.character.race, false));
    std::vector<std::uint64_t> readied;
    for (const auto &item : srd.items)
    {
        const auto added = character.add_item({item.key, item.name, item.quantity});
        if (item.readied)
        {
            readied.push_back(added);
        }
    }
    const auto id = party.add_pc(std::move(character));
    for (const auto item : readied)
    {
        (void)party.equip(id, item);
    }
    auto state = party.checkpoint();
    std::uint32_t gold = 0;
    const RollPurpose purpose("starting gold");
    for (int die = 0; die < 3; ++die)
    {
        gold += static_cast<std::uint32_t>(roll_die(state.random_state, 6) * 10);
    }
    party.restore(std::move(state));
    party.add_coins(Coin::gold, gold);
    return id;
}

// The ids a rest's choice takes: a spell memorized again is its id with "#2",
// "#3" and so on after it ("cleric:cure_light_wounds#2").
[[nodiscard]] std::vector<std::string> numbered(const std::vector<std::string> &spells)
{
    std::vector<std::string> ids;
    for (std::size_t n = 0; n < spells.size(); ++n)
    {
        const auto copies =
            std::count(spells.begin(), spells.begin() + static_cast<std::ptrdiff_t>(n), spells[n]);
        ids.push_back(copies ? spells[n] + "#" + std::to_string(copies + 1) : spells[n]);
    }
    return ids;
}

// The original's casters memorize their spells at a Long Rest, as a new
// party does at its first camp.
void memorize(CampaignParty &party, std::span<const DefaultPartyMember> members,
              std::span<const MemberId> ids)
{
    const bool casters = std::ranges::any_of(members,
                                             [](const DefaultPartyMember &member)
                                             {
                                                 return !member.original.spells.empty();
                                             });
    if (!casters || !party.rest() || !party.state().spell_rest)
    {
        return;
    }
    for (std::size_t n = 0; n < members.size() && party.state().spell_rest; ++n)
    {
        const auto &waiting = party.state().spell_rest->members;
        if (std::ranges::find(waiting, ids[n]) == waiting.end())
        {
            continue;
        }
        if (members[n].original.spells.empty())
        {
            party.keep_rest_spells(ids[n]);
            continue;
        }
        party.choose_spells(ids[n], {{}, numbered(members[n].original.spells)});
    }
}
} // namespace

std::vector<DefaultPartyMember> load_default_party(const std::filesystem::path &file)
{
    const PartyReader read(file);
    const auto document = detail::read_json_file(file, "default party");
    const auto &format = read.field<std::string>(document, "format", "file");
    if (format != "opengold-default-party-v1")
    {
        read.reject("format", "must be opengold-default-party-v1");
    }
    std::vector<DefaultPartyMember> party;
    for (const auto &entry : read.field<Json::Array>(document, "members", "file"))
    {
        DefaultPartyMember member;
        member.name = read.text(entry, "name", "member " + std::to_string(party.size() + 1));
        const auto where = member.name;
        member.gender = read.text(entry, "gender", where);
        member.original =
            read.original(read.object(entry, "original", where), where + ", original");
        // A Buck Rogers character's picture is its body icon.
        if (!member.original.buck_rogers)
        {
            member.appearance = read.appearance(entry, where);
        }
        // A game whose SRD party is not made yet leaves it out.
        if (entry.find("srd"))
        {
            member.srd = read.srd(read.object(entry, "srd", where), member.name, where + ", srd");
            member.srd->character.gender = member.gender;
        }
        party.push_back(std::move(member));
    }
    if (party.size() != 6)
    {
        read.reject("members", "a default party has six members");
    }
    return party;
}

void add_default_party(CampaignParty &party, std::span<const DefaultPartyMember> members)
{
    const auto before = party.checkpoint();
    try
    {
        const bool original = rolls_in_place(*party.character_rules());
        std::vector<MemberId> ids;
        for (std::size_t n = 0; n < members.size(); ++n)
        {
            try
            {
                ids.push_back(original ? add_original_member(party, members[n], 1 + n)
                                       : add_srd_member(party, members[n]));
            }
            catch (const std::exception &failure)
            {
                // Says whom, for whoever edits the file.
                throw std::runtime_error(members[n].name + ": " + failure.what());
            }
        }
        if (original)
        {
            memorize(party, members, ids);
        }
    }
    catch (...)
    {
        party.restore(before);
        throw;
    }
}
} // namespace opengold
