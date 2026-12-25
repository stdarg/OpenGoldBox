#ifndef OPENGOLD_UA_SESSION_H
#define OPENGOLD_UA_SESSION_H

#include "opengold/campaign_encounter.h"
#include "opengold/campaign_party.h"
#include "opengold/exploration_session.h"
#include "opengold/original_game.h"
#include "opengold/original_combat.h"
#include "opengold/rolf_tour.h"
#include "opengold/ua_combat.h"
#include "opengold/ua_design.h"
#include "opengold/ua_view.h"

#include <array>
#include <bitset>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Playing an adventure made with Unlimited Adventures' construction kit
// (docs/PROJECT-REFERENCE.md, Playing a design). A design is not a DAX campaign: its
// areas hold the kit's own event records, not scripts, so it has a session of
// its own beside the DAX games' RolfTourSession. It speaks the same language
// to the view (ExplorationSession): the same TourSnapshot (where the party stands, what is said,
// the choices), the same exploration commands and answers, a fight as a
// CampaignEncounter for the original rules' combat, and the 3D view drawn by
// the same renderer from the design's own wall sets.
namespace opengold::ua
{

// One of an area's 100 event records, 20 bytes; byte 0 is its kind.
using EventRecord = std::array<std::uint8_t, 20>;

// The kinds of event the kit offers (the event editor's forms, SCRIPT.GLB).
enum class EventKind : std::uint8_t
{
    none = 0,
    combat = 1,
    text = 2,
    give_treasure = 3,
    damage = 4,
    stairs = 5,
    training_hall = 6,
    tavern = 7,
    shop = 8,
    temple = 9,
    question_buttons = 10,
    transfer_module = 11,
    guided_tour = 12,
    add_npc = 13,
    npc_says = 14,
    encounter = 15,
    utilities = 16,
    sounds = 17,
    who_tries = 18,
    who_pays = 19,
    password = 20,
    question_list = 21,
    small_town = 22,
    chain = 23,
    vault = 24,
    combat_treasure = 25,
    gain_experience = 26,
    pass_time = 27,
    camp = 29,
    remove_npc = 32,
    pick_one_combat = 33,
    teleporter = 34,
    quest_stage = 35,
    yes_no = 36,
    tavern_tales = 37,
    special_item = 38,
};

// An area of the design as the session plays it.
struct DesignArea
{
    unsigned number{};
    Area area;

