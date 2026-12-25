#ifndef OPENGOLDBOX_TOWN_SHEET_DIALOG_H
#define OPENGOLDBOX_TOWN_SHEET_DIALOG_H
#include "character_sheet_data.h"
#include "dialog_host.h"
#include "opengold/campaign_party.h"
#include "portrait_catalog.h"
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/window.hpp>
#include <cstdint>
#include <exception>
#include <functional>
#include <optional>
#include <vector>

class CombatView;

// A party member's sheet opened from the exploration screen's party list, or
// to read only from a fight.
// A D&D member's under the original rules is a page over the whole view,
// where a click readies an item, the portrait opens the portraits and the
// Inventory heading has the member's auto-equip strategy; the SRD's and Buck
// Rogers's stay dialogs with Make leader and Change portrait, the SRD's with
// the strategy under its text.
// The window's controls come
// from the creation scene; the campaign view hears when the leader changes, so neither depends on
// the other's internals (Effective C++ Item 31).
class TownSheetDialog : public godot::Window
{
    GDCLASS(TownSheetDialog, godot::Window)
  public:
    void _ready() override;
    enum class CrewAction
    {
        gear_available,
        trade_available,
        gear,
        trade
    };
    using CrewMenu = std::function<bool(opengold::MemberId, CrewAction)>;
    // A member's combat icon as the party shows it, or null where it has none.
    using CombatIcon = std::function<godot::Ref<godot::Texture2D>(const opengold::PartyMember &,
                                                                  opengold::por::IconPose)>;
    // The host's campaign, read at each use because loading a save replaces
    // it; what follows a change of leader or portrait; where a failed handler
    // is shown; the crew's menu; and the combat icons. All are required.
    using CombatArt = std::function<const opengold::por::CharacterArt *()>;
    void connect_host(CampaignAccess campaign, std::function<void()> party_changed,
                      FailureReport report, CrewMenu crew_menu, CombatIcon combat_icon,
                      CombatArt combat_art);
    // Whether a member may level up where the party is now, and how the host
    // opens the level-up window for one, running `closed` once it closes.
    // The text sheet's Level up button shows only while the first allows.
    using AdvancementAllowed = std::function<bool(opengold::MemberId)>;
    using OpenAdvancement = std::function<void(opengold::MemberId, std::function<void()> closed)>;
    void connect_advancement(AdvancementAllowed allowed, OpenAdvancement open);
    using OpenInventory = std::function<bool(opengold::MemberId)>;
    void connect_inventory(OpenInventory open);
    // Escape closes the sheet, as Close does.
    void _unhandled_input(const godot::Ref<godot::InputEvent> &event) override;
    // Shows the member in a party slot; an empty or invalid slot is ignored.
    void show_member(std::int64_t slot);
    // Shows the member in a party slot to read only, as in a fight: its items
    // cannot be readied or put away, and its leader, portrait, strategy and
    // crew controls are hidden.
    void view_member(std::int64_t slot);
    godot::Window *view_inventory(CombatView &combat, std::int64_t slot);
    // Sizes the window and its controls to the campaign view.
    void fit(godot::Vector2 view_size);
    // Reads the portraits again, from another new art folder; an open
    // portrait dialog shows them at once.
    void forget_portraits();
    // Shows a failed handler's error; called by presentation::run_guarded.
    void report_failure(const std::exception &failure);

  protected:
    static void _bind_methods()
    {
    }

  private:
    void connect_controls();
    void open_member(std::int64_t slot, bool read_only);
    // Shows the window for the member show_sheet drew: the character sheet
    // over the whole view, a text sheet centred.
    void present();
    AdvancementAllowed advancement_allowed_;
    OpenAdvancement open_advancement_;
    // Level up gives way to the level-up window; the sheet comes back once
    // it closes, with the keyboard on Level up while another level waits.
    void level_up();
    void return_from_level_up();
    CampaignAccess campaign_;
    CrewMenu crew_menu_;
    void open_crew_menu(bool trade_credits);
    OpenInventory open_inventory_;
    void open_inventory();
    godot::Window &show_combat_inventory(godot::Node &parent, CombatView &combat,
                                         opengold::MemberId member);
    void refresh_combat_inventory(godot::Window &window, const CombatView &combat,
                                  opengold::MemberId member);
    void combat_inventory_action(std::int64_t member, std::int64_t item, std::int64_t index,
                                 bool from_record);
    std::function<void()> party_changed_;
    FailureReport report_;
    CombatIcon combat_icon_;
    opengold::por::IconPose combat_pose_{opengold::por::IconPose::ready};
    void toggle_combat_pose();
    CombatArt combat_art_;
    std::optional<opengold::por::CharacterAppearance> combat_draft_;
    std::vector<std::vector<unsigned>> combat_body_groups_;
    void setup_combat_appearance();
    void open_combat_appearance();
    void refresh_combat_appearance();
    void change_combat_part(int part, int direction);
    void change_combat_size(std::int64_t size);
    void change_combat_color_target(std::int64_t index);
    void change_combat_color(int index);
    void save_combat_appearance();
    void close_combat_appearance();
    void combat_appearance_input(const godot::Ref<godot::InputEvent> &event);
    [[nodiscard]] std::size_t combat_body_group() const;
    opengold::MemberId member_{};
    // The sheet is shown to read only (view_member).
    bool read_only_{};
    // The campaign view's size, which the window is fitted to.
    godot::Vector2 view_size_;
    // What had keyboard focus when the sheet opened, which gets it back.
    godot::ObjectID opener_;
    // Loaded when the first sheet opens.
    std::optional<PortraitCatalog> portraits_;

    // Draws the shown member's sheet; `notice` goes on its item's row.
    void show_sheet(const presentation::ItemNotice &notice = {});
    // The member the character sheet last showed.
    opengold::MemberId shown_{};
    // A click on an item's row readies it or puts it away.
    void toggle_item(std::int64_t item);
    // A D&D character under the original rules has the character sheet of
    // character_sheet.tscn; the SRD's and Buck Rogers's keep the text sheet.
    [[nodiscard]] bool has_character_sheet(const opengold::CampaignParty &campaign) const;
    void make_leader();
    void change_portrait();
    // The member's auto-equip preference (EQUIP-1), shown only while the
    // Options screen has auto-equip on.
    void gear_preference_selected(std::int64_t index);
    void close();
};
#endif
