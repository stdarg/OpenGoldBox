#include "character_creation_view.h"
#include "combat_view.h"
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
#include <string>
#include <cstdint>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/check_box.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/margin_container.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <functional>
#include <stdexcept>

using namespace godot;
using namespace opengold;
using presentation::required_node;

unsigned CampaignParty::enable_all_test_spells(MemberId id, TestSpellGrant grant)
{
    auto &target = edit(id);
    const auto &sheet = target.character.sheet();
    const auto count = sheet.original ? original::enable_all_test_spells(sheet, target.vitals)
                                      : srd5::enable_all_test_spells(*rules_, sheet, target.vitals);

    if (count && grant == TestSpellGrant::permanent)
    {
        target.vitals.spells_always_ready = true;
    }

    return count;
}

unsigned CampaignParty::level_up_for_testing(MemberId id)
{
    editable();
    auto &target = edit(id);
    const auto level = next_level(target);
    if (!level || target.vitals.dead || is_simulacrum(id))
    {
        throw std::runtime_error("This character cannot level up");
    }
    const auto choice = default_advancement(id);
    if (target.character.sheet().original)
    {
        std::vector<std::string> spells;
        const auto offer = sting_training(id);
        const bool learns =
            std::ranges::any_of(offer.classes,
                                [](const std::string &klass)
                                {
                                    return klass == "magic_user" || klass == "ranger";
                                });
        if (learns)
        {
            const auto options = advancement_options(id, choice).spells;
            if (!options.empty())
            {
                spells.push_back(options.front().id);
            }
        }
        train_by_sting(id, std::move(spells));
    }
    else
    {
        const auto experience = target.experience;
        target.experience = std::max(experience, rules_->experience_for_level(level));
        try
        {
            advance(id, choice);
        }
        catch (...)
        {
            target.experience = experience;
            throw;
        }
    }
    return member(id).character.sheet().level;
}

void por::RolfTourSession::clear_map_knowledge_for_testing()
{
    snapshot_.visited.reset();
    snapshot_.seen.reset();
    ++snapshot_.revision;
}

namespace
{
constexpr const char *gold_amount = "Body/Rows/Gold/Amount";
constexpr const char *experience_amount = "Body/Rows/CharacterTools/Rows/Experience/Amount";
constexpr const char *character_list = "Body/Rows/CharacterTools/Rows/Recipient/Character";
constexpr const char *show_secret_doors = "Body/Rows/MapTools/Row/ShowAllSecretDoors";
constexpr const char *reveal_map = "Body/Rows/MapTools/Row/RevealMap";
constexpr const char *hide_map = "Body/Rows/MapTools/Row/HideMap";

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

// The digits an amount field goes back to when an edit brings in anything else.
constexpr const char *kept_digits = "kept_digits";

LineEdit &amount_field(Node &parent, const char *placeholder)
{
    auto &field = child<LineEdit>(parent, "Amount");
    field.set_h_size_flags(Control::SIZE_EXPAND_FILL);
    field.set_placeholder(i18n::text(placeholder));
    field.set_meta(kept_digits, String());
    return field;
}

void clear_amount(LineEdit &field)
{
    field.clear();
    field.set_meta(kept_digits, String());
}

// The whole number in the field, 0 when there is none.
std::uint32_t entered_amount(const LineEdit &field)
{
    const std::string digits = field.get_text().utf8().get_data();
    const auto *end = digits.data() + digits.size();
    std::uint32_t amount{};
    const auto parsed = std::from_chars(digits.data(), end, amount);

    if (parsed.ec == std::errc::result_out_of_range)
    {
        throw std::runtime_error(N_("That amount is too large."));
    }

    return parsed.ec == std::errc{} && parsed.ptr == end ? amount : 0;
}

// Controls that work on the same thing, inside the theme's thin neutral border.
PanelContainer &tool_group(Node &parent, const char *name)
{
    auto &group = child<PanelContainer>(parent, name);
    group.set_theme_type_variation("CombatLogPanel");
    return group;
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
    auto &status = required_node<Label>(window, "Body/Rows/Status");
    status.set_text(message);
    status.set_visible(!message.is_empty());
}

void show_party_gold(Window &window, const CampaignParty &party)
{
    required_node<Label>(window, "Body/Rows/PartyGold")
        .set_text(i18n::format(N_("Party gold: {gold} GP"), {{"gold", party.purse_gold()}}));
}
} // namespace