    [[nodiscard]] bool overland() const noexcept
    {
        // Areas 1 to 4 are the overland maps (docs/PROJECT-REFERENCE.md).
        return number <= 4;
    }
};

// What a design's monsters fight as under the original rules: the bestiary's
// key for MONST record `number`.
[[nodiscard]] std::string monster_key(unsigned number);

// The original rules' content of a design: its monsters (MONST, by
// monster_key) and the kit's item types (ITEMS.DAT). Throws when ITEMS.DAT
// cannot be read.
[[nodiscard]] original::Content load_design_content(const DesignFiles &files);

// The design's items (ITEM.DAT, numbered from 1) and their types (ITEMS.DAT),
// the design's own files or the kit's. Throws when either cannot be read.
struct DesignItems
{
    std::vector<ItemRecord> items;
    std::vector<por::ItemTemplate> types;
    // The kit's item words (decode_item_words); empty without CKIT.EXE, when
    // an item shows its type's name.
    std::vector<std::string> words;
};

[[nodiscard]] DesignItems load_design_items(const DesignFiles &files);

// Item `number` as a member carries it; nullopt for no item (0, past the
// list, or a record the kit leaves unused). It is named by the kit's words,
// last first (hero.c, item_name); an identified item shows every one.
[[nodiscard]] std::optional<por::Equipment> design_item(const DesignItems &items, unsigned number,
                                                        bool identified);

// The items a MONST record carries (its tail) as the kit loads them
// (saveload.c, mon_load): unidentified, with their charges, each readied in
// turn where the creature may ready it. A scroll (FFh) is made where it is
// handed over, not here.
[[nodiscard]] std::vector<por::Equipment> monster_items(const Monster &monster,
                                                        const DesignItems &items);

// A MONST record's ten effects (+1AEh), held for good at strength FFh as the
// kit loads them (saveload.c, mon_load).
[[nodiscard]] std::vector<por::EffectRecord> monster_effects(const Monster &monster);

// The numbers a MONST record fights with under the original rules: its
// record and readied items as the original rules recalculate a creature
// (original::combatant_from_record), its size its combat icon's.
[[nodiscard]] original::Combatant
monster_combatant(const Monster &monster, const DesignItems &items, rules::Footprint icon);

// The kit's price of `price` at one of its rates, 0 to 19 (temple.c,
// rate_price): what shops, temples and training halls ask, in platinum.
[[nodiscard]] unsigned rated_price(unsigned price, unsigned rate);

// What a new character of the design starts with by its game record:
// experience and platinum go to creation (original::design_character_rules).
[[nodiscard]] original::StartingStock starting_stock(const GameSettings &game);

// The items a new character starts with (create.c's table): the game
// record's set (1 to 8; 0 none) for its class group, fighters, paladins and
// rangers first, then clerics, thieves and magic-users.
[[nodiscard]] std::vector<unsigned> starting_items(unsigned set,
                                                   const rules::CharacterSheet &sheet);

// A new member made for the design gets the rest of its start: the game
// record's gems, jewelry and equipment, readied where it can be.
void outfit_new_character(CampaignParty &party, MemberId id, const DesignFiles &files);

// What the difficulty does to a design's fight: what the party's side, its
// members and allies, adds to its attack rolls, and what it does to each
// monster against the party.
struct DesignStrength
{
    int party_to_hit{};
    rules::OriginalStrength foes;
};

// The kit's five levels give the party's side +2, +1, 0, -1 and -2 to hit
// (fxcore.c, fx_attack_roll) and the foes' Hit Points x (level + 1) / 4
// (evcmds.c, monster_add). Easy plays its level 1, Normal its 3, Hard its 4,
// Nightmare and Infernal its 5; its level 2 has no difficulty of the game's.
// The table is original_monster_strength's (difficulty.h).
[[nodiscard]] DesignStrength design_strength(Difficulty difficulty, DesignDifficulty plays);

class UaSession final : public ExplorationSession
{
  public:
    // The design's start: the game record's area and entry point. Throws
    // when the design has no game record or its start area.
    [[nodiscard]] static UaSession start(DesignFiles files);

    // The design where a saved game left it (ua_save.cpp): `state` is what
    // saved_state wrote. campaign_party then names the loaded party, and no
    // start event runs again. Throws on a state this build cannot read or one
    // that does not fit the design.
    [[nodiscard]] static UaSession resume(DesignFiles files, std::string_view state);

    // The first line of a saved state, naming its layout, which the save
    // version covers (docs/CAMPAIGN-GUIDE.md): a new tag needs a new save version.
    static constexpr std::string_view saved_state_format = "UA-STATE 5";
    // What a saved game keeps of the design's play: the area and pose, the
    // quest flags, the events done, the clock, the vault and the tithe. A game
    // is saved only while nothing waits for the player (can_leave), so no
    // event is ever saved half-run; throws otherwise.
    [[nodiscard]] std::string saved_state() const;

    // The party plays the design; its members' fights run through `party`'s
    // rules. The start square's event runs once the party is there.
    void campaign_party(std::shared_ptr<CampaignParty> party) override;
    void join_scrolls(MemberId member, std::uint64_t item);

    // The game's difficulty and how it plays in the design (design_strength),
    // from the next fight on. A design starts at Normal, playing both.
    void difficulty(Difficulty difficulty, DesignDifficulty plays) noexcept
    {
        difficulty_ = difficulty;
        design_difficulty_ = plays;
    }

    [[nodiscard]] const por::TourSnapshot &snapshot() const noexcept override
    {
        return snapshot_;
    }

    // The design from its start again, its flags cleared; campaign_party
    // then runs the start square's event.
    void restart() override;

    // Nothing in a design moves by itself between the player's answers.
    // A camp waiting for its casters' spells ends once they are chosen.
    void advance(double) override;

