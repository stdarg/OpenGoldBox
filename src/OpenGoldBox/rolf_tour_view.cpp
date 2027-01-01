#include "shop_filter.h"
#ifndef PRODUCTION_BUILD
#include "character_creation_view.h"
#endif
#include "godot_images.h"
#include "game_rules.h"
#include "character_sheet_text.h"
#include "class_text.h"
#include "godot_nodes.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "character_text.h"
#include "character_sheet_data.h"
#include "party_card.h"
#include "hp_presentation.h"
#include "localization.h"
#include "display_units.h"
#include "game_resources.h"
#include "shop_data_files.h"
#include "game_companions.h"
#include "game_encounters.h"
#include "game_monsters.h"
#include "game_wall_art.h"
#include "rolf_tour_view.h"
#include "compass_keys.h"
#include "spell_preparation.h"
#include <godot_cpp/classes/popup_menu.hpp>
#include "rolf_tour_view_internal.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/campaign_session.h"
#include "opengold/original_game.h"
#include "opengold/original_rules.h"
#include "opengold/diagnostic_log.h"
#include "character_sheet_model.h"
#include "inventory_label.h"
#include "opengold/campaign_party.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/minimap_landmarks.h"
#include "opengold/npc_portraits.h"
#include "opengold/srd5.h"
#include "opengold/scroll_key.h"
#include "opengold/ua_session.h"
#include "godot_path.h"
#include "godot_keys.h"
#include "godot_text.h"
#include "guarded_handlers.h"
#include "godot_sound_output.h"
#include "monster_picture_timing.h"
#include "close_up_art.h"
#include "unloadable_art.h"
#include <chrono>
#include <godot_cpp/classes/accept_dialog.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/aspect_ratio_container.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/range.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/style_box.hpp>
#include <godot_cpp/classes/video_stream.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/classes/video_stream_player.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <span>
#include <utility>
#include <array>
#include <cmath>
#include <filesystem>
#include <limits>
#include <vector>

using namespace godot;
using namespace opengold::por;
using opengold::Coin;
using opengold::gold_value;
using presentation::required_node;

// The exploring screen, over a RolfTourSession or an Unlimited Adventures design.
// Map of this file, top to bottom:
//   starting       prepare_view, restart
//   steps, menus   left to look, choices_input
//   settings       apply_session_settings, apply_settings
//   shop and gear  refresh_inventory, trade_item_to, equip_item, give_up_item,
//                  use_inventory_item, scrolls
//   camp spells    cast_menu, refresh_cast, cast_use
//   the party      party_selected, open_member_sheet
//   keys and mouse respond_to_input
//   notices        the text of rests, doors, loot and gear changes
//   refresh        every control's text and state, from the session's snapshot
//   checks         tour_visuals, what the Godot tests read
// Rests are in rolf_tour_rest.cpp, the ending in rolf_tour_ending.cpp and the
// Buck Rogers solar map in rolf_tour_solar_map.cpp.
namespace
{
const std::array<Vector2, 4> direction{Vector2(0, -1), Vector2(1, 0), Vector2(0, 1),
                                       Vector2(-1, 0)};
// The original's fireball sample (START.EXE effect 11), which Valhingen
// Graveyard's storm plays as thunder.
constexpr unsigned original_fireball_sound = 11;
constexpr std::array<const char *, 4> direction_name{N_("North"), N_("East"), N_("South"),
                                                     N_("West")};
constexpr std::array<const char *, 8> wilderness_direction_name{
    N_("North"), N_("Northeast"), N_("East"), N_("Southeast"),
    N_("South"), N_("Southwest"), N_("West"), N_("Northwest")};

// Curse's wilderness scripts keep the town the party is at in this cell; the
// dungeon and the ruins that several towns share read it to tell them apart.
constexpr EclAddress curse_town_cell{0x4C9B};

// Which town's dungeon map 53 is: Shadowdale's (town 1), Ashabenford's (2) or
// Essembra's (8), as its script's opening tells them apart.
[[nodiscard]] const char *curse_town_dungeon(std::uint16_t town)
{
    if (town < 2)
    {
        return N_("Shadowdale Dungeon");
    }
    return town == 2 ? N_("Ashabenford Dungeon") : N_("Essembra Dungeon");
}

// A Curse of the Azure Bonds area's name, as the cluebook's maps and the
// scripts' own words name it. Area 0 is the wilderness, which has no map. A
// map that holds two places is named by the script that plays it, and a map
// several towns share by the town.
[[nodiscard]] const char *curse_area_name(const TourSnapshot &s, const RolfTourSession &session)
{
    switch (s.area_id)
    {
    case 0:
        return N_("Overland");
    case 1:
        return s.script_id == 2 ? N_("Tilverton Thieves' Guild") : N_("Tilverton");
    case 3:
        return N_("Tilverton Sewers");
    case 4:
        return N_("Fire Knife Hideout");
    case 16:
        return N_("Yulash");
    case 17:
        return N_("Pit of Moander");
    case 21:
        return session.script_variable(curse_town_cell) == 5 ? N_("Voonlar Ruins")
                                                             : N_("Phlan Ruins");
    case 32:
        return s.script_id == 33 ? N_("Shrine of Bane") : N_("Zhentil Keep");
    case 33:
        return N_("Cave of the Beholder");
    case 37:
        return N_("Oxam's Tower");
    case 50:
        return s.script_id == 50 ? N_("Cave of the Dracolich") : N_("Village of Haptooth");
    case 51:
        return N_("Wizard's Tower");
    case 53:
        return curse_town_dungeon(session.script_variable(curse_town_cell));
    case 64:
        return N_("Burial Glen");
    case 66:
        return N_("Ruins of Myth Drannor");
    case 67:
        return N_("Grand Ruined Temple");
    case 69:
        return session.script_variable(curse_town_cell) == 7 ? N_("Teshwave Ruins")
                                                             : N_("Hillsfar Ruins");
    default:
        return N_("Curse of the Azure Bonds");
    }
}

// A Secret of the Silver Blades area's name, as the cluebook's maps and the
// scripts' own words name it. Area 0 is the opening vision, which has no map.
[[nodiscard]] const char *secret_area_name(unsigned area_id)
{
    switch (area_id)
    {
    case 16:
        return N_("New Verdigris");
    case 32:
        return N_("Ruins of Old Verdigris");
    case 33:
        return N_("Well of Knowledge");
    case 34:
        return N_("Black Circle Headquarters");
    // Mine levels 1 to 8, then levels 9 and 10 with the way to the temple.
    case 48:
    case 49:
        return N_("Mines of Verdigris");
    case 50:
        return N_("Temple of Tyr");
    case 64:
        return N_("Dungeon, levels 10 to 7");
    case 65:
        return N_("Dungeon, levels 6 to 3");
    case 66:
        return N_("Dungeon, levels 2 and 1");
    case 68:
        return N_("Drider Base");
    case 80:
        return N_("Western Crevasses");
    case 81:
        return N_("Frost Giant Village");
    case 82:
        return N_("Eastern Crevasses");
    case 96:
        return N_("Castle Entrance");
    case 97:
        return N_("Middle Level of the Castle");
    case 98:
        return N_("Dreadlord's Sanctum");
    default:
        return N_("Secret of the Silver Blades");
    }
}

// Gateway's maps as the cluebook's sections name them (docs/PROJECT-REFERENCE.md,
// Area names): one map a place, the overland's six by their region, and the
// final battle's four as Ascore.
[[nodiscard]] const char *gateway_area_name(unsigned area_id)
{
    switch (area_id)
    {
    case 1:
        return N_("Yartar");
    case 2:
        return N_("Kraken Complex in Sub-Yartar");
    case 3:
        return N_("Nesme");
    case 4:
        return N_("Silverymoon");
    case 5:
        return N_("Everlund");
    case 6:
        return N_("Neverwinter");
    case 7:
        return N_("Port Llast and the Gallant Prince");
    case 8:
        return N_("Luskan");
    case 9:
        return N_("Hosttower of the Arcane");
    case 10:
        return N_("Uttersea, Tuern");
    case 11:
        return N_("Gundarlun");
    case 12:
        return N_("Purple Rocks");
    case 13:
        return N_("Kraken Headquarters");
    case 14:
        return N_("Secomber");
    case 15:
        return N_("Loudwater");
    case 16:
        return N_("Llorkh");
    case 17:
        return N_("Arena Beneath Llorkh");
    case 18:
        return N_("Star Mounts");
    case 19:
        return N_("Sundabar");
    case 20:
    case 27:
    case 28:
    case 29:
    case 30:
        return N_("Ascore");
    case 21:
        return N_("The Sword Coast");
    case 22:
        return N_("The Dessarin Valley");
    case 23:
        return N_("The Silver Marches");
    case 24:
        return N_("The Eastern Wilds");
    case 25:
        return N_("The High Forest");
    case 26:
        return N_("The Delimbiyr Vale");
    default:
        return N_("Gateway to the Savage Frontier");
    }
}

// The areas the session can enter: the town (0), the Slums (20), Kuto's
// Well's plaza (29) and catacombs (32), and Podol Plaza (18).
[[nodiscard]] const char *district_name(unsigned area_id)
{
    if (area_id == 20)
    {
        return N_("Slums");
    }
    if (area_id == 18)
    {
        return N_("Podol Plaza");
    }
    if (area_id == 29 || area_id == 32)
    {
        return N_("Kuto's Well");
    }
    if (area_id == 2)
    {
        return N_("Cadorna Textile House");
    }
    if (area_id == 15)
    {
        return N_("Mendor's Library");
    }
    if (area_id == 21)
    {
        return N_("Sokal Keep");
    }
    if (area_id == 26)
    {
        return N_("Wilderness");
    }
    if (area_id == 14)
    {
        return N_("Kovel Mansion");
    }
    if (area_id == 24 || area_id == 31)
    {
        return N_("Temple of Bane");
    }
    if (area_id == 17)
    {
        return N_("Nomad Camp");
    }
    if (area_id == 22 || area_id == 23)
    {
        return N_("Pyramid");
    }
    // The western and eastern windows' caves.
    if (area_id == 25 || area_id == 27)
    {
        return N_("Wilderness");
    }
    if (area_id == 13)
    {
        return N_("Kobold Caves");
    }
    if (area_id == 16 || area_id == 30)
    {
        return N_("Lizard Men's Keep");
    }
    if (area_id == 10)
    {
        return N_("Valhingen Graveyard");
    }
    if (area_id == 9)
    {
        return N_("Stojanow Gate");
    }
    if (area_id == 6)
    {
        return N_("Old Town");
    }
    if (area_id == 3 || area_id == 4 || area_id == 5 || area_id == 7)
    {
        return N_("Valjevo Castle");
    }
    if (area_id == 1)
    {
        return N_("Buccaneers' Base");
    }
    if (area_id == 28)
    {
        return N_("Zhentil Outpost");
    }
    return N_("New Phlan");
}

} // namespace

// The name of the area the party is in, in the game being played, in the
// player's language; with no session, the game's first area. A design names
// its areas itself, as its designer wrote them.
[[nodiscard]] String place_name(opengold::GoldBoxGame game,
                                const opengold::ExplorationSession *session)
{
    if (!session)
    {
        return presentation::gs(opengold::game_title(game));
    }
    if (!session->dax())
    {
        const auto name = session->area_name();
        return name.empty() ? i18n::text(N_("Unlimited Adventures")) : String::utf8(name.c_str());
    }
    static const TourSnapshot none;
    const auto *campaign = session ? session->dax() : nullptr;
    const TourSnapshot &s = campaign ? campaign->snapshot() : none;
    switch (game)
    {
    case opengold::GoldBoxGame::pool_of_radiance:
        return i18n::text(district_name(s.area_id));
    case opengold::GoldBoxGame::secret_of_the_silver_blades:
        return secret_area_name(s.area_id);
    case opengold::GoldBoxGame::gateway_to_the_savage_frontier:
        return gateway_area_name(s.area_id);
    case opengold::GoldBoxGame::curse_of_the_azure_bonds:
        return i18n::text(campaign ? curse_area_name(s, *campaign)
                                   : N_("Curse of the Azure Bonds"));
    default:
        return i18n::text(opengold::game_title(game));
    }
}

namespace
{
// A Teleport destination's name: its place, and which of the place's maps.
[[nodiscard]] const char *teleport_place(unsigned map)
{
    switch (map)
    {
    case 29:
        return N_("Kuto's Well, the plaza");
    case 32:
        return N_("Kuto's Well, the catacombs");
    case 31:
        return N_("Temple of Bane, the street east of the temple");
    case 24:
        return N_("Temple of Bane, the temple's block");
    case 26:
        return N_("Central Wilderness, the grove");
    case 22:
        return N_("Pyramid, the prison of souls");
    case 23:
        return N_("Pyramid, the laboratories");
    case 25:
        return N_("Western wilderness, the cave");
    case 27:
        return N_("Eastern wilderness, the cave");
    case 16:
        return N_("Lizard Men's Keep, the first level");
    case 30:
        return N_("Lizard Men's Keep, the flooded level");
    case 3:
        return N_("Valjevo Castle, the northwest quarter");
    case 4:
        return N_("Valjevo Castle, the northeast quarter");
    case 5:
        return N_("Valjevo Castle, the southeast quarter");
    case 7:
        return N_("Valjevo Castle, the tower's upper level");
    default:
        return district_name(map);
    }
}

using presentation::all_items_filter;
using presentation::filters_by_shopper;
using presentation::shop_filters;

constexpr std::array loot_filters{N_("All Items"),
                                  N_("Gold, Gems and Jewelry"),
                                  N_("Identified Magic"),
                                  N_("Unidentified Magic"),
                                  N_("Armor"),
                                  N_("Weapons")};

} // namespace

void RolfTourView::_bind_methods()
{
    ADD_SIGNAL(MethodInfo("save_requested", PropertyInfo(Variant::BOOL, "saving")));
    // Each refresh tells the host whether the game is won, for the winner
    // bank (opengold::WinnerCapture).
    ADD_SIGNAL(MethodInfo("game_shown", PropertyInfo(Variant::BOOL, "game_won")));
    // The Menu button: the host opens the in-game menu.
    ADD_SIGNAL(MethodInfo("menu_requested"));
    ADD_SIGNAL(MethodInfo("exploration_refreshed"));
    // The solar map's Change: the host opens the Options.
    ADD_SIGNAL(MethodInfo("options_requested"));
    ADD_SIGNAL(MethodInfo("party_member_selected", PropertyInfo(Variant::INT, "slot")));
    ADD_SIGNAL(MethodInfo("level_up_requested", PropertyInfo(Variant::INT, "id")));
    // Reincarnate from camp: the new body's pages belong to the creation view.
    ADD_SIGNAL(MethodInfo("reincarnation_requested", PropertyInfo(Variant::INT, "caster"),
                          PropertyInfo(Variant::INT, "target"),
                          PropertyInfo(Variant::STRING, "action")));
    ClassDB::bind_method(D_METHOD("tour_visuals"), &RolfTourView::tour_visuals);
}

void RolfTourView::_notification(int what)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_notification(what);
                              });
}

void RolfTourView::respond_to_notification(int what)
{
    if (what == NOTIFICATION_RESIZED && ready_)
    {
        layout();
        required_node<Control>(*this, "TourVisuals").queue_redraw();
    }
}

void RolfTourView::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  always_show_position_ = settings::always_show_position();
                                  prepare_view();
                              });
}

void RolfTourView::prepare_view()
{
    i18n::prepare_ui(*this);
    // Resizing the window can notify this view before dynamic controls exist.
    ready_ = false;
    // Child nodes are scene-owned; these lookups are temporary non-owning views.
    required_node<Button>(*this, "%Continue")
        .connect("pressed", presentation::guarded(this, &RolfTourView::next));
    required_node<Button>(*this, "%Restart")
        .connect("pressed", presentation::guarded(this, &RolfTourView::restart));
    required_node<Button>(*this, "%Left")
        .connect("pressed", presentation::guarded(this, &RolfTourView::left));
    required_node<Button>(*this, "%Right")
        .connect("pressed", presentation::guarded(this, &RolfTourView::right));
    required_node<Button>(*this, "%Forward")
        .connect("pressed", presentation::guarded(this, &RolfTourView::forward));
    required_node<Button>(*this, "%TurnAround")
        .connect("pressed", presentation::guarded(this, &RolfTourView::turn_around));
    required_node<Button>(*this, "%Look")
        .connect("pressed", presentation::guarded(this, &RolfTourView::look));
    required_node<Button>(*this, "%Camp")
        .connect("pressed", presentation::guarded(this, &RolfTourView::camp));
    required_node<Button>(*this, "%Search")
        .connect("pressed", presentation::guarded(this, &RolfTourView::toggle_search));
    required_node<Button>(*this, "%QuestItems")
        .connect("pressed", presentation::guarded(this, &RolfTourView::view_quest_items));
    auto &inventory_button = required_node<Button>(*this, "%Inventory");
    inventory_button.connect("pressed", presentation::guarded(this, &RolfTourView::inventory));
    // The standalone tour keeps its own entry point; the game's party has records.
    inventory_button.set_visible(!embedded_party_);
    required_node<Button>(*this, "InventoryPanel/%Close")
        .connect("pressed", presentation::guarded(this, &RolfTourView::inventory));
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        auto *member = &required_node<Button>(*this, String("%PartyList/Rows/Member") +
                                                         String::num_uint64(slot));
        member->connect("pressed",
                        presentation::guarded(this, &RolfTourView::party_selected).bind(slot));
        member->connect("focus_entered",
                        presentation::guarded(this, &RolfTourView::shop_member_focused).bind(slot));
        member->connect("opened",
                        presentation::guarded(this, &RolfTourView::open_member_sheet).bind(slot));
        member->connect(
            "inventory_requested",
            presentation::guarded(this, &RolfTourView::open_member_inventory).bind(slot));
        member->connect("member_reordered",
                        presentation::guarded(this, &RolfTourView::reorder_party_member));
        auto arrow = presentation::instantiate_control<Button>(
            "res://scenes/control_templates/party_advance.tscn");
        arrow->set_text(i18n::text(N_("Level up")));
        arrow->connect("pressed",
                       presentation::guarded(this, &RolfTourView::level_up_requested).bind(slot));
        presentation::attach_child(*member, std::move(arrow));
    }
    required_node<ItemList>(*this, "%Choices")
        .connect("gui_input", presentation::guarded(this, &RolfTourView::choices_input));
    required_node<Window>(*this, "%ChoiceModal")
        .connect("window_input", presentation::guarded(this, &RolfTourView::choice_window_input));
    auto &filter = required_node<OptionButton>(*this, "%ShopFilter");
    for (const char *kind : shop_filters)
    {
        filter.add_item(i18n::text(kind));
    }
    filter.select(static_cast<std::int32_t>(all_items_filter));
    filter.connect("item_selected",
                   presentation::guarded(this, &RolfTourView::shop_filter_selected));
    required_node<Label>(*this, "%FilterLabel").set_text(i18n::text(N_("Filter")));
    auto &loot_filter = required_node<OptionButton>(*this, "%LootFilter");
    for (const char *kind : loot_filters)
    {
        loot_filter.add_item(i18n::text(kind));
    }
    loot_filter.connect("item_selected",
                        presentation::guarded(this, &RolfTourView::loot_filter_selected));
    required_node<ItemList>(*this, "%Choices")
        .connect("resized", presentation::guarded(this, &RolfTourView::fit_choice_columns));
    required_node<ItemList>(*this, "InventoryPanel/%Items")
        .connect("item_selected", presentation::guarded(this, &RolfTourView::inventory_selected));
    required_node<ItemList>(*this, "InventoryPanel/%Items")
        .connect("gui_input", presentation::guarded(this, &RolfTourView::inventory_input));
    auto &strategy = required_node<OptionButton>(*this, "InventoryPanel/%AutoEquipStrategy");
    strategy.add_item(i18n::text(N_("Maximize defense")));
    strategy.add_item(i18n::text(N_("Maximize damage")));
    strategy.connect("item_selected",
                     presentation::guarded(this, &RolfTourView::inventory_strategy_selected));
    required_node<Button>(*this, "InventoryPanel/%Equip")
        .connect("pressed",
                 presentation::guarded(this, &RolfTourView::equip_item).bind(true, false));
    required_node<Button>(*this, "InventoryPanel/%Unequip")
        .connect("pressed",
                 presentation::guarded(this, &RolfTourView::equip_item).bind(false, false));
    required_node<Control>(*this, "InventoryPanel")
        .connect("equipment_set_requested",
                 presentation::guarded(this, &RolfTourView::change_inventory_set));
    required_node<Button>(*this, "InventoryPanel/%Halve")
        .connect("pressed",
                 presentation::guarded(this, &RolfTourView::change_stack).bind(true, 0, 0));
    required_node<Button>(*this, "InventoryPanel/%Join")
        .connect("pressed",
                 presentation::guarded(this, &RolfTourView::change_stack).bind(false, 0, 0));
    required_node<Control>(*this, "InventoryPanel")
        .connect("split_requested",
                 presentation::guarded(this, &RolfTourView::split_inventory_stack));
    required_node<Button>(*this, "InventoryPanel/%Trade")
        .connect("pressed", presentation::guarded(this, &RolfTourView::open_trade_menu));
    required_node<Window>(*this, "InventoryPanel/%TradePopup")
        .connect("window_input", presentation::guarded(this, &RolfTourView::trade_popup_input));
    auto &recipients = required_node<ItemList>(*this, "InventoryPanel/%TradeRecipients");
    recipients.connect("item_clicked",
                       presentation::guarded(this, &RolfTourView::trade_recipient_clicked));
    recipients.connect("item_activated",
                       presentation::guarded(this, &RolfTourView::trade_recipient_chosen));
    required_node<Button>(*this, "InventoryPanel/%Identify")
        .connect("pressed", presentation::guarded(this, &RolfTourView::identify_item));
    required_node<Button>(*this, "InventoryPanel/%CastIdentify")
        .connect("pressed", presentation::guarded(this, &RolfTourView::cast_identify));
    required_node<Button>(*this, "InventoryPanel/%Sell")
        .connect("pressed", presentation::guarded(this, &RolfTourView::give_up_item).bind(true));
    required_node<Button>(*this, "InventoryPanel/%UndoSale")
        .connect("pressed", presentation::guarded(this, &RolfTourView::undo_shop_sale));
    required_node<Button>(*this, "InventoryPanel/%Drop")
        .connect("pressed", presentation::guarded(this, &RolfTourView::give_up_item).bind(false));
    required_node<Button>(*this, "InventoryPanel/%UseItem")
        .connect("pressed", presentation::guarded(this, &RolfTourView::use_inventory_item));
    required_node<Button>(*this, "%Cast")
        .connect("pressed", presentation::guarded(this, &RolfTourView::cast_menu));
    required_node<Button>(*this, "CastPanel/%Close")
        .connect("pressed", presentation::guarded(this, &RolfTourView::cast_menu));
    required_node<OptionButton>(*this, "CastPanel/%Action")
        .connect("item_selected", presentation::guarded(this, &RolfTourView::cast_action_selected));
    required_node<Button>(*this, "CastPanel/%Use")
        .connect("pressed", presentation::guarded(this, &RolfTourView::cast_use));
    required_node<Button>(*this, "MemberSheet/%Spells")
        .connect("pressed", presentation::guarded(this, &RolfTourView::open_member_spells));
    required_node<Button>(*this, "MemberSheet/%Inventory")
        .connect("pressed", presentation::guarded(this, &RolfTourView::open_sheet_inventory));
    required_node<Button>(*this, "MemberSheet/%MakeLeader")
        .connect("pressed", presentation::guarded(this, &RolfTourView::make_sheet_leader));
    required_node<Button>(*this, "MemberSheet/%Close")
        .connect("pressed", presentation::guarded(this, &RolfTourView::close_sheet));
    required_node<Window>(*this, "MemberSheet")
        .connect("close_requested", presentation::guarded(this, &RolfTourView::close_sheet));
    required_node<Window>(*this, "MemberSheet")
        .connect("window_input", presentation::guarded(this, &RolfTourView::member_sheet_input));
    required_node<Button>(*this, "%LeaveShop")
        .connect("pressed", presentation::guarded(this, &RolfTourView::leave_shop));
    required_node<Button>(*this, "%ShopRecord")
        .connect("pressed", presentation::guarded(this, &RolfTourView::open_selected_member_sheet));
    required_node<Button>(*this, "%LeaveTemple")
        .connect("pressed", presentation::guarded(this, &RolfTourView::leave_temple));
    required_node<Button>(*this, "%Appraise")
        .connect("pressed", presentation::guarded(this, &RolfTourView::appraise_at_shop));
    required_node<Button>(*this, "%DetectMagic")
        .connect("pressed", presentation::guarded(this, &RolfTourView::detect_treasure_magic));
    required_node<Button>(*this, "%TakeAll")
        .connect("pressed", presentation::guarded(this, &RolfTourView::take_all_treasure));
    connect_solar_map();
    auto &menu = required_node<Button>(*this, "%Menu");
    menu.connect("pressed", presentation::guarded(this, &RolfTourView::request_menu));
    menu.set_visible(embedded_party_);
    ready_ = true;
    layout();
    if (Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    const auto args = OS::get_singleton()->get_cmdline_user_args();
    no_fog_ = settings::flag("--no-fog");
    town_check_ = args.has("--town-check");
    checking_ = args.has("--tour-check") || town_check_;
    rest_check_ = args.has("--rest-check");
    mastery_rest_check_ = args.has("--mastery-rest-check");
    capture_ = args.has("--capture");
    if (campaign_ && args.has("--party-check"))
    {
        town_check_ = checking_ = true;
    }
    // An original OpenGoldBox footstep cue, not extracted SSI sound data.
    footstep_.instantiate();
    footstep_->set_format(AudioStreamWAV::FORMAT_16_BITS);
    footstep_->set_mix_rate(22050);
    PackedByteArray samples;
    samples.resize(2205 * 2);
    std::uint32_t noise = 7;
    for (int i = 0; i < 2205; ++i)
    {
        noise = noise * 1664525U + 1013904223U;
        const double envelope = std::exp(-i / 280.0);
        const auto sample =
            static_cast<std::int16_t>((static_cast<int>(noise >> 16) - 32768) * 0.13 * envelope);
        samples.set(i * 2, static_cast<std::uint16_t>(sample) & 255);
        samples.set(i * 2 + 1, static_cast<std::uint16_t>(sample) >> 8);
    }
    footstep_->set_data(samples);
    auto &footstep = required_node<AudioStreamPlayer>(*this, "Footstep");
    footstep.set_stream(footstep_);
    footstep_full_volume_ = footstep.get_volume_linear();
    // The storm's thunder is the original's own sample, from the player's
    // game; a game without the sound bank leaves it silent.
    const auto game = presentation::path_from_godot(application_settings(*this).game_path());
    if (std::filesystem::is_directory(game))
    {
        try
        {
            original_sound_ = std::make_unique<SoundPlayer>(
                SoundBank::load(game),
                std::make_unique<GodotSoundOutput>(
                    required_node<AudioStreamPlayer>(*this, "OriginalSound")));
        }
        catch (const std::runtime_error &)
        {
            original_sound_.reset();
        }
    }
    // Pools of Darkness and Treasures step to their own footstep (explore.pas,
    // StepForward) and play their scripts' sound effects (eclvm.pas,
    // EclPlaySound), from the player's copy of the game.
    const auto chosen = application_settings(*this).chosen_game();
    if (chosen == opengold::GoldBoxGame::pools_of_darkness ||
        chosen == opengold::GoldBoxGame::treasures_of_the_savage_frontier)
    {
        const auto folder =
            presentation::path_from_godot(application_settings(*this).game_folder(chosen));
        try
        {
            if (std::filesystem::is_directory(folder))
            {
                game_sounds_ = std::make_unique<SoundPlayer>(
                    SoundBank::load(folder, chosen), std::make_unique<GodotSoundOutput>(footstep));
            }
        }
        catch (const std::runtime_error &)
        {
            game_sounds_.reset();
        }
    }
    apply_sound_volume();
    setup_rest();
    setup_inn_rest();
    setup_wait();
    if (entry_ == Entry::new_campaign)
    {
        restart();
    }
    if (embedded_party_)
    {
        required_node<Button>(*this, "%Restart").hide();
    }
}