void CharacterCreationView::fit_admin_panel(Window *window)
{
    const auto font = window->get_theme_font("title_font");
    const auto font_size = window->get_theme_font_size("title_font_size");
    const auto height = static_cast<int>(std::ceil(font->get_height(font_size)));
    if (window->get_theme_constant("title_height") != height)
    {
        window->add_theme_constant_override("title_height", height);
        for (const auto *key : {"embedded_border", "embedded_unfocused_border"})
        {
            const Ref<StyleBoxFlat> border = window->get_theme_stylebox(key);
            if (border.is_valid())
            {
                const Ref<StyleBoxFlat> fitted = border->duplicate();
                fitted->set_expand_margin(SIDE_TOP, static_cast<float>(height));
                window->add_theme_stylebox_override(key, fitted);
            }
        }
    }
    const auto content = required_node<Control>(*window, "Body").get_combined_minimum_size();
    const Vector2i size(content.max(Vector2(620, 0)).ceil());
    if (window->get_size() != size)
    {
        window->set_size(size);
        if (window->is_visible())
        {
            window->move_to_center();
        }
    }
}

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
    const auto *combat = Object::cast_to<Control>(get_node_or_null("CampaignCombat"));
    const bool on_play_screen =
        state.fighting ? combat && combat->is_visible_in_tree() : state.exploring;
    if (!campaign_ || !on_play_screen || !campaign_->selected() || key.is_ctrl_pressed() ||
        key.is_meta_pressed() || key.is_alt_pressed())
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
        auto &gold = amount_field(coins, N_("Gold pieces"));
        gold.connect(
            "text_changed",
            presentation::guarded(this, &CharacterCreationView::admin_amount_edited).bind(&gold));
        button(coins, "AddGold", N_("Add Gold"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_add_gold));
        child<Label>(rows, "PartyGold");
        auto &character_tools = child<VBoxContainer>(tool_group(rows, "CharacterTools"), "Rows");
        auto &recipient_row = child<HBoxContainer>(character_tools, "Recipient");
        label(recipient_row, "Label", N_("Character"));
        child<OptionButton>(recipient_row, "Character").set_h_size_flags(Control::SIZE_EXPAND_FILL);
        auto &character_actions = child<HBoxContainer>(character_tools, "Actions");
        button(character_actions, "EnableSpells", N_("Enable All Spells"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_enable_spells)
                         .bind(false));
        button(character_actions, "EnableSpellsPermanently", N_("Enable All Spells Permanently"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_enable_spells)
                         .bind(true));
        button(character_actions, "LevelUp", N_("Level Up"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_level_up));
        auto &experience_row = child<HBoxContainer>(character_tools, "Experience");
        auto &experience = amount_field(experience_row, N_("Experience points"));
        experience.connect("text_changed",
                           presentation::guarded(this, &CharacterCreationView::admin_amount_edited)
                               .bind(&experience));
        button(experience_row, "GiveExperience", N_("Give Experience"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_give_experience));
        auto &map_tools = child<HBoxContainer>(tool_group(rows, "MapTools"), "Row");
        auto &secret_doors = child<CheckBox>(map_tools, "ShowAllSecretDoors");
        secret_doors.set_text(i18n::text(N_("Show All Secret Doors")));
        secret_doors.set_theme_type_variation("PlainCheckBox");
        secret_doors.set_h_size_flags(Control::SIZE_SHRINK_BEGIN);
        secret_doors.connect(
            "toggled",
            presentation::guarded(this, &CharacterCreationView::admin_preview_secret_doors));
        button(map_tools, "RevealMap", N_("Reveal Entire Map"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_set_map_revealed)
                         .bind(true));
        button(map_tools, "HideMap", N_("Hide Entire Map"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::admin_set_map_revealed)
                         .bind(false));
        child<Label>(rows, "Status").set("autowrap_mode", 3);
        auto &footer = child<HBoxContainer>(rows, "Actions");
        button(footer, "Shop", N_("Admin Shop"))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::open_admin_shop));
        footer.add_spacer(false);
        button(footer, "Close", N_("Close")).connect("pressed", Callable(&window, "hide"));
        // Wrapped feedback learns its height after the window gives it a width.
        required_node<Control>(window, "Body")
            .connect(
                "minimum_size_changed",
                presentation::guarded(this, &CharacterCreationView::fit_admin_panel).bind(&window),
                Object::CONNECT_DEFERRED);
    }
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &amount = required_node<LineEdit>(window, gold_amount);
    auto &characters = required_node<OptionButton>(window, character_list);
    fill_recipients(characters, *campaign_);
    const bool fighting = play_state().fighting;
    const auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    auto &secret_doors = required_node<CheckBox>(window, show_secret_doors);
    secret_doors.set_pressed_no_signal(town && town->previewing_secret_doors());
    secret_doors.set_disabled(!town);
    const bool map_disabled = !town || !town->can_change_map_visibility();
    required_node<Button>(window, reveal_map).set_disabled(map_disabled);
    required_node<Button>(window, hide_map).set_disabled(map_disabled);
    show_party_gold(window, *campaign_);
    notice(window, {});
    fit_admin_panel(&window);
    window.move_to_center();
    window.popup();
    if (fighting)
    {
        pause_fight_for(window);
        characters.grab_focus();
    }
    else
    {
        amount.grab_focus();
    }
}

void CharacterCreationView::admin_preview_secret_doors(bool enabled)
{
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->preview_secret_doors(enabled);
    }
}