    void set_searching(bool searching) override
    {
        snapshot_.searching = searching;
    }

    // A step in a dungeon; the wilderness's take 12 hours (move.c).
    void step_times(por::StepTimes times) override
    {
        step_times_ = times;
    }

    // The kit's camp (rest.c, camp_rest): the party rests in five-minute
    // steps, each a chance for the area's rest encounter of the party's zone
    // to break it; an unbroken rest heals and memorizes as the rules rest.
    bool camp(RestKind kind) override;

    void decline_camp() override
    {
    }

    [[nodiscard]] unsigned inn_clock_minute() const override;
    bool start_inn_rest(const InnRestRequest &request) override;
    void decline_inn_rest() override;

    // The kit's camp menu (ua_camp.cpp): Rest for a time the player sets,
    // Alter and Fix, through the snapshot's choices.
    bool camp_menu() override;

    bool wait_for(std::chrono::hours duration) override;

    [[nodiscard]] bool can_leave() const override
    {
        return snapshot_.phase == por::TourPhase::completed && !snapshot_.inn_rest_offered;
    }

    // While nothing waits, and at the treasure and camp menus, which act for
    // the selected member.
    [[nodiscard]] bool can_select_member() const override
    {
        return can_leave() || treasure_open_ || camp_open_ ||
               (snapshot_.phase == por::TourPhase::awaiting_continue &&
                shop_menu_ticket_ != 0 && snapshot_.continue_ticket == shop_menu_ticket_);
    }

    void party_selection_changed() override;

    // No member turns on the party in a design yet.
    [[nodiscard]] bool turns_on_party(MemberId) const override
    {
        return false;
    }

    // The 3D view in a dungeon; on the overland the area's big picture with
    // the party's marker.
    [[nodiscard]] std::optional<Image> view_picture() override;
    // The area's name as the designer wrote it.
    [[nodiscard]] std::string area_name() const override;

    // A dungeon's walls and doors, where its header allows the overhead map
    // (bit 0 of +7), in the window around the party; none out of doors.
    // Secret doors show as walls.
    [[nodiscard]] const por::GeoMap *area_map() const override
    {
        return area_map_ ? &*area_map_ : nullptr;
    }

    // An area larger than 16 by 16 squares shows the window of it around the
    // party, as the kit's map scrolls with it.
    [[nodiscard]] MapOrigin map_origin() const override
    {
        return {map_left_, map_top_};
    }

    [[nodiscard]] por::RolfTourSession *dax() noexcept override
    {
        return nullptr;
    }

    [[nodiscard]] const por::RolfTourSession *dax() const noexcept override
    {
        return nullptr;
    }

    [[nodiscard]] const DesignArea &area() const noexcept
    {
        return area_;
    }

    [[nodiscard]] const DesignFiles &files() const noexcept
    {
        return files_;
    }

    // A step, a turn or a look; false while an event waits or the way is shut.
    bool explore(por::ExplorationCommand command) override;
    // Answers to what an event waits for, with the snapshot's ticket.
    bool continue_dialogue(std::uint64_t ticket);
    bool choose(std::uint64_t ticket, std::size_t choice) override;
    bool input(std::uint64_t ticket, std::string_view value) override;

    // The fight an event started, until resolve_combat takes its result.
    [[nodiscard]] const std::optional<CampaignEncounter> &
    pending_encounter() const noexcept override
    {
        return encounter_;
    }

    bool resolve_combat(const rules::Snapshot &outcome) override;
    // The fight could not be set up: the adventure stops there, saying why.
    bool reject_combat(std::string diagnostic) override;

    // The 3D view where the party stands, from the area's wall sets.
    [[nodiscard]] Image observe_view();

    // Events the session cannot run yet, by kind, in the order met.
    [[nodiscard]] const std::vector<std::string> &diagnostics() const noexcept
    {
        return diagnostics_;
    }

    // A quest flag (the kit's 1-based flags, 0 to 255 values).
    [[nodiscard]] std::uint8_t quest_flag(unsigned number) const;

