#ifndef OPENGOLD_CAMPAIGN_PARTY_H
#define OPENGOLD_CAMPAIGN_PARTY_H
#include "opengold/character.h"
#include "opengold/character_creator.h"
#include "opengold/coin_purse.h"
#include "opengold/equipment.h"
#include "opengold/item_conversion.h"
#include "opengold/shop_sale.h"
#include "opengold/training_hall.h"
#include <string_view>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace opengold::por
{
// Only read_character() names the script machine, by reference, so files that
// include this header do not compile the machine (Effective C++ Item 31).
class EclMachine;
} // namespace opengold::por

namespace opengold
{
using MemberId = rules::EntityId;

// Scripts scan party slots 0 to 8 (Skullcrusher's search, ECL4:2 0xAA95);
// no member fills slot 8, so it always reads as empty.
inline constexpr unsigned ecl_scanned_slots = 8;

// A place, 0 to 7, in the party's marching order; a PC or an NPC may hold any
// (free_position). A slot is not a MemberId, because the member in a slot
// changes as the party changes (Effective C++ Item 18).
struct PartySlot
{
    unsigned index{};

    friend bool operator==(PartySlot, PartySlot) = default;
};

using RestKind = rules::RestKind;
enum class RestDenial
{
    none,
    vitality,
    cooldown,
    combat,
    spending
};

struct MemberRestInfo
{
    MemberId id{};
    rules::RecoveryInfo recovery;
    RestDenial denial{RestDenial::none};
    std::uint64_t wait_milliseconds{};
};

struct RestTicket
{
    std::uint64_t session{}, revision{};
    auto operator<=>(const RestTicket &) const = default;
};

// A completed hour grants a bounded spending window, not an undoable preview.
struct ShortRestSession
{
    RestTicket ticket;
    std::uint64_t completed_minutes{};
    unsigned completed_subminute_milliseconds{};
    std::vector<MemberId> members;
    // How long the rest lasted, for rules whose memorizing takes its
    // preparation within the rest (rests_any_length); 0 in a save from
    // before it was kept, which limits nothing.
    std::uint64_t rested_minutes{};
    // The minute of the rest, from its start, an interruption ends it at
    // (gametime.pas, CampRest): the rest goes on for its spells no later,
    // and those whose preparation is not done by then are not had. 0 when
    // nothing interrupts it.
    std::uint64_t interrupted_minutes{};
};

struct RestResult
{
    RestKind kind{};
    std::uint64_t duration_minutes{};
    std::vector<MemberId> members;
    std::optional<RestTicket> spending;
};

struct InnRestRequest
{
    std::chrono::minutes duration{std::chrono::hours{8}};
    bool until_healed{};
    bool use_healing_spells{};
    bool until_memorized{};
    std::optional<unsigned> wake_minute; // minutes since local midnight
};

struct InnRestResult
{
    std::chrono::minutes duration{};
    unsigned healing_spells{};
    bool recovered{};
    bool injured{};
};

// How the party tries a locked door: Bash is Strength (Athletics) by anyone
// conscious; Pick is Dexterity (Sleight of Hand) by a conscious Rogue, whose
// Thieves' Tools double the chance (LOCK-1) and Magic Lock Picks give
// Advantage (SECRET-1); Knock is the spell, cast by a member who has it
// prepared, and always opens it.
enum class DoorMethod
{
    bash,
    pick,
    knock
};

// One member's check against a locked door. The difficulty is the lock's, or
// lower for a Rogue picking it with Thieves' Tools.
struct DoorAttempt
{
    MemberId member{};
    rules::AbilityCheckRoll roll;
    int difficulty{};
    bool thieves_tools{};
    bool magic_lock_picks{}; // used up for Advantage on the check (SECRET-1)
};

// One member's d6 roll to find a secret door: found when the die is at most
// `needed` (SECRET-1).
struct SecretDoorRoll
{
    MemberId member{};
    int die{}, needed{};
};

// A typical early monster's Armor Class, which auto-equip rates weapons
// against (EQUIP-1) and a shop's hover tells the roll to hit.
inline constexpr int rated_armor_class = 13;

// What a shop's hover tells of an item for one member, rated as the party
// knows the item (an unidentified one by its plain stats) and as the member
// would hold it in place of what it holds now (EQUIP-1).
struct ItemPreview
{
    std::optional<rules::WeaponAttackView> attack; // a weapon's
    // Armor or a shield's Armor Class on the member, and the member's now.
    std::optional<int> armor_class;
    int armor_class_now{};
    // Armor Class falls as it gets better (the original rules).
    bool descending_armor_class{};
    unsigned weight_hundredths{};
};

enum class ItemAcquisition
{
    separate, // A new record, including a trade between characters.
    shop_or_loot,
    purchase,
    native_import // Keep the full inventory already present in an imported game.
};

// Which way auto-equip (EQUIP-1) settles a choice between a shield and a
// second hand on the weapon: each character's own setting, on its sheet.
enum class GearPreference : std::uint8_t
{
    defense, // the higher Armor Class first, then the higher damage
    damage   // the higher damage first, then the higher Armor Class
};

// What readying an item does when readied items stand in its way, holding
// its place or the hands it needs: the change is refused, as the original
// refuses it, or they are put away for it, as a click on the character sheet
// swaps them (#884). Where one of them may not be put away, such as a cursed
// one, all stay and the change is refused.
enum class TakenPlace : std::uint8_t
{
    refuse,
    swap
};

// Whether auto-equip puts on a magic item the party has not identified.
enum class UnidentifiedMagic : std::uint8_t
{
    equip,
    skip
};

// What auto-equip did with an item a member gained (EQUIP-1), by the names
// the party knows the items by.
struct GearChange
{
    MemberId member{};
    std::string name;                    // The member's.
    std::vector<std::string> equipped;   // The gained item first.
    std::vector<std::string> unequipped; // Items that went to the pack.
    // An alignment-bound sword (#267) that burned its taker for this much and
    // stayed in the pack; nothing was equipped.
    std::string burned_by;
    int burn_damage{};
};

struct PartyMember
{
    MemberId id{};
    Character character;
    std::string npc_source; // Empty for PCs; explicit campaign conversion identity for NPCs.
    rules::VitalState vitals;
    std::vector<std::uint64_t> equipped;
    unsigned morale{100};
    unsigned experience{};
    std::optional<std::uint64_t> last_rest_minutes;
    unsigned last_rest_subminute_milliseconds{};
    std::map<std::uint64_t, por::Equipment> item_sources;
    std::string creation_source; // Stable pool candidate identity, empty for authored PCs.
    // The level at which the member last bought a hall's experience; 0 for never.
    unsigned hall_experience_level{};
    bool quick{}; // The computer plays it in fights (Quick) until the player takes control.
    GearPreference gear_preference{GearPreference::defense};
    Purse personal_wealth{}; // Champions of Krynn Original character record.
    std::array<std::optional<std::vector<std::uint64_t>>, 2> equipment_sets;
};

// What a fight reports about one member's items. The report is cumulative: it
// gives what is left and what is readied now, not what the last command used.
// rules::CombatantView says what each field means.
struct FightItems
{
    bool equipment_destroyed{};
    bool curse_lifted{};
    std::vector<std::pair<std::string, unsigned>> thrown_gear_left;
    std::vector<std::pair<std::uint64_t, unsigned>> item_uses_left;
    std::vector<rules::BundleSpellUses> bundle_uses;
    std::optional<std::vector<std::uint64_t>> readied_items;
    std::vector<std::pair<std::uint64_t, int>> item_pluses;
    std::vector<std::uint64_t> uncursed_items;
    std::vector<rules::GainedItem> items_gained;