bool RolfTourView::shop_layout() const
{
    return session_ && session_->snapshot().phase == TourPhase::shopping;
}

void RolfTourView::layout()
{
    required_node<Node>(*this, "Layout").call("apply_layout", shop_layout());
    required_node<Label>(*this, "%Legend").hide();
    required_node<Node>(*this, "MemberSheet/WindowLayout").call("fit", Vector2i(get_size()));
}

RolfTourSession &RolfTourView::dax_session() const
{
    auto *campaign = dax();
    if (!campaign)
    {
        throw std::logic_error("No DAX campaign is being played");
    }
    return *campaign;
}

opengold::ua::UaSession *RolfTourView::played_design() const noexcept
{
    return dynamic_cast<opengold::ua::UaSession *>(session_.get());
}

String RolfTourView::member_name(opengold::MemberId id) const
{
    return presentation::gs(campaign_->member(id).character.sheet().name);
}

void RolfTourView::restart()
{
    loot_search_.reset();
    loot_filter_ = opengold::por::LootFilter::all;
    shop_sales_.clear();
    bool loading_campaign = false;
    forget_monster_picture();
    try
    {
        auto &settings = application_settings(*this);
        error_ = "";
        if (!campaign_ || !embedded_party_)
        {
            // The town on its own plays an SRD fighter.
            campaign_ = new_campaign_party(GameRules{}, game_rules_files(settings));
            opengold::rules::CharacterDraft d;
            d.race = "human";
            d.gender = "female";
            d.character_class = "fighter";
            d.alignment = "neutral_good";
            d.background = "soldier";
            d.name = "Adventurer";
            d.rolled = true;
            for (auto &roll : d.rolls)
            {
                roll = {{6, 5, 4, 1}, 3};
            }
            (void)campaign_->add_pc(opengold::Character(*campaign_->character_rules(), d, {}));
            campaign_->add_coins(Coin::gold, 9999);
        }
        campaign_->gifts_raise_npc_morale(settings::gifts_to_npcs(settings.chosen_game()));
        required_node<RichTextLabel>(*this, "%Dialogue").call("reset_history");
        if (session_)
        {
            session_->restart();
            session_->campaign_party(campaign_);
        }
        else if (settings.chosen_game() == opengold::GoldBoxGame::unlimited_adventures)
        {
            // A design made with the kit, from the kit's folder and the
            // design's (docs/PROJECT-REFERENCE.md, From the startup menu).
            session_ = std::make_unique<opengold::ua::UaSession>(
                opengold::ua::UaSession::start(opengold::ua::DesignFiles(
                    presentation::path_from_godot(settings.game_folder(settings.chosen_game())),
                    presentation::path_from_godot(settings.design_folder()))));
            apply_design_difficulty();
            apply_step_times();
            session_->campaign_party(campaign_);
        }
        else
        {
            // The game chosen on the startup menu: Pool of Radiance's campaign
            // with OpenGoldBox's data for it, or another game's from its folder.
            const auto game = settings.chosen_game();
            loading_campaign = true;
            const bool pool_of_radiance = game == opengold::GoldBoxGame::pool_of_radiance;
            if (pool_of_radiance)
            {
                session_ =
                    std::make_unique<opengold::DaxExplorationSession>(opengold::load_campaign(
                        presentation::path_from_godot(settings.game_path()), game,
                        {&game_encounters(), &game_wall_art(game), game_monsters(game)}));
            }
            else
            {
                session_ =
                    std::make_unique<opengold::DaxExplorationSession>(opengold::load_campaign(
                        presentation::path_from_godot(settings.game_folder(game)), game));
            }
            loading_campaign = false;
            auto &campaign = dax_session();
            apply_session_settings(campaign);
            apply_step_times();
            if (pool_of_radiance)
            {
                use_shop_data(settings, campaign);
                campaign.companion_rules(campaign_->character_rules(), game_companions());
            }
            if (campaign_)
            {
                campaign.campaign_party(campaign_);
                campaign_->forget_spells_past_worn_slots(settings::ring_spells_forgotten(game));
            }
        }
        rendered_pose_.reset();
        rendered_sprite_id_ = 999;
        shown_approach_ = 0;
        approach_seconds_ = 0;
        displayed_ticket_ = 0;
        played_footsteps_ = 0;
        played_thunder_ = 0;
        played_script_sounds_ = 0;
        played_music_starts_ = 0;
        music_.reset();
        shown_revision_ = 0;
        shown_shop_purchase_ = 0;
        session_->advance(0);
    }
    catch (const std::exception &error)
    {
        session_.reset();
        forget_monster_picture();
        error_ = String::utf8(error.what());
        if (loading_campaign)
        {
            const auto &settings = application_settings(*this);
            const auto game = settings.chosen_game();
            error_ +=
                String("\n") + i18n::format("Check the {game} data folder at {folder}.",
                                            {{"game", presentation::gs(opengold::game_title(game))},
                                             {"folder", settings.game_folder(game)}});
        }
    }
    refresh();
}

void RolfTourView::next()
{
    if (!session_)
    {
        return;
    }
    if (fight_waits_on_picture_ || approach_in_progress())
    {
        return;
    }
    const auto &s = session_->snapshot();
    auto &choices = required_node<ItemList>(*this, "%Choices");
    const auto selected = choices.get_selected_items();
    if (s.phase == TourPhase::shopping)
    {
        if (!selected.is_empty())
        {
            dax_session().buy(s.continue_ticket,
                              shop_rows_.at(static_cast<std::size_t>(selected[0])));
        }
    }
    else if (s.phase == TourPhase::treasure)
    {
        const auto item = static_cast<std::int64_t>(
            required_node<Control>(*this, "%LootItems").call("selected_index"));
        take_treasure(item);
    }
    else if (s.phase == TourPhase::awaiting_input)
    {
        session_->input(s.continue_ticket,
                        required_node<LineEdit>(*this, "%Answer").get_text().utf8().get_data());
    }
    else
    {
        auto choice = selected.is_empty() ? 0 : selected[0];
        if (!selected.is_empty() && dax() && dax()->listed_buck_rogers_gear_owner())
        {
            const Dictionary entry = choices.get_item_metadata(choice);
            choice = static_cast<std::int32_t>(entry.get("choice", choice));
        }
        session_->choose(s.continue_ticket, choice);
    }
    refresh();
}

namespace
{
// A shop's stock fills three columns, each narrower than a third of the list
// by its item's padding and the gap between columns.
constexpr int shop_column_count = 3;
constexpr int shop_column_margin = 16;
} // namespace

// A shop lists its stock in three equal columns across the list; every other
// list, a treasure's too, in one.
void RolfTourView::fit_choice_columns()
{
    auto &choices = required_node<ItemList>(*this, "%Choices");
    const bool shop = session_ && session_->snapshot().phase == TourPhase::shopping;
    choices.set_max_columns(shop ? shop_column_count : 1);
    choices.set_fixed_column_width(
        shop ? std::max(0, static_cast<int>(choices.get_size().x) / shop_column_count -
                               shop_column_margin)
             : 0);
}

// Whether a shop's filter lists the item: armor and shields, weapons, the
// rest, or all.
bool RolfTourView::passes_shop_filter(const opengold::por::Equipment &item) const
{
    return !campaign_ ||
           presentation::shop_filter_matches(*campaign_, campaign_->selected(), shop_filter_, item);
}

void RolfTourView::shop_filter_selected(std::int64_t index)
{
    shop_filter_ = index;
    // The list is drawn again under the new filter.
    displayed_ticket_ = 0;
    refresh();
}

void RolfTourView::loot_filter_selected(std::int64_t index)
{
    if (loot_search_ || !session_ || session_->snapshot().phase != TourPhase::treasure ||
        index < 0 || index >= static_cast<std::int64_t>(loot_filters.size()))
    {
        return;
    }
    loot_filter_ = static_cast<opengold::por::LootFilter>(index);
    show_loot_items(true);
    refresh();
}

void RolfTourView::choice_window_input(const Ref<InputEvent> &event)
{
    if (dax() && dax()->appraisal_close_choice() && presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "%ChoiceModal").set_input_as_handled();
        leave_temple();
        return;
    }
    const Ref<InputEventKey> key = event;
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && key->get_keycode() == Key::KEY_J)
    {
        // The original's optional STING key still belongs to the training prompt.
        required_node<Window>(*this, "%ChoiceModal").set_input_as_handled();
        respond_to_input(event);
    }
}

// A dialogue answer takes one click. A purchase still takes a double click
// or the explicit Buy action, and treasure keeps its Take action.
void RolfTourView::choices_input(const Ref<InputEvent> &event)
{
    const Ref<InputEventMouseButton> click = event;
    if (click.is_null() || click->get_button_index() != MOUSE_BUTTON_LEFT || !click->is_pressed() ||
        !session_)
    {
        return;
    }
    const auto &state = session_->snapshot();
    const bool purchase = state.phase == TourPhase::shopping && click->is_double_click();
    const bool prompt = state.phase == TourPhase::awaiting_continue && state.choices.size() > 1 &&
                        !fight_waits_on_picture_;
    if (!purchase && !prompt)
    {
        return;
    }
    auto &choices = required_node<ItemList>(*this, "%Choices");
    if (prompt && click->is_double_click())
    {
        choices.accept_event();
        return;
    }
    const auto row = choices.get_item_at_position(click->get_position(), true);
    if (row >= 0 && !choices.is_item_disabled(row) && choices.is_item_selectable(row))
    {
        choices.select(row);
        choices.accept_event();
        next();
    }
}

// On the wilderness map the three buttons step west, north and east, as the
// original's arrow keys do there.
bool RolfTourView::on_overland() const
{
    return session_ && session_->snapshot().overland;
}

void RolfTourView::left()
{
    movement(on_overland() ? ExplorationCommand::west : ExplorationCommand::turn_left);
}

void RolfTourView::right()
{
    movement(on_overland() ? ExplorationCommand::east : ExplorationCommand::turn_right);
}

void RolfTourView::forward()
{
    movement(on_overland() ? ExplorationCommand::north : ExplorationCommand::forward);
}

void RolfTourView::turn_around()
{
    movement(on_overland() ? ExplorationCommand::south : ExplorationCommand::turn_around);
}

void RolfTourView::setup_wait()
{
    auto &window = *presentation::attach_modal_dialog(*this, "WaitDialog");
    window.set_title(i18n::text(N_("Wait")));
    window.connect("close_requested", presentation::guarded(this, &RolfTourView::close_wait));
    window.connect("window_input", presentation::guarded(this, &RolfTourView::wait_input));
    required_node<Label>(window, "Content/Duration/Label")
        .set_text(i18n::text(N_("Hours to wait")));
    auto &hours = required_node<Range>(window, "Content/Duration/Hours");
    hours.set_max(max_exploration_wait_hours);
    hours.connect("value_changed", presentation::guarded(this, &RolfTourView::update_wait));
    auto &cancel = required_node<Button>(window, "Content/Actions/Cancel");
    cancel.set_text(i18n::text(N_("Cancel")));
    cancel.connect("pressed", presentation::guarded(this, &RolfTourView::close_wait));
    auto &confirm = required_node<Button>(window, "Content/Actions/Confirm");
    confirm.set_text(i18n::text(N_("Wait")));
    confirm.connect("pressed", presentation::guarded(this, &RolfTourView::confirm_wait));
    required_node<Button>(*this, "%Wait")
        .connect("pressed", presentation::guarded(this, &RolfTourView::show_wait));
}

bool RolfTourView::can_wait() const
{
    return campaign_ && session_ && session_->can_leave() && !campaign_->in_combat() &&
           !on_solar_map() && !campaign_->state().spell_rest && !campaign_->state().training_rest;
}

void RolfTourView::show_wait()
{
    if (!can_wait())
    {
        return;
    }
    auto &window = required_node<Window>(*this, "WaitDialog");
    auto &hours = required_node<Range>(window, "Content/Duration/Hours");
    hours.set_value_no_signal(1);
    update_wait(1);
    window.popup_centered();
    // SpinBox is omitted from the extension build profile. Its editor is a LineEdit.
    Object *editor = hours.call("get_line_edit");
    if (auto *line = Object::cast_to<LineEdit>(editor))
    {
        line->grab_focus();
        line->select_all();
    }
}

void RolfTourView::update_wait(double duration)
{
    auto &window = required_node<Window>(*this, "WaitDialog");
    const auto design_minutes = static_cast<unsigned>(campaign_->state().time_minutes % 1440);
    const auto clock = dax()
                           ? dax()->game_clock()
                           : GameClock{.hour = design_minutes / 60, .minute = design_minutes % 60};
    const auto game = campaign_->game();
    const auto format = settings::adventure_clock_format();
    const auto formatted = [&](unsigned hour)
    {
        const auto time = format_adventure_clock(hour, clock.minute, format, game);
        return String(time.c_str());
    };
    const auto future = clock.hour + static_cast<unsigned>(duration);
    const auto days = future / 24;
    required_node<Label>(window, "Content/Current")
        .set_text(i18n::format(N_("Current time: {time}"), {{"time", formatted(clock.hour)}}));
    required_node<Label>(window, "Content/Projected")
        .set_text(
            i18n::format(days == 0   ? N_("Wait until {time} today")
                         : days == 1 ? N_("Wait until {time} tomorrow")
                                     : N_("Wait until {time} in {days} days"),
                         {{"time", formatted(future % 24)}, {"days", String::num_uint64(days)}}));
}

void RolfTourView::confirm_wait()
{
    if (!can_wait())
    {
        close_wait();
        return;
    }
    auto &window = required_node<Window>(*this, "WaitDialog");
    auto &hours = required_node<Range>(window, "Content/Duration/Hours");
    hours.call("apply");
    if (session_->wait_for(std::chrono::hours{static_cast<int>(hours.get_value())}))
    {
        close_wait();
        refresh();
    }
}

void RolfTourView::close_wait()
{
    required_node<Window>(*this, "WaitDialog").hide();
    auto &opener = required_node<Button>(*this, "%Wait");
    if (opener.is_visible_in_tree() && !opener.is_disabled())
    {
        opener.grab_focus();
    }
}

void RolfTourView::wait_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        close_wait();
        get_viewport()->set_input_as_handled();
    }
}

void RolfTourView::toggle_search()
{
    if (!session_)
    {
        return;
    }
    session_->set_searching(!session_->snapshot().searching);
    refresh();
}

void RolfTourView::request_menu()
{
    emit_signal("menu_requested");
}

std::optional<opengold::UnidentifiedMagic> RolfTourView::auto_equip_setting()
{
    if (!settings::auto_equip())
    {
        return std::nullopt;
    }
    return settings::skip_unidentified_magic() ? opengold::UnidentifiedMagic::skip
                                               : opengold::UnidentifiedMagic::equip;
}

void RolfTourView::apply_session_settings(RolfTourSession &campaign)
{
    campaign.encounter_challenge(settings::encounter_challenge());
    campaign.difficulty(settings::difficulty_setting());
    campaign.set_auto_equip(auto_equip_setting());
    campaign.keep_mines_safe(settings::secret_mines_stay_safe());
    campaign.train_after_win(settings::curse_win_training());
    campaign.keep_vaults(settings::vault_folder());
}

void RolfTourView::apply_design_difficulty()
{
    if (auto *design = played_design())
    {
        design->difficulty(settings::difficulty(), settings::design_difficulty());
    }
}

void RolfTourView::apply_step_times()
{
    if (session_)
    {
        const auto game = application_settings(*this).chosen_game();
        session_->step_times({settings::step_time(game), settings::search_step_time(game)});
    }
}

std::optional<std::tuple<unsigned, bool, bool>> RolfTourView::autosave_map() const
{
    if (!is_visible_in_tree() || !is_processing() || !session_ || !can_leave() ||
        required_node<Control>(*this, "InventoryPanel").is_visible())
    {
        return std::nullopt;
    }
    const auto &map = session_->snapshot();
    return std::tuple{map.area_id, map.overland, map.solar_map};
}

void RolfTourView::apply_settings()
{
    if (campaign_)
    {
        const auto game = application_settings(*this).chosen_game();
        campaign_->forget_spells_past_worn_slots(settings::ring_spells_forgotten(game));
        campaign_->gifts_raise_npc_morale(settings::gifts_to_npcs(game));
    }
    if (auto *campaign = dax())
    {
        apply_session_settings(*campaign);
    }
    const bool showed_position = always_show_position_;
    always_show_position_ = settings::always_show_position();
    apply_design_difficulty();
    apply_step_times();
    // The solar map's options show at once (rolf_tour_solar_map.cpp), and so
    // do the position and the area map.
    if (on_solar_map() || showed_position != always_show_position_)
    {
        refresh();
        required_node<Control>(*this, "TourVisuals").queue_redraw();
    }
}

void RolfTourView::apply_sound_volume()
{
    if (original_sound_)
    {
        original_sound_->set_volume(settings::sound_volume(settings::SoundKind::effects));
    }
    if (music_)
    {
        music_->set_volume(settings::sound_volume(settings::SoundKind::music));
    }
    if (game_sounds_)
    {
        game_sounds_->set_volume(settings::sound_volume(settings::SoundKind::effects));
        return;
    }
    const auto share = static_cast<float>(settings::volume_share(settings::SoundKind::effects));
    required_node<AudioStreamPlayer>(*this, "Footstep")
        .set_volume_linear(footstep_full_volume_ * share);
}