    // Puts the party on a square of an area, facing `facing`, without running
    // its event: for tools and tests that walk a design, as the kit's own
    // test mode does. Throws for a square outside the area.
    void place(unsigned area, unsigned x, unsigned y, por::MapDirection facing);
    // Runs the event of the square the party stands on, as Look does.
    void look();

    // Whether a step from the party's square in `direction` is open.
    [[nodiscard]] bool can_step(por::MapDirection direction) const;

  private:
    UaSession(DesignFiles files, GameSettings game);

    // A step of the event loop waits for this answer.
    enum class Wait : std::uint8_t
    {
        nothing,
        words,
        choice,
        typing,
        combat,
        inn,
    };

    struct Pending
    {
        Wait wait{Wait::nothing};
        // Called with the choice made (0 for Return) or the typed text.
        std::function<void(std::size_t, std::string_view)> resume;
    };

    void load_area(unsigned number);
    [[nodiscard]] EventRecord record(unsigned number) const;
    [[nodiscard]] unsigned square_event(unsigned x, unsigned y) const;
    // Text pool slot `slot` (1-based; 0 is none), its first two carets the
    // selected member's name unless `names` is false.
    [[nodiscard]] std::string text(unsigned slot, bool names = true) const;

    // The event loop (the kit's events_run): event `n` and its chain, until
    // they end or one waits for the player.
    void run_events(unsigned n);
    void pump();
    [[nodiscard]] bool event_passes(unsigned n, const EventRecord &event);
    void run_kind(unsigned n, const EventRecord &event);
    // The kind chose event `next` to run next (0 none: its chain then).
    void finish_kind(unsigned next);
    void after_kind();
    void end_events();
    bool answer(std::uint64_t ticket, Wait wait, std::size_t choice, std::string_view typed);

    [[nodiscard]] bool done(unsigned n) const;
    void set_done(unsigned n, bool value);
    void push_event(unsigned n);
    [[nodiscard]] unsigned pop_event();

    // What an event shows, then what waits for the player.
    void say(const std::string &words);
    // The kit's own words and choices, which the view translates.
    void say_kit(rules::Message message);
    void ask_kit(std::vector<rules::Message> choices, std::function<void(std::size_t)> then);
    void type_answer(bool number, std::function<void(std::string_view)> then);

    // Whether the player may leave without picking a member.
    enum class Picking : std::uint8_t
    {
        optional,
        required,
    };

    void pick_member(Picking picking, std::function<void(MemberId)> then);
    [[nodiscard]] std::string member_name(MemberId id) const;
    [[nodiscard]] bool member_active(MemberId id) const;
    // The party's purse pays a price in platinum; false when it cannot.
    bool pay_platinum(unsigned amount);
    [[nodiscard]] std::uint64_t platinum_in_gold(unsigned amount) const;
    void wait_for_return(std::function<void()> then);
    void ask(std::vector<std::string> choices, std::function<void(std::size_t)> then);
    void ask_yes_no(std::function<void(bool)> then);
    void show_event_text(const EventRecord &event, std::function<void()> then);
    void unsupported(EventKind kind);

    // The event kinds.
    void text_event(const EventRecord &event);
    void show_texts(const EventRecord &event, unsigned from);
    void treasure_event(const EventRecord &event, bool now);
    // The camp menu's parts (ua_camp.cpp).
    void kit_camp_menu();
    void rest_time_menu();
    // A rest of `minutes`, which a rest encounter may break; true when it
    // was not broken.
    bool rest_for(unsigned minutes);
    // The rest encounter that would break the rest going on for its
    // casters' spells, rolled ahead and taken back (the rolls come again as
    // it goes on), tells the party's rest.
    void foresee_rest_encounter();
    // The rest is over: its encounter comes, or it ends in peace.
    void end_rest(std::optional<unsigned> event);
    void alter_menu();
    void order_menu();
    void drop_member();
    void fix_party();