    [[nodiscard]] bool operator==(const FightItems &) const = default;
};

[[nodiscard]] FightItems reported_items(const rules::CombatantView &actor);

// The member as the report leaves it. The items the fight made are not added:
// CampaignParty::finish_combat() adds those, once the fight is over. Throws when
// the report has more of something left than the member carries, or has item
// uses and there is no game to read the items by.
[[nodiscard]] PartyMember member_after_fight(PartyMember member, const FightItems &items,
                                             const rules::RulesModule &rules,
                                             std::optional<GoldBoxGame> game);

struct HazardHit
{
    MemberId target{};
    rules::HazardAttackResult result;
};

// The most rewards a party may have claimed. Every fight won claims its loot
// and its experience, and the originals pay every fight with no limit
// (Pools of Darkness postcbt.pas DetermineLootExp and AwardExperience), so a
// whole campaign claims thousands. This is the save format's bound on a list.
inline constexpr std::size_t max_claimed_rewards = 65536;

struct PartyState
{
    std::vector<PartyMember> roster;
    std::array<MemberId, 8> slots{};
    MemberId next_id{1};
    PartySlot selected_slot{};
    MemberId leader{}; // Speaks for the party and buys in shops; 0 means the first member.
    Purse wealth{};    // Pooled for player purchases, including in Champions.
    // The current quote for one legacy pooled gem or jewel, pending Keep or Sell.
    std::array<unsigned, 2> pooled_appraisal_quotes{};
    // The steel a Champions saved game's bank held when its characters came
    // into Death Knights, 100 for each lot in its 4C33h, which Death Knights'
    // vault starts with (saveload.pas, LoadVault); 0 once the vault has it.
    std::uint32_t banked_steel{};
    bool quick_magic{};    // Members on Quick may cast spells.
    bool exit_only_save{}; // Chosen once when starting this campaign.
    std::uint64_t time_minutes{};
    // The minute Detect Magic ends; until then item lists mark magic items.
    std::uint64_t detect_magic_until{};
    // Friends (MAGIC-6): the member whose Charisma it raises, by how much, and
    // the minute it ends.
    MemberId friends_member{};
    int friends_bonus{};
    std::uint64_t friends_until{};
    // The minute Find Traps ends (MAGIC-6). The original's trap scripts in
    // Kovel Mansion and the Kobold Caves ask for it.
    std::uint64_t find_traps_until{};
    RandomState random_state{42};
    std::vector<std::string> claimed_rewards;
    unsigned subminute_milliseconds{};
    std::uint64_t next_combat_scope{1};
    std::uint64_t next_rest_session{1};
    std::optional<ShortRestSession> short_rest;
    std::optional<ShortRestSession> spell_rest; // Completed-rest choices, consumed once per member.
    std::optional<ShortRestSession>
        training_rest; // Rule-owned training replacements after spell choices.
    // The training_rest follows a Short Rest, which changes fewer choices.
    bool training_after_short_rest{};
    // The spell_rest follows a Short Rest: Memorize Spell changes one spell.
    bool spells_after_short_rest{};
    std::map<MemberId, std::vector<std::string>> spell_plans;
};

// How the party's eight positions are shared. Every DOS game keeps its
// members in one list: an NPC joins while fewer than eight are in it
// (AddCreatureToParty, mon_add), a player character while fewer than six of
// them are (the Add Character menu). A joining NPC stands after every
// member, as the games append it to their list, in one of the last two
// positions, the NPC positions, when it can. A developer tool's party of
// eight opens all eight to player characters.
enum class NpcPositions
{
    shared,
    open_to_player_characters
};

enum class ShopCurrency
{
    gold,
    steel,
    platinum
};

// How a spell cast, or an item used, outside a fight came out.
struct CampCasting
{
    bool worked{true};
    // The caster's own gear spoiled it (rules::CampMiscast).
    bool miscast{};

    explicit operator bool() const
    {
        return worked;
    }
};

struct LootAppraisal
{
    unsigned value{};
    bool known{};
    bool restricted{};
    std::vector<MemberId> eligible;
};

struct LootPickup
{
    std::size_t item;
    MemberId recipient;
};

using LootPlanner = std::function<std::vector<LootPickup>(const std::atomic_bool *)>;

// One shared campaign value store. Sessions share this owner, never separate PCs.
// While combat owns mutable vitals, roster/equipment/script mutations are barred.
enum class PackAction
{
    drop,
    halve,
    join
};

class CampaignParty
{
  public:
    // A party of characters alone, unless its rules are one original game's: it
    // holds no items, whose numbers only a game gives a meaning (game()).
    explicit CampaignParty(std::unique_ptr<rules::RulesModule> rules);
    CampaignParty(std::unique_ptr<rules::RulesModule> rules, GoldBoxGame game);
    // A game's party: its rules module and the character rules it makes and
    // keeps its characters by, both under the rules the game chose.
    CampaignParty(std::unique_ptr<rules::RulesModule> rules,
                  std::shared_ptr<const rules::CharacterRules> creation);
    CampaignParty(std::unique_ptr<rules::RulesModule> rules,
                  std::shared_ptr<const rules::CharacterRules> creation, GoldBoxGame game);

    // The game the party plays, by whose numbers its items' records are read
    // (item_conversion.h). Throws for a party made without one.
    [[nodiscard]] GoldBoxGame game() const;

    [[nodiscard]] const PartyState &state() const noexcept
    {
        return state_;
    }

    [[nodiscard]] const PartyMember &member(MemberId id) const;

    [[nodiscard]] MemberId selected() const
    {
        return state_.slots.at(state_.selected_slot.index);
    }

    void select(PartySlot slot);
    // The designated leader, or the first member when none is designated.
    [[nodiscard]] MemberId leader() const;
    void make_leader(MemberId id);
    // Quick combat, as in the original: the computer plays a member on Quick
    // until the player takes control of the party or, unless Quick is kept,
    // the fight ends (CombatDemo::keep_quick). Settings, so they change during
    // a fight too.
    void set_quick(MemberId id, bool on = true);
    void set_gear_preference(MemberId id, GearPreference preference);
    // A new look, such as another portrait, which a player may choose at any time.
    void set_appearance(MemberId id, por::CharacterAppearance appearance);
    void take_control();
    void set_quick_magic(bool on);

    void set_exit_only_save(bool on) noexcept
    {
        state_.exit_only_save = on;
    }

    // Whether a member forgets the memorized spells its readied gear no
    // longer gives slots for as the gear comes off (a Ring of Wizardry: the
    // game's option, on by default; rules::RulesModule).
    void forget_spells_past_worn_slots(bool on);
    // Whether an item handed to an NPC raises its morale, and one taken from
    // it lowers it, a point for each 100 gold pieces the item is worth (the
    // Options screen's Gifts to NPCs, off by default: no original does this,
    // though Pool of Radiance's manual says treasure "may help their morale").
    void gifts_raise_npc_morale(bool on) noexcept;
    // A member left on the field when the party flees is lost for good: dead
    // and out of the party (the original's rule).
    void lose(MemberId id);
    // A champion who lost a duel is left with 1 Hit Point, not dying (the
    // original engine's rule); a dead one stays dead.
    void recover_duelist(MemberId id);
    // Who speaks for the party now: the leader, or the first conscious member
    // when the leader is down. 0 when nobody can speak.
    [[nodiscard]] MemberId spokesman() const;
    MemberId add_pc(Character character, std::optional<rules::VitalState> saved = {});
    using ItemConversion = std::function<std::optional<por::Equipment>(const por::Equipment &)>;

    struct BroughtMoney
    {
        std::uint32_t platinum{}, gems{}, jewelry{};
        std::uint32_t copper{}, silver{}, electrum{}, gold{};
    };

    enum class ConvertedItems
    {
        unreadied,
        readied_as_they_were,
        left_behind
    };

    // DOS Load Game restores an existing group directly, bypassing the Add Character menu.
    enum class TransferRoster
    {
        individual,
        saved_party
    };

    // A member of another game's party brought into this one (Curse's Add
    // Character from Pool of Radiance), as this party's rules take it in:
    // its numbers, experience and items, and the platinum it starts with; its
    // money stays behind. Throws when the rules take in no one. A game that
    // renumbers the items it takes in (Treasures from Gateway) converts each
    // one, nothing for an item it cannot use, and takes them unreadied
    // unless told to keep them readied as they were (Pools of Darkness from
    // Secret).
    // `own_money`, when given, is the money the member keeps from its game in
    // place of the platinum it would start with (Treasures' option: a
    // Gateway character's own platinum, gems and jewelry; Pools of
    // Darkness's own rule for a Secret character).
    MemberId bring_across(const PartyMember &from, const ItemConversion &convert_item = {},
                          std::optional<BroughtMoney> own_money = std::nullopt,
                          ConvertedItems converted = ConvertedItems::unreadied,
                          TransferRoster roster = TransferRoster::individual);
    // A permanent NPC of the game before's winning party (winner_bank.h),
    // into one of the two NPC positions as an NPC, with its morale: its
    // numbers and items as bring_across takes a player character's, and no
    // money. Its source is `from_game`'s, so this game's own NPCs are never
    // taken for it (docs/PROJECT-REFERENCE.md, Winning NPCs). Throws for a player
    // character or when both NPC positions are taken.
    MemberId bring_npc_across(const PartyMember &from, std::string_view from_game,
                              const ItemConversion &convert_item = {},
                              ConvertedItems converted = ConvertedItems::unreadied,
                              TransferRoster roster = TransferRoster::individual);