void RolfTourView::look()
{
    if (!required_node<Button>(*this, "%Look").is_disabled())
    {
        movement(ExplorationCommand::look);
    }
}

void RolfTourView::view_quest_items()
{
    auto *tour = dax();
    if (!tour || !tour->can_view_quest_items())
    {
        return;
    }
    const auto items = tour->quest_items();
    if (items.empty())
    {
        show_note(i18n::text(N_("Empty!")));
        return;
    }
    auto &list = required_node<ItemList>(*this, "%QuestItemList");
    list.clear();
    for (const auto name : items)
    {
        list.set_item_selectable(list.add_item(i18n::text(name)), false);
    }
    required_node<AcceptDialog>(*this, "%QuestInventory").popup_centered();
}

void RolfTourView::appraise_at_shop()
{
    if (!dax())
    {
        return;
    }
    dax_session().appraise_at_shop(session_->snapshot().continue_ticket);
    refresh();
}

void RolfTourView::leave_temple()
{
    if (auto *town = dax())
    {
        auto leave = town->appraisal_close_choice();
        if (!leave)
        {
            leave = town->temple_leave_choice();
        }
        if (leave)
        {
            town->choose(town->snapshot().continue_ticket, *leave);
            refresh();
        }
    }
}

void RolfTourView::leave_shop()
{
    if (!dax())
    {
        return;
    }
    const auto &s = session_->snapshot();
    if (s.phase != TourPhase::treasure)
    {
        if (dax_session().leave_shop(s.continue_ticket))
        {
            shop_sales_.clear();
        }
        refresh();
        return;
    }
    if (loot_search_)
    {
        loot_search_.reset();
        treasure_notice_ = String();
    }
    // As in the original, leaving with items in the pile asks first.
    if (dax_session().treasure_entry_count() && !treasure_leave_warned_)
    {
        treasure_leave_warned_ = true;
        refresh();
        return;
    }
    treasure_leave_warned_ = false;
    treasure_notice_ = String();
    dax_session().leave_treasure(s.continue_ticket);
    refresh();
}

namespace
{
// The camp action that casts a member's Detect Magic under the original
// rules, as their treasure menu offers it (postcbt.pas, LootMenu): its first
// memorized.
std::optional<std::string> detect_magic_action(const opengold::CampaignParty &campaign,
                                               opengold::MemberId id)
{
    if (!campaign.rule_module().plays_original_records())
    {
        return std::nullopt;
    }
    for (const auto &action : campaign.camp_actions(id))
    {
        if (action.id.ends_with(":detect_magic"))
        {
            return action.id;
        }
    }
    return std::nullopt;
}
} // namespace

void RolfTourView::detect_treasure_magic()
{
    if (loot_search_ || !campaign_ || !campaign_->selected())
    {
        return;
    }
    const auto id = campaign_->selected();
    const auto action = detect_magic_action(*campaign_, id);
    if (!action)
    {
        return;
    }
    const bool miscast = campaign_->use_camp_action(id, id, *action).miscast;
    treasure_leave_warned_ = false;
    treasure_notice_ =
        i18n::format(miscast ? N_("{name} miscasts a spell.")
                             : N_("{name} casts Detect Magic: a * marks each magic item."),
                     {{"name", member_name(id)}});
    // The pile is listed again, marked, at the next refresh.
    displayed_ticket_ = std::numeric_limits<std::uint64_t>::max();
    refresh();
}

void RolfTourView::take_treasure(std::int64_t item)
{
    const auto &s = session_->snapshot();
    if (loot_search_ || item < 0 ||
        item >= static_cast<std::int64_t>(dax_session().treasure_entry_count()) || !campaign_)
    {
        return;
    }
    const auto index = static_cast<std::size_t>(item);
    if (!dax_session().treasure_matches(index, loot_filter_))
    {
        return;
    }
    const auto &pile = dax_session().treasure_pile();
    const bool is_money = index == pile.size();
    const bool shared_funds =
        is_money ||
        opengold::por::valuable_kind(dax_session().game(), pile[index]) == opengold::Coin::gems;
    const auto label = is_money ? shop_amount(*campaign_, dax_session().treasure_money())
                                : i18n::text(pile[index].label());
    treasure_leave_warned_ = false;
    if (dax_session().take_treasure(s.continue_ticket, index))
    {
        treasure_notice_ =
            shared_funds
                ? i18n::format(N_("The party takes {amount}."), {{"amount", label}})
                : i18n::format(N_("{name} takes {item}."),
                               {{"name", member_name(campaign_->selected())}, {"item", label}});
    }
    else
    {
        treasure_notice_ = i18n::text(s.diagnostic);
    }
}

RolfTourView::LootSearch::LootSearch(std::uint64_t request_ticket, std::string party_before,
                                     opengold::por::LootFilter active_filter,
                                     opengold::LootPlanner plan)
    : ticket(request_ticket), party(std::move(party_before)), filter(active_filter),
      result(std::async(std::launch::async, std::move(plan), &stop))
{
}

RolfTourView::LootSearch::~LootSearch()
{
    stop.store(true, std::memory_order_relaxed);
}

void RolfTourView::take_all_treasure()
{
    auto *town = dax();
    if (loot_search_ || !campaign_ || !town || session_->snapshot().phase != TourPhase::treasure ||
        !town->treasure_entry_count(loot_filter_))
    {
        return;
    }
    const auto ticket = session_->snapshot().continue_ticket;
    const auto strict = required_node<Button>(*this, "%LootEligibleOnly").is_pressed();
    // The worker plans against the current party. Compare the saved party
    // fields before applying that plan to the live packs.
    loot_search_.emplace(ticket, opengold::encode_campaign(*campaign_, nullptr, {}, town->game()),
                         loot_filter_, town->plan_treasure_pickup(strict, loot_filter_));
    treasure_leave_warned_ = false;
    treasure_notice_ = i18n::text(N_("Finding what the party can carry..."));
    refresh();
}