    void take_npc_shares();
    // The treasure menu (ua_treasure.cpp; postcmbt.c, loot_menu): Take,
    // Detect and Exit while the treasure holds something.
    void offer_treasure();
    void treasure_menu();
    void take_treasure();
    void take_treasure_money();
    void take_treasure_items();
    void detect_treasure_magic();
    void leave_treasure();
    [[nodiscard]] bool treasure_left() const;
    [[nodiscard]] std::string treasure_label(const por::Equipment &item) const;
    [[nodiscard]] std::optional<std::string> detect_magic_spell() const;
    void take_loot(const rules::Snapshot &outcome);
    void award_fight_experience(const rules::Snapshot &outcome);
    void award_treasure_experience(unsigned monster_xp, std::span<const MemberId> standing);
    [[nodiscard]] std::optional<por::Equipment> random_scroll();
    void damage_event(const EventRecord &event);
    void damage_round(const EventRecord &event);
    void damage_member(const EventRecord &event, MemberId member);
    void transfer_event(const EventRecord &event, EventKind kind);
    void transfer(const EventRecord &event, EventKind kind);
    void menu_event(unsigned n, const EventRecord &event);
    void choose_branch(unsigned n, const EventRecord &event, unsigned way);
    void utilities_event(const EventRecord &event);
    void experience_event(const EventRecord &event);
    void quest_event(const EventRecord &event);
    void yes_no_event(unsigned n, const EventRecord &event);
    void flag_event(const EventRecord &event);
    void combat_event(const EventRecord &event, bool pick_one);