    // The original games' Modify Character: whether the member's rules still
    // let its scores and Hit Points be changed (a player character, before
    // its first experience as its game counts it).
    [[nodiscard]] bool modifiable(MemberId id) const;
    // The draft Modify starts from: the member's creation draft, holding a
    // Buck Rogers member's record as it is now (game_record), with whatever
    // it has bought or been given since it was made.
    [[nodiscard]] rules::CharacterDraft modify_draft(MemberId id) const;
    // The member made again from `draft`, modify_draft() with Modify's
    // changes (rules::CharacterRules::modified) and name, at its new full Hit
    // Points; a Buck Rogers member keeps the Hit Points its changed record
    // has. Throws, changing nothing, unless the member is modifiable and the
    // draft keeps its race, gender, class and alignment.
    void modify(MemberId id, const rules::CharacterDraft &draft);

    // Developer tools only (dev_tools/party_tester): player characters may
    // also take the two NPC positions, so up to eight of them fight. A game
    // party never allows it, and no save holds such a party.
    void open_npc_positions_to_player_characters() noexcept
    {
        npc_positions_ = NpcPositions::open_to_player_characters;
    }

    // How an NPC's record finds it as it joins: its experience and its
    // current Hit Points (Secret's AddCreatureToParty takes the record whole).
    struct RecordedStanding
    {
        unsigned experience{};
        int hit_points{};
    };

    // An NPC joins as `converted`, at full Hit Points with no experience, or
    // as its record `standing` has it. One who is in the roster already
    // rejoins as it is.
    MemberId recruit(std::string source, Character converted, unsigned morale = 100,
                     std::optional<RecordedStanding> standing = std::nullopt);
    // Whether an NPC could join: fewer than eight members are in the party.
    [[nodiscard]] bool has_room_for_npc() const;
    // Whether a player character could join: fewer than six of them and
    // fewer than eight members are in the party.
    [[nodiscard]] bool has_room_for_player_character() const;
    // Simulacrum from camp (LEVELS-3): `action`, one of the caster's camp
    // actions for the spell, makes a copy of `original` named `name` that
    // joins the party in an NPC position. The caster's earlier simulacrum is
    // destroyed; twelve hours pass. Atomic.
    MemberId create_simulacrum(MemberId caster, MemberId original, std::string_view action,
                               std::string name);
    // Whether the member is a simulacrum, which gains no levels.
    [[nodiscard]] bool is_simulacrum(MemberId id) const;
    // Reincarnate from camp (LEVELS-5): the species of the body the next
    // casting forms. The dice are read, not spent, until reincarnate().
    [[nodiscard]] std::string reincarnation_species() const;
    // `action`, one of the caster's camp actions for Reincarnate, gives the
    // dead `target` a body of reincarnation_species() (reincarnation_draft()),
    // with that species' `choices` and `appearance`; Raise Dead's offering is
    // paid. Atomic.
    void reincarnate(const rules::CharacterRules &creation, MemberId caster, MemberId target,
                     std::string_view action, ReincarnationChoices choices,
                     por::CharacterAppearance appearance);
    void rejoin(MemberId id);
    void remove(MemberId id);
    // The name a script writes into the member's record, which it keeps
    // (Curse's rakshasa joins as Tirsheya, ECL6:66 0x8A1F).
    void rename(MemberId id, std::string name);
    // Moves a member of the party, a player character or an NPC, to `place`
    // (from 0) among its members, the others keeping their order. A fight
    // stands the party in this order, the first half in the front rank
    // (PLACE-1). The members change positions; none is emptied or filled.
    void move_member(MemberId id, std::size_t place);
    [[nodiscard]] std::vector<rules::EquipmentChoice> equipment_choices(MemberId id,
                                                                        std::uint64_t item) const;
    // An alignment-bound sword (#267) taken up by a member of another
    // alignment stays in the pack and burns the member for its damage, which
    // is returned; otherwise nothing is returned.
    std::optional<rules::HazardAttackResult>
    equip(MemberId id, std::uint64_t item,
          rules::EquipmentOperation operation = rules::EquipmentOperation::equip,
          TakenPlace taken_place = TakenPlace::refuse);
    // Readies an item an original game's save has readied, as its load does:
    // what readying it does to its bearer (stone, a burn) was done there.
    void ready_as_saved(MemberId id, std::uint64_t item);
    void unequip(MemberId id, std::uint64_t item);
    void save_equipment_set(MemberId id, unsigned slot);
#ifndef PRODUCTION_BUILD
    enum class TestSpellGrant
    {
        until_cast,
        permanent
    };