void CharacterCreationView::admin_set_map_revealed(bool revealed)
{
    auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    if (!town || !town->can_change_map_visibility())
    {
        return;
    }
    town->set_map_revealed(revealed);
    notice(required_node<Window>(*this, "AdminPanel"),
           i18n::text(revealed ? N_("Map revealed.") : N_("Map hidden.")));
}

// A fight going on takes the member as the change leaves it.
void CharacterCreationView::admin_change_member(MemberId member,
                                                const std::function<void()> &change)
{
    if (campaign_->in_combat())
    {
        required_node<CombatView>(*this, "CampaignCombat")
            .change_member_for_testing(member, change);
    }
    else
    {
        change();
    }
}

void CharacterCreationView::admin_refresh_party()
{
    refresh_party();
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->refresh();
    }
}

// Typed or pasted, an edit with anything but digits is undone whole: what its
// digits alone spell ("1.5", "-5") is not the amount meant.
void CharacterCreationView::admin_amount_edited(const String &text, LineEdit *field)
{
    bool only_digits = true;

    for (std::int64_t at = 0; at < text.length(); ++at)
    {
        only_digits = only_digits && text[at] >= U'0' && text[at] <= U'9';
    }

    if (only_digits)
    {
        field->set_meta(kept_digits, text);
        return;
    }

    const String kept = field->get_meta(kept_digits);
    const auto caret = field->get_caret_column() - (text.length() - kept.length());
    field->set_text(kept);
    field->set_caret_column(static_cast<std::int32_t>(std::max<std::int64_t>(caret, 0)));
}

void CharacterCreationView::admin_add_gold()
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &amount = required_node<LineEdit>(window, gold_amount);
    try
    {
        const auto gold = entered_amount(amount);

        if (!gold)
        {
            notice(window, i18n::text(N_("Enter a positive whole number of gold pieces.")));
            return;
        }

        campaign_->add_gold_for_testing(gold);
        clear_amount(amount);
        admin_refresh_party();
        show_party_gold(window, *campaign_);
        notice(window, {});
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}

void CharacterCreationView::admin_give_experience()
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &amount = required_node<LineEdit>(window, experience_amount);
    auto &list = required_node<OptionButton>(window, character_list);
    const auto id = recipient(list);
    try
    {
        const auto experience = entered_amount(amount);

        if (!experience)
        {
            notice(window, i18n::text(N_("Enter a positive whole number of experience points.")));
            return;
        }

        admin_change_member(id,
                            [&]
                            {
                                campaign_->give_experience_for_testing(id, experience);
                            });

        clear_amount(amount);
        notice(window, i18n::format(N_("{name} gains {amount} XP."),
                                    {{"name", list.get_item_text(list.get_selected())},
                                     {"amount", experience}}));
        admin_refresh_party();
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}

void CharacterCreationView::admin_enable_spells(bool permanently)
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &list = required_node<OptionButton>(window, character_list);
    const auto id = recipient(list);
    using enum CampaignParty::TestSpellGrant;
    try
    {
        unsigned count = 0;

        admin_change_member(id,
                            [&]
                            {
                                count = campaign_->enable_all_test_spells(
                                    id, permanently ? permanent : until_cast);
                            });

        const auto *message = !count        ? N_("{name} has no class spell list.")
                              : permanently ? N_("{name} has {count} spells ready to cast "
                                                 "permanently.")
                                            : N_("{name} has {count} spells ready to cast.");
        notice(window, i18n::format(message, {{"name", list.get_item_text(list.get_selected())},
                                              {"count", count}}));
        admin_refresh_party();
    }
    catch (const std::exception &failure)
    {
        notice(window, i18n::text(failure.what()));
    }
}

void CharacterCreationView::admin_level_up()
{
    auto &window = required_node<Window>(*this, "AdminPanel");
    auto &list = required_node<OptionButton>(window, character_list);
    const auto id = recipient(list);
    try
    {
        unsigned level = 0;

        admin_change_member(id,
                            [&]
                            {
                                level = campaign_->level_up_for_testing(id);
                            });

        notice(window,
               i18n::format(N_("{name} is now level {level}."),
                            {{"name", list.get_item_text(list.get_selected())}, {"level", level}}));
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
        label(search, "Label", N_("Filter"));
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
    auto &characters = required_node<OptionButton>(window, "Body/Rows/Filters/Character");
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
    auto &characters = required_node<OptionButton>(window, "Body/Rows/Filters/Character");
    if (selected.is_empty() || !recipient(characters))
    {
        return;
    }
    try
    {
        const auto index = static_cast<std::int64_t>(list.get_item_metadata(selected[0]));
        const auto &item = admin_catalog_.at(static_cast<std::size_t>(index));
        const auto id = recipient(characters);

        admin_change_member(id,
                            [&]
                            {
                                campaign_->take_item(id, item);
                            });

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
