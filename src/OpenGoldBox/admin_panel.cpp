#include "character_creation_view.h"
#include "game_resources.h"
#include "godot_nodes.h"
#include "game_lifecycle.h"
#include "guarded_handlers.h"
#include "godot_text.h"
#include "localization.h"
#include "opengold/original_content.h"
#include "opengold/original_spells.h"
#include "opengold/srd5.h"
#include "rolf_tour_view.h"
#include "shop_filter.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/margin_container.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <array>
#include <charconv>
#include <stdexcept>

using namespace godot;
using namespace opengold;
using presentation::required_node;

unsigned CampaignParty::enable_all_test_spells(MemberId id)
{
    auto &target = edit(id);
    const auto &sheet = target.character.sheet();
    return sheet.original ? original::enable_all_test_spells(sheet, target.vitals)
                          : srd5::enable_all_test_spells(*rules_, sheet, target.vitals);
}

namespace
{
template <typename T> T &child(Node &parent, const char *name)
{
    auto *control = memnew(T);
    control->set_name(name);
    parent.add_child(control);
    return *control;
}

VBoxContainer &dialog_body(Window &dialog)
{
    auto &margin = child<MarginContainer>(dialog, "Body");
    margin.set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
    for (const auto *edge : {"margin_left", "margin_top", "margin_right", "margin_bottom"})
    {
        margin.add_theme_constant_override(edge, 20);
    }
    auto &rows = child<VBoxContainer>(margin, "Rows");
    rows.add_theme_constant_override("separation", 12);
    return rows;
}

Window &test_window(Node &host, const char *name, const char *title)
{
    auto *window = memnew(Window);
    window->set_name(name);
    window->set_title(i18n::text(title));
    window->set_visible(false);
    window->set_transient(true);
    window->set_exclusive(true);
    window->set_flag(Window::FLAG_RESIZE_DISABLED, true);
    host.add_child(window);
    window->connect("close_requested", Callable(window, "hide"));
    return *window;
}

Button &button(Node &parent, const char *name, const char *title)
{
    auto &control = child<Button>(parent, name);
    control.set_text(i18n::text(title));
    return control;
}

void label(Node &parent, const char *name, const char *title)
{
    child<Label>(parent, name).set_text(i18n::text(title));
}

void fill_recipients(OptionButton &list, const CampaignParty &party)
{
    const auto before = list.get_selected() >= 0
                            ? static_cast<std::int64_t>(list.get_selected_metadata())
                            : static_cast<std::int64_t>(party.selected());
    list.clear();
    int selected = 0;
    for (auto id : party.state().slots)
    {
        if (!id)
        {
            continue;
        }
        list.add_item(presentation::gs(party.member(id).character.sheet().name));
        const auto row = list.get_item_count() - 1;
        list.set_item_metadata(row, static_cast<std::int64_t>(id));
        if (static_cast<std::int64_t>(id) == before)
        {
            selected = row;
        }
    }
    list.select(selected);
}

MemberId recipient(const OptionButton &list)
{
    return static_cast<MemberId>(static_cast<std::int64_t>(list.get_selected_metadata()));
}

void notice(Window &window, const String &message)
{
    required_node<Label>(window, "Body/Rows/Status").set_text(message);
}
} // namespace

void CharacterCreationView::admin_window_input(const Ref<InputEvent> &event, Window *window)
{
    if (event.is_valid() && event->is_action_pressed("ui_cancel"))
    {
        window->set_input_as_handled();
        window->hide();
    }
}

void CharacterCreationView::admin_item_selected(std::int64_t)
{
    required_node<Button>(*this, "AdminPanel/AdminShop/Body/Rows/Actions/Give").set_disabled(false);
}

bool CharacterCreationView::admin_shortcut(const InputEventKey &key)
{
    const auto state = play_state();
    if (!campaign_ || !state.exploring || state.fighting || !campaign_->selected() ||
        key.is_ctrl_pressed() || key.is_meta_pressed() || key.is_alt_pressed())
    {
        admin_key_index_ = 0;
        return false;
    }
    if (key.get_unicode() == '~' || key.get_keycode() == KEY_ASCIITILDE)
    {
        admin_key_index_ = 1;
        return true;
    }
    static constexpr std::array steps{KEY_3, KEY_X, KEY_Q};
    if (!admin_key_index_)
    {
        return false;
    }
    if (key.get_keycode() == KEY_SHIFT)
    {
        return false;
    }
    if (key.get_keycode() != steps[admin_key_index_ - 1])
    {
        admin_key_index_ = 0;
        return false;
    }
    if (++admin_key_index_ > steps.size())
    {
        admin_key_index_ = 0;
        open_admin_panel();
    }
    return true;
}