    // Readies every spell of the member's classes, of any level. The count is
    // 0, and nothing changes, for a member whose classes cast none.
    [[nodiscard]] unsigned enable_all_test_spells(MemberId member, TestSpellGrant grant);
    void add_gold_for_testing(std::uint32_t gold);
    [[nodiscard]] unsigned level_up_for_testing(MemberId member);
    // Adds exactly `amount` to the member's experience, without the share its
    // rules would make of an award. Throws, adding none, for a member who gains
    // no experience and past the most the rules can count.
    void give_experience_for_testing(MemberId member, unsigned amount);
    // Makes `change` to the member while `combat`, this party's fight, goes
    // on, and has the fight take the member as it is then. Throws, leaving
    // the party as it was, when either refuses.
    void change_fighting_member_for_testing(rules::CombatSession &combat, MemberId member,
                                            const std::function<void()> &change);
#endif
    void load_equipment_set(MemberId id, unsigned slot);
    [[nodiscard]] const std::vector<std::uint64_t> &equipment_set(MemberId id, unsigned slot) const;
    // Why equip() or unequip() would refuse this change now, in the words it
    // throws; none when it would go through. Changes nothing.
    [[nodiscard]] std::optional<std::string>
    equipment_refusal(MemberId id, std::uint64_t item, rules::EquipmentOperation operation,
                      TakenPlace taken_place = TakenPlace::refuse) const;
    [[nodiscard]] rules::EquipmentInfo equipment_info(MemberId id, std::uint64_t item) const;
    // The party's gold pays; the item goes to the member. The first asks
    // the item's stored value, the second the shop's `price`.
    void purchase(MemberId id, const por::Equipment &item);
    // As above at `price` in shop currency, a shop's own price for the item (Secret's
    // price levels), the item keeping its value.
    void purchase(MemberId id, const por::Equipment &item, std::uint64_t price);
    // The member picks up `item` for nothing, from a treasure. Throws when
    // it would take the member past its carrying capacity.
    void take_item(MemberId id, const por::Equipment &item,
                   ItemAcquisition acquisition = ItemAcquisition::separate);
    [[nodiscard]] LootAppraisal appraise_loot(const por::Equipment &item,
                                              const SaleMarket &market) const;
    // Capture everything the search reads before handing it to a worker.
    [[nodiscard]] LootPlanner plan_loot(std::span<const por::Equipment> items,
                                        const SaleMarket &market, bool eligible_only) const;
    [[nodiscard]] std::vector<std::size_t> collect_loot(std::span<const por::Equipment> items,
                                                        std::span<const LootPickup> pickups);
    // The indices actually assigned. Existing inventory and selection remain in place.
    [[nodiscard]] std::vector<std::size_t> take_all_loot(std::span<const por::Equipment> items,
                                                         const SaleMarket &market,
                                                         bool eligible_only);
    // What the member carries weighs, in hundredths of a pound: each item at
    // the rules' weight, or at its original record's (ten coins to the pound)
    // when the rules give none. Coins weigh nothing.
    // Weight of a single inventory record in hundredths of a pound.
    [[nodiscard]] unsigned
    inventory_item_weight(const PartyMember &member, const InventoryItem &item,
                          std::optional<unsigned> remaining = std::nullopt) const;
    [[nodiscard]] unsigned carried_weight(MemberId id) const;
    [[nodiscard]] rules::InventoryLoad
    inventory_load(MemberId id, const rules::CombatantView *combatant = nullptr) const;
    // The most the member can carry, in pounds.
    [[nodiscard]] unsigned carrying_capacity(MemberId id) const;
    // Whether the member could use `item` fully (the rules' can_use_item):
    // a shop or a treasure shows the rest in dark red.
    [[nodiscard]] bool can_use(MemberId id, const por::Equipment &item) const;
    // Whether `item` is armor or a shield that would not raise the member's
    // Armor Class in place of the armor or shield it wears, judged as
    // auto-equip judges it (EQUIP-1): Scale Mail on a Barbarian whose
    // Unarmored Defense is as good. A shop shows such an item in gray.
    [[nodiscard]] bool adds_no_armor_class(MemberId id, const por::Equipment &item) const;
    [[nodiscard]] bool adds_no_armor_class(MemberId id, const InventoryItem &item) const;
    [[nodiscard]] ItemPreview preview(MemberId id, const por::Equipment &item) const;
    // The rules keys of the gear the member has readied, as profile() gives
    // them to the rules: one for each of PartyMember::equipped, in its order,
    // then any the party adds. For a sheet that explains the profile's
    // numbers (rules::SheetDisplayRules).
    [[nodiscard]] std::vector<std::string> readied_gear(MemberId id) const;
    // The member's gear as the party knows it with a weapon it carries in
    // place of the one it holds, the weapon last, as preview() tries an
    // item: nothing is readied. A bow or crossbow has the first arrows or
    // quarrels the member carries for it before it, where none it shoots
    // are readied. Empty when the item is no weapon.
    [[nodiscard]] std::vector<std::string> gear_with_weapon(MemberId id, std::uint64_t item) const;
    // Where the rules put an original item: a weapon, armor, a shield, worn
    // or carried; a shop's filter sorts its stock by it.
    [[nodiscard]] rules::EquipmentSlot equipment_slot(const por::Equipment &item) const;
    // Auto-equip (EQUIP-1): a melee weapon, armor, shield or worn item (a
    // ring, bracers, a cloak, gauntlets, a necklace or boots) the member just
    // gained goes on when the gear it makes rates better than what the
    // member wears, by the member's gear preference, and a worn item in a free
    // place unless it rates worse; whatever it replaces goes to the pack. Untrained armor, armor
    // the member lacks the Strength for, a known cursed item and, when asked, an unidentified magic
    // item stay in the pack. Nothing is returned when nothing changed.
    [[nodiscard]] std::optional<GearChange> auto_equip(MemberId id, std::uint64_t item,
                                                       UnidentifiedMagic unidentified);
    // Reads a Manual of Bodily Health the member carries (MAGIC-3):
    // Constitution and its maximum rise by 2, Hit Points with the new maximum,
    // and the book's magic is spent.
    void read_manual(MemberId id, std::uint64_t item);
    // Drinks one of a potion stack the member carries, outside combat (MAGIC-3).
    CampCasting drink_potion(MemberId id, std::uint64_t item);
    // Spends a charge of a Wand of Secrets the member carries, outside combat
    // (SECRET-1). Throws when the wand has none left or the member cannot act.
    void use_wand_of_secrets(MemberId id, std::uint64_t item);
    // Quotes, purchases and sales use the store's currency. Training and
    // other services continue to use the campaign's ordinary price coin.
    [[nodiscard]] ShopCurrency shop_currency() const;
    [[nodiscard]] CoinRates shop_rates() const;
    [[nodiscard]] std::uint64_t shop_balance() const;
    [[nodiscard]] unsigned identification_fee() const;
    // The shop's ID: for the game's fee from the purse, any item's hidden name
    // words are revealed, as in the original. False when there were none.
    [[nodiscard]] bool identify_at_shop(MemberId id, std::uint64_t item);
    // What the shop in `market` offers for an item the member carries, in
    // shop currency, for the share of a stack still carried (shop_offer, SELL-1).
    // The higher Charisma modifier of the member and the leader bargains. An
    // item with no original record, such as a scroll a member wrote, is worth
    // nothing.
    [[nodiscard]] unsigned sale_offer(MemberId id, std::uint64_t item,
                                      const SaleMarket &market) const;
    // The shop's Sell: the whole entry goes, taken off first when equipped,
    // and the party receives the quoted amount in shop currency.
    // Throws, changing nothing, for a cursed item, worn or packed (SELL-1),
    // under the original rules only for a worn one.
    [[nodiscard]] unsigned sell(MemberId id, std::uint64_t item, const SaleMarket &market);
    void sell_for(MemberId id, std::uint64_t item, Coin coin, unsigned offer);
    [[nodiscard]] ShopSale sell_with_receipt(MemberId id, std::uint64_t item,
                                             const SaleMarket &market);
    // Restores the stack to the seller's pack and takes back the sale's coins.
    // If either side cannot be restored, nothing changes.
    [[nodiscard]] std::uint64_t undo_shop_sale(const ShopSale &sale);
    // Drop: the whole entry is gone for good, taken off first when equipped.
    // Throws, changing nothing, for a cursed item as sell() does.
    [[nodiscard]] std::string pack_action_refusal(MemberId id, std::uint64_t item,
                                                  PackAction action) const;
    bool change_combat_pack(rules::CombatSession &combat, MemberId id, std::uint64_t item,
                            PackAction action, std::optional<unsigned> retained = std::nullopt);
    void drop(MemberId id, std::uint64_t item);
    // Join matching unequipped stacks, up to 255 per stack. An equipped
    // stack or an item without a compatible partner cannot be joined.
    void join_like_items(MemberId id, std::uint64_t item);
    // Secret and UA JOIN use the game's type-73 template for the new bundle.
    [[nodiscard]] bool joins_scrolls(MemberId id, std::uint64_t item) const;
    void join_scrolls(MemberId id, std::uint64_t item, const por::ItemTemplate &bundle_type);
    std::uint64_t halve_item(MemberId id, std::uint64_t item);
    // Leave the requested quantity in the original entry and return the new entry's ID.
    std::uint64_t split_item(MemberId id, std::uint64_t item, std::optional<unsigned> retained);
    [[nodiscard]] bool can_trade_item(MemberId donor, std::uint64_t item) const;
    [[nodiscard]] bool trade_loses_scribing(MemberId donor, std::uint64_t item) const;
    void trade_item(MemberId donor, std::uint64_t item, MemberId recipient);
    // The party's coins' rates, by its rules, and what its purse is worth in
    // gold at them.
    [[nodiscard]] CoinRates coin_rates() const;
    [[nodiscard]] std::uint64_t purse_gold() const;
    // Curse's and Secret's ROB of the member's items (eclmenu.pas, RobItems):
    // each goes, readied or not, when 1d100 is at most `chance_percent`, 50
    // less for an item heavier than 24 coins and 90 less for one heavier
    // than 255.
    void rob_items(MemberId id, unsigned chance_percent);
    // The original's DESTROY ITEMS (Curse's opcode 0x40): every item of this
    // original type the party's members carry is gone, cursed or not.
    void destroy_items(std::uint8_t type);
    // Treasures' FIND NAMED ITEM and TAKE NAMED ITEM, and Gateway's FIND ITEM
    // and DESTROY ITEMS: whether a member carries an item of the original type
    // (0 for any) whose three name words are these, the first word first (a
    // last word of 0 matches any name); with `take`, the first such item is
    // gone.
    [[nodiscard]] bool find_named_item(std::uint8_t type, std::array<std::uint8_t, 3> words,
                                       bool take);
    void set_wealth(Purse wealth);
    // The steel a Champions save's bank held, as its characters come in
    // (PartyState::banked_steel); and that steel, taken as Death Knights'
    // vault starts with it, which leaves none.
    void bank_steel(std::uint32_t steel);
    [[nodiscard]] std::uint32_t take_banked_steel();
    // Money a joining character brings; throws if the party purse cannot hold it.
    void add_coins(Coin coin, std::uint32_t count, MemberId owner = {});
    [[nodiscard]] bool uses_personal_wealth() const;
    void set_personal_wealth(MemberId owner, const Purse &amount);
    // Assign pooled money from older Champions saves in party order.
    static void distribute_champions_wealth(PartyState &state);
    // Quote a pooled gem or jewel in the game's appraisal currency. Keep the quote
    // with the pooled item until a confirmed Keep or Sell consumes it.
    [[nodiscard]] unsigned appraise_gem(Coin kind, GoldBoxGame game, bool quote_only = false);
    [[nodiscard]] unsigned appraise_valuable(MemberId owner, std::uint64_t item);
    [[nodiscard]] bool unappraised_valuable(MemberId owner, std::uint64_t item) const;
    // Each living member gains `amount`, or only `only` when it is given (a
    // duel's champion, as the original's other members stand aside).
    void award_experience(unsigned amount, std::string reward_id, MemberId only = {});
    void award_experience(unsigned amount, std::string reward_id,
                          std::span<const MemberId> recipients);
    // A script's gift of experience (Secret's AWARD EXPERIENCE): each living
    // member, or only `only`, gains `amount` divided among its own classes,
    // with no bonus for its prime scores.
    void grant_script_experience(unsigned amount, MemberId only = {});
    void grant_script_experience(unsigned amount, std::span<const MemberId> recipients);
    // A member's share of a fight's experience as its rules give it (the
    // original's bonus for prime scores, divided among its classes);
    // nothing for a dead member.
    void grant_experience_share(unsigned amount, MemberId id);
    void grant_experience_shares(unsigned amount, std::span<const MemberId> recipients);
    // The first member who can cast this spell out of a fight casts it (a
    // script's SPELL); or only `only`, when a script chose the caster.
    // None when the chosen member (or the party) cannot cast it.
    [[nodiscard]] std::optional<MemberId> cast_exploration_spell(std::string_view spell,
                                                                 MemberId only = {});
    // A training hall's experience session: half the experience between the
    // member's level and the next, once per level, paid in the party's gold.
    [[nodiscard]] ExperienceOffer experience_offer(MemberId id, TrainingHall hall) const;