    // The services (ua_services.cpp): each ends by calling its ServiceEnd
    // with the event it chose, or the small town's menu takes over again.
    using ServiceEnd = std::function<void(unsigned)>;
    [[nodiscard]] ServiceEnd service_end(const EventRecord &event);
    void training_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void hall_menu(const EventRecord &event, const ServiceEnd &end);
    void choose_class(const EventRecord &event, const ServiceEnd &end, MemberId member);
    void train_member(const EventRecord &event, const ServiceEnd &end, unsigned fee, MemberId id);
    void tavern_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void tavern_menu(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void drink(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void shop_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void shop_menu(const EventRecord &event, const ServiceEnd &end);
    void shop_buy(const EventRecord &event, const ServiceEnd &end);
    void shop_sell(const EventRecord &event, const ServiceEnd &end, bool identify);
    [[nodiscard]] bool can_sell_item(MemberId seller, std::uint64_t item) const;
    void quote_shop_service(const EventRecord &event, const ServiceEnd &end, bool identify,
                            MemberId seller, std::uint64_t item);
    void temple_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void temple_menu(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void temple_heal(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void cure(rules::TempleService service, unsigned price, MemberId id);
    void donate(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void appraise(std::function<void()> back);
    void appraise_one(bool gem, std::function<void()> back);
    void vault_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void vault_menu(const ServiceEnd &end);
    void vault_leave_item(const ServiceEnd &end);
    void vault_take(const ServiceEnd &end);
    void vault_take_item(const ServiceEnd &end);
    // An item as its record keeps it, of the design's types and words.
    [[nodiscard]] por::Equipment item_from_record(const por::ItemRecord &stored) const;
    void inn_event(const EventRecord &event, bool in_town, const ServiceEnd &end);
    void town_event(const EventRecord &event);
    void tour_event(const EventRecord &event);
    void tour_step(const EventRecord &event, unsigned step);
    [[nodiscard]] std::optional<Character> npc_character(unsigned number) const;
    [[nodiscard]] static std::string_view hall_class_id(std::size_t slot);
    [[nodiscard]] MemberId npc_member(unsigned number) const;
    void add_npc_event(const EventRecord &event);
    void remove_npc_event(const EventRecord &event);
    void encounter_event(const EventRecord &event);
    void encounter_turn(const EventRecord &event);
    void encounter_action(const EventRecord &event, unsigned action);
    void outcome(const EventRecord &event, bool passed);
    void who_tries_event(const EventRecord &event);
    void try_once(const EventRecord &event);
    [[nodiscard]] bool member_passes(const EventRecord &event, MemberId id);
    void who_pays_event(const EventRecord &event);
    void password_event(const EventRecord &event);
    void ask_password(const EventRecord &event);
    void begin_combat(const EventRecord &event, bool pick_one);
    [[nodiscard]] FightField fight_field(bool outdoors);
    [[nodiscard]] unsigned fight_distance(const EventRecord &event) const;

    // The step forward the party takes, and its square's events.
    void step_ahead();
    void step_to(unsigned x, unsigned y, por::MapDirection facing);
    // A step on the wilderness map in one of the kit's eight facings (0
    // north, on clockwise), and the square it reaches unless it is barred.
    bool step_overland(unsigned facing);
    [[nodiscard]] std::optional<std::pair<unsigned, unsigned>>
    overland_destination(unsigned facing) const;
    [[nodiscard]] std::string zone_text(unsigned zone) const;
    // The kit's doors (ua_doors.cpp, move.c): a secret door ahead says so and
    // a locked one asks "Blocked:"; false for a wall that only stops a step.
    bool door_ahead(WallKind kind);
    void door_menu(WallKind kind);
    [[nodiscard]] bool bash_door(WallKind kind);
    [[nodiscard]] bool pick_lock(WallKind kind);
    [[nodiscard]] bool knock(WallKind kind);
    [[nodiscard]] bool party_has_thief() const;

    void move_party(unsigned x, unsigned y, por::MapDirection facing);
    void refresh_map_window();
    // The zone of the party's square (its bits 2 to 4).
    [[nodiscard]] unsigned party_zone() const;
    // A rest encounter breaks this five-minute step of a rest: its event.
    [[nodiscard]] std::optional<unsigned> rest_encounter();
    // The area's step events whose count this step reaches, in order.
    [[nodiscard]] std::vector<unsigned> due_step_events();
    // A step's events: those its steps make due, then the square's.
    void run_step_events(unsigned square);
    void step_back();
    void advance_minutes(unsigned minutes);
    // Without a party the clock keeps whole minutes.
    void advance_time(std::chrono::seconds elapsed);
    [[nodiscard]] unsigned hour() const;
    // Members who can still act, and every member.
    [[nodiscard]] std::vector<MemberId> active_members() const;
    [[nodiscard]] std::vector<MemberId> party_members() const;
    [[nodiscard]] bool party_has_class_group(unsigned group) const;
    [[nodiscard]] bool party_has_race(unsigned race) const;
    // 1 to `sides`, and 0 to 99, from the session's dice.
    [[nodiscard]] unsigned roll(unsigned sides);
    [[nodiscard]] unsigned roll_percent();
    void refresh_snapshot();

    DesignFiles files_;
    GameSettings game_;
    DesignItems items_;
    CombatIcons icons_;
    DesignArea area_;
    std::optional<por::GeoMap> area_map_;
    // The squares of the area the party has stood on, and where the
    // overhead map's window over it starts.
    std::vector<bool> stood_on_;
    unsigned map_left_{}, map_top_{};
    ViewArt view_art_;
    std::optional<OverlandArt> overland_art_;
    std::shared_ptr<CampaignParty> party_;
    por::TourSnapshot snapshot_;
    std::uint64_t next_ticket_{1};
    std::uint32_t dice_{0x5EED};
    std::vector<std::string> diagnostics_;

    // The saved state the events read and write: quest flags and the done
    // bits of every area's events (area * 100 + event - 1).
    std::array<std::uint8_t, 256> quest_flags_{};
    std::vector<bool> done_bits_ = std::vector<bool>(64 * 100, false);
    // Where a step back takes the party: the square it stepped from.
    std::optional<por::PartyPose> step_back_pose_;
    bool looking_{};
    // A bash and a pick failed at the door ahead: neither is offered again
    // until the party steps (the kit's door_tries).
    bool bash_tried_{}, pick_tried_{};
    // The start square's event has run.
    bool started_{};
    // The clock while no party plays (the party keeps it otherwise).
    std::uint64_t clock_minutes_{};
    // Minutes rested toward the next rest encounter roll (the kit's
    // encounter_ticks), from a camp's start.
    unsigned rest_ticks_{};
    // The clock at the rest step rolling for an encounter, which the kit
    // advances before each roll; none outside a rest.
    std::optional<std::uint64_t> rest_clock_;

    // The camp waits while its casters choose their spells (rest.c,
    // camp_rest): the clock as the rest's own time ended, that time, and the
    // encounter that broke it already, if one did.
    struct CampMemorizing
    {
        std::uint64_t rest_end_minutes{}, rested_minutes{};
        std::optional<unsigned> event;
    };

    std::optional<CampMemorizing> camp_memorizing_;
    // The steps counted toward each of the area's eight step events (the
    // kit's cursor_obj 1FDh), from the party's arrival in the area.
    std::array<unsigned, 8> step_counts_{};

    // The event loop's place between steps.
    enum class LoopStep : std::uint8_t
    {
        outer,
        next_event,
        after_kind,
    };

    LoopStep loop_step_{LoopStep::outer};
    unsigned current_{}, chained_event_{};
    bool running_{}, chain_due_{}, chain_allowed_{true}, party_moved_{}, moved_last_pass_{};
    bool rerun_square_{}, step_back_due_{}, again_{};
    // No member can act any more, or an event ended the adventure.
    bool party_lost_{};
    // The adventure's own end event ran: the game is won.
    bool adventure_won_{};
    std::vector<unsigned> event_stack_;
    Pending pending_;
    std::optional<CampaignEncounter> encounter_;
    // The pending fight's monsters by id, their MONST numbers, for its loot and
    // experience; and whether they keep their treasure (byte 0Ch's bit 80h).
    std::map<rules::EntityId, unsigned> fielded_monsters_;
    bool monsters_keep_treasure_{};
    // The items the monsters left, for the treasure.
    std::vector<por::Equipment> loot_;
    // The fight's loss ends the adventure (an event may say it does not).
    bool party_can_lose_{true};
    Difficulty difficulty_{default_difficulty};
    DesignDifficulty design_difficulty_{default_design_difficulty};
    por::StepTimes step_times_;
    // What a treasure event put in the pile: money (the Purse's places) and
    // ITEM.DAT numbers.
    std::array<unsigned, 7> treasure_wealth_{};
    std::vector<unsigned> treasure_items_;
    bool treasure_identified_{};
    // What the treasure menu holds: platinum, gems and jewelry, and the
    // items; whether Detect has shown which are magic; whether the menu is
    // open, when the player may choose who takes.
    std::array<unsigned, 3> pile_money_{};
    std::vector<por::Equipment> pile_items_;
    bool treasure_open_{};
    std::uint64_t treasure_menu_ticket_{};
    // The camp menu is open; the rest it offers, and the unit Add and
    // Subtract change.
    enum class RestUnit : std::uint8_t
    {
        days,
        hours,
        minutes,
    };
    bool camp_open_{};
    // An inn's camp menu: what its Exit goes back to; no rest encounter
    // breaks a rest meanwhile.
    std::function<void()> camp_end_;
    unsigned rest_minutes_{24 * 60};
    RestUnit rest_unit_{RestUnit::hours};
    // A tavern's drinks this visit and the next tale it tells in order.
    unsigned drunkenness_{}, tavern_tale_next_{};
    // The open shop's ITEM.DAT numbers.
    std::vector<unsigned> shop_stock_;
    std::uint64_t shop_menu_ticket_{};
    // Platinum given to temples toward a tithe's goal, kept for the game.
    std::uint64_t donated_{};
    // A successful tithe's child is dispatched when the current visit ends.
    unsigned temple_child_on_leave_{};

    // The vault's platinum, gems and jewelry, and the items left in it (50
    // at most), kept for the game.
    Purse vault_{};
    std::vector<por::ItemRecord> vault_items_;
    // A guided tour's two texts, once each at their step.
    std::array<bool, 2> tour_text_shown_{};
    // An encounter's range, and the surprise the fight it leads to takes.
    unsigned encounter_range_{};
    std::optional<Surprise> encounter_surprise_;
    // Who tries and a password: the tries left.
    unsigned tries_left_{};
    std::vector<std::string> tavern_tales_;
};

} // namespace opengold::ua

#endif