void CharacterCreationView::open_admin_panel()
{
    if (!has_node("AdminPanel"))
    {
        auto &window = test_window(*this, "AdminPanel", N_("Admin Panel"));
        window.connect(
            "window_input",
            presentation::guarded(this, &CharacterCreationView::admin_window_input).bind(&window));
        auto &rows = dialog_body(window);
        auto &coins = child<HBoxContainer>(rows, "Gold");
        label(coins, "Label", N_("Party gold"));
        auto &amount = child<LineEdit>(coins, "Amount");
        amount.set_h_size_flags(Control::SIZE_EXPAND_FILL);
        amount.set_placeholder(i18n::text(N_("Gold pieces")));
        button(coins, "AddGold", N_("Add Gold"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_add_gold));
        auto &caster = child<HBoxContainer>(rows, "Spells");
        label(caster, "Label", N_("Character"));
        child<OptionButton>(caster, "Character").set_h_size_flags(Control::SIZE_EXPAND_FILL);
        button(caster, "EnableSpells", N_("Enable All Spells"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_enable_spells));
        child<Label>(rows, "Status").set("autowrap_mode", 3);
        auto &footer = child<HBoxContainer>(rows, "Actions");
        button(footer, "Shop", N_("Admin Shop"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::open_admin_shop));
        button(footer, "Close", N_("Close")).connect("pressed", Callable(&window, "hide"));
    }
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &amount = required_node<LineEdit>(window, "Body/Rows/Gold/Amount");
    fill_recipients(required_node<OptionButton>(window, "Body/Rows/Spells/Character"), *campaign_);
    notice(window,
           i18n::format(N_("Party balance: {gold} GP"), {{"gold", campaign_->purse_gold()}}));
    window.popup_centered(Vector2i(620, 210));
    amount.grab_focus();
}

void CharacterCreationView::admin_refresh_party()
{
    refresh_party();
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->refresh();
    }
}

void CharacterCreationView::admin_add_gold()
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &amount = required_node<LineEdit>(window, "Body/Rows/Gold/Amount");
    const std::string value = amount.get_text().strip_edges().utf8().get_data();
    std::uint32_t gold{};
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), gold);
    if (!gold || parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size())
    {
        notice(window, i18n::text(N_("Enter a positive whole number of gold pieces.")));
        return;
    }
    try
    {
        campaign_->add_coins(Coin::gold, gold);
        amount.clear();
        admin_refresh_party();
        notice(window,
               i18n::format(N_("Party balance: {gold} GP"), {{"gold", campaign_->purse_gold()}}));
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}

void CharacterCreationView::admin_enable_spells()
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    const NodePath list_path{"Body/Rows/Spells/Character"};
    const auto &list = required_node<OptionButton>(window, list_path);
    const auto id = recipient(list);
    try
    {
        const auto count = campaign_->enable_all_test_spells(id);
        const auto name = list.get_item_text(list.get_selected());
        notice(window, count
                           ? i18n::format(N_("{name} has {count} spells ready to cast."),
                                          {{"name", name}, {"count", count}})
                           : i18n::format(N_("{name} has no class spell list."), {{"name", name}}));
        admin_refresh_party();
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}