    // Training under rules that train at halls (the original's): the member's
    // classes this hall would raise a level now, or why it turns the member
    // away.
    struct HallTraining
    {
        TrainingDenial denial{TrainingDenial::none};
        std::vector<std::string> classes;
        // What the hall asks for that training, in gold.
        std::uint32_t fee{};
    };

    // The class mask of one of New Phlan's halls under rules that train at
    // halls: its script's classes (original_class_mask) and, at the Clerics'
    // hall, the Paladins of Pool of Radiance while its creation offers them
    // (the game's Enable Paladins option). The hall's greeting, its list of
    // members and its training all read this one mask.
    [[nodiscard]] unsigned hall_class_mask(TrainingHall hall) const;
    // The classes one of New Phlan's halls trains, of those a character can
    // have under the party's rules.
    [[nodiscard]] std::vector<std::string> classes_trained(TrainingHall hall) const;
    [[nodiscard]] HallTraining hall_training(MemberId id, TrainingHall hall) const;
    // The same at a hall of the later games, made of its script's class mask
    // (original_mask_classes).
    [[nodiscard]] HallTraining hall_training(MemberId id, unsigned class_mask) const;
    // Pays the fee and trains the member: a level in the classes
    // hall_training() names, a magic-user's learning `spells` (one). Atomic:
    // throws, changing nothing, when the hall cannot.
    void train_at_hall_level(MemberId id, TrainingHall hall, std::vector<std::string> spells);
    void train_at_hall_level(MemberId id, unsigned class_mask, std::vector<std::string> spells);
    // Pool of Radiance's training under STING (chargen.pas, TrainingMenu with
    // stingMode): free, whatever the member's state, the hall's classes and
    // its experience, in each class its race's limit and the experience
    // table let rise. None when no class can.
    [[nodiscard]] HallTraining sting_training(MemberId id) const;
    // Trains the member a level in the classes sting_training() names, a
    // magic-user's learning `spells` (one); the experience stays, cut short
    // of the level after next as any training cuts it. Atomic: throws,
    // changing nothing, when no class can rise.
    void train_by_sting(MemberId id, std::vector<std::string> spells);
    // Rules-provided petitions at an Original Rules hall, recorded for save replay.
    [[nodiscard]] rules::TrainingChoiceGroup hall_lessons(MemberId id, unsigned class_mask) const;
    void train_hall_lesson(MemberId id, unsigned class_mask, const std::string &grant);
    // Whether the member has the experience and the state to gain a level,
    // wherever the rules let it.
    [[nodiscard]] bool ready_to_advance(MemberId id) const;
    // Whether a living character, of this party or saved to the Character
    // Pool for it, has the experience for a level it has not gained. A fight
    // or a rest keeps the level waiting, and ready_to_advance() false.
    [[nodiscard]] bool level_due(const PartyMember &character) const;
    // Atomic: throws, changing nothing, unless experience_offer() allows it.
    void buy_experience(MemberId id, TrainingHall hall);
    // Why the hall cannot teach the member a skill now; none when it can. The
    // fee of each lesson is checked when it is bought.
    [[nodiscard]] TrainingDenial skill_training_denial(MemberId id, TrainingHall hall) const;
    // The skills and Expertise the hall teaches the member, as whole grants.
    [[nodiscard]] rules::TrainingChoiceGroup skill_lessons(MemberId id, TrainingHall hall) const;
    // One lesson per level, paid in the party's gold. Atomic.
    void train_skill(MemberId id, TrainingHall hall, const std::string &grant);
    [[nodiscard]] bool can_advance(MemberId id) const;
    // The classes the member's next level may be taken in (MULTI-1); one it
    // does not qualify for is unavailable.
    [[nodiscard]] std::vector<rules::AdvancementOption> advancement_classes(MemberId id) const;
    [[nodiscard]] rules::AdvancementOptions
    advancement_options(MemberId id, const rules::AdvancementChoice &choice = {}) const;
    [[nodiscard]] rules::AdvancementChoice default_advancement(MemberId id) const;
    [[nodiscard]] PartyMember preview_advancement(MemberId id,
                                                  const rules::AdvancementChoice &choice) const;
    void advance(MemberId id, const rules::AdvancementChoice &choice);
    // Keeps a change the rules make on the member for good, outside a level
    // (the original rules' refused proposal in Treasures' romance), as a
    // spell's lasting change is kept. Atomic.
    void keep_lasting_change(MemberId id, const rules::AdvancementChoice &change);
    // Keeps a human's change of class (Curse's ChangeClass), as a lasting
    // change, then puts away each readied item the member's classes may no
    // longer use, unless it is cursed. Atomic.
    void keep_class_change(MemberId id, const rules::AdvancementChoice &change);
    // Roll and commit a module-defined scripted drain atomically.
    [[nodiscard]] bool drain_level(MemberId id);
    // Long Rest spell choices for a member offered them by the completed rest,
    // by the slots its readied gear allows.
    [[nodiscard]] rules::SpellChoiceOptions spell_choice_options(MemberId id) const;
    [[nodiscard]] const std::vector<std::string> &spell_plan(MemberId id) const;
    void set_spell_plan(MemberId id, std::vector<std::string> prepared);
    void apply_available_spell_plans();
    // The member's sheet as its readied gear makes it (rules::EquipmentRules::sheet_as_worn).
    [[nodiscard]] rules::CharacterSheet sheet_as_worn(const PartyMember &member) const;
    [[nodiscard]] rules::CharacterSheet spell_target_as_worn(const PartyMember &member) const;
    // The rest the pending spell choices follow: a Long Rest, or a Short Rest
    // for Memorize Spell.
    [[nodiscard]] rules::SpellChoiceContext rest_spell_context() const;
    [[nodiscard]] PartyMember preview_spell_choices(MemberId id, const rules::SpellChoices &) const;
    void choose_spells(MemberId id, const rules::SpellChoices &);
    void keep_rest_spells(MemberId id);
    [[nodiscard]] PartyMember preview_rest_training(RestTicket, MemberId,
                                                    std::span<const std::string>) const;
    void replace_rest_training(RestTicket, MemberId, std::span<const std::string>);
    void keep_rest_training(RestTicket, MemberId);
    // Atomic original loot delivery. A full party purse leaves it unclaimed.
    [[nodiscard]] bool award_loot(const std::array<unsigned, 7> &wealth,
                                  const std::vector<por::Equipment> &items, std::string reward_id);
    [[nodiscard]] bool rest();
    // The campaign service must first approve the location and interruption profile.
    [[nodiscard]] std::vector<MemberRestInfo> rest_info(RestKind kind) const;
    // A rest completes in one step; an interrupted rest is never started here.
    [[nodiscard]] std::optional<RestResult> rest(RestKind kind);
    // A long rest of `length`, for rules that rest any length
    // (rests_any_length): five minutes to 99 days, 23 hours and 55 minutes.
    // It goes on as its members scribe and memorize (choose_spells). Throws
    // for other rules or lengths. The automatic healing plan can run
    // longer than the manual menu allows.
    [[nodiscard]] std::optional<RestResult> rest(std::chrono::minutes length,
                                                 bool automatic_healing = false);
    // The rest whose spells are being chosen is interrupted `since_start`
    // after it began, under rules that rest any length: it goes on no
    // later, and a member gets only the spells its preparation finished by
    // then. Interrupted as its own time ends, a member who finished none is
    // asked for none. Throws when no such rest waits or the interruption
    // comes before its end.
    void interrupt_rest_at(std::chrono::minutes since_start);
    // How long, from its start, the rest whose spells are being chosen may
    // go on: until the longest preparation of a member who memorized all its
    // slots anew and scribed what it marked; the rest's own length when that
    // is shorter, or when no rest waits for its spells.
    [[nodiscard]] std::chrono::minutes longest_rest_to_memorize() const;
    // The rest the camp proposes, for rules that rest any length: the
    // party's longest preparation for its scribing and for memorizing again
    // the spells its members cast (camp.pas, RestForSpellPrep), or a day
    // when there is none to make.
    [[nodiscard]] std::chrono::minutes proposed_rest() const;
    [[nodiscard]] std::string unfinished_spell_preparation() const;
    // Whole days required by the members able to regain hit points by resting.
    [[nodiscard]] std::chrono::minutes proposed_healing_rest() const;
    InnRestResult preview_inn_rest(const InnRestRequest &request, unsigned minute_of_day);
    InnRestResult preview_camp_rest(const InnRestRequest &request, unsigned minute_of_day);
    InnRestResult rest_at_camp(const InnRestRequest &request, unsigned minute_of_day,
                               std::optional<std::chrono::minutes> interrupted = std::nullopt);
    InnRestResult rest_at_inn(const InnRestRequest &request, unsigned minute_of_day);