void RolfTourView::finish_treasure_search()
{
    if (!loot_search_)
    {
        return;
    }
    auto *town = dax();
    if (!town || !campaign_ || session_->snapshot().phase != TourPhase::treasure ||
        session_->snapshot().continue_ticket != loot_search_->ticket)
    {
        loot_search_.reset();
        treasure_notice_ = String();
        return;
    }
    if (loot_search_->result.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
    {
        return;
    }
    const auto ticket = loot_search_->ticket;
    const auto filter = loot_search_->filter;
    const auto party_before = std::move(loot_search_->party);
    auto result = std::move(loot_search_->result);
    loot_search_.reset();
    if (party_before != opengold::encode_campaign(*campaign_, nullptr, {}, town->game()))
    {
        treasure_notice_ = i18n::text(N_("The party changed. Choose Take All again."));
        refresh();
        return;
    }
    std::size_t count{};
    try
    {
        count = town->collect_treasure(ticket, result.get(), filter);
    }
    catch (const std::exception &)
    {
        treasure_notice_ = i18n::text(N_("Could not collect the loot. Try again."));
        refresh();
        throw;
    }
    if (count)
    {
        treasure_leave_warned_ = false;
        const auto collected = i18n::plural("Collected {count} item.", "Collected {count} items.",
                                            static_cast<int>(count));
        const auto left = town->treasure_entry_count();
        if (!left)
        {
            required_node<Node>(*this, "%DialogueBounds").call("show_passage", collected);
            leave_shop();
            return;
        }
        const auto remaining =
            i18n::plural("{count} item remains.", "{count} items remain.", static_cast<int>(left));
        treasure_notice_ = collected + String(" ") + remaining;
    }
    else
    {
        treasure_leave_warned_ = false;
        const auto &diagnostic = session_->snapshot().diagnostic;
        treasure_notice_ = diagnostic.empty() ? i18n::text(N_("No loot fits the available packs."))
                                              : i18n::text(diagnostic);
    }
    refresh();
}

bool RolfTourView::can_open_crew_menu(CrewMenuPage page) const
{
    return dax() && dax()->can_open_buck_rogers_gear() &&
           (page != CrewMenuPage::trade_credits || !session_->snapshot().solar_map);
}

bool RolfTourView::open_crew_menu(opengold::MemberId owner, CrewMenuPage page, OpenedFrom from)
{
    if (!dax() || !dax()->open_buck_rogers_gear(owner, page == CrewMenuPage::trade_credits))
    {
        return false;
    }
    return_to_crew_sheet_ = from == OpenedFrom::sheet ? owner : 0;
    refresh();
    return true;
}

void RolfTourView::inventory()
{
    auto &panel = required_node<Control>(*this, "InventoryPanel");
    if (panel.is_visible())
    {
        panel.hide();
        const auto member = std::exchange(return_to_inventory_sheet_, 0);
        if (member)
        {
            return_to_member_sheet(member);
        }
        else if (embedded_party_ && campaign_ && campaign_->selected())
        {
            required_node<Button>(*this,
                                  String("%PartyList/Rows/Member") +
                                      String::num_uint64(campaign_->state().selected_slot.index))
                .grab_focus();
        }
        return;
    }
    if (campaign_)
    {
        (void)open_inventory(campaign_->selected(), OpenedFrom::town);
    }
}

bool RolfTourView::open_inventory(opengold::MemberId owner, OpenedFrom from)
{
    if (!session_ || !campaign_ || !owner ||
        (from != OpenedFrom::sheet && campaign_->selected() != owner &&
         !session_->can_select_member()))
    {
        return false;
    }
    const auto &slots = campaign_->state().slots;
    const auto found = std::ranges::find(slots, owner);
    if (found == slots.end())
    {
        return false;
    }
    if (dax() && opengold::is_buck_rogers(dax()->game()))
    {
        return open_crew_menu(owner, CrewMenuPage::gear, from);
    }
    if (campaign_->selected() != owner && session_->can_select_member())
    {
        select_buyer(static_cast<unsigned>(found - slots.begin()));
    }
    return_to_inventory_sheet_ = from == OpenedFrom::sheet ? owner : 0;
    displayed_inventory_owner_ = 0;
    refresh_inventory();
    required_node<Control>(*this, "InventoryPanel").show();
    required_node<ItemList>(*this, "InventoryPanel/%Items").call_deferred("grab_focus");
    return true;
}

void RolfTourView::return_to_member_sheet(opengold::MemberId member)
{
    const auto &slots = campaign_->state().slots;
    const auto found = std::ranges::find(slots, member);
    if (found != slots.end())
    {
        const auto slot = static_cast<unsigned>(found - slots.begin());
        required_node<Button>(*this, String("%PartyList/Rows/Member") + String::num_uint64(slot))
            .grab_focus();
        if (embedded_party_)
        {
            emit_signal("party_member_selected", slot);
        }
        else
        {
            open_member_sheet(slot);
        }
    }
}

void RolfTourView::show_loot_items(bool retain_selection)
{
    Array entries;
    const auto &pile = dax_session().treasure_pile();
    const bool sensing = campaign_->detecting_magic();
    for (std::size_t i = 0; i < pile.size(); ++i)
    {
        if (!dax_session().treasure_matches(i, loot_filter_))
        {
            continue;
        }
        const auto &item = pile[i];
        const auto estimate = dax_session().appraise_treasure(i);
        const String name = i18n::text(item.label());
        Array row;
        row.push_back((sensing && opengold::por::is_magic(item.stored) ? String("* ") : String()) +
                      name);
        const bool unappraised =
            item.stored.value == 0 && opengold::por::valuable_kind(dax_session().game(), item);
        row.push_back(unappraised ? i18n::text(N_("Unappraised"))
                                  : shop_amount(*campaign_, estimate.value));
        row.push_back(name);
        row.push_back(static_cast<std::int64_t>(i));
        entries.push_back(row);
    }
    if (dax_session().treasure_matches(pile.size(), loot_filter_))
    {
        const auto money = dax_session().treasure_money();
        const auto price_coin = static_cast<opengold::Coin>(campaign_->coin_rates().price_coin);
        const auto name = i18n::text(opengold::is_buck_rogers(dax_session().game()) ? N_("Credits")
                                     : price_coin == opengold::Coin::gold ? N_("Gold pieces")
                                                                          : N_("Coins"));
        Array row;
        row.push_back(name);
        row.push_back(shop_amount(*campaign_, money));
        row.push_back(name);
        row.push_back(static_cast<std::int64_t>(pile.size()));
        entries.push_back(row);
    }
    required_node<Control>(*this, "%LootItems").call("show_items", entries, retain_selection);
}

opengold::MemberId RolfTourView::inventory_holder() const
{
    if (!campaign_)
    {
        return 0;
    }
    // A record can open during dialogue while the script holds party selection.
    return return_to_inventory_sheet_ ? return_to_inventory_sheet_ : campaign_->selected();
}

void RolfTourView::set_inventory_status(const String &message)
{
    required_node<Control>(*this, "InventoryPanel").call("show_status", message);
}

namespace
{
bool matches_equipped_item(const opengold::PartyMember &member, const opengold::InventoryItem &item)
{
    const auto source = member.item_sources.find(item.id);
    const auto &inventory = member.character.inventory();
    return std::ranges::any_of(
        member.equipped,
        [&](std::uint64_t id)
        {
            const auto equipped = inventory.find(id);
            if (!equipped)
            {
                return false;
            }
            const auto other = member.item_sources.find(id);
            if (source == member.item_sources.end() || other == member.item_sources.end())
            {
                return equipped->get().definition_id == item.definition_id;
            }
            const auto &a = source->second.stored;
            const auto &b = other->second.stored;
            return a.type == b.type && a.name_components == b.name_components &&
                   a.magic_bonus == b.magic_bonus && a.save_bonus == b.save_bonus &&
                   a.cursed_raw == b.cursed_raw && a.effect_codes == b.effect_codes;
        });
}
} // namespace

void RolfTourView::refresh_inventory()
{
    auto &panel = required_node<Control>(*this, "InventoryPanel");
    auto *items = &required_node<ItemList>(*this, "InventoryPanel/%Items");
    const auto holder = inventory_holder();
    panel.call("show_load", holder ? inventory_load_text(*campaign_, holder) : String());
    if (!holder)
    {
        displayed_inventory_owner_ = 0;
        items->call("show_inventory_rows", Array());
        return;
    }
    const auto selected = items->get_selected_items();
    const auto retain = displayed_inventory_owner_ == holder && !selected.is_empty()
                            ? inventory_id_at(selected[0])
                            : 0;
    if (displayed_inventory_owner_ != holder)
    {
        items->call("reset_inventory_sort");
        displayed_inventory_owner_ = holder;
    }
    const auto &m = campaign_->member(holder);
    required_node<Label>(*this, "InventoryPanel/%Header")
        .set_text(i18n::format("{name} / {class} / party {funds}",
                               {{"name", String::utf8(m.character.sheet().name.c_str())},
                                {"class", i18n::class_summary(m.character.sheet())},
                                {"funds", shop_amount(*campaign_, campaign_->shop_balance())}}));
    required_node<Control>(*this, "InventoryPanel/%AutoEquipRow")
        .set_visible(settings::auto_equip());
    required_node<OptionButton>(*this, "InventoryPanel/%AutoEquipStrategy")
        .select(static_cast<int>(m.gear_preference));
    // In a shop every line says what the shop pays for it (SELL-1).
    const bool shopping = session_ && session_->snapshot().phase == TourPhase::shopping;
    const auto market = shopping ? sale_market() : opengold::SaleMarket{};
    Array rows;
    PackedColorArray colors;
    for (const auto &item : m.character.inventory().items())
    {
        const bool equipped = std::ranges::find(m.equipped, item.id) != m.equipped.end();
        auto row = inventory_display_row(*campaign_, m, item, equipped,
                                         i18n::text(equipped ? N_("Equipped") : N_("Not equipped")),
                                         market);
        // Detect Magic marks magic items, as the original's item lists did.
        auto name = String(row["name"]);
        if (campaign_->detecting_magic() && campaign_->magical(m.id, item.id))
        {
            name = "* " + name;
            row["name"] = name;
        }
        auto accessible = (equipped ? i18n::text("Equipped / ") : String()) + name;
        if (shopping)
        {
            auto style = Color(0, 0, 0, 0);
            if (!campaign_->rule_module().can_use_item(m.character.sheet(),
                                                       opengold::rules_definition(m, item)))
            {
                style = get_theme_color("shop_item_unusable", "OpenGoldPalette");
            }
            else if (!equipped && campaign_->adds_no_armor_class(m.id, item) &&
                     !matches_equipped_item(m, item))
            {
                style = get_theme_color("shop_item_no_gain", "OpenGoldPalette");
                row["reason"] = i18n::format(N_("No Armor Class improvement for {name}."),
                                             {{"name", member_name(m.id)}});
            }
            colors.push_back(style);
            accessible = i18n::format(N_("{item} / sells for {offer}"),
                                      {{"item", accessible}, {"offer", row["value"]}});
        }
        row["accessible"] = accessible;
        rows.push_back(row);
    }
    items->call("show_inventory_rows", rows, colors, static_cast<std::int64_t>(retain));
    required_node<Button>(*this, "InventoryPanel/%Equip").set_disabled(!items->get_item_count());
    required_node<Button>(*this, "InventoryPanel/%Unequip").set_disabled(!items->get_item_count());
    const bool native = dax() && campaign_->rule_module().plays_original_records() &&
                        !opengold::is_buck_rogers(dax()->game());
    const bool design = campaign_->rule_module().plays_original_records() && played_design();
    const bool stacked = std::ranges::any_of(m.item_sources,
                                             [](const auto &item)
                                             {
                                                 return item.second.stored.stack_size > 0;
                                             });
    required_node<Control>(*this, "InventoryPanel/%OriginalActions")
        .set_visible(native || design || stacked);
    required_node<Button>(*this, "InventoryPanel/%Halve").set_visible(native);
    required_node<Button>(*this, "InventoryPanel/%Split").set_visible(native);
    required_node<Button>(*this, "InventoryPanel/%Trade").set_visible(native);
    if (design)
    {
        required_node<Button>(*this, "InventoryPanel/%Join").set_disabled(true);
    }
    if (native)
    {
        for (const char *path : {"InventoryPanel/%Halve", "InventoryPanel/%Join",
                                 "InventoryPanel/%Split", "InventoryPanel/%Trade"})
        {
            required_node<Button>(*this, path).set_disabled(true);
        }
    }
    auto &identify = required_node<Button>(*this, "InventoryPanel/%Identify");
    identify.set_text(i18n::format(
        "ID ({fee})", {{"fee", shop_amount(*campaign_, campaign_->identification_fee())}}));
    identify.set_visible(shopping);
    identify.set_disabled(true);
    // Any shop buys any item but a cursed one, and any item but a cursed one
    // can be dropped (SELL-1).
    auto &sell = required_node<Button>(*this, "InventoryPanel/%Sell");
    sell.set_visible(identify.is_visible());
    sell.set_disabled(!items->get_item_count());
    auto &undo = required_node<Button>(*this, "InventoryPanel/%UndoSale");
    undo.set_visible(shopping);
    undo.set_disabled(shop_sales_.empty());
    undo.set_tooltip_text(String());
    if (shopping && !shop_sales_.empty())
    {
        const auto &sale = shop_sales_.back();
        undo.set_tooltip_text(i18n::format(N_("Return {item} to {name} and repay {amount}."),
                                           {{"item", inventory_label(sale.item)},
                                            {"name", member_name(sale.seller)},
                                            {"amount", shop_amount(*campaign_, sale.amount)}}));
    }
    required_node<Button>(*this, "InventoryPanel/%Drop").set_disabled(!items->get_item_count());
    drop_warned_.reset();
    // Any member who can cast Identify may cast it on the selected item.
    auto &spell = required_node<Button>(*this, "InventoryPanel/%CastIdentify");
    spell.set_visible(campaign_->identifier().has_value());
    spell.set_disabled(!items->get_item_count());
    required_node<Button>(*this, "InventoryPanel/%UseItem").hide();
    set_inventory_status(i18n::text(N_("Inventory is empty. Visit a shop to buy equipment.")));
    const auto current = items->get_selected_items();
    if (!current.is_empty())
    {
        inventory_selected(current[0]);
    }
}

void RolfTourView::inventory_strategy_selected(std::int64_t index)
{
    if (inventory_holder() && index >= 0 && index <= 1)
    {
        campaign_->set_gear_preference(inventory_holder(),
                                       static_cast<opengold::GearPreference>(index));
    }
}

void RolfTourView::inventory_input(const Ref<InputEvent> &event)
{
    const Ref<InputEventMouseButton> click = event;
    if (click.is_null() || click->get_button_index() != MOUSE_BUTTON_LEFT || !click->is_pressed() ||
        !inventory_holder())
    {
        return;
    }
    auto &list = required_node<ItemList>(*this, "InventoryPanel/%Items");
    const auto row = list.get_item_at_position(click->get_position(), true);
    const auto &member = campaign_->member(inventory_holder());
    const auto id = inventory_id_at(row);
    if (!id)
    {
        return;
    }
    const auto slot = campaign_->equipment_info(member.id, id).slot;
    using opengold::rules::EquipmentSlot;
    const bool equipped = std::ranges::find(member.equipped, id) != member.equipped.end();
    if (!equipped && (slot == EquipmentSlot::carried || slot == EquipmentSlot::unsupported))
    {
        return;
    }
    list.grab_focus();
    list.select(row);
    inventory_selected(row);
    list.accept_event();
    equip_item(!equipped, true);
}

void RolfTourView::inventory_selected(std::int64_t index)
{
    if (!inventory_holder())
    {
        return;
    }
    const auto &m = campaign_->member(inventory_holder());
    const auto found = m.character.inventory().find(inventory_id_at(index));
    if (!found)
    {
        return;
    }
    drop_warned_.reset();
    const auto &item = found->get();
    required_node<Button>(*this, "InventoryPanel/%Identify")
        .set_disabled(!campaign_->magical(m.id, item.id));
    auto &sell = required_node<Button>(*this, "InventoryPanel/%Sell");
    const bool needs_appraisal = campaign_->unappraised_valuable(m.id, item.id);
    sell.set_disabled(needs_appraisal);
    sell.set_tooltip_text(needs_appraisal
                              ? i18n::text(N_("Have the valuable appraised before selling it."))
                              : String());
    trade_warned_.reset();
    if (required_node<Control>(*this, "InventoryPanel/%OriginalActions").is_visible())
    {
        const bool cannot_split =
            !campaign_->pack_action_refusal(m.id, item.id, opengold::PackAction::halve).empty();
        required_node<Button>(*this, "InventoryPanel/%Halve").set_disabled(cannot_split);
        required_node<Button>(*this, "InventoryPanel/%Split").set_disabled(cannot_split);
        const bool equipped = std::ranges::find(m.equipped, item.id) != m.equipped.end();
        const bool joins_scrolls = !equipped && campaign_->joins_scrolls(m.id, item.id);
        required_node<Button>(*this, "InventoryPanel/%Join")
            .set_disabled(
                !joins_scrolls &&
                !campaign_->pack_action_refusal(m.id, item.id, opengold::PackAction::join).empty());
        required_node<Button>(*this, "InventoryPanel/%Trade")
            .set_disabled(occupied_slots().size() < 2 || !campaign_->can_trade_item(m.id, item.id));
    }
    // The Manual and some potions are used outside combat (MAGIC-3), and a
    // scroll whose spell the member can read or copy now (MAGIC-6).
    // Where a Pools of Darkness or Pool of Radiance script bars magic, the
    // items menu offers no Use (viewchar.pas, UseItemMenu).
    required_node<Button>(*this, "InventoryPanel/%UseItem")
        .set_visible(!(dax() && dax()->magic_barred()) &&
                     (campaign_->rule_module().usable_outside_combat(item.definition_id) ||
                      (dax() && dax()->item_page(m.id, item.id)) ||
                      !campaign_->copyable_spells(m.id, item.id).empty() ||
                      !campaign_->scroll_actions(m.id, item.id).empty()));
    try
    {
        set_inventory_status(i18n::text(campaign_->rule_module().equipment_note(
            m.character.sheet(), opengold::rules_definition(m, item))));
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

std::uint64_t RolfTourView::inventory_id_at(std::int64_t row) const
{
    auto &list = required_node<ItemList>(*this, "InventoryPanel/%Items");
    if (row < 0 || row >= list.get_item_count())
    {
        return 0;
    }
    const Dictionary entry = list.get_item_metadata(static_cast<std::int32_t>(row));
    return static_cast<std::int64_t>(entry.get("id", 0));
}

void RolfTourView::select_inventory_id(std::uint64_t item)
{
    auto &list = required_node<ItemList>(*this, "InventoryPanel/%Items");
    if (static_cast<bool>(list.call("select_inventory_id", static_cast<std::int64_t>(item))))
    {
        inventory_selected(list.get_selected_items()[0]);
    }
}

RolfTourView::InventoryPick RolfTourView::picked_inventory_item() const
{
    const auto selection =
        required_node<ItemList>(*this, "InventoryPanel/%Items").get_selected_items();
    if (selection.is_empty() || !inventory_holder())
    {
        throw std::runtime_error("Select an item first.");
    }
    const auto &inventory = campaign_->member(inventory_holder()).character.inventory();
    const auto item = inventory.find(inventory_id_at(selection[0]));
    if (!item)
    {
        throw std::runtime_error("Select an existing item.");
    }
    return {selection[0], item->get()};
}

std::uint64_t RolfTourView::selected_inventory_item() const
{
    return picked_inventory_item().item.id;
}

void RolfTourView::split_inventory_stack(std::int64_t candidate, std::int64_t retained)
{
    if (candidate > 0 && retained > 0 && retained <= 255)
    {
        change_stack(true, candidate, retained);
    }
}

void RolfTourView::change_stack(bool halve, std::int64_t candidate, std::int64_t retained)
{
    try
    {
        const auto donor = inventory_holder();
        const auto item = selected_inventory_item();
        if (candidate && std::uint64_t(candidate) != item)
        {
            return;
        }
        if (halve)
        {
            const auto keep =
                retained ? std::optional(static_cast<unsigned>(retained)) : std::nullopt;
            campaign_->split_item(donor, item, keep);
        }
        else if (campaign_->joins_scrolls(donor, item))
        {
            if (auto *design = played_design())
            {
                design->join_scrolls(donor, item);
            }
            else
            {
                dax_session().join_scrolls(donor, item);
            }
        }
        else
        {
            campaign_->join_like_items(donor, item);
        }
        refresh_inventory();
        refresh();
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

void RolfTourView::open_trade_menu()
{
    auto &trade = required_node<Button>(*this, "InventoryPanel/%Trade");
    if (!trade.is_visible_in_tree() || trade.is_disabled())
    {
        return;
    }
    auto &recipients = required_node<ItemList>(*this, "InventoryPanel/%TradeRecipients");
    auto &popup = required_node<Window>(*this, "InventoryPanel/%TradePopup");
    const auto donor = inventory_holder();
    const auto definition =
        opengold::rules_definition(campaign_->member(donor), picked_inventory_item().item);
    const auto font = recipients.get_theme_font("font");
    const auto font_size = recipients.get_theme_font_size("font_size");
    const auto frame = recipients.get_theme_stylebox("panel")->get_minimum_size();
    const auto unusable = get_theme_color("shop_item_unusable", "OpenGoldPalette");
    const auto anchor = trade.get_global_rect();
    auto width = anchor.size.x;
    recipients.clear();
    // Slots keep the displayed front rank before the rear rank.
    for (const auto slot : occupied_slots())
    {
        const auto id = campaign_->state().slots[slot];
        if (id == donor)
        {
            continue;
        }
        const auto name = member_name(id);
        const auto row = recipients.add_item(name);
        recipients.set_item_metadata(row, static_cast<std::int64_t>(slot));
        if (!campaign_->rule_module().can_use_item(campaign_->member(id).character.sheet(),
                                                   definition))
        {
            recipients.set_item_custom_fg_color(row, unusable);
        }
        const Vector2 label =
            font->call("get_string_size", name, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size);
        width = std::max(width, label.x + frame.x + 24);
    }
    if (recipients.get_item_count() == 0)
    {
        return;
    }
    const auto viewport = get_viewport_rect();
    const auto row_height =
        std::ceil(font->get_height(font_size)) + recipients.get_theme_constant("v_separation");
    const Vector2 size = Vector2(width, frame.y + row_height * recipients.get_item_count())
                             .min(viewport.size)
                             .ceil();
    const Vector2 below = anchor.position + Vector2(0, anchor.size.y);
    const Vector2 origin = below.clamp(viewport.position, viewport.get_end() - size);
    popup.set_size(Vector2i(size));
    popup.set_position(Vector2i(origin));
    popup.popup();
    recipients.select(0);
    recipients.grab_focus();
}

void RolfTourView::trade_popup_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        auto &popup = required_node<Window>(*this, "InventoryPanel/%TradePopup");
        popup.set_input_as_handled();
        popup.hide();
    }
}

void RolfTourView::trade_recipient_clicked(std::int64_t row, Vector2, std::int64_t button)
{
    if (button == MouseButton::MOUSE_BUTTON_LEFT)
    {
        trade_recipient_chosen(row);
    }
}

void RolfTourView::trade_recipient_chosen(std::int64_t row)
{
    auto &popup = required_node<Window>(*this, "InventoryPanel/%TradePopup");
    const NodePath recipients_path{"InventoryPanel/%TradeRecipients"};
    const auto &recipients = required_node<ItemList>(*this, recipients_path);
    if (popup.is_visible() && row >= 0 && row < recipients.get_item_count())
    {
        const auto slot =
            static_cast<std::int64_t>(recipients.get_item_metadata(static_cast<std::int32_t>(row)));
        popup.hide();
        trade_item_to(slot);
    }
}

void RolfTourView::trade_item_to(std::int64_t slot)
{
    try
    {
        const auto donor = inventory_holder();
        const auto item = selected_inventory_item();
        const auto recipient = campaign_->state().slots.at(static_cast<std::size_t>(slot));
        const auto chosen = std::tuple{donor, item, recipient};
        if (campaign_->trade_loses_scribing(donor, item) && trade_warned_ != chosen)
        {
            trade_warned_ = chosen;
            set_inventory_status(i18n::text(
                N_("This scroll is marked for scribing. Choose the recipient again to trade it.")));
            return;
        }
        dax_session().trade_item(donor, item, recipient);
        refresh_inventory();
        refresh();
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

void RolfTourView::equip_item(bool equip, bool swap)
{
    try
    {
        // Copies: equipping can replace the member's inventory, and with it
        // anything still pointing into it (Effective C++ Item 28).
        const auto picked = picked_inventory_item();
        const auto id = inventory_holder();
        const auto item = picked.item.id;
        const auto definition = opengold::rules_definition(campaign_->member(id), picked.item);
        std::optional<opengold::rules::HazardAttackResult> burn;
        if (equip)
        {
            using opengold::rules::EquipmentSlot;
            const auto slot = campaign_->rule_module().equipment_info(definition).slot;
            const auto place = swap || slot == EquipmentSlot::armor || slot == EquipmentSlot::weapon
                                   ? opengold::TakenPlace::swap
                                   : opengold::TakenPlace::refuse;
            burn = campaign_->equip(id, item, opengold::rules::EquipmentOperation::equip, place);
        }
        else
        {
            campaign_->unequip(id, item);
        }
        refresh_inventory();
        refresh();
        // An alignment-bound sword refuses a wielder of another alignment (#267).
        if (burn)
        {
            set_inventory_status(presentation::burn_notice(*campaign_, id, burn->damage));
            return;
        }
        if (equip && campaign_->rule_module().stones_wielder(picked.item.definition_id))
        {
            set_inventory_status(
                i18n::format(N_("{name} turns to stone."), {{"name", member_name(id)}}));
            return;
        }
        set_inventory_status(equip ? i18n::text("Equipped.") + " " +
                                         i18n::text(campaign_->rule_module().equipment_note(
                                             campaign_->member(id).character.sheet(), definition))
                                   : i18n::text("Item unequipped."));
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

void RolfTourView::change_inventory_set(std::int64_t slot, bool save_set)
{
    if (const auto id = inventory_holder())
    {
        try
        {
            if (save_set)
            {
                campaign_->save_equipment_set(id, static_cast<unsigned>(slot));
            }
            else
            {
                campaign_->load_equipment_set(id, static_cast<unsigned>(slot));
                refresh_inventory();
                refresh();
            }
            set_inventory_status(i18n::format(save_set ? N_("Saved equipment set {number}.")
                                                       : N_("Loaded equipment set {number}."),
                                              {{"number", slot + 1}}));
        }
        catch (const std::exception &failure)
        {
            set_inventory_status(i18n::text(failure.what()));
        }
    }
}

void RolfTourView::identify_item()
{
    if (!shop_layout())
    {
        return;
    }
    try
    {
        const auto picked = picked_inventory_item();
        const auto id = inventory_holder();
        const auto item = picked.item.id;
        if (!campaign_->magical(id, item))
        {
            return;
        }
        const bool revealed = campaign_->identify_at_shop(id, item);
        refresh_inventory();
        refresh();
        const auto name = campaign_->member(id).character.inventory().find(item)->get().name;
        set_inventory_status(i18n::format(revealed
                                              ? N_("The shop identifies it: {item}.")
                                              : N_("The shop learns nothing new about {item}."),
                                          {{"item", i18n::text(name)}}));
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

opengold::SaleMarket RolfTourView::sale_market() const
{
    // A design has no shops yet: an item sells for half its own value.
    if (const auto *campaign = dax())
    {
        return {.shop = campaign->shop_stock(), .town = campaign->town_stock()};
    }
    return {};
}

void RolfTourView::give_up_item(bool sell)
{
    try
    {
        const auto picked = picked_inventory_item();
        const auto id = inventory_holder();
        const auto &m = campaign_->member(id);
        const auto item = picked.item.id;
        const auto label = inventory_label(m, picked.item);
        const auto name = String::utf8(m.character.sheet().name.c_str());
        if (!sell && settings::warn_before_drop() &&
            (drop_warned_ != item ||
             !required_node<Control>(*this, "InventoryPanel/%IgnoreDropWarning").is_visible()))
        {
            drop_warned_ = item;
            required_node<Control>(*this, "InventoryPanel")
                .call("show_drop_warning",
                      i18n::format(N_("{item} will be gone for good. Press Drop again to drop it."),
                                   {{"item", label}}));
            return;
        }
        String done;
        if (sell)
        {
            if (!session_ || session_->snapshot().phase != TourPhase::shopping)
            {
                return;
            }
            // Allocate room for the receipt before committing the sale.
            shop_sales_.reserve(shop_sales_.size() + 1);
            shop_sales_.push_back(campaign_->sell_with_receipt(id, item, sale_market()));
            done = i18n::format(N_("{name} sells {item} for {offer}."),
                                {{"name", name},
                                 {"item", label},
                                 {"offer", shop_amount(*campaign_, shop_sales_.back().amount)}});
        }
        else
        {
            campaign_->drop(id, item);
            done = i18n::format(N_("{name} drops {item}. It is gone."),
                                {{"name", name}, {"item", label}});
        }
        refresh_inventory();
        auto &list = required_node<ItemList>(*this, "InventoryPanel/%Items");
        if (list.get_item_count())
        {
            const auto next = std::min<std::int32_t>(picked.row, list.get_item_count() - 1);
            list.select(next);
            inventory_selected(next);
        }
        refresh();
        set_inventory_status(done);
    }
    catch (const std::exception &e)
    {
        drop_warned_.reset();
        set_inventory_status(i18n::text(e.what()));
    }
}

void RolfTourView::undo_shop_sale()
{
    if (!session_ || session_->snapshot().phase != TourPhase::shopping || shop_sales_.empty())
    {
        return;
    }
    try
    {
        const auto &sale = shop_sales_.back();
        const auto seller = sale.seller;
        const auto message = i18n::format(N_("{name} gets {item} back. The party repays {amount}."),
                                          {{"name", member_name(seller)},
                                           {"item", inventory_label(sale.item)},
                                           {"amount", shop_amount(*campaign_, sale.amount)}});
        const auto restored = campaign_->undo_shop_sale(sale);
        shop_sales_.pop_back();
        refresh_inventory();
        if (inventory_holder() == seller)
        {
            select_inventory_id(restored);
        }
        refresh();
        set_inventory_status(message);
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

namespace
{
// Where the Wand of Secrets points (SECRET-1), or that it found nothing.
String wand_of_secrets_notice(const String &name, const std::optional<WandSign> &sign)
{
    if (!sign)
    {
        return i18n::format(
            N_("{name} points the Wand of Secrets. It does not pulse: no hidden secret door or trap is within 60 feet."),
            {{"name", name}});
    }
    if (sign->trap)
    {
        return i18n::format(
            N_("{name} points the Wand of Secrets. It pulses toward a trap at ({x}, {y})."),
            {{"name", name}, {"x", sign->x}, {"y", sign->y}});
    }
    static constexpr std::array<const char *, 4> walls{
        N_("{name} points the Wand of Secrets. It pulses toward a secret door in the north wall of ({x}, {y})."),
        N_("{name} points the Wand of Secrets. It pulses toward a secret door in the east wall of ({x}, {y})."),
        N_("{name} points the Wand of Secrets. It pulses toward a secret door in the south wall of ({x}, {y})."),
        N_("{name} points the Wand of Secrets. It pulses toward a secret door in the west wall of ({x}, {y}).")};
    return i18n::format(walls[index(sign->side)], {{"name", name}, {"x", sign->x}, {"y", sign->y}});
}
} // namespace

std::vector<presentation::ReadableItem> RolfTourView::readable_items()
{
    std::vector<presentation::ReadableItem> readable;
    if (!dax())
    {
        return readable;
    }
    for (const auto id : campaign_->state().slots)
    {
        if (!id)
        {
            continue;
        }
        for (const auto &item : campaign_->member(id).character.inventory().items())
        {
            if (auto page = dax()->item_page(id, item.id))
            {
                readable.push_back({id, item.name, item.id, std::move(*page)});
            }
        }
    }
    return readable;
}

void RolfTourView::use_inventory_item()
{
    try
    {
        // A copy of the item: reading or drinking it takes it from the inventory.
        const auto picked = picked_inventory_item();
        const auto id = inventory_holder();
        const auto &item = picked.item;
        const auto name = member_name(id);
        if (const auto page = dax() ? dax()->item_page(id, item.id) : std::nullopt)
        {
            presentation::show_item_page(*this, *page, i18n::text(item.name));
            return;
        }
        // A scroll's spells are read, or copied, from the Cast menu (MAGIC-6);
        // an original scroll's are scribed.
        if (opengold::rules::parse_scroll_key(item.definition_id) ||
            !campaign_->copyable_spells(id, item.id).empty() ||
            !campaign_->scroll_actions(id, item.id).empty())
        {
            scroll_item_ = item.id;
            required_node<Control>(*this, "InventoryPanel").hide();
            required_node<Label>(*this, "CastPanel/%Status").set_text(String());
            refresh_cast();
            required_node<Control>(*this, "CastPanel").show();
            return;
        }
        String result;
        if (item.definition_id == "manual_of_bodily_health")
        {
            campaign_->read_manual(id, item.id);
            result = i18n::format(
                N_("{name} reads the Manual of Bodily Health: Constitution rises by 2."),
                {{"name", name}});
        }
        else if (item.definition_id == "wand_of_secrets")
        {
            if (!dax())
            {
                throw std::runtime_error("The wand can be used only while exploring.");
            }
            result = wand_of_secrets_notice(name, dax_session().point_wand_of_secrets(id, item.id));
        }
        else
        {
            const bool miscast = campaign_->drink_potion(id, item.id).miscast;
            result = miscast ? i18n::format(N_("{name} miscasts a spell."), {{"name", name}})
                             : i18n::format(N_("{name} uses the {item}."),
                                            {{"name", name}, {"item", i18n::text(item.name)}});
        }
        refresh_inventory();
        refresh();
        set_inventory_status(result);
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

// The name of the charged item the Cast menu uses, not a scroll it reads;
// empty when it is neither.
String RolfTourView::charged_item_name() const
{
    if (!scroll_item_ || !campaign_->rule_module().plays_original_records())
    {
        return {};
    }
    const auto item =
        campaign_->member(inventory_holder()).character.inventory().find(*scroll_item_);
    return item && campaign_->rule_module().usable_outside_combat(item->get().definition_id)
               ? i18n::text(item->get().name)
               : String();
}

// Reads the scroll's spell `id` on `patient`, or copies one ("copy:N") into
// the member's spellbook (MAGIC-6).
void RolfTourView::read_or_copy_scroll(const std::string &id, opengold::MemberId patient,
                                       const String &label)
{
    const auto caster = inventory_holder();
    const auto name = member_name(caster);
    String result;
    if (id.starts_with("copy:"))
    {
        campaign_->copy_scroll_spell(caster, *scroll_item_,
                                     static_cast<unsigned>(std::stoul(id.substr(5))));
        result =
            campaign_->rule_module().plays_original_records()
                ? i18n::format(N_("{name} will scribe the spell at the next rest."),
                               {{"name", name}})
                : i18n::format(N_("{name} copies the spell into the spellbook."), {{"name", name}});
    }
    else
    {
        const auto used = charged_item_name();
        const auto casting =
            dax() && campaign_->rule_module().plays_original_records()
                ? dax_session().read_scroll_outside_combat(caster, *scroll_item_, patient, id)
                : campaign_->read_scroll(caster, *scroll_item_, patient, id);
        result = casting.miscast ? i18n::format(N_("{name} miscasts a spell."), {{"name", name}})
                 : !used.is_empty()
                     ? i18n::format(N_("{name} uses the {item}."), {{"name", name}, {"item", used}})
                 : casting.worked
                     ? i18n::format(N_("{name} reads {spell} from the scroll."),
                                    {{"name", name}, {"spell", label}})
                     : i18n::format(N_("{name} fails to read {spell}, and it is lost."),
                                    {{"name", name}, {"spell", label}});
    }
    refresh_cast();
    refresh();
    required_node<Label>(*this, "CastPanel/%Status").set_text(result);
}

void RolfTourView::cast_identify()
{
    try
    {
        const auto picked = picked_inventory_item();
        const auto holder = inventory_holder();
        const auto item = picked.item.id;
        const auto caster = campaign_->identifier();
        if (!caster)
        {
            throw std::runtime_error("That spell or feature cannot be used now");
        }
        const bool revealed = campaign_->cast_identify(*caster, holder, item);
        refresh_inventory();
        refresh();
        const auto name = campaign_->member(holder).character.inventory().find(item)->get().name;
        const auto caster_name = member_name(*caster);
        set_inventory_status(i18n::format(
            revealed ? N_("{name} casts Identify: {item}.")
                     : N_("{name} casts Identify and learns nothing new about {item}."),
            {{"name", caster_name}, {"item", i18n::text(name)}}));
    }
    catch (const std::exception &e)
    {
        set_inventory_status(i18n::text(e.what()));
    }
}

// The Cast menu: the selected member's spells and features outside combat,
// the same ones the Camp dialog's Cast / Use offers.
void RolfTourView::cast_menu()
{
    auto *panel = &required_node<Control>(*this, "CastPanel");
    if (panel->is_visible())
    {
        panel->hide();
        if (return_to_inventory_sheet_ &&
            !required_node<Control>(*this, "InventoryPanel").is_visible())
        {
            return_to_member_sheet(std::exchange(return_to_inventory_sheet_, 0));
        }
        return;
    }
    if (!session_ || !campaign_ || !campaign_->selected() || campaign_->in_combat())
    {
        return;
    }
    scroll_item_.reset();
    required_node<Label>(*this, "CastPanel/%Status").set_text(String());
    refresh_cast();
    panel->show();
}

void RolfTourView::refresh_cast()
{
    auto *action = &required_node<OptionButton>(*this, "CastPanel/%Action");
    auto *target = &required_node<OptionButton>(*this, "CastPanel/%Target");
    action->clear();
    target->clear();
    const auto caster = scroll_item_ ? inventory_holder() : campaign_ ? campaign_->selected() : 0;
    if (!caster)
    {
        return;
    }
    const auto &member = campaign_->member(caster);
    // A scroll read or copied from: the member's own, while it still holds a
    // spell (MAGIC-6).
    if (scroll_item_ && !member.character.inventory().find(*scroll_item_))
    {
        scroll_item_.reset();
    }
    const auto name = String::utf8(member.character.sheet().name.c_str());
    const auto used = charged_item_name();
    required_node<Label>(*this, "CastPanel/%Header")
        .set_text(!used.is_empty()
                      ? i18n::format(N_("{name}: use the {item}"), {{"name", name}, {"item", used}})
                  : scroll_item_ ? i18n::format(N_("{name}: read a scroll"), {{"name", name}})
                                 : i18n::format(N_("{name}: cast a spell or use a feature"),
                                                {{"name", name}}));
    cast_options_.clear();
    const auto add = [&](const String &label, const std::string &id, bool whole_party)
    {
        action->add_item(label);
        const int row = action->get_item_count() - 1;
        action->set_item_metadata(row, presentation::gs(id));
        action->call("set_spell_tooltip", row,
                     presentation::camp_cast_description(member.character.sheet(), id));
        cast_options_.push_back({id, whole_party});
    };
    if (scroll_item_)
    {
        for (const auto &offered : campaign_->scroll_actions(caster, *scroll_item_))
        {
            add(i18n::render(offered.label), offered.id, offered.whole_party);
        }
        // Copying takes a bottle of Magic Ink of the spell's level or higher
        // and two hours a spell level; the original's scribing takes no ink
        // and is done at the next day's rest.
        const bool original = campaign_->rule_module().plays_original_records();
        for (const auto &copy : campaign_->copyable_spells(caster, *scroll_item_))
        {
            if (original)
            {
                add(i18n::format(N_("Scribe {spell} into the spellbook at the next rest"),
                                 {{"spell", i18n::text(copy.name)}}),
                    "copy:" + std::to_string(copy.entry), true);
                continue;
            }
            add(i18n::format(
                    N_("Copy {spell} into the spellbook (Magic Ink of level {level} or higher, {hours} hours)"),
                    {{"spell", i18n::text(opengold::srd5::spell_label(copy.spell))},
                     {"level", static_cast<int>(copy.level)},
                     {"hours", static_cast<int>(2 * copy.level)}}),
                "copy:" + std::to_string(copy.entry), true);
        }
    }
    else
    {
        auto actions = campaign_->camp_actions(caster);
        std::vector<String> labels;
        for (const auto &offered : actions)
        {
            labels.push_back(i18n::render(offered.label));
        }
        expand_teleport(actions, labels);
        for (std::size_t n = 0; n < actions.size(); ++n)
        {
            add(labels[n], actions[n].id, actions[n].whole_party);
        }
    }
    for (const auto id : campaign_->state().slots)
    {
        if (id)
        {
            const int index = target->get_item_count();
            target->add_item(member_name(id));
            target->set_item_metadata(index, static_cast<int64_t>(id));
        }
    }
    const bool offered = action->get_item_count() > 0;
    required_node<Button>(*this, "CastPanel/%Use").set_disabled(!offered);
    if (!offered)
    {
        required_node<Label>(*this, "CastPanel/%Status")
            .set_text(i18n::text(N_("Nothing to cast or use outside combat.")));
    }
    cast_action_selected(action->get_selected());
}

void RolfTourView::expand_teleport(std::vector<opengold::rules::CampAction> &actions,
                                   std::vector<String> &labels) const
{
    const auto teleport = [](const std::string &id)
    {
        return id == "teleport" || id.starts_with("teleport_");
    };
    const auto first = std::find_if(actions.begin(), actions.end(),
                                    [&](const auto &offered)
                                    {
                                        return teleport(offered.id);
                                    });
    if (first == actions.end())
    {
        return;
    }
    const auto at = static_cast<std::size_t>(first - actions.begin());
    const auto cheapest = actions[at];
    const auto label = labels[at];
    for (std::size_t n = actions.size(); n-- > 0;)
    {
        if (teleport(actions[n].id))
        {
            actions.erase(actions.begin() + static_cast<std::ptrdiff_t>(n));
            labels.erase(labels.begin() + static_cast<std::ptrdiff_t>(n));
        }
    }
    const auto destinations = dax() ? dax()->teleport_destinations() : std::vector<unsigned>{};
    for (std::size_t n = 0; n < destinations.size(); ++n)
    {
        auto entry = cheapest;
        const auto map = destinations[n];
        const auto game = dax()->game();
        String place;
        if (game == opengold::GoldBoxGame::pool_of_radiance)
        {
            place = i18n::text(teleport_place(map));
        }
        else
        {
            auto location = opengold::game_title(game);
            if (game == opengold::GoldBoxGame::curse_of_the_azure_bonds)
            {
                TourSnapshot destination;
                destination.area_id = map;
                destination.script_id = dax()->resources()->districts.at(map)->script;
                location = curse_area_name(destination, *dax());
            }
            else if (game == opengold::GoldBoxGame::secret_of_the_silver_blades)
            {
                location = secret_area_name(map);
            }
            else if (game == opengold::GoldBoxGame::gateway_to_the_savage_frontier)
            {
                location = gateway_area_name(map);
            }
            place =
                i18n::format("{game} / Map {map}", {{"game", i18n::text(location)}, {"map", map}});
        }
        entry.id += "@" + std::to_string(map);
        actions.insert(actions.begin() + static_cast<std::ptrdiff_t>(at + n), entry);
        labels.insert(labels.begin() + static_cast<std::ptrdiff_t>(at + n),
                      i18n::format(N_("{spell}: {place}"), {{"spell", label}, {"place", place}}));
    }
}

void RolfTourView::cast_action_selected(std::int64_t index)
{
    // A whole-party action, and copying a spell, choose no member.
    const bool party = index >= 0 && static_cast<std::size_t>(index) < cast_options_.size() &&
                       cast_options_[static_cast<std::size_t>(index)].whole_party;
    required_node<OptionButton>(*this, "CastPanel/%Target").set_visible(!party);
}

void RolfTourView::cast_use()
{
    auto *status = &required_node<Label>(*this, "CastPanel/%Status");
    try
    {
        auto *action = &required_node<OptionButton>(*this, "CastPanel/%Action");
        auto *target = &required_node<OptionButton>(*this, "CastPanel/%Target");
        if (!campaign_ || campaign_->in_combat() || action->get_selected() < 0 ||
            target->get_selected() < 0)
        {
            return;
        }
        const String id = action->get_selected_metadata();
        const auto patient =
            static_cast<unsigned>(static_cast<int64_t>(target->get_selected_metadata()));
        if (scroll_item_)
        {
            read_or_copy_scroll(std::string(id.utf8().get_data()), patient,
                                action->get_item_text(action->get_selected()));
            return;
        }
        const auto result = use_outside_combat(
            campaign_->selected(), patient, id, action->get_item_text(action->get_selected()),
            target->is_visible() ? target->get_item_text(target->get_selected()) : String());
        if (!result)
        {
            return;
        }
        refresh_cast();
        refresh();
        status->set_text(*result);
    }
    catch (const std::exception &e)
    {
        status->set_text(i18n::text(e.what()));
    }
}

void RolfTourView::party_selected(std::int64_t index)
{
    if (index < 0 || index >= 8 || !session_ || !campaign_ || !campaign_->state().slots[index])
    {
        return;
    }
    const auto slot = static_cast<unsigned>(index);
    if (session_->snapshot().phase == TourPhase::shopping ||
        session_->snapshot().phase == TourPhase::treasure)
    {
        // In a shop, clicking a member chooses the buyer; at a treasure, who takes.
        select_buyer(slot);
        return;
    }
    if (session_->can_select_member())
    {
        campaign_->select(opengold::PartySlot{slot});
        session_->party_selection_changed();
    }
    if (required_node<Control>(*this, "CastPanel").is_visible())
    {
        // The Cast menu follows the chosen member, and their own spells: a
        // scroll belongs to the member who opened it.
        scroll_item_.reset();
        refresh_cast();
    }
    refresh();
}

void RolfTourView::reorder_party_member(std::int64_t source, std::int64_t destination)
{
    if (!embedded_party_ || !session_ || !campaign_ || !session_->can_leave() ||
        campaign_->in_combat() || source < 0 || source >= 8 || destination < 0 ||
        destination >= 8 || source == destination)
    {
        return;
    }
    const auto &slots = campaign_->state().slots;
    const auto movable = [&](opengold::MemberId id)
    {
        return id && campaign_->member(id).npc_source.empty();
    };
    if (!movable(slots[source]) || !movable(slots[destination]))
    {
        return;
    }
    const auto place = std::count_if(slots.begin(), slots.begin() + destination, movable);
    campaign_->move_member(slots[source], static_cast<std::size_t>(place));
    session_->party_selection_changed();
    refresh();
}

void RolfTourView::open_member_inventory(std::int64_t slot)
{
    if (campaign_ && slot >= 0 && slot < 8)
    {
        (void)open_inventory(campaign_->state().slots[slot], OpenedFrom::town);
    }
}

void RolfTourView::open_member_sheet(std::int64_t index)
{
    if (index < 0 || index >= 8 || !session_ || !campaign_ || !campaign_->state().slots[index])
    {
        return;
    }
    const auto slot = static_cast<unsigned>(index);
    if (campaign_->state().selected_slot.index != slot)
    {
        party_selected(slot);
    }
    if (embedded_party_)
    {
        emit_signal("party_member_selected", slot);
        return;
    }
    sheet_member_ = campaign_->state().slots[slot];
    const auto &m = campaign_->member(sheet_member_);
    const auto &s = m.character.sheet();
    required_node<Button>(*this, "MemberSheet/%Spells")
        .set_visible(presentation::has_spell_preparation(campaign_->rule_module(),
                                                         campaign_->sheet_as_worn(m)));
    required_node<Button>(*this, "MemberSheet/%MakeLeader")
        .set_disabled(sheet_member_ == campaign_->leader());
    std::string text = s.name + "\nLevel " + std::to_string(s.level) + " " + s.race + " " +
                       s.gender + " " + s.character_class + "\n" + s.alignment + " / " +
                       s.background + "\nXP " + std::to_string(m.experience) + "\nAC " +
                       std::to_string(campaign_->profile(m.id).armor_class) + " / HP " +
                       std::to_string(m.vitals.hit_points) + "/" + std::to_string(s.hit_points) +
                       "\n" + m.vitals.description + "\n\n";
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto ability = opengold::rules::all_abilities[i];
        text += std::string(i18n::ability_names[i]) + ": " + std::to_string(s.scores[ability]) +
                " / Save " + std::to_string(s.saving_throws[ability]) + "\n";
    }
    required_node<RichTextLabel>(*this, "MemberSheet/%Text").set_text(String::utf8(text.c_str()));
    sheet_opener_ = presentation::focused_control(*this);
    // Not popup_centered: Godot clamps that to the physical screen, which can
    // be narrower than the stretched view the sheet is fitted to.
    auto &sheet = required_node<Window>(*this, "MemberSheet");
    sheet.move_to_center();
    sheet.popup();
}

void RolfTourView::open_selected_member_sheet()
{
    if (campaign_ && campaign_->selected())
    {
        open_member_sheet(campaign_->state().selected_slot.index);
    }
}

void RolfTourView::open_member_spells()
{
    const auto &member = campaign_->member(sheet_member_);
    presentation::show_spell_preparation(
        required_node<Window>(*this, "MemberSheet"),
        presentation::spell_preparation_data(campaign_->rule_module(),
                                             campaign_->sheet_as_worn(member), member.vitals,
                                             campaign_->spell_plan(member.id)),
        presentation::guarded(this, &RolfTourView::store_member_spell_plan)
            .bind(static_cast<std::int64_t>(member.id)));
}

String RolfTourView::store_member_spell_plan(const PackedStringArray &ids, std::int64_t member)
{
    try
    {
        campaign_->set_spell_plan(static_cast<opengold::MemberId>(member),
                                  presentation::spell_preparation_ids(ids));
        return {};
    }
    catch (const std::runtime_error &failure)
    {
        return i18n::text(failure.what());
    }
}

void RolfTourView::open_sheet_inventory()
{
    close_sheet();
    (void)open_inventory(sheet_member_, OpenedFrom::sheet);
}

void RolfTourView::make_sheet_leader()
{
    campaign_->make_leader(sheet_member_);
    required_node<Button>(*this, "MemberSheet/%MakeLeader").set_disabled(true);
    refresh();
}

void RolfTourView::shop_member_focused(unsigned slot)
{
    if (session_ && campaign_ && session_->snapshot().phase == TourPhase::shopping &&
        campaign_->state().selected_slot.index != slot)
    {
        select_buyer(slot);
    }
}

void RolfTourView::select_buyer(unsigned slot)
{
    if (!session_ || !campaign_ || !session_->can_select_member() || slot >= 8 ||
        !campaign_->state().slots[slot])
    {
        return;
    }
    campaign_->select(opengold::PartySlot{slot});
    session_->party_selection_changed();
    if (session_->snapshot().phase == TourPhase::shopping && filters_by_shopper(shop_filter_))
    {
        displayed_ticket_ = 0;
    }
    refresh();
}

std::vector<unsigned> RolfTourView::occupied_slots() const
{
    std::vector<unsigned> slots;
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        if (campaign_->state().slots[slot])
        {
            slots.push_back(slot);
        }
    }
    return slots;
}

void RolfTourView::buyer_key(Key keycode)
{
    const auto slots = occupied_slots();
    if (slots.empty())
    {
        return;
    }
    if (keycode == Key::KEY_TAB)
    {
        // Cycle through the member rows in display order, wrapping at the end.
        const auto current =
            std::find(slots.begin(), slots.end(), campaign_->state().selected_slot.index);
        const auto next =
            current == slots.end() || current + 1 == slots.end() ? slots.begin() : current + 1;
        select_buyer(*next);
        return;
    }
    // Number keys pick the nth visible member row.
    const auto row = static_cast<std::size_t>(keycode) - static_cast<std::size_t>(Key::KEY_1);
    if (row < slots.size())
    {
        select_buyer(slots[row]);
    }
}

void RolfTourView::close_sheet()
{
    required_node<Window>(*this, "MemberSheet").hide();
    presentation::return_focus(sheet_opener_);
}

void RolfTourView::member_sheet_input(const Ref<InputEvent> &event)
{
    if (event->is_action_pressed("ui_cancel"))
    {
        required_node<Window>(*this, "MemberSheet").set_input_as_handled();
        close_sheet();
    }
}

bool RolfTourView::member_row_has_keyboard_focus() const
{
    auto *focused = get_viewport()->gui_get_focus_owner();
    // A click focuses a row too, but hides the focus: Enter then goes on
    // with the text, as it does after a click anywhere else.
    return focused && required_node<Node>(*this, "%PartyList/Rows").is_ancestor_of(focused) &&
           bool(focused->call("has_focus", true));
}

void RolfTourView::level_up_requested(int slot)
{
    if (embedded_party_ && campaign_ && session_ && session_->can_leave())
    {
        emit_signal("level_up_requested", campaign_->state().slots.at(slot));
    }
}

ExplorationCommand RolfTourView::step_command(presentation::Compass direction)
{
    // In Compass's order.
    static constexpr std::array<ExplorationCommand, 8> steps{
        ExplorationCommand::north,     ExplorationCommand::northeast, ExplorationCommand::east,
        ExplorationCommand::southeast, ExplorationCommand::south,     ExplorationCommand::southwest,
        ExplorationCommand::west,      ExplorationCommand::northwest};
    return steps[static_cast<std::size_t>(direction)];
}

void RolfTourView::movement(ExplorationCommand command)
{
    if (!session_)
    {
        return;
    }
    if (session_->explore(command))
    {
        refresh();
    }
    else if (session_->snapshot().phase == TourPhase::completed)
    {
        auto &note = required_node<Label>(*this, "%Movement");
        note.set_text(i18n::text(N_("The way is blocked")));
        note.show();
    }
}

void RolfTourView::_input(const Ref<InputEvent> &event)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_input(event);
                              });
}

void RolfTourView::respond_to_input(const Ref<InputEvent> &event)
{
    if (ending_film_playing())
    {
        const Ref<InputEventKey> film_key = event;
        const Ref<InputEventMouseButton> film_click = event;
        // The original's own film takes a key only on screens it lets end it.
        const bool key_ends_it =
            !closing_film_ || closing_film_->screens.at(closing_screen_).after_key.has_value();
        if (key_ends_it &&
            ((film_key.is_valid() && film_key->is_pressed() && !film_key->is_echo()) ||
             (film_click.is_valid() && film_click->is_pressed())))
        {
            end_ending_film();
        }
        get_viewport()->set_input_as_handled();
        return;
    }
    if (required_node<Window>(*this, "WaitDialog").is_visible())
    {
        wait_input(event);
        return;
    }
    if (required_node<Window>(*this, "InnRestDialog").is_visible())
    {
        inn_rest_input(event);
        return;
    }
    if (required_node<Window>(*this, "RestDialog").is_visible())
    {
        return;
    }
    if (const Ref<InputEventMouseButton> click = event;
        click.is_valid() && click->get_button_index() == MOUSE_BUTTON_LEFT &&
        (fight_waits_on_picture_ || approach_in_progress()))
    {
        get_viewport()->set_input_as_handled();
        if (click->is_pressed() && fight_waits_on_picture_ && !approach_in_progress())
        {
            dismiss_monster_picture();
        }
        return;
    }
    if (on_solar_map())
    {
        solar_map_pointer(event);
    }
    const Ref<InputEventKey> key = event;
    if (key.is_null() || !key->is_pressed() || key->is_echo())
    {
        return;
    }
#ifndef PRODUCTION_BUILD
    if (auto *host = Object::cast_to<CharacterCreationView>(get_parent());
        host && host->admin_shortcut(*key.ptr()))
    {
        get_viewport()->set_input_as_handled();
        return;
    }
#endif
    if (approach_in_progress() && (fight_waits_on_picture_ || session_->snapshot().continue_ticket))
    {
        get_viewport()->set_input_as_handled();
        return;
    }
    const bool inventory_open = required_node<Control>(*this, "InventoryPanel").is_visible();
    if (inventory_open && required_node<Window>(*this, "InventoryPanel/%TradePopup").is_visible())
    {
        return;
    }
    if (inventory_open && key->get_keycode() == Key::KEY_ESCAPE &&
        required_node<Control>(*this, "InventoryPanel/%IgnoreDropWarning").is_visible())
    {
        drop_warned_.reset();
        set_inventory_status(String());
        get_viewport()->set_input_as_handled();
        return;
    }
    // Escape closes the inventory or the spell list first; with neither open
    // it goes on to the host, which opens the in-game menu.
    if (key->get_keycode() == Key::KEY_ESCAPE && !fight_waits_on_picture_)
    {
        if (inventory_open)
        {
            inventory();
            get_viewport()->set_input_as_handled();
        }
        else if (required_node<Control>(*this, "CastPanel").is_visible())
        {
            cast_menu();
            get_viewport()->set_input_as_handled();
        }
        else if (session_ && session_->snapshot().taking_credits)
        {
            session_->input(session_->snapshot().continue_ticket, {});
            refresh();
            get_viewport()->set_input_as_handled();
        }
        else if (dax() && dax()->buck_rogers_gear_open())
        {
            const auto &screen = session_->snapshot();
            const auto back = std::ranges::find_if(screen.host_choices,
                                                   [](const auto &label)
                                                   {
                                                       return label.source == "Back" ||
                                                              label.source == "No" ||
                                                              label.source == "Exit";
                                                   });
            if (back != screen.host_choices.end())
            {
                session_->choose(screen.continue_ticket,
                                 static_cast<std::size_t>(back - screen.host_choices.begin()));
                refresh();
            }
            get_viewport()->set_input_as_handled();
        }
        return;
    }
    if (fight_waits_on_picture_)
    {
        // The close-up stays until a key is pressed, and that key does only this.
        dismiss_monster_picture();
        get_viewport()->set_input_as_handled();
        return;
    }
    // Modified application commands have their own handler.
    if (key->is_alt_pressed() || key->is_ctrl_pressed() || key->is_meta_pressed())
    {
        return;
    }
    if (inventory_open)
    {
        if (key->is_ctrl_pressed() || key->is_meta_pressed() || key->is_shift_pressed())
        {
            return;
        }
        static constexpr std::array bindings{
            std::pair{Key::KEY_E, "InventoryPanel/%Equip"},
            std::pair{Key::KEY_U, "InventoryPanel/%Unequip"},
            std::pair{Key::KEY_I, "InventoryPanel/%Identify"},
            std::pair{Key::KEY_S, "InventoryPanel/%Sell"},
            std::pair{Key::KEY_Z, "InventoryPanel/%UndoSale"},
            std::pair{Key::KEY_D, "InventoryPanel/%Drop"},
            std::pair{Key::KEY_H, "InventoryPanel/%Halve"},
            std::pair{Key::KEY_J, "InventoryPanel/%Join"},
            std::pair{Key::KEY_T, "InventoryPanel/%Trade"},
        };
        const auto binding = std::ranges::find(bindings, key->get_keycode(),
                                               [](const auto &entry)
                                               {
                                                   return entry.first;
                                               });
        if (binding != bindings.end())
        {
            auto &button = required_node<Button>(*this, binding->second);
            if (button.is_visible_in_tree() && !button.is_disabled())
            {
                button.emit_signal("pressed");
            }
            get_viewport()->set_input_as_handled();
        }
        return;
    }
    if (required_node<Control>(*this, "CastPanel").is_visible())
    {
        return;
    }
    if (required_node<LineEdit>(*this, "%Answer").has_focus() &&
        key->get_keycode() != Key::KEY_ENTER)
    {
        return;
    }
    // Enter on a party row the keyboard has reached selects that member or
    // opens the selected member's sheet (party_member_row.gd).
    if ((key->get_keycode() == Key::KEY_ENTER || key->get_keycode() == Key::KEY_KP_ENTER) &&
        member_row_has_keyboard_focus())
    {
        return;
    }
    const bool shopping = session_ && session_->snapshot().phase == TourPhase::shopping;
    const bool listing =
        shopping || (session_ && session_->snapshot().phase == TourPhase::treasure);
    const auto code = key->get_keycode();
    const bool party_number = !key->is_ctrl_pressed() && !key->is_meta_pressed() &&
                              code >= Key::KEY_1 && code <= Key::KEY_8;
    if (listing && campaign_ && (code == Key::KEY_TAB || party_number))
    {
        buyer_key(code);
        get_viewport()->set_input_as_handled();
        return;
    }
    if (party_number && campaign_ && session_ && session_->can_select_member())
    {
        const auto slots = occupied_slots();
        const auto row = static_cast<std::size_t>(code) - static_cast<std::size_t>(Key::KEY_1);
        if (row < slots.size())
        {
            party_selected(slots[row]);
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    // Pool of Radiance's STING (chargen.pas, MainMenu): launched with --sting,
    // J at a training hall's menu trains for nothing.
    if (key->get_keycode() == Key::KEY_J && settings::flag("--sting") && dax() &&
        dax()->use_sting(dax()->snapshot().continue_ticket))
    {
        refresh();
        get_viewport()->set_input_as_handled();
        return;
    }
    if (shopping && code == Key::KEY_B)
    {
        next();
        get_viewport()->set_input_as_handled();
        return;
    }
    if (shopping && code == Key::KEY_ENTER)
    {
        // Let the focused control handle Enter as usual while browsing stock.
        return;
    }
    if (session_ && (session_->snapshot().choices.size() > 1 || listing) &&
        code != Key::KEY_ENTER && !(shopping && (code == Key::KEY_I || code == Key::KEY_V)))
    {
        return;
    }
    if (on_solar_map() && solar_map_key(key->get_keycode()))
    {
        get_viewport()->set_input_as_handled();
        return;
    }

    // On the wilderness map the arrows step that way; in a district they turn,
    // walk forward, and turn around. The corners are the map's diagonal steps.
    if (const auto direction = presentation::travel_direction(key->get_keycode()))
    {
        switch (*direction)
        {
        case presentation::Compass::north:
            forward();
            break;
        case presentation::Compass::east:
            right();
            break;
        case presentation::Compass::south:
            turn_around();
            break;
        case presentation::Compass::west:
            left();
            break;
        default:
            movement(step_command(*direction));
            break;
        }

        get_viewport()->set_input_as_handled();
        return;
    }

    switch (key->get_keycode())
    {
    case Key::KEY_ENTER:
        next();
        break;
    case Key::KEY_L:
        look();
        break;
    case Key::KEY_S:
        toggle_search();
        break;
    case Key::KEY_C:
        camp();
        break;
    case Key::KEY_W:
        if (key->is_ctrl_pressed() || key->is_meta_pressed() || key->is_alt_pressed() ||
            key->is_shift_pressed() || !can_wait())
        {
            return;
        }
        show_wait();
        break;
    case Key::KEY_I:
        inventory();
        break;
    case Key::KEY_M:
        // M for the original's Magic menu; unavailable while the Cast button is.
        if (!required_node<Button>(*this, "%Cast").is_disabled())
        {
            cast_menu();
        }
        break;
    case Key::KEY_V:
        // V for the original's View: the selected member's sheet.
        open_selected_member_sheet();
        break;
    default:
        return;
    }
    get_viewport()->set_input_as_handled();
}

void RolfTourView::_process(double delta)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  advance_frame(delta);
                                  advance_closing_film(delta);
                              });
}

void RolfTourView::advance_frame(double delta)
{
    if (Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    finish_treasure_search();
    if (rest_save_open_)
    {
        auto *save = Object::cast_to<Window>(get_parent()->get_node_or_null("SaveSlots"));
        if (!save || !save->is_visible())
        {
            rest_save_open_ = false;
            refresh_rest();
        }
    }
    if (note_seconds_ > 0 && (note_seconds_ -= delta) <= 0)
    {
        refresh();
    }
    if (session_)
    {
        session_->advance(checking_ ? 0.3 : delta);
        if (session_->snapshot().footsteps != played_footsteps_)
        {
            played_footsteps_ = session_->snapshot().footsteps;
            constexpr unsigned game_footstep = 10;
            if (!checking_ && game_sounds_)
            {
                game_sounds_->play(game_footstep);
            }
            else if (!checking_)
            {
                required_node<AudioStreamPlayer>(*this, "Footstep").play();
            }
        }
        if (session_->snapshot().script_sounds != played_script_sounds_)
        {
            played_script_sounds_ = session_->snapshot().script_sounds;
            if (!checking_ && game_sounds_)
            {
                game_sounds_->play(session_->snapshot().script_sound);
            }
        }
        if (session_->snapshot().thunder != played_thunder_)
        {
            played_thunder_ = session_->snapshot().thunder;
            if (!checking_ && original_sound_)
            {
                original_sound_->play(original_fireball_sound);
            }
        }
        follow_music(session_->snapshot());
        // Treasures' overland colors turn while it is shown.
        auto *treasures = dax();
        const bool colors_turned = treasures && !checking_ && treasures->turn_colors(delta);
        if (session_->snapshot().revision != shown_revision_ || colors_turned)
        {
            refresh();
        }
        follow_approach(delta);
        if (shown_monster_picture_)
        {
            monster_picture_seconds_ += delta;
            required_node<Control>(*this, "TourVisuals").queue_redraw();
        }
    }
    if (mastery_rest_check_)
    {
        check_mastery_rest_controls();
        return;
    }
    if (rest_check_)
    {
        check_rest_controls();
        return;
    }
    if (checking_)
    {
        check_run();
    }
}

namespace
{
String rest_notice(const std::string &resource, const std::string &text)
{
    auto result = i18n::campaign(resource, text);
    // Original dialogue stays in its original-content domain; these appended
    // messages are generated by our campaign host and use the engine catalog.
    for (
        const auto *source :
        {N_("Rest is not allowed here."),
         N_("Short rest complete: one hour passed; eligible members can spend Hit Dice."),
         N_("Long rest complete: eight hours passed; eligible members recovered HP and supported resources."),
         N_("Eight hours passed; no one can benefit from another Long Rest so soon."),
         N_("Rest denied: no active member is eligible."),
         N_("The rest was interrupted. Rest again to recover."),
         N_("Spells still to memorize"),
         N_("Your camp is attacked!"),
         N_("The monsters go on their way."),
         N_("You get away."),
         N_("Your party flees the battle."),
         N_("You have lost the fight."),
         N_("Loot is retained until your party has room in its purses."),
         N_("This temple is now the party's sanctuary for Word of Recall."),
         N_("Word of Recall takes the party back to its sanctuary."),
         N_("Teleport takes the party away."),
         N_("The way is blocked."),
         N_("Locked."),
         N_("Wizard locked."),
         N_("You find a secret door in the north wall."),
         N_("You find a secret door in the east wall."),
         N_("You find a secret door in the south wall."),
         N_("You find a secret door in the west wall."),
         N_("The way to Stojanow Gate is not in the game yet."),
         N_("The way to Valjevo Castle is not in the game yet."),
         N_("The way to Valhingen Graveyard is not in the game yet."),
         N_("The way to Kovel Mansion is not in the game yet."),
         N_("The way to the nomad camp is not in the game yet."),
         N_("The way to the Pyramid is not in the game yet."),
         N_("The way to the Temple of Bane is not in the game yet."),
         N_("The way to the western wilderness is not in the game yet."),
         N_("The way to the eastern wilderness is not in the game yet."),
         N_("The river's stench drives you back."),
         N_("Tyranthraxus is destroyed, and Phlan is free of him. You have won."),
         N_("You have won."),
         N_("Eldamar's soul is free, and the Dreadlord is no more. You have won."),
         N_("The party gains experience."),
         N_("The way to another area is not in the game yet.")})
    {
        result = result.replace(String::utf8(source), i18n::text(source));
    }
    // The parley's spokesman, the members lost in a flight and the NPCs who
    // take their shares of a fight's treasure are named.
    const String speaks = " speaks for the party.", lost = " is left behind and lost.",
                 gains = " gains experience.", shares = " takes a share of the treasure.";
    auto lines = result.split("\n");
    for (int n = 0; n < lines.size(); ++n)
    {
        if (lines[n].ends_with(speaks))
        {
            lines[n] =
                i18n::format(N_("{name} speaks for the party."),
                             {{"name", lines[n].substr(0, lines[n].length() - speaks.length())}});
        }
        else if (lines[n].ends_with(lost))
        {
            lines[n] =
                i18n::format(N_("{name} is left behind and lost."),
                             {{"name", lines[n].substr(0, lines[n].length() - lost.length())}});
        }
        else if (lines[n].ends_with(shares))
        {
            lines[n] =
                i18n::format(N_("{name} takes a share of the treasure."),
                             {{"name", lines[n].substr(0, lines[n].length() - shares.length())}});
        }
        else if (lines[n].begins_with("The party rests ") && lines[n].ends_with(" minutes."))
        {
            // "The party rests D days, H hours and M minutes."
            const auto numbers = lines[n].replace(",", " ").split(" ", false);
            lines[n] = i18n::format(
                N_("The party rests {days} days, {hours} hours and {minutes} minutes."),
                {{"days", numbers[3]}, {"hours", numbers[5]}, {"minutes", numbers[8]}});
        }
        else if (lines[n].ends_with(gains) && lines[n] != "The party gains experience.")
        {
            lines[n] =
                i18n::format(N_("{name} gains experience."),
                             {{"name", lines[n].substr(0, lines[n].length() - gains.length())}});
        }
    }
    return String("\n").join(lines);
}

// Choices the campaign host adds use the engine catalog; the rest are original.
String choice_label(const std::string &resource, const std::string &choice)
{
    for (const auto *host : {N_("Bash"), N_("Pick"), N_("Knock"), N_("Exit"), N_("Pass through")})
    {
        if (choice == host)
        {
            return i18n::text(host);
        }
    }
    return i18n::campaign(resource + "/choices", choice);
}

String coin_amount(std::uint64_t amount, const opengold::CoinRates &rates)
{
    const auto steel = static_cast<std::size_t>(opengold::Coin::platinum);
    return i18n::format(rates.price_coin == steel ? N_("{amount} steel") : N_("{amount} gp"),
                        {{"amount", amount}});
}

} // namespace

String payment_notice(const CoinPayment &payment, const opengold::CoinRates &rates)
{
    return i18n::format("The party pays {amount}.",
                        {{"amount", coin_amount(payment.coins.owed[rates.price_coin], rates)}});
}

namespace
{
// The shop types the Shop & Temple Manager offers, for the catalog: a shop
// names its type over the shopkeeper's portrait.
[[maybe_unused]] constexpr std::array shop_types{N_("Arms & Armor"), N_("General Items"),
                                                 N_("Silver Items"), N_("Jewelry"),
                                                 N_("Rogue's Shop"), N_("Magic User's Shop")};

// A weapon's hover lines for its buyer: the d20 roll that hits the benchmark Armor Class
// (a natural 1 always misses and a 20 always hits) and the damage a hit deals.
String weapon_hover(const opengold::rules::WeaponAttackView &attack)
{
    const std::initializer_list<i18n::Argument> to_hit{
        {"ac", attack.target_armor_class},
        {"roll", attack.minimum_roll},
        {"bonus", presentation::signed_modifier(attack.attack_bonus)}};
    String text =
        attack.disadvantage
            ? i18n::format(N_("To hit AC {ac}: roll {roll} or more ({bonus}), with Disadvantage"),
                           to_hit)
            : i18n::format(N_("To hit AC {ac}: roll {roll} or more ({bonus})"), to_hit);
    if (!attack.trained)
    {
        text += "\n" + i18n::text(N_("Not trained: no training bonus to hit"));
    }
    const auto damage =
        presentation::damage_dice_text(attack.dice, attack.sides, attack.damage_bonus);
    const auto type = i18n::text(attack.damage_type);
    text += "\n" +
            (attack.two_handed_sides
                 ? i18n::format(N_("Damage: {dice} {type}; {two_handed} with both hands"),
                                {{"dice", damage},
                                 {"type", type},
                                 {"two_handed",
                                  presentation::damage_dice_text(
                                      attack.dice, attack.two_handed_sides, attack.damage_bonus)}})
                 : i18n::format(N_("Damage: {dice} {type}"), {{"dice", damage}, {"type", type}}));
    return text;
}

// What hovering over a shop's item tells of it for the member buying it: a
// weapon's roll to hit and damage, armor or a shield's Armor Class on the
// member, and every item's price and weight.
String shop_item_hover(const opengold::ItemPreview &preview, const String &item,
                       const String &buyer, const String &price)
{
    String text = item;
    if (preview.attack)
    {
        text += "\n" + weapon_hover(*preview.attack);
    }
    if (preview.armor_class)
    {
        text += "\n" + i18n::format(N_("Armor Class: {ac} for {name} (now {now})"),
                                    {{"ac", *preview.armor_class},
                                     {"name", buyer},
                                     {"now", preview.armor_class_now}});
    }
    return text + "\n" +
           i18n::format("{price}, {weight} lb",
                        {{"price", price},
                         {"weight", display_units::weight(preview.weight_hundredths / 100.0)}});
}

// Preserve the original whole-pound display. Metric rounds only after
// converting the actual load, not the already rounded pound count.
String carried_weight_text(const opengold::CampaignParty &party, opengold::MemberId id)
{
    const auto hundredths = static_cast<std::int64_t>(party.carried_weight(id));
    return display_units::metric() ? display_units::weight(static_cast<double>(hundredths) / 100.0)
                                   : String::num_int64((hundredths + 99) / 100);
}

// The campaign party's refusals a shop shows as its diagnostic, for the
// catalog.
[[maybe_unused]] constexpr std::array shop_refusals{N_("Not enough money"),
                                                    N_("Too heavy to carry")};

String loot_notice(const LootTaken &loot, const opengold::CoinRates &rates)
{
    PackedStringArray parts;
    if (const auto amount = opengold::gold_value(loot.wealth, rates); amount)
    {
        parts.push_back(coin_amount(amount, rates));
    }
    const auto gems = loot.wealth[static_cast<std::size_t>(opengold::Coin::gems)];
    if (gems)
    {
        parts.push_back(i18n::plural("{count} gem", "{count} gems", static_cast<int>(gems)));
    }
    const auto jewelry = loot.wealth[static_cast<std::size_t>(opengold::Coin::jewelry)];
    if (jewelry)
    {
        parts.push_back(i18n::plural("{count} piece of jewelry", "{count} pieces of jewelry",
                                     static_cast<int>(jewelry)));
    }
    // Each kind of item once, in the order found, with how many there are.
    std::vector<std::pair<std::string, int>> kinds;
    for (const auto &item : loot.items)
    {
        const auto kind = std::find_if(kinds.begin(), kinds.end(),
                                       [&](const auto &seen)
                                       {
                                           return seen.first == item;
                                       });
        if (kind == kinds.end())
        {
            kinds.emplace_back(item, 1);
        }
        else
        {
            ++kind->second;
        }
    }
    for (const auto &[name, count] : kinds)
    {
        const auto label = String::utf8(name.c_str());
        parts.push_back(
            count == 1 ? label
                       : i18n::format(N_("{item} ×{count}"), {{"item", label}, {"count", count}}));
    }
    if (parts.is_empty())
    {
        return {};
    }
    return i18n::format(N_("The party takes {loot}."), {{"loot", String(", ").join(parts)}});
}

// What auto-equip (EQUIP-1) did for one member.
String gear_change_notice(const opengold::GearChange &change)
{
    const auto name = String::utf8(change.name.c_str());
    const auto items = [](const std::vector<std::string> &names)
    {
        PackedStringArray parts;
        for (const auto &item : names)
        {
            parts.push_back(i18n::text(item));
        }
        return String(", ").join(parts);
    };
    if (!change.burned_by.empty())
    {
        return i18n::format(
            N_("{name} takes up {item}, which burns them for {damage} damage and stays in the pack."),
            {{"name", name},
             {"item", i18n::text(change.burned_by)},
             {"damage", change.burn_damage}});
    }
    auto notice = i18n::format(N_("{name} equips {items}."),
                               {{"name", name}, {"items", items(change.equipped)}});
    if (!change.unequipped.empty())
    {
        notice += " " + i18n::plural(N_("{items} goes to the pack."), N_("{items} go to the pack."),
                                     static_cast<int>(change.unequipped.size()),
                                     {{"items", items(change.unequipped)}});
    }
    return notice;
}

// What auto-equip put on, a line for each member, each line first.
String gear_change_notices(const TourSnapshot &s)
{
    String notices;
    for (const auto &change : s.gear_changes)
    {
        notices += "\n" + gear_change_notice(change);
    }
    return notices;
}

String door_check_notice(const DoorCheck &check)
{
    const auto name = String::utf8(check.member.c_str());
    if (check.method == opengold::DoorMethod::knock)
    {
        return i18n::format("{name} casts Knock, and the lock opens.", {{"name", name}});
    }
    if (check.native_sides && !check.die)
    {
        return i18n::format(check.native_success_faces
                                ? N_("{name} forces the door using Strength.")
                                : N_("{name} lacks the Strength to force the door."),
                            {{"name", name}});
    }
    if (check.native_sides)
    {
        return i18n::format(
            "{name} tries to force the door using Strength: d{sides} {die}, needs {needed} or less — {outcome}.",
            {{"name", name},
             {"sides", static_cast<int>(check.native_sides)},
             {"die", check.die},
             {"needed", static_cast<int>(check.native_success_faces)},
             {"outcome",
              i18n::text(check.total >= check.difficulty ? N_("success") : N_("failure"))}});
    }
    const auto reason = check.method == opengold::DoorMethod::bash
                            ? i18n::text(N_("Strength (Athletics)"))
                            : i18n::text(N_("Dexterity (Sleight of Hand)"));
    return i18n::format(
        "{name}, {reason}: d20 {die}, modifier {modifier}, total {total} vs DC {dc} — {outcome}.",
        {{"name", name},
         {"reason", reason},
         {"die", check.die},
         {"modifier", check.total - check.die},
         {"total", check.total},
         {"dc", check.difficulty},
         {"outcome", i18n::text(check.total >= check.difficulty ? N_("success") : N_("failure"))}});
}

enum class ExplorationTextKind
{
    authored = 1,
    roll = 2
};

void append_roll(String &passage, Array &styles, const String &roll)
{
    if (!passage.is_empty())
    {
        passage += "\n";
    }
    styles.append(Vector3i(static_cast<int>(passage.length()), static_cast<int>(roll.length()),
                           static_cast<int>(ExplorationTextKind::roll)));
    passage += roll;
}

String secret_door_search_notice(const SecretDoorSearch &search)
{
    const auto name = String::utf8(search.member.c_str());
    if (search.passive_discovery)
    {
        static constexpr std::array discovery{N_("{name} finds a secret door in the north wall."),
                                              N_("{name} finds a secret door in the east wall."),
                                              N_("{name} finds a secret door in the south wall."),
                                              N_("{name} finds a secret door in the west wall.")};
        return i18n::format(discovery[index(*search.passive_discovery)], {{"name", name}});
    }
    return i18n::format(
        "{name} searches for a secret door: d6 {die}, needing {needed} or less — {outcome}.",
        {{"name", name},
         {"die", search.die},
         {"needed", search.needed},
         {"outcome", i18n::text(search.die <= search.needed ? N_("success") : N_("failure"))}});
}

// Script dialogue followed by the coins the party's purses exchanged for it,
// any checks made against a locked door and any search for a secret door.
String event_dialogue(const std::string &resource, const TourSnapshot &s,
                      const opengold::CoinRates &rates, Array &styles)
{
    styles.clear();
    // Our campaign host's own dialogue, such as a training hall's, is
    // translated from its messages; the script's text is original.
    auto result =
        s.host_dialogue.empty() ? rest_notice(resource, s.dialogue) : i18n::render(s.host_dialogue);
    if (s.inn_rest_notice)
    {
        const auto notice = i18n::render(*s.inn_rest_notice);
        result = result.is_empty() ? notice : notice + String("\n") + result;
    }
    if (!s.authored_dialogue.empty())
    {
        // A translated or rewritten passage does not match its original bytes.
        // Use the source's recorded ranges, including mixed script/engine passages.
        std::int64_t previous_end = 0;
        for (const auto &[offset, text] : s.authored_dialogue)
        {
            if (s.dialogue.compare(std::min(offset, s.dialogue.size()), text.size(), text) != 0)
            {
                continue;
            }
            const auto original = String::utf8(text.c_str());
            const auto where = result.find(original, previous_end);
            if (where >= 0)
            {
                styles.append(Vector3i(static_cast<int>(where), static_cast<int>(original.length()),
                                       static_cast<int>(ExplorationTextKind::authored)));
                previous_end = where + original.length();
            }
        }
    }
    for (const auto &payment : s.payments)
    {
        result += "\n" + payment_notice(payment, rates);
    }
    for (const auto &loot : s.loot_taken)
    {
        const auto notice = loot_notice(loot, rates);
        if (!notice.is_empty())
        {
            result += (result.is_empty() ? "" : "\n") + notice;
        }
    }
    result += gear_change_notices(s);
    for (const auto &check : s.door_checks)
    {
        const auto notice = door_check_notice(check);
        if (check.thieves_tools)
        {
            result += "\n" + i18n::format("{name} uses Thieves’ Tools, doubling the chance.",
                                          {{"name", String::utf8(check.member.c_str())}});
        }
        if (check.magic_lock_picks)
        {
            result += "\n" + i18n::format("{name} uses up a set of Magic Lock Picks for Advantage.",
                                          {{"name", String::utf8(check.member.c_str())}});
        }
        if (check.die)
        {
            append_roll(result, styles, notice);
        }
        else
        {
            result += "\n" + notice;
        }
    }
    if (!s.door_checks.empty())
    {
        result +=
            "\n" + i18n::text(s.door_opened ? N_("The door opens.") : N_("The door stays locked."));
    }
    for (const auto &search : s.secret_door_searches)
    {
        const auto notice = secret_door_search_notice(search);
        if (search.passive_discovery)
        {
            result += (result.is_empty() ? "" : "\n") + notice;
        }
        else
        {
            append_roll(result, styles, notice);
        }
    }
    for (const auto &roll : s.exploration_rolls)
    {
        append_roll(result, styles, i18n::render(roll));
    }
    return result;
}
} // namespace

void RolfTourView::sync_monster_picture()
{
    const auto *picture = dax() ? dax()->scene_animation() : nullptr;
    const bool fight_waits = dax() && dax()->monster_picture();
    if (picture == shown_monster_picture_)
    {
        fight_waits_on_picture_ = fight_waits;
        return;
    }
    forget_monster_picture();
    fight_waits_on_picture_ = fight_waits;
    shown_monster_picture_ = picture;
    if (!picture)
    {
        return;
    }
    for (const auto &frame : *picture)
    {
        monster_frames_.push_back(presentation::image_texture(frame.image));
        monster_delays_.push_back(frame.delay);
    }
    // New art drawn from the close-up's description replaces it, with its
    // timing. A folder that cannot be used leaves the original, and the log
    // names its file.
    const auto source = dax_session().scene_animation_source();
    if (!source)
    {
        return;
    }
    for (const auto &closeups :
         settings::art_directories(application_settings(*this).chosen_game(), "closeups"))
    {
        const auto folder =
            closeups.path_join(presentation::close_up_folder_name(source->first, source->second));
        auto replacement = presentation::load_close_up_art(folder, monster_delays_);
        if (!replacement.problem.is_empty())
        {
            log_unloadable_art(("Cannot load close-up art " + folder + ": " + replacement.problem)
                                   .utf8()
                                   .get_data());
        }
        if (replacement.art)
        {
            monster_frames_ = std::move(replacement.art->frames);
            monster_delays_ = std::move(replacement.art->delays);
            break;
        }
    }
}

void RolfTourView::forget_monster_picture()
{
    shown_monster_picture_ = nullptr;
    fight_waits_on_picture_ = false;
    monster_frames_.clear();
    monster_delays_.clear();
    monster_picture_seconds_ = 0;
    monster_picture_check_frames_ = 0;
}

namespace
{
constexpr double distant_hold = 0.5;
constexpr double near_hold = 1.0;
constexpr double approach_duration = 2 * distant_hold + near_hold;
} // namespace

int RolfTourView::shown_sprite_frame() const
{
    if (!approach_in_progress())
    {
        return session_->snapshot().approach && session_->snapshot().sprite_frame >= 0
                   ? 0
                   : session_->snapshot().sprite_frame;
    }
    const int timed_frame = approach_seconds_ < distant_hold       ? 2
                            : approach_seconds_ < 2 * distant_hold ? 1
                                                                   : 0;
    // Keep the full approach time by holding the first frame the map has room for.
    return std::min(timed_frame, static_cast<int>(session_->snapshot().approach_depth));
}

bool RolfTourView::approach_in_progress() const
{
    return session_ && session_->snapshot().sprite_frame >= 0 && session_->snapshot().approach &&
           sprites_[2].is_valid() && approach_seconds_ < approach_duration;
}

void RolfTourView::follow_approach(double delta)
{
    const bool playing = approach_in_progress();
    if (playing)
    {
        const int previous = shown_sprite_frame();
        approach_seconds_ += delta;
        if (approach_in_progress())
        {
            if (shown_sprite_frame() != previous)
            {
                required_node<Control>(*this, "TourVisuals").queue_redraw();
            }
            return;
        }
        monster_picture_seconds_ = 0;
    }
    if (dax() && dax()->automatic_encounter_continue())
    {
        session_->choose(session_->snapshot().continue_ticket, 0);
        session_->advance(0);
        refresh();
    }
    else if (playing)
    {
        refresh();
    }
}

std::size_t RolfTourView::current_monster_frame() const
{
    return presentation::monster_frame_at(monster_delays_, monster_picture_seconds_);
}

void RolfTourView::dismiss_monster_picture()
{
    if (dax() && dax()->start_encounter())
    {
        refresh();
    }
}

void RolfTourView::refresh()
{
    layout();
    if (return_to_crew_sheet_ && dax() && !dax()->buck_rogers_gear_open())
    {
        return_to_member_sheet(std::exchange(return_to_crew_sheet_, 0));
    }
    if (session_ && session_->snapshot().game_won != won_game_shown_)
    {
        won_game_shown_ = session_->snapshot().game_won;
        if (won_game_shown_)
        {
            play_ending_film();
        }
    }
    if (session_)
    {
        emit_signal("game_shown", session_->snapshot().game_won);
    }
    sync_monster_picture();
    if (dax() && (rendered_sprite_id_ != session_->snapshot().sprite_id ||
                  shown_approach_ != session_->snapshot().approach))
    {
        for (unsigned n = 0; n < sprites_.size(); ++n)
        {
            const auto &source = dax()->sprites()[n];
            // Only Rolf's tour has a guide to show (Curse's campaign has none).
            sprites_[n].unref();
            if (source.width && source.height)
            {
                sprites_[n] = presentation::image_texture(source);
            }
        }
        rendered_sprite_id_ = session_->snapshot().sprite_id;
        if (shown_approach_ != session_->snapshot().approach)
        {
            shown_approach_ = session_->snapshot().approach;
            approach_seconds_ = 0;
        }
    }
    // A design's view shows from its start; a DAX campaign's once the party
    // has stood somewhere.
    const auto solar_state =
        on_solar_map()
            ? std::optional<opengold::original::SolarMapState>(dax_session().solar_map_state())
            : std::nullopt;
    if (session_ &&
        (!dax() || session_->snapshot().visited.any() || session_->snapshot().overland) &&
        (!rendered_pose_ || *rendered_pose_ != session_->snapshot().pose ||
         rendered_overland_ != std::array{session_->snapshot().overland_x,
                                          session_->snapshot().overland_y,
                                          session_->snapshot().overland_direction} ||
         rendered_picture_revision_ != session_->snapshot().picture_revision ||
         rendered_solar_ != solar_state))
    {
        try
        {
            const auto pose = session_->snapshot().pose;
            const auto source = session_->view_picture();
            if (!source)
            {
                // Nothing to draw here yet (a design's overland): no 3D view.
                wall_image_.unref();
                wall_view_.unref();
            }
            else
            {
                const auto image = presentation::rgba_image(*source);
                wall_image_ = image;
                if (wall_view_.is_null())
                {
                    wall_view_ = ImageTexture::create_from_image(image);
                }
                else
                {
                    wall_view_->set_image(image);
                }
            }
            rendered_pose_ = pose;
            rendered_overland_ = {session_->snapshot().overland_x, session_->snapshot().overland_y,
                                  session_->snapshot().overland_direction};
            rendered_picture_revision_ = session_->snapshot().picture_revision;
            rendered_solar_ = solar_state;
        }
        catch (const std::exception &error)
        {
            session_.reset();
            forget_monster_picture();
            error_ = String::utf8(error.what());
        }
    }
    const bool loaded = session_ != nullptr;
    const auto game = dax() ? dax()->game() : application_settings(*this).chosen_game();
    static const TourSnapshot none;
    const TourSnapshot &s = loaded ? session_->snapshot() : none;
    refresh_rest();
    const bool waiting = loaded && s.phase == TourPhase::awaiting_continue;
    const bool completed = loaded && s.phase == TourPhase::completed;
    // A script that opens the camp menu (the nomads' lodging) shows the camp
    // dialog once for that event.
    if (completed && s.inn_rest_offered && inn_offer_run_ != s.event_runs)
    {
        inn_offer_run_ = s.event_runs;
        show_inn_rest();
    }
    else if (completed && !s.inn_rest_offered && s.camp_offered && camp_offer_run_ != s.event_runs)
    {
        camp_offer_run_ = s.event_runs;
        camp();
    }
    if (completed && s.camp_menu_open && camp_menu_run_ != s.event_runs)
    {
        camp_menu_run_ = s.event_runs;
        show_camp_dialog();
    }
    const bool faulted = !loaded || s.phase == TourPhase::faulted;
    const bool treasure = loaded && s.phase == TourPhase::treasure;
    const bool combat_loot = treasure && dax() && dax()->collecting_combat_loot();
    const bool loot_available = treasure && dax_session().treasure_entry_count();
    const bool matching_loot = loot_available && dax_session().treasure_entry_count(loot_filter_);
    const bool in_shop = loaded && s.phase == TourPhase::shopping;
    const bool answer = loaded && s.phase == TourPhase::awaiting_input;
    const auto appraisal_close = dax() ? dax()->appraisal_close_choice() : std::nullopt;
    const auto service_exit = appraisal_close ? appraisal_close
                              : dax()         ? dax()->temple_leave_choice()
                                              : std::nullopt;
    required_node<Button>(*this, "%LeaveTemple")
        .set_text(i18n::text(appraisal_close ? N_("Close") : N_("Leave")));
    const bool multiple = waiting && s.choices.size() > 1;
    const bool reading = waiting || answer || fight_waits_on_picture_;
    const String district = place_name(application_settings(*this).chosen_game(), session_.get());
    // While a shopkeeper greets or serves the party, the shopkeeper's name
    // and the shop's type stand over the portrait.
    const auto *shop = dax() ? opengold::phlan_shop_serving(s, dax()->shops()) : nullptr;
    const auto shop_name =
        shop ? i18n::format(N_("{shop} ({shopkeeper})"),
                            {{"shop", i18n::text(shop->name.empty() ? shop->type : shop->name)},
                             {"shopkeeper", String::utf8(shop->shopkeeper.c_str())}})
        : s.phase == TourPhase::shopping ? i18n::text(N_("Shop"))
                                         : String();
    auto &location = required_node<Label>(*this, "%Location");
    location.set_text(shop_name);
    location.set_visible(false);
    const bool map_hidden = map_withheld();
    const bool show_pool_map = loaded && !map_hidden && campaign_ &&
                               game == opengold::GoldBoxGame::pool_of_radiance &&
                               session_->area_map();
    required_node<Control>(*this, "%MapKey")
        .set_visible(loaded && !map_hidden && session_->area_map());
    if (show_pool_map)
    {
        required_node<Label>(*this, "%MapGold")
            .set_text(
                i18n::format(N_("Party gold {balance}"),
                             {{"balance", shop_amount(*campaign_, campaign_->purse_gold())}}));
    }
    required_node<Control>(*this, "%MapFunds").set_visible(show_pool_map);
    auto &map_title = required_node<Label>(*this, "%MapTitle");
    map_title.set_text(map_hidden ? i18n::text(N_("No map here")) : String());
    map_title.set_visible(map_hidden);
    const auto place = shop_name.is_empty() ? district : shop_name;
    required_node<Label>(*this, "%Title").set_text(place);
    auto coordinates =
        i18n::format(N_("{place} {x}, {y} {direction}"),
                     {{"place", place},
                      {"x", s.pose.x},
                      {"y", s.pose.y},
                      {"direction", i18n::text(direction_name[index(s.pose.facing)])}});
    if (opengold::is_buck_rogers(game) && s.overland && !s.solar_map)
    {
        coordinates = i18n::format(
            N_("{place} {x}, {y} {direction}"),
            {{"place", place},
             {"x", s.overland_x},
             {"y", s.overland_y},
             {"direction", i18n::text(wilderness_direction_name[s.overland_direction % 8])}});
    }
    // Where the area keeps the party lost, only its facing shows, except in
    // Secret and the Buck Rogers games, which hide only the map.
    if (map_hidden && game != opengold::GoldBoxGame::secret_of_the_silver_blades &&
        !opengold::is_buck_rogers(game))
    {
        coordinates = i18n::format(
            N_("{place}, facing {direction}"),
            {{"place", place}, {"direction", i18n::text(direction_name[index(s.pose.facing)])}});
    }
    if (s.searching)
    {
        coordinates += String("   ") + i18n::text(N_("Searching"));
    }
    if (dax())
    {
        const auto time = dax()->adventure_time(settings::adventure_clock_format());
        if (!time.empty())
        {
            coordinates += String(". ") + String::utf8(time.c_str());
        }
    }
    required_node<Label>(*this, "%Coordinates").set_text(coordinates);
    const auto phases = dax() ? dax()->moon_phases() : std::nullopt;
    auto &moons = required_node<Label>(*this, "%Moons");
    moons.set_visible(phases.has_value());
    if (phases)
    {
        moons.set_text(String::utf8(presentation::krynn_moons_text(*phases).c_str()));
    }
    required_node<Label>(*this, "%Speaker")
        .set_text(faulted           ? i18n::text(N_("Unable to continue"))
                  : in_shop         ? i18n::text(N_("Shop / select an item"))
                  : s.tour_finished ? String()
                                    : i18n::text(N_("Rolf  /  Council guide")));
    if (treasure && campaign_ && campaign_->selected())
    {
        const auto &taker = campaign_->member(campaign_->selected());
        required_node<Label>(*this, "%LootSpeaker")
            .set_text(i18n::format(
                N_("Treasure / {name} takes: carrying {carried}/{capacity} lb"),
                {{"name", String::utf8(taker.character.sheet().name.c_str())},
                 {"carried", carried_weight_text(*campaign_, campaign_->selected())},
                 {"capacity",
                  display_units::weight(campaign_->carrying_capacity(campaign_->selected()))}}));
    }
    else if (in_shop && campaign_ && campaign_->selected())
    {
        const auto &buyer = campaign_->member(campaign_->selected());
        required_node<Label>(*this, "%Speaker")
            .set_text(i18n::format(
                N_("Shop / buying for {name}: party {funds}, carrying {carried}/{capacity} lb"),
                {{"name", String::utf8(buyer.character.sheet().name.c_str())},
                 {"funds", shop_amount(*campaign_, campaign_->shop_balance())},
                 {"carried", carried_weight_text(*campaign_, campaign_->selected())},
                 {"capacity",
                  display_units::weight(campaign_->carrying_capacity(campaign_->selected()))}}));
    }
    const auto resource =
        "por/area/" + std::to_string(s.area_id) + "/script/" + std::to_string(s.script_id);
    const bool following_rolf = game == opengold::GoldBoxGame::pool_of_radiance && !s.tour_finished;
    Array passage_styles;
    String passage =
        faulted ? (loaded ? i18n::text(s.diagnostic) : error_)
        : s.dialogue.empty() && s.host_dialogue.empty() && s.secret_door_searches.empty() &&
                !s.inn_rest_notice && s.loot_taken.empty() && s.door_checks.empty() &&
                s.payments.empty() && s.exploration_rolls.empty()
            ? (following_rolf ? i18n::text("Following Rolf...") : String())
            : event_dialogue(resource + "/dialogue", s,
                             campaign_ ? campaign_->coin_rates() : opengold::srd_coin_rates,
                             passage_styles);
    auto &continue_button = required_node<Button>(*this, "%Continue");
    continue_button.set_disabled(fight_waits_on_picture_ || approach_in_progress() ||
                                 (!waiting && !in_shop && !treasure && !answer) ||
                                 (treasure && (!matching_loot || loot_search_)) ||
                                 service_exit == std::size_t{0});
    continue_button.set_text(i18n::text(treasure                   ? N_("Take")
                                        : in_shop                  ? N_("Buy")
                                        : multiple || service_exit ? N_("Choose")
                                        : answer                   ? N_("Submit")
                                                                   : N_("Continue")));
    continue_button.set_meta("key_hint", s.phase == TourPhase::shopping ? "B" : "Enter");
    continue_button.set_visible(!completed && !(dax() && dax()->automatic_encounter_continue()));
    auto &progress = required_node<Label>(*this, "%Progress");
    progress.set_visible(!treasure);
    required_node<Control>(*this, "%LootItems")
        .set_tooltip_text(treasure ? i18n::text(N_("Tab or number keys: choose who takes"))
                                   : String());
    progress.set_text(
        faulted                      ? i18n::text("Stopped")
        : treasure && campaign_      ? i18n::text(N_("Tab or number keys: choose who takes"))
        : in_shop && campaign_       ? i18n::text(N_("Tab or number keys: choose the buyer"))
        : s.tour_finished || waiting ? String()
                                     : i18n::text("Following the guide"));
    progress.set_tooltip_text(in_shop ? progress.get_text() : String());
    auto &movement_note = required_node<Label>(*this, "%Movement");
    movement_note.set_text(note_seconds_ > 0 ? note_ : i18n::text(N_("Movement paused")));
    movement_note.set_visible(note_seconds_ > 0 || (!completed && !treasure));
    for (const char *name :
         {"%Left", "%Forward", "%Right", "%TurnAround", "%Camp", "%Cast", "%Search"})
    {
        required_node<Button>(*this, name).set_disabled(!completed);
    }
    required_node<Node>(*this, "Layout").call("set_overland_navigation", s.overland);
    required_node<Button>(*this, "%Look").set_disabled(!completed || (dax() && !dax()->can_look()));
    required_node<Button>(*this, "%Wait").set_disabled(!can_wait());
    for (const char *name : {"%Cast", "%Search", "%Look", "%Camp", "%Wait"})
    {
        required_node<Button>(*this, name).set_visible(!reading && !on_solar_map());
    }
    for (const char *name : {"%QuickLoad", "%QuickSave"})
    {
        required_node<Button>(*this, name)
            .set_visible(embedded_party_ && (completed || treasure) && !on_solar_map());
    }
    required_node<Button>(*this, "%QuestItems").set_visible(dax() && dax()->can_view_quest_items());
    // Pressed while Search mode is on, whether the button or S turned it on.
    required_node<Button>(*this, "%Search").set_pressed_no_signal(s.searching);
    required_node<Button>(*this, "%LeaveShop").set_visible(in_shop || treasure);
    auto &shop_record = required_node<Button>(*this, "%ShopRecord");
    shop_record.set_visible(in_shop && campaign_);
    shop_record.set_disabled(!campaign_ || !campaign_->selected());
    required_node<Control>(*this, "%LootItems").set_visible(treasure);
    required_node<Button>(*this, "%LootEligibleOnly").set_visible(combat_loot && loot_available);
    auto &take_all = required_node<Button>(*this, "%TakeAll");
    take_all.set_visible(treasure);
    take_all.set_disabled(!matching_loot || loot_search_);
    auto &loot_filter = required_node<OptionButton>(*this, "%LootFilter");
    loot_filter.set_visible(treasure);
    loot_filter.set_disabled(loot_search_.has_value());
    if (!treasure)
    {
        loot_filter_ = opengold::por::LootFilter::all;
    }
    const auto filter_index = static_cast<std::int32_t>(loot_filter_);
    if (loot_filter.get_selected() != filter_index)
    {
        loot_filter.select(filter_index);
    }
    loot_filter.set_tooltip_text(loot_filter.get_item_text(filter_index));
    required_node<Button>(*this, "%LootEligibleOnly").set_disabled(loot_search_.has_value());
    if (!combat_loot)
    {
        required_node<Button>(*this, "%LootEligibleOnly").set_pressed_no_signal(false);
    }
    required_node<Button>(*this, "%DetectMagic")
        .set_visible(treasure && campaign_ && campaign_->selected() &&
                     !dax_session().treasure_pile().empty() &&
                     detect_magic_action(*campaign_, campaign_->selected()));
    required_node<Button>(*this, "%DetectMagic").set_disabled(loot_search_.has_value());
    required_node<Button>(*this, "%LeaveShop")
        .set_text(i18n::text(!treasure                ? N_("Leave shop")
                             : treasure_leave_warned_ ? N_("Leave it behind")
                             : combat_loot            ? N_("Finish Looting")
                                                      : N_("Leave")));
    required_node<LineEdit>(*this, "%Answer").set_visible(answer);
    required_node<LineEdit>(*this, "%Answer")
        .set_max_length(s.taking_credits ? 10
                        : s.number_input ? 6
                                         : 40);
    auto *choices = &required_node<ItemList>(*this, "%Choices");
    choices->set_visible(in_shop || multiple || (service_exit && *service_exit > 0));
    fit_choice_columns();
    if (treasure &&
        (displayed_ticket_ != s.continue_ticket || displayed_loot_leader_ != campaign_->leader()))
    {
        show_loot_items(displayed_ticket_ == s.continue_ticket);
        displayed_loot_leader_ = campaign_->leader();
        if (displayed_ticket_ != s.continue_ticket)
        {
            if (matching_loot)
            {
                required_node<Control>(*this, "%LootItems").grab_focus();
            }
            else if (loot_available)
            {
                loot_filter.grab_focus();
            }
            else
            {
                required_node<Button>(*this, "%LeaveShop").grab_focus();
            }
        }
    }
    // A shop's filter shows in a shop, and lists everything again in the next.
    // The campaign's native shop can appraise gems and jewelry.
    required_node<Button>(*this, "%Appraise").set_visible(in_shop && dax() && dax()->appraises());
    required_node<Control>(*this, "%FilterLabel").set_visible(in_shop);
    required_node<Control>(*this, "%ShopFilter").set_visible(in_shop);
    if (!in_shop && shop_filter_ != all_items_filter)
    {
        shop_filter_ = all_items_filter;
        required_node<OptionButton>(*this, "%ShopFilter")
            .select(static_cast<std::int32_t>(all_items_filter));
    }
    if (displayed_ticket_ != s.continue_ticket)
    {
        choices->clear();
        Array inventory_rows;
        if (in_shop)
        {
            // ItemList fills each row left to right, so give it the sorted stock directly.
            shop_rows_.clear();
            const auto &stock = dax_session().shop_stock();
            std::vector<String> names;
            for (std::size_t n = 0; n < stock.size(); ++n)
            {
                names.push_back(i18n::text(stock[n].label()));
                if (passes_shop_filter(stock[n]))
                {
                    shop_rows_.push_back(n);
                }
            }
            std::ranges::stable_sort(shop_rows_,
                                     [&](std::size_t a, std::size_t b)
                                     {
                                         return names[a].naturalnocasecmp_to(names[b]) < 0;
                                     });
            for (const auto n : shop_rows_)
            {
                choices->add_item(i18n::format(
                    N_("{item} / {price}"),
                    {{"item", names[n]},
                     {"price", shop_amount(*campaign_, dax_session().shop_price(n))}}));
            }
        }
        else if (const auto owner = dax() ? dax()->listed_buck_rogers_gear_owner() : 0;
                 owner && campaign_)
        {
            if (const auto record =
                    opengold::original::buck_rogers_record_of(campaign_->game_record(owner)))
            {
                const auto files = game_rules_files(application_settings(*this));
                const auto &stock = buck_rogers_stock(files);
                for (std::size_t index = 0; index < record->items.size(); ++index)
                {
                    const auto &item = record->items[index];
                    const auto name =
                        i18n::text(opengold::buck_rogers_item_name(item, stock.item_words));
                    auto row =
                        inventory_display_row(static_cast<std::int64_t>(index + 1), name, item);
                    row["choice"] = static_cast<std::int64_t>(index);
                    inventory_rows.push_back(row);
                }
                const auto exit = i18n::text(N_("Exit"));
                Dictionary action;
                action["choice"] = static_cast<std::int64_t>(record->items.size());
                action["name"] = exit;
                action["value"] = "";
                action["status"] = "";
                action["weight"] = "";
                inventory_rows.push_back(action);
            }
        }
        else if (!s.host_choices.empty())
        {
            for (std::size_t row = 0; row < s.host_choices.size(); ++row)
            {
                if (service_exit != row)
                {
                    choices->add_item(i18n::render(s.host_choices[row]));
                }
            }
        }
        else
        {
            for (const auto &c : s.choices)
            {
                choices->add_item(s.choosing_member ? String::utf8(c.c_str())
                                                    : choice_label(resource, c));
            }
        }
        if (inventory_rows.is_empty())
        {
            choices->call("present", Array());
        }
        else
        {
            choices->call("reset_inventory_sort");
            choices->call("show_inventory_rows", inventory_rows);
        }
        if (choices->get_item_count())
        {
            choices->select(0);
        }
        if (in_shop || multiple)
        {
            choices->grab_focus();
        }
        if (answer)
        {
            required_node<LineEdit>(*this, "%Answer").clear();
            required_node<LineEdit>(*this, "%Answer").grab_focus();
        }
        displayed_ticket_ = s.continue_ticket;
    }
    // What the chosen member could not use fully is drawn in dark red; in a
    // shop, else what the purse cannot pay for in yellow, else armor or a
    // shield that would not raise the member's Armor Class in gray. All are
    // drawn again whenever another member is chosen.
    if (in_shop && campaign_ && campaign_->selected())
    {
        const auto chosen = campaign_->selected();
        const auto name = member_name(chosen);
        const auto &stock = dax_session().shop_stock();
        const auto purse = campaign_->shop_balance();
        for (int row = 0; row < choices->get_item_count() && row < static_cast<int>(stock.size());
             ++row)
        {
            const auto index = shop_rows_.at(static_cast<std::size_t>(row));
            const auto &item = stock[index];
            Color color;
            String guidance;
            const bool usable = campaign_->can_use(chosen, item);
            if (!usable)
            {
                color = get_theme_color("shop_item_unusable", "OpenGoldPalette");
                guidance = i18n::format(N_("This item is not usable by {name}."), {{"name", name}});
            }
            else if (dax_session().shop_price(index) > purse)
            {
                color = get_theme_color("shop_item_unaffordable", "OpenGoldPalette");
                guidance = i18n::text(N_("The party cannot afford this item."));
            }
            else if (campaign_->adds_no_armor_class(chosen, item))
            {
                color = get_theme_color("shop_item_no_gain", "OpenGoldPalette");
                guidance =
                    i18n::format(N_("No Armor Class improvement for {name}."), {{"name", name}});
            }
            choices->set_item_custom_fg_color(row, color);
            auto hover =
                shop_item_hover(campaign_->preview(chosen, item), i18n::text(item.label()), name,
                                shop_amount(*campaign_, dax_session().shop_price(index)));
            if (!guidance.is_empty())
            {
                hover += "\n" + guidance;
            }
            choices->set_item_tooltip(row, hover);
            choices->set_item_metadata(row, usable ? Variant{} : Variant{guidance});
        }
    }
    auto &dialogue_box = required_node<Node>(*this, "%DialogueBounds");
    dialogue_box.call("show_mode",
                      in_shop                                ? "shopping"
                      : treasure                             ? "treasure"
                      : service_exit                         ? "temple"
                      : multiple && !fight_waits_on_picture_ ? "multiple"
                      : answer                               ? "answer"
                                                             : "normal",
                      in_shop,
                      treasure && !combat_loot ? rest_notice(resource + "/dialogue", s.dialogue)
                                               : String());
    if (treasure)
    {
        passage_styles.clear();
        // Show the current warning or pickup, with any auto-equip results.
        // Otherwise show what coins were collected.
        const auto equipped = gear_change_notices(s).replace("\n", " ");
        String line =
            treasure_leave_warned_
                ? i18n::text(N_("There is still treasure here. Leave it behind, or take more?"))
                : treasure_notice_ +
                      (treasure_notice_.is_empty() ? equipped.trim_prefix(" ") : equipped);
        for (const auto &loot : s.loot_taken)
        {
            if (line.is_empty())
            {
                line = loot_notice(loot,
                                   campaign_ ? campaign_->coin_rates() : opengold::srd_coin_rates);
            }
        }
        passage = line.is_empty() ? i18n::text(N_("Choose what to take.")) : line;
    }
    else if (in_shop)
    {
        passage_styles.clear();
        if (s.shop_purchase && campaign_)
        {
            const auto &receipt = *s.shop_purchase;
            passage = i18n::format(N_("Bought {item} x{quantity} for {buyer} ({price} total)."),
                                   {{"item", i18n::text(receipt.item)},
                                    {"quantity", receipt.quantity},
                                    {"buyer", String::utf8(receipt.buyer.c_str())},
                                    {"price", shop_amount(*campaign_, receipt.price)}});
        }
        else
        {
            passage = i18n::text(s.diagnostic);
        }
        passage += gear_change_notices(s);
    }
    if (answer && !s.diagnostic.empty())
    {
        passage += "\n" + String::utf8(s.diagnostic.c_str());
    }
    if (waiting && !s.diagnostic.empty())
    {
        const auto diagnostic = i18n::text(s.diagnostic) + "\n";
        passage = diagnostic +
                  event_dialogue(resource + "/dialogue", s,
                                 campaign_ ? campaign_->coin_rates() : opengold::srd_coin_rates,
                                 passage_styles);
        for (int at = 0; at < passage_styles.size(); ++at)
        {
            auto span = static_cast<Vector3i>(passage_styles[at]);
            span.x += static_cast<int>(diagnostic.length());
            passage_styles[at] = span;
        }
    }
    if (const auto *campaign = dax())
    {
        const auto &p = campaign->party();
        required_node<Label>(*this, "%Party")
            .set_text(
                i18n::format("Fighter / Level 1 / HP {current}/{maximum}\n{gold} gp / {items}",
                             {{"current", p.hit_points},
                              {"maximum", p.max_hit_points},
                              {"gold", gold_value(p.wealth)},
                              {"items", i18n::plural("{count} item", "{count} items",
                                                     static_cast<int>(p.inventory.size()))}}));
    }
    if (loaded && campaign_ && campaign_->selected())
    {
        const auto id = campaign_->selected();
        const auto &member = campaign_->member(id);
        const bool buck_rogers = opengold::is_buck_rogers(game);
        const auto crew =
            buck_rogers ? opengold::original::buck_rogers_record_of(campaign_->game_record(id))
                        : std::nullopt;
        const auto item_count =
            crew ? crew->items.size() : member.character.inventory().items().size();
        const auto identity =
            i18n::format(N_("{name} / HP {current}/{maximum} / {items}"),
                         {{"name", String::utf8(member.character.sheet().name.c_str())},
                          {"current", member.vitals.hit_points},
                          {"maximum", campaign_->hit_point_maximum(id)},
                          {"items", i18n::plural("{count} item", "{count} items",
                                                 static_cast<int>(item_count))}});
        auto funds = String{};
        if (crew && dax())
        {
            funds = i18n::format(
                N_("Personal credits {credits} / Pooled credits {pool}"),
                {{"credits", static_cast<std::int64_t>(crew->creature.credits)},
                 {"pool", static_cast<std::int64_t>(dax()->pooled_buck_rogers_credits())}});
        }
        else if (!buck_rogers)
        {
            funds = i18n::format(N_("party {funds}"),
                                 {{"funds", shop_amount(*campaign_, campaign_->shop_balance())}});
        }
        required_node<Label>(*this, "%Party")
            .set_text(funds.is_empty() ? identity : identity + String("\n") + funds);
    }
    // During a close-up the message remains the one that led to the fight.
    // The flight view supplies its own status text only when not interrupted.
    if ((!fight_waits_on_picture_ || !s.dialogue.empty()) &&
        (!on_solar_map() || reading || !s.dialogue.empty()))
    {
        const auto receipt = in_shop && s.shop_purchase ? s.shop_purchase->revision : 0;
        dialogue_box.call("show_passage", passage, receipt && receipt != shown_shop_purchase_,
                          passage_styles);
        shown_shop_purchase_ = receipt;
    }
    show_solar_map(s, reading);
    auto &speaker = required_node<Label>(*this, "%Speaker");
    speaker.set_visible(!speaker.get_text().is_empty());
    dialogue_box.call("read_passage", reading);
    show_party_rows();
    emit_signal("exploration_refreshed");
    required_node<Control>(*this, "TourVisuals").queue_redraw();
    // Marked shown only once everything above succeeded, so a failed refresh
    // is tried again on the next frame (Effective C++ Item 29).
    shown_revision_ = s.revision;
}

// Each member's card (party_card.h), the same while exploring and in a shop.
// The selected member, who receives services, is highlighted, and the list
// scrolls to them when the selection changes.
void RolfTourView::show_party_rows()
{
    const auto selected = campaign_ ? campaign_->state().selected_slot.index : 0U;
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        auto *button = &required_node<Button>(*this, String("%PartyList/Rows/Member") +
                                                         String::num_uint64(slot));
        const auto id = campaign_ ? campaign_->state().slots[slot] : 0;
        button->set_visible(id != 0);
        if (!id)
        {
            continue;
        }
        if (!portraits_)
        {
            portraits_ = PortraitCatalog::load(application_settings(*this));
        }
        const auto &m = campaign_->member(id);
        const bool may_act = embedded_party_ && session_ && session_->can_leave();
        button->call("set_reorder_slot", may_act && !campaign_->in_combat() && m.npc_source.empty()
                                             ? static_cast<int>(slot)
                                             : -1);
        auto *arrow = &required_node<Button>(*button, "Advance");
        arrow->set_visible(may_act && campaign_->can_advance(id));
        arrow->set_tooltip_text(i18n::format(
            "Level up {name}", {{"name", String::utf8(m.character.sheet().name.c_str())}}));
        auto card = presentation::party_card(
            *campaign_, id,
            portraits_->texture(m.character.appearance(), m.character.creation_data()));
        card["selected"] = slot == selected;
        card["leader"] = id == campaign_->leader();
        card["hostile"] = session_ && session_->turns_on_party(id);
        const auto phase = session_ ? session_->snapshot().phase : TourPhase::completed;
        card["record_click"] = phase != TourPhase::shopping && phase != TourPhase::treasure &&
                               !required_node<Control>(*this, "CastPanel").is_visible();
        card["inventory_click"] = slot == selected || (session_ && session_->can_select_member());
        button->call("show_member", card);
        if (slot == selected && shown_selected_slot_ != slot)
        {
            shown_selected_slot_ = slot;
            required_node<Node>(*this, "Layout").call("show_party_member", button);
        }
    }
    required_node<Node>(*this, "Layout").call("fit_party_columns");
}

void RolfTourView::forget_portraits()
{
    portraits_.reset();
    npc_portraits_.clear();
}

#ifndef PRODUCTION_BUILD
void RolfTourView::preview_secret_doors(bool enabled)
{
    preview_secret_doors_ = enabled;
    required_node<Control>(*this, "TourVisuals").queue_redraw();
}

bool RolfTourView::can_reveal_map() const
{
    const auto *campaign = dax();
    return campaign && !on_solar_map() && !map_withheld() && campaign->map().valid_geometry();
}

void RolfTourView::reveal_map()
{
    auto &campaign = dax_session();
    const auto &map = campaign.map();
    MapKnowledge known;
    const auto present = [](auto value)
    {
        return value != 0;
    };
    for (std::size_t square = 0; square < map.cells.size(); ++square)
    {
        const auto &cell = map.cells[square];
        // Original maps pad the layout with empty records. Keep the black
        // background there, even when the authored walls and rooms are shown.
        if (cell.event_raw || std::ranges::any_of(cell.walls, present) ||
            std::ranges::any_of(cell.doors, present))
        {
            known.set(square);
        }
    }
    campaign.remember_seen(known);
    refresh();
}
#endif

// A complete NPC or shopkeeper portrait from the new art's portraits/ folder;
// null without the new art, or, logged once, when the file cannot be loaded:
// the view then shows the original's picture.
Ref<Texture2D> RolfTourView::npc_portrait(std::string_view file)
{
    for (const auto &folder :
         settings::art_directories(application_settings(*this).chosen_game(), "portraits"))
    {
        const auto path = folder.path_join(String::utf8(std::string(file).c_str()));
        if (!FileAccess::file_exists(path))
        {
            continue;
        }
        const std::string key = path.utf8().get_data();
        auto found = npc_portraits_.find(key);
        if (found == npc_portraits_.end())
        {
            const auto image = Image::load_from_file(path);
            if (image.is_null())
            {
                log_unloadable_art("Cannot load portrait " + key);
            }
            found = npc_portraits_
                        .emplace(key, image.is_null()
                                          ? Ref<Texture2D>()
                                          : Ref<Texture2D>(ImageTexture::create_from_image(image)))
                        .first;
        }
        if (found->second.is_valid())
        {
            return found->second;
        }
    }
    return {};
}

// The original refuses the area map (and most games the coordinates) while
// the area's script keeps the party lost, unless the Options screen's Always
// show the position is on.
bool RolfTourView::map_withheld() const
{
    const auto *tour = dax();
    return tour && tour->position_hidden() && !always_show_position_;
}

// What the minimap tells of a place under the pointer: its name and kind, then
// a line for its shopkeeper, the classes it trains or where one can go from it.
static String landmark_tooltip(const opengold::Landmark &place, const char *category,
                               bool original_rules)
{
    const auto kind = place.shop_type.empty() ? i18n::text(category) : i18n::text(place.shop_type);
    auto tooltip = i18n::format(N_("{name} ({category})"),
                                {{"name", i18n::text(place.name)}, {"category", kind}});
    if (!place.proprietor.empty())
    {
        tooltip += "\n" + String::utf8(place.proprietor.c_str());
    }
    if (!place.classes_trained.empty())
    {
        PackedStringArray classes;
        for (const auto &klass : place.classes_trained)
        {
            classes.push_back(
                original_rules ? i18n::class_label(klass, opengold::GoldBoxGame::pool_of_radiance)
                               : i18n::class_label(klass));
        }
        tooltip +=
            "\n" + i18n::format(N_("Trains: {classes}"), {{"classes", String(", ").join(classes)}});
    }
    if (!place.destinations.empty())
    {
        PackedStringArray destinations;
        for (const auto &destination : place.destinations)
        {
            destinations.push_back(i18n::text(destination));
        }
        tooltip += "\n" + i18n::format(destinations.size() == 1 ? N_("Destination: {places}")
                                                                : N_("Destinations: {places}"),
                                       {{"places", String(", ").join(destinations)}});
    }
    return tooltip;
}

// Each visible tile publishes its own edges. Classify both faces of a
// passage so the adjacent tile cannot paint a door across the opening.
static bool minimap_passage(const opengold::por::GeoMap &map, unsigned x, unsigned y,
                            opengold::por::MapDirection side, std::span<const unsigned> appearances)
{
    if (appearances.empty())
    {
        return false;
    }
    const auto open = [&](unsigned appearance)
    {
        return std::ranges::find(appearances, appearance) != appearances.end();
    };
    if (open(map.at(x, y).walls[index(side)]))
    {
        return true;
    }
    const auto next_x = static_cast<int>(x) + step_x(side);
    const auto next_y = static_cast<int>(y) + step_y(side);
    if (!map.wrap_view && (next_x < 0 || next_y < 0 || next_x >= static_cast<int>(map.width) ||
                           next_y >= static_cast<int>(map.height)))
    {
        return false;
    }
    const auto &opposite = map.at(map.wrapped_x(next_x), map.wrapped_y(next_y));
    return open(opposite.walls[index(reversed(side))]);
}

Dictionary RolfTourView::tour_visuals()
{
    Dictionary data;
    if (!session_ || wall_view_.is_null() || (dax() && session_->snapshot().visited.none()))
    {
        return data;
    }
    const auto &state = session_->snapshot();
    const bool approach = approach_in_progress();
    data["fight_waits"] = fight_waits_on_picture_ && !approach;
    data["wall"] = wall_view_;
    // The image itself: a headless check cannot read a texture's pixels back.
    data["wall_image"] = wall_image_;
    // A design has no portraits or sprites (docs/PROJECT-REFERENCE.md).
    auto *campaign = dax();
    const auto *design = played_design();
    data["tavern_interior"] =
        (campaign && !state.overland &&
         campaign->game() == opengold::GoldBoxGame::pool_of_radiance &&
         opengold::in_new_phlan_tavern(state.area_id, state.pose.x, state.pose.y)) ||
        (design && design->in_tavern());
    if (campaign && fight_waits_on_picture_ && !approach && !monster_frames_.empty())
    {
        data["picture"] = monster_frames_[current_monster_frame()];
    }
    else if (campaign)
    {
        const auto portrait_file =
            opengold::speaking_npc_portrait(state, campaign->shops(), campaign->temples());
        const auto portrait =
            portrait_file.empty() ? Ref<Texture2D>() : npc_portrait(portrait_file);
        if (!approach && portrait.is_valid())
        {
            data["picture"] = portrait;
        }
        else if (!approach && !monster_frames_.empty())
        {
            data["picture"] = monster_frames_[current_monster_frame()];
        }
        else if (const int frame = shown_sprite_frame(); frame >= 0 && sprites_[frame].is_valid())
        {
            // Each distance frame carries its own place in the 3D view, its
            // feet lower the nearer it is (portrait.pas, Show3DSprite).
            // Dark Queen's sprite 39 names a column past the view's edge for
            // its farthest frame: such a frame stands in the middle.
            constexpr int view_width = 88;
            const auto &source = campaign->sprites()[frame];
            const bool in_view =
                source.x_offset >= 0 && source.x_offset + source.width <= view_width;
            const int left = in_view ? source.x_offset : (view_width - source.width) / 2;
            data["sprite"] = sprites_[frame];
            data["sprite_frame"] = frame;
            data["sprite_rect"] =
                Rect2(static_cast<real_t>(left), source.y_offset, source.width, source.height);
        }
    }
    if (on_solar_map())
    {
        solar_visuals(data);
        return data;
    }
    const auto display_map = campaign ? campaign->map_with_secret_door_art() : std::nullopt;
    const auto *map = display_map ? &*display_map : session_->area_map();
    if (!map || map_withheld())
    {
        return data;
    }
    const auto passages = campaign ? std::span<const unsigned>(campaign->wall_art().passages)
                                   : std::span<const unsigned>{};
    const auto rubble = campaign ? std::span<const unsigned>(campaign->wall_art().rubble)
                                 : std::span<const unsigned>{};
    Array cells;
    cells.resize(map->cells.size());
    int known_edges = 0;
    for (unsigned y = 0; y < map->height; ++y)
    {
        for (unsigned x = 0; x < map->width; ++x)
        {
            const unsigned index = y * map->width + x;
            if (!no_fog_ && !state.seen.test(index))
            {
                cells[index] = -1;
                continue;
            }
            const auto &cell = map->at(x, y);
            int flags = state.visited.test(index) ? 1 : 0;
            for (unsigned side = 0; side < 4; ++side)
            {
                if (minimap_passage(*map, x, y, opengold::por::MapDirection{side}, passages))
                {
                    flags |= 1 << (9 + side);
                    continue;
                }
                if (cell.walls[side])
                {
                    flags |= 1 << (1 + side);
                }
                if (cell.doors[side] == 1 &&
                    minimap_passage(*map, x, y, opengold::por::MapDirection{side}, rubble))
                {
                    flags |= 1 << (13 + side);
                }
                else if (cell.doors[side])
                {
                    flags |= 1 << (5 + side);
                }
            }
            cells[index] = flags;
            if (state.seen.test(index))
            {
                known_edges |= flags;
            }
        }
    }
    if (campaign_ && campaign && campaign->game() == opengold::GoldBoxGame::pool_of_radiance)
    {
        Dictionary places;
        const auto landmarks = opengold::minimap_landmarks(
            state.area_id, *map, state.visited, state.seen, campaign->shops(), campaign->temples(),
            {.classes_trained =
                 [this](opengold::TrainingHall hall)
             {
                 return campaign_->classes_trained(hall);
             },
             .sokal_keep_free =
                 campaign->script_variable(opengold::por::ecl_sokal_keep_commission) >= 254});
        static constexpr std::array categories{N_("Shops"),  N_("Temples"),        N_("Civic"),
                                               N_("Inns"),   N_("Taverns"),        N_("Training"),
                                               N_("Travel"), N_("Fortune-teller"), N_("Ohlo")};
        for (std::size_t tile = 0; tile < landmarks.size(); ++tile)
        {
            if (const auto &place = landmarks[tile])
            {
                const auto category = static_cast<int>(place->category);
                Dictionary mark;
                mark["category"] = category;
                mark["entrance"] = place->entrance;
                mark["show_symbol"] = place->show_symbol;
                mark["tooltip"] =
                    landmark_tooltip(*place, categories[category],
                                     campaign_->rule_module().plays_original_records());
                places[static_cast<int>(tile)] = mark;
            }
        }
        data["landmarks"] = places;
    }
    data["cells"] = cells;
#ifndef PRODUCTION_BUILD
    if (campaign && preview_secret_doors_)
    {
        Array markers;
        markers.resize(map->cells.size());
        markers.fill(0);
        const auto mark = [&](int x, int y, opengold::por::MapDirection facing)
        {
            if (x >= 0 && y >= 0 && x < static_cast<int>(map->width) &&
                y < static_cast<int>(map->height))
            {
                const auto cell = static_cast<unsigned>(y) * map->width + static_cast<unsigned>(x);
                markers[cell] = static_cast<int>(markers[cell]) | (1 << (5 + index(facing)));
            }
        };
        for (const auto &edge : campaign->secret_door_edges())
        {
            const auto x = static_cast<int>(edge.x);
            const auto y = static_cast<int>(edge.y);
            mark(x, y, edge.facing);
            mark(x + step_x(edge.facing), y + step_y(edge.facing), reversed(edge.facing));
        }
        data["secret_door_preview"] = markers;
    }
#endif
    data["known_edges"] = known_edges;
    data["columns"] = map->width;
    data["rows"] = map->height;
    const auto origin = session_->map_origin();
    data["pose"] = Vector2i(static_cast<int>(state.pose.x - origin.x),
                            static_cast<int>(state.pose.y - origin.y));
    data["facing"] = static_cast<int>(index(state.pose.facing));
    return data;
}

void RolfTourView::capture_frame(const String &name)
{
    if (!capture_)
    {
        return;
    }
    const auto directory = ProjectSettings::get_singleton()->globalize_path("user://checks");
    std::filesystem::create_directories(presentation::path_from_godot(directory));
    const auto path = directory.path_join(name + String(".png"));
    const auto image = get_viewport()->get_texture()->get_image();
    if (checking_ && !town_check_ && session_ && image.is_valid())
    {
        // The tour check waits a frame at each dialogue pause before capture.
        // Check actual framebuffer pixels, including hidden cells, rather than
        // merely checking the flag that the draw code was supposed to honor.
        const auto &state = session_->snapshot();
        // Named paths, not temporaries: GCC 16 takes the node reference for one
        // into the temporary NodePath.
        const NodePath map_path{"%MapBounds"};
        const auto &map = required_node<Control>(*this, map_path);
        const auto *area = session_->area_map();
        const unsigned columns = area ? area->width : opengold::por::GeoMap::default_width,
                       rows = area ? area->height : opengold::por::GeoMap::default_height;
        const double cell = std::min(map.get_size().x / columns, map.get_size().y / rows);
        for (unsigned y = 0; y < rows; ++y)
        {
            for (unsigned x = 0; x < columns; ++x)
            {
                if (x == state.pose.x && y == state.pose.y)
                {
                    continue; // Party arrow covers its cell.
                }
                const auto center = map.get_global_transform_with_canvas().xform(
                    Vector2(static_cast<godot::real_t>((x + .5) * cell),
                            static_cast<godot::real_t>((y + .5) * cell)));
                const auto expected =
                    get_theme_color(!no_fog_ && !state.seen.test(y * columns + x) ? "map_black"
                                    : state.visited.test(y * columns + x)         ? "map_visited"
                                                                                  : "map_seen",
                                    "OpenGoldPalette");
                if (!image
                         ->get_pixel(static_cast<int32_t>(center.x), static_cast<int32_t>(center.y))
                         .is_equal_approx(expected))
                {
                    throw std::runtime_error("Overhead fog pixel mismatch at " + std::to_string(x) +
                                             "," + std::to_string(y));
                }
            }
        }
    }
    if (image.is_null() || image->save_png(path) != OK)
    {
        throw std::runtime_error("Failed to capture tour scene");
    }
    UtilityFunctions::print("Screenshot: ", path);
}