void CharacterCreationView::open_admin_shop()
{
    auto &panel = required_node<Window>(*this, "AdminPanel");
    try
    {
        const auto files = game_rules_files(application_settings(*this));
        admin_catalog_ = test_item_catalog(files.original_game, files.game, files.design);
    }
    catch (const std::exception &failure)
    {
        notice(panel, i18n::text(failure.what()));
        return;
    }
    if (!panel.has_node("AdminShop"))
    {
        auto &window = test_window(panel, "AdminShop", N_("Admin Shop"));
        window.connect(
            "window_input",
            presentation::guarded(this, &CharacterCreationView::admin_window_input).bind(&window));
        auto &rows = dialog_body(window);
        auto &filters = child<HBoxContainer>(rows, "Filters");
        label(filters, "CharacterLabel", N_("Character"));
        auto &characters = child<OptionButton>(filters, "Character");
        characters.set_h_size_flags(Control::SIZE_EXPAND_FILL);
        label(filters, "CategoryLabel", N_("Category"));
        auto &category = child<OptionButton>(filters, "Category");
        for (const auto *entry : presentation::shop_filters)
        {
            category.add_item(i18n::text(entry));
        }
        auto &search = child<HBoxContainer>(rows, "Search");
        label(search, "Label", N_("Name"));
        auto &name = child<LineEdit>(search, "Name");
        name.set_h_size_flags(Control::SIZE_EXPAND_FILL);
        auto &items = child<ItemList>(rows, "Items");
        items.set_v_size_flags(Control::SIZE_EXPAND_FILL);
        child<Label>(rows, "Status").set("autowrap_mode", 3);
        auto &footer = child<HBoxContainer>(rows, "Actions");
        auto &give = button(footer, "Give", N_("Give to Player"));
        give.connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_give_item));
        button(footer, "Close", N_("Close")).connect("pressed", Callable(&window, "hide"));
        items.connect("item_selected",
                      presentation::guarded(this, &CharacterCreationView::admin_item_selected));
        const auto refresh =
            presentation::guarded(this, &CharacterCreationView::admin_filter_items);
        name.connect("text_changed", refresh.unbind(1));
        characters.connect("item_selected", refresh.unbind(1));
        category.connect("item_selected", refresh.unbind(1));
    }
    auto &window = required_node<Window>(panel, "AdminShop");
    fill_recipients(required_node<OptionButton>(window, "Body/Rows/Filters/Character"), *campaign_);
    required_node<OptionButton>(window, "Body/Rows/Filters/Category")
        .select(presentation::all_items_filter);
    auto &name = required_node<LineEdit>(window, "Body/Rows/Search/Name");
    name.clear();
    admin_filter_items();
    window.popup_centered(Vector2i(720, 520));
    name.grab_focus();
}

void CharacterCreationView::admin_filter_items()
{
    auto &window = required_node<Window>(*this, "AdminPanel/AdminShop");
    const NodePath characters_path{"Body/Rows/Filters/Character"};
    const auto &characters = required_node<OptionButton>(window, characters_path);
    const auto category =
        required_node<OptionButton>(window, "Body/Rows/Filters/Category").get_selected();
    const auto query = required_node<LineEdit>(window, "Body/Rows/Search/Name").get_text();
    auto &list = required_node<ItemList>(window, "Body/Rows/Items");
    list.clear();
    for (std::size_t i = 0; i < admin_catalog_.size(); ++i)
    {
        const auto &item = admin_catalog_[i];
        const auto name = presentation::gs(item.label());
        if ((query.is_empty() || name.findn(query) >= 0) &&
            presentation::shop_filter_matches(*campaign_, recipient(characters), category, item))
        {
            const auto row = list.add_item(name);
            list.set_item_metadata(row, static_cast<std::int64_t>(i));
        }
    }
    required_node<Button>(window, "Body/Rows/Actions/Give").set_disabled(true);
    notice(window, list.get_item_count() ? String() : i18n::text(N_("No items match.")));
}

void CharacterCreationView::admin_give_item()
{
    auto &window = required_node<Window>(*this, "AdminPanel/AdminShop");
    auto &list = required_node<ItemList>(window, "Body/Rows/Items");
    const auto selected = list.get_selected_items();
    const NodePath characters_path{"Body/Rows/Filters/Character"};
    const auto &characters = required_node<OptionButton>(window, characters_path);
    if (selected.is_empty() || !recipient(characters))
    {
        return;
    }
    try
    {
        const auto index = static_cast<std::int64_t>(list.get_item_metadata(selected[0]));
        const auto &item = admin_catalog_.at(static_cast<std::size_t>(index));
        campaign_->take_item(recipient(characters), item);
        notice(window,
               i18n::format(N_("Gave {item} to {name}."),
                            {{"item", presentation::gs(item.label())},
                             {"name", characters.get_item_text(characters.get_selected())}}));
        admin_refresh_party();
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}