    // How long, from its start, the last rest whose spells were chosen went
    // on for them (rests_any_length), so a camp rolls its encounters over
    // that time and not over a cure cast meanwhile; 0 before one ends.
    [[nodiscard]] std::uint64_t last_rest_minutes() const noexcept
    {
        return last_rest_minutes_;
    }

    // Spends Hit Dice one at a time until the member is at full HP or out of dice.
    [[nodiscard]] std::vector<rules::HitDieResult> heal_with_hit_dice(RestTicket ticket,
                                                                      MemberId id);
    [[nodiscard]] rules::Message recover_rest_choice(RestTicket ticket, MemberId id,
                                                     std::string_view choice);
    void finish_short_rest(RestTicket ticket);
    // Whether a temple's service would help an active member (TEMPLE-1);
    // Remove Curse also helps one bound to a cursed item or, under the original
    // rules, carrying one.
    [[nodiscard]] bool temple_service_helps(MemberId target, rules::TempleService service) const;
    // A statue can be selected for Stone to Flesh even when its worn gear prevents the cure.
    [[nodiscard]] bool stone_to_flesh_blocked(MemberId target) const;
    // A temple casts the service on an active member it would help, paid
    // from the party's gold.
    void temple_service(MemberId target, rules::TempleService service, std::uint32_t price_gp);
    void repair_at_temple();
    // An attack from outside combat, such as an arrow trap, on a random active
    // conscious member, or on anyone when the attack picks so; nothing when
    // none is conscious or the one picked cannot be harmed.
    [[nodiscard]] std::optional<HazardHit> hazard_attack(const rules::HazardAttack &attack);
    // The same on an active member a script chose, such as a fall down a well;
    // nothing when that member is already down, unless the attack harms the
    // fallen, or dead.
    [[nodiscard]] std::optional<rules::HazardAttackResult>
    hazard_attack(MemberId target, const rules::HazardAttack &attack);
    // The chance in percent that the member climbs a sheer wall (CADORNA-1).
    [[nodiscard]] unsigned climbing_chance(MemberId id) const;
    // The chance in percent that the member picks a lock or disarms a trap
    // with a DC 15 Dexterity (Sleight of Hand) check: a conscious Rogue only,
    // doubled with Thieves' Tools (LOCK-1, KOVEL-1).
    [[nodiscard]] unsigned thieves_tools_chance(MemberId id) const;
    // A script turns the member to stone (RulesModule::turn_to_stone).
    void turn_to_stone(MemberId id);
    // What the member, with its readied gear, adds to a saving throw of this
    // ability out of a fight; none under rules whose saves are their own
    // numbers (RulesModule::saving_throw_bonus).
    [[nodiscard]] std::optional<int> saving_throw_bonus(MemberId id, rules::Ability ability) const;
    // The chance in percent that the member forces a door of this difficulty
    // with a Strength (Athletics) check.
    [[nodiscard]] unsigned bash_chance(MemberId id, int difficulty) const;
    // The member's current Hit Point maximum, raised by Aid.
    [[nodiscard]] int hit_point_maximum(MemberId id) const;
    // A Buck Rogers member's record as it is now (buck_rogers_characters.h):
    // what its last fight, shop or training left in its vitals, else its
    // creation's; empty for a member of another game.
    [[nodiscard]] std::string game_record(MemberId id) const;
    // Keeps a Buck Rogers member's record as the game changed it; its Hit
    // Points and death follow the record's.
    void keep_game_record(MemberId id, std::string record);
    // Publish the two prepared records of a native crew trade together.
    void keep_game_record_pair(MemberId first, std::string first_record, MemberId second,
                               std::string second_record);
    // Every living member's Hit Points to its maximum.
    void heal_living_members();
    // Every member alive and well at its Hit Point maximum: the dead raised
    // and statues freed, at no cost (Curse's win, eclvm.pas EclProgram 8, and
    // Gateway's PROGRAM 12h); true when any member was not.
    bool restore_every_member();
    // The effects of the game record an NPC joined from (LoadCreatureData),
    // but those its race, classes and worn gear already give it.
    void keep_record_effects(MemberId id, std::span<const por::EffectRecord> effects);
    // Up to `amount` Hit Points back to a living member, short of its
    // maximum (Treasures' Fix); the Hit Points given.
    [[nodiscard]] int restore_hit_points(MemberId id, int amount);
    // The member's status effects, such as Aid or a used Relentless Endurance.
    [[nodiscard]] std::vector<rules::StatusEffectView> status_effects(MemberId id) const;
    // Spells and features an active member can use outside combat (CLASS-3).
    [[nodiscard]] std::vector<rules::CampAction> camp_actions(MemberId id) const;
    // The spells the member has memorized and not cast, by id, a copy each.
    [[nodiscard]] std::vector<std::string> memorized_spells(MemberId id) const;
    [[nodiscard]] bool camp_action_needs_confirmation(MemberId target,
                                                      std::string_view action) const;
    // Atomic: on a throw nothing changes.
    CampCasting use_camp_action(MemberId user, MemberId target, std::string_view action,
                                bool confirmed = false);
    // The first active member who can cast Identify now, if any. Identify is
    // cast on an item, so camp_actions() leaves it out.
    [[nodiscard]] std::optional<MemberId> identifier() const;
    // Identify, cast by `caster` on an item `holder` carries. False when the
    // item hid nothing; the spell slot is spent either way.
    [[nodiscard]] bool cast_identify(MemberId caster, MemberId holder, std::uint64_t item);

    // Whether Detect Magic is in effect: item lists mark magic items.
    [[nodiscard]] bool detecting_magic() const;

    // Whether Detect Magic would sense the member's item: an enchantment, a
    // curse, charges or a spell.
    [[nodiscard]] bool magical(MemberId id, std::uint64_t item) const;
    // The spells the member can read outside combat from a scroll it carries
    // (MAGIC-6). Each action's id names the spell's place on the scroll.
    [[nodiscard]] std::vector<rules::CampAction> scroll_actions(MemberId id,
                                                                std::uint64_t item) const;
    // Reads a carried scroll on `target` without changing readied equipment. A spell for the whole
    // party ignores the target. The spell leaves the scroll, and a scroll with none left
    // is gone. It has not worked when the reading failed (Use Magic Device's Arcana check)
    // and the spell was lost to no effect. Atomic: on a throw nothing changes.
    CampCasting read_scroll(MemberId reader, std::uint64_t item, MemberId target,
                            std::string_view action, bool underwater = false);
    [[nodiscard]] CampCasting read_shopkeeper_scroll(MemberId reader, std::uint64_t item,
                                                     std::string_view action);
    // A spell on a scroll the member can copy into its spellbook now: its place
    // on the scroll and its level.
    using ScrollCopy = rules::ScrollCopy;
    [[nodiscard]] std::vector<ScrollCopy> copyable_spells(MemberId id, std::uint64_t item) const;
    // Copies a spell from a scroll the member carries into its spellbook
    // (MAGIC-6): it takes a bottle of Magic Ink of the spell's level or higher
    // the member carries and two hours for each spell level, and the spell
    // leaves the scroll. Under the original rules it takes no ink: the spell
    // is marked, and scribed as the member's next day's rest ends, which lasts
    // at least the party's longest preparation (camp.pas, CampScribeMenu,
    // CampSpellPrepTime; gametime.pas, CheckScribeDone).
    void copy_scroll_spell(MemberId id, std::uint64_t item, unsigned entry);
    // Why the inventory's Use offers no Cast for a scroll's spell.
    enum class ScrollCastRefusal : std::uint8_t
    {
        none,
        combat_only, // the spell is read only in a fight
    };

    // A spell the member reads on a scroll it carries, as the inventory's Use
    // offers it outside combat (MAGIC-6).
    struct ScrollUse
    {
        std::string spell; // its id
        std::string name;  // as ScrollCopy's
        unsigned level{};
        // The available casting actions, several for a spell cast in more
        // than one way; none while cast_refusal says why.
        std::vector<rules::CampAction> casts;
        ScrollCastRefusal cast_refusal{};
        // copy_scroll_spell()'s entry, while copy_refusal is none.
        unsigned copy_entry{};
        rules::ScrollCopyRefusal copy_refusal{};
    };

