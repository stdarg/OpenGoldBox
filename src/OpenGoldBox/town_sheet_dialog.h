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

// A party member's sheet opened from the exploration screen's party list.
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
    // The host's campaign, read at each use because loading a save replaces
    // it; what follows a change of leader or portrait; and where a failed
    // handler is shown. All three are required.
    enum class CrewAction
    {
        gear_available,
        trade_available,
        gear,
        trade
    };
    using CrewMenu = std::function<bool(opengold::MemberId, CrewAction)>;
    // A member's combat icon as the party shows it, or null where it has none.
    using CombatIcon = std::function<godot::Ref<godot::Texture2D>(opengold::MemberId)>;
    void connect_host(CampaignAccess campaign, std::function<void()> party_changed,
                      FailureReport report, CrewMenu crew_menu, CombatIcon combat_icon);
    // Escape closes the original rules' character sheet.
    void _unhandled_input(const godot::Ref<godot::InputEvent> &event) override;
    // Shows the member in a party slot; an empty or invalid slot is ignored.
    void show_member(std::int64_t slot);
    // Sizes the window and its controls to the campaign view.
    void fit(godot::Vector2 view_size);
    // Reads the portraits again when next shown, from another new art folder.
    void forget_portraits();
    // Shows a failed handler's error; called by presentation::run_guarded.
    void report_failure(const std::exception &failure);

  protected:
    static void _bind_methods()
    {
    }

  private:
    void connect_controls();
    CampaignAccess campaign_;
    CrewMenu crew_menu_;
    void open_crew_menu(bool trade_credits);
    std::function<void()> party_changed_;
    FailureReport report_;
    CombatIcon combat_icon_;
    opengold::MemberId member_{};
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