    // What Use offers for each spell on a scroll the member carries, a spell
    // the scroll holds twice once; none when the member cannot read the
    // scroll, or for an item that is no scroll.
    [[nodiscard]] std::vector<ScrollUse> scroll_uses(MemberId id, std::uint64_t item,
                                                     bool with_shopkeeper = false) const;
    // The spells the member can write on a scroll now (MAGIC-6), with a
    // bottle of Magic Ink it carries.
    [[nodiscard]] std::vector<rules::ScrollWriting> writable_spells(MemberId id) const;
    // Writes a scroll of one spell (MAGIC-6): it takes a bottle of Magic Ink
    // of the spell's level or higher the member carries and two hours for each
    // spell level, and no spell slot. The Camp dialog offers it.
    void write_scroll(MemberId id, std::string_view spell);
    // The member's Charisma as the party's spokesman, with Friends (MAGIC-6).
    [[nodiscard]] int reaction_charisma(MemberId id) const;

    // Whether Find Traps is in effect (MAGIC-6).
    [[nodiscard]] bool finding_traps() const;

    // Eligible active members, in party order, try once each until one meets
    // the difficulty. Returns every attempt; the door opens if the last succeeded.
    [[nodiscard]] std::vector<DoorAttempt> try_door(DoorMethod method, int difficulty);
    [[nodiscard]] bool can_try_door(DoorMethod method) const;
    // The original's search for a secret door (SECRET-1): each conscious
    // active member in party order rolls a d6 and finds it on 1 while the
    // party searches, an elf on 1 or 2, or not at all otherwise, an elf on 1.
    // Rolls stop at the first find; the door is found if the last succeeded.
    [[nodiscard]] std::vector<SecretDoorRoll> search_for_secret_door(bool searching);
    // Minutes, seconds and milliseconds all convert; a bare number does not
    // (Effective C++ Item 18).
    void advance_time(std::chrono::milliseconds elapsed);

    [[nodiscard]] std::uint64_t time_hours() const noexcept
    {
        return state_.time_minutes / 60;
    }

    [[nodiscard]] rules::CharacterProfile profile(MemberId id) const;
    [[nodiscard]] rules::AbilityCheckModifier ability_check(MemberId id, rules::Ability ability,
                                                            std::string_view skill = {}) const;
    [[nodiscard]] rules::RecoveryInfo recovery_info(MemberId id) const;
    // Applies the selected character's HP and coin changes. Original Champions
    // reads that character's own seven counts. Other titles use script_coins()
    // to settle a script's denominations against the pooled purse.
    // The cells are Pool of Radiance's, moved to where `game` keeps them.
    [[nodiscard]] std::optional<CoinExchange>
    read_character(PartySlot slot, const por::EclMachine &vm,
                   GoldBoxGame game = GoldBoxGame::pool_of_radiance);

    [[nodiscard]] PartyState checkpoint() const
    {
        return state_;
    }

    void restore(PartyState state);
    static void validate(const PartyState &state,
                         NpcPositions npc_positions = NpcPositions::shared);
    static void validate_rest_choices(const PartyState &state, const rules::RulesModule &rules,
                                      NpcPositions npc_positions = NpcPositions::shared);
    [[nodiscard]] std::vector<rules::Participant> participants() const;
    void begin_combat();
    // Combat changes vitals only: characters keep their gear throughout.
    void apply_combat(const rules::Snapshot &snapshot);

    // A simulacrum that melted away in the fight leaves the party. The items
    // the fight reported making are dropped: finish_combat() keeps them.
    void end_combat() noexcept;

    // Ends a fight that is over, as end_combat() does, and adds to each member
    // the items the last apply_combat() says the fight made and that outlast
    // it. A fight reports them after every command and may yet take them back,
    // so they are added here and not as they are reported. apply_combat() has
    // tried each on its member's inventory and refused the report of one that
    // cannot be kept. Should one be refused here all the same, this throws with
    // the party as it was, still in its fight.
    void finish_combat();

    [[nodiscard]] bool in_combat() const noexcept
    {
        return combat_;
    }

    [[nodiscard]] const rules::RulesModule &rule_module() const noexcept
    {
        return *rules_;
    }

    [[nodiscard]] rules::Identity identity() const
    {
        return rules_->identity();
    }

    // The game's character rules; only a game's party has them.
    [[nodiscard]] const std::shared_ptr<const rules::CharacterRules> &character_rules() const;

    // The setting the game chose for its rules (CharacterRules::game_setting),
    // empty for a party without character rules.
    [[nodiscard]] std::string game_setting() const
    {
        return creation_ ? creation_->game_setting() : std::string{};
    }

  private:
    void reconcile_wealth(PartyState &state) const;
    void add_coins_to_purse(Coin coin, std::uint32_t count, MemberId owner);
    // After `member`'s readied gear was `gear_before`: the memorized spells it
    // no longer has slots for, forgotten as forget_spells_past_worn_slots
    // has it (a Ring of Wizardry taken off, sold, dropped or taken).
    void drop_member_item(PartyMember &holder, std::uint64_t item) const;
    // The places in the member's pack that the items a fight has made will take
    // when it is over: none outside a fight.
    [[nodiscard]] std::size_t places_made_by_fight(MemberId member) const;
    void change_member_pack(PartyMember &holder, std::uint64_t item, PackAction action,
                            std::optional<unsigned> retained = std::nullopt) const;
    void forget_spells_lost_with_gear(PartyMember &member,
                                      const std::vector<std::string> &gear_before) const;
    [[nodiscard]] bool under_bestowed_curse(const PartyMember &member) const;
    // Remove Curse on `member`'s cursed items, as the rules have it
    // (rules::CursedItemRelief). The original rules' touches none when the
    // spell had a bestowed curse to lift.
    void relieve_of_cursed_items(PartyMember &member, bool curse_lifted) const;
    void require_party_admission(const rules::CharacterSheet &candidate) const;
    MemberId insert_pc(Character character, std::optional<rules::VitalState> saved);
    // Another game's member made again under this party's rules, with its
    // converted items: bring_across's and bring_npc_across's work. `npc_source`
    // empty takes it as a player character.
    MemberId take_in(const PartyMember &from, const ItemConversion &convert_item,
                     ConvertedItems converted, std::string npc_source, TransferRoster roster);
    // A member of the party in a fight's result, on its side or charmed onto
    // the monsters'; never a creature charmed onto the party's side.
    [[nodiscard]] bool fights_for_party(const rules::CombatantView &actor) const;
    // The member's next level, or 0 at its rules cap or the Training Hall's
    // limit (LEVELS-2).
    [[nodiscard]] unsigned next_level(const PartyMember &m) const;
    // The member with the level `choice` takes, whether or not it is ready
    // for one; preview_advancement() checks that first.
    [[nodiscard]] PartyMember preview_level(MemberId id,
                                            const rules::AdvancementChoice &choice) const;
    [[nodiscard]] std::vector<DoorAttempt> cast_knock(int difficulty);

    // What an equipment change leaves the member with: the items readied
    // and, where a unit left its stack, the inventory and its item sources.
    struct EquipmentOutcome
    {
        std::vector<std::uint64_t> equipped;
        Inventory inventory;
        std::map<std::uint64_t, por::Equipment> sources;
        bool inventory_changed{};
    };

    // Works a change out without making it; none when the item is already as
    // asked. Throws the reason a change is refused.
    [[nodiscard]] std::optional<EquipmentOutcome>
    equipment_outcome(MemberId id, std::uint64_t item, rules::EquipmentOperation operation,
                      TakenPlace taken_place) const;
    void change_equipment(MemberId id, std::uint64_t item, rules::EquipmentOperation operation,
                          TakenPlace taken_place = TakenPlace::refuse);
    // The readied items a swap puts away for `item`: those the rules name in
    // its way, when every one may be put away; none otherwise.
    [[nodiscard]] std::vector<std::uint64_t> swapped_out(MemberId id, std::uint64_t item) const;
    // One way auto-equip could put an item on: equipment changes in order.
    using EquipmentPlan = std::vector<std::pair<std::uint64_t, rules::EquipmentOperation>>;
    [[nodiscard]] std::vector<EquipmentPlan>
    equipment_plans(const PartyMember &m, std::uint64_t item, UnidentifiedMagic unidentified) const;
    // The member's gear rated as the party knows it: an unidentified item by
    // its plain stats.
    [[nodiscard]] rules::GearRating known_gear_rating(const PartyMember &m) const;

    // The rules key the party knows `item` by, and the member's known gear
    // with it in place of the gear it would replace: a weapon replaces the
    // weapons held, and the shield too when it takes both hands; armor the
    // armor worn; a shield the shield and the weapons. No gear for an item
    // of another slot.
    struct GearInPlace
    {
        std::string key;
        rules::EquipmentSlot slot{};
        std::vector<std::string> gear;
    };

    [[nodiscard]] GearInPlace gear_in_place(const PartyMember &m, const por::Equipment &item) const;
    [[nodiscard]] GearInPlace gear_in_place(const PartyMember &m, std::string key) const;
    [[nodiscard]] bool adds_no_armor_class(const PartyMember &m, const GearInPlace &item) const;
    std::optional<rules::HazardAttackResult> refuse_bound_weapon(MemberId id, std::uint64_t item);
    void take_into(PartyState &state, MemberId id, const por::Equipment &item,
                   ItemAcquisition acquisition) const;
    [[nodiscard]] unsigned carried_weight(const PartyMember &holder,
                                          const rules::CombatantView *combatant = nullptr) const;
    [[nodiscard]] unsigned quote_sale(MemberId seller, const por::Equipment &item,
                                      unsigned quantity, const SaleMarket &market) const;
    std::unique_ptr<rules::RulesModule> rules_;
    std::shared_ptr<const rules::CharacterRules> creation_;
    std::optional<GoldBoxGame> game_;
    PartyState state_;
    // The last rest's length with its memorizing (last_rest_minutes), kept
    // only while its camp ends: not part of the party's state.
    std::uint64_t last_rest_minutes_{};
    NpcPositions npc_positions_{NpcPositions::shared};
    bool gifts_raise_npc_morale_{};
    bool combat_{};
    bool combat_registered_{};
    std::uint64_t combat_elapsed_{};
    unsigned combat_offerings_{}; // gold the current fight's offerings already took
    // The fight's members whose identity apply_combat() has checked, with the
    // Hit Point maximum it was checked at: a member is checked again only
    // when that changes.
    std::vector<std::pair<MemberId, int>> combat_checked_;

    // The report each member's inventory already reflects in this fight, so
    // that apply_combat() copies no member to keep the same report again. Only
    // change_combat_pack() and change_fighting_member_for_testing() edit items
    // during a fight, and they drop the member's entry: restore() and every
    // other change to a member's items refuse to run then (outside_combat(),
    // editable()). apply_combat() runs only in a fight, and begin_combat() and
    // end_combat() clear them all.
    std::vector<std::pair<MemberId, FightItems>> combat_items_;
    // What finish_combat() adds: the last report's items for each member.
    std::vector<std::pair<MemberId, std::vector<rules::GainedItem>>> combat_gained_;

    void elapse(PartyState &state, std::chrono::milliseconds elapsed,
                std::span<const MemberId> in_combat = {}) const;

    // Time passing, worked out without touching the party (everything that
    // can throw), then applied with moves only, so a caller need not copy the
    // whole party to stay atomic.
    struct Elapsed
    {
        std::vector<std::pair<MemberId, rules::VitalState>> vitals;
        // The characters the time changed: their age grown with the clock
        // (AD&D aging), or items gone with it.
        std::vector<std::pair<MemberId, Character>> characters;
        RandomState random;
        std::uint64_t time_minutes{};
        unsigned subminute_milliseconds{};
    };

    [[nodiscard]] Elapsed elapsed(const PartyState &state, std::chrono::milliseconds elapsed,
                                  std::span<const MemberId> in_combat = {}) const;
    static void apply(PartyState &state, Elapsed elapsed) noexcept;
    // A member of `state`, which may be a working copy of state_. Throws for a
    // missing id rather than dereferencing the end of the roster.
    [[nodiscard]] static const PartyMember &member_in(const PartyState &state, MemberId id);
    [[nodiscard]] static PartyMember &member_in(PartyState &state, MemberId id);
    void editable() const;
    void outside_combat() const;
    [[nodiscard]] bool can_be_harmed(MemberId id, const rules::HazardAttack &attack) const;
    // Throws unless each of `ids` holds a party position.
    void require_active(std::initializer_list<MemberId> ids) const;
    // The members in `state`'s positions, in party order, as a whole-party
    // spell's targets. They refer into `state`.
    [[nodiscard]] static std::vector<rules::CampTarget> camp_targets(PartyState &state);
    // The member loses these items whole, readied or not, and the memorized
    // spells its gear no longer gives slots for (forget_spells_lost_with_gear).
    void remove_items(MemberId id, std::span<const std::uint64_t> items);
    void require_rest_ticket(RestTicket ticket) const;
    void require_rest_member(RestTicket ticket, MemberId id) const;
    void elapse_rest(PartyState &state, std::span<const MemberId> members, std::uint64_t rested,
                     std::uint64_t remaining) const;
    void short_rest_benefits(PartyState &state, const std::vector<MemberId> &members) const;
    // The spells marked on a member's scrolls to be scribed at its next rest
    // (the original rules' scribing), by the scroll's inventory ID; and those
    // scribed into its book as a rest ends, leaving their scrolls: all, or
    // the first `count` the rest had time for.
    [[nodiscard]] std::vector<std::pair<std::uint64_t, rules::ScrollCopy>>
    pending_scribing(const PartyMember &member) const;
    void scribe_pending(PartyMember &member,
                        std::size_t count = std::numeric_limits<std::size_t>::max()) const;
    // Gives the members who can rest a Long Rest's benefits after a rest of
    // `rested_minutes`, and returns them in the order given.
    [[nodiscard]] std::vector<MemberId> long_rest_benefits(PartyState &state,
                                                           const std::vector<MemberId> &members,
                                                           RestTicket ticket,
                                                           std::uint64_t rested_minutes) const;
    [[nodiscard]] std::optional<RestResult> rest_for(RestKind kind,
                                                     std::optional<std::chrono::minutes> length);
    InnRestResult prepare_inn_rest(const InnRestRequest &request, unsigned minute_of_day);
    [[nodiscard]] rules::SpellChoices camp_healing_preparation(const PartyMember &) const;
    [[nodiscard]] rules::SpellChoices planned_rest_spells(const PartyMember &) const;
    [[nodiscard]] bool needs_rest_healing() const;
    InnRestResult perform_camp_rest(const InnRestRequest &, unsigned minute_of_day,
                                    std::optional<std::chrono::minutes> interrupted);
    unsigned cast_rest_healing(std::span<const MemberId> casters);
    // The member's preparation for its scribing (pending_scribing) and its
    // memorizing of `choices`, for rules that rest any length.
    [[nodiscard]] std::chrono::minutes preparation(const PartyMember &member,
                                                   const rules::SpellChoices &choices) const;
    // The rest goes on until the member's scribing and its memorizing of
    // `choices` are done, or until its interruption: the clock passes what
    // the preparation needs beyond the rest's length, each whole day of the
    // rest that adds healing the party. The member scribes the spells whose
    // time came; the result is `choices` without the spells it had no time
    // to memorize.
    [[nodiscard]] rules::SpellChoices rest_to_memorize(MemberId id,
                                                       const rules::SpellChoices &choices);
    PartyMember &edit(MemberId id);
    // An item worth `item_value` gold went from `donor` to `recipient`: their
    // morale moves when gifts_raise_npc_morale is on.
    void move_gift_morale(MemberId donor, MemberId recipient, unsigned item_value);
    // The position a joining member takes under the party's layout, if one is free.
    [[nodiscard]] std::optional<unsigned> free_position(bool npc) const;
    // A free position after every member, for a joining NPC: the DOS games
    // append each newcomer to their list, the party's order (AddCharToParty).
    // An NPC position comes first; with none after everyone, the members
    // after the last free position move up one and the last one is freed.
    unsigned make_last_position();
    // Why free_position finds none.
    [[nodiscard]] const char *no_position_reason(bool npc) const;
    [[nodiscard]] static unsigned player_characters_in(const PartyState &state);
    void join(MemberId id, bool npc);
    void take_revival_changes(PartyMember &raised, rules::Revival by) const;
    CampCasting read_scroll_on(MemberId user, std::uint64_t item, MemberId target,
                               std::string_view action, bool underwater, bool shopkeeper);
    CampCasting read_original_scroll(MemberId user, std::uint64_t item, MemberId target,
                                     const rules::CampAction &chosen, bool underwater);
};

// The item's key as the rules see it: ":unidentified" is added while its magic
// is not identified (#262).
[[nodiscard]] std::string rules_definition(const PartyMember &member, const InventoryItem &item);
// The charges a member's Wand of Secrets has left (SECRET-1). A spent wand
// stays in the pack, and each Long Rest gives it back 1d3, up to 3.
[[nodiscard]] unsigned wand_charges(const PartyMember &member, std::uint64_t item);
void set_wand_charges(PartyMember &member, std::uint64_t item, unsigned charges);
// Reveals the item's hidden name words, so it takes its full name. False when
// nothing was hidden.
bool identify_item(PartyMember &member, std::uint64_t item);
} // namespace opengold
#endif
