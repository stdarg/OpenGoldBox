// The scroll dialog: what the exploration inventory's Use offers for a scroll,
// a Cast and a Write to Spellbook for the spell chosen on it (MAGIC-6).
#include "rolf_tour_view.h"
#include "godot_keys.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "opengold/campaign_party.h"
#include "opengold/srd5.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/popup_menu.hpp>
#include <godot_cpp/classes/window.hpp>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <utility>

using namespace godot;

namespace
{
using opengold::rules::ScrollCopyRefusal;
using presentation::required_node;
using ScrollCastRefusal = opengold::CampaignParty::ScrollCastRefusal;
using ScrollUse = opengold::CampaignParty::ScrollUse;

// The original rules name a scroll's spell; the game names an SRD spell by
// its id.
String spell_name(const ScrollUse &use)
{
    return use.name.empty() ? i18n::text(opengold::srd5::spell_label(use.spell))
                            : i18n::text(use.name);
}

// Why the dialog offers no Cast for the spell, or cannot cast it yet.
String cast_note(const ScrollUse &use)
{
    switch (use.cast_refusal)
    {
    case ScrollCastRefusal::combat_only:
        if (use.spell == "charm_person" || use.spell == "magic_user:charm_person")
        {
            return i18n::text(N_("In exploration, Charm Person requires a shopkeeper."));
        }

        return i18n::format(N_("{spell} can be cast only in combat."),
                            {{"spell", spell_name(use)}});
    case ScrollCastRefusal::none:
        if (!use.casts.empty() && use.casts.front().on_shopkeeper)
        {
            return i18n::text(N_(
                "Cast on the shopkeeper for half-price purchases until you leave, if the spell succeeds."));
        }
        break;
    }

    return {};
}

// Why the member cannot write the spell into its spellbook; or, when it can,
// what the writing takes: the original rules' is done at the next rest, and
// the SRD's takes ink and time at once.
String write_note(const ScrollUse &use, const String &member, bool original_rules)
{
    const auto spell = spell_name(use);
    const auto level = static_cast<int>(use.level);

    switch (use.copy_refusal)
    {
    case ScrollCopyRefusal::known:
        return i18n::format(N_("{name} already knows {spell}."),
                            {{"name", member}, {"spell", spell}});
    case ScrollCopyRefusal::level:
        return i18n::format(N_("{name} cannot learn level {level} spells yet."),
                            {{"name", member}, {"level", level}});
    case ScrollCopyRefusal::marked:
        return i18n::format(N_("{spell} is already marked to be written at the next rest."),
                            {{"spell", spell}});
    case ScrollCopyRefusal::unavailable:
        return i18n::format(N_("{name} cannot write {spell} into a spellbook."),
                            {{"name", member}, {"spell", spell}});
    case ScrollCopyRefusal::none:
        break;
    }

    if (original_rules)
    {
        return i18n::text(N_("Writing finishes during the next rest."));
    }

    return i18n::format(N_("Writing takes Magic Ink of level {level} or higher and {hours} hours."),
                        {{"level", level}, {"hours", 2 * level}});
}
} // namespace

void RolfTourView::setup_scroll_dialog()
{
    auto &window = *presentation::attach_modal_dialog(*this, "ScrollDialog");
    const auto close = presentation::guarded(this, &RolfTourView::close_scroll_dialog);
    window.connect("close_requested", close);
    window.connect("window_input", presentation::guarded(this, &RolfTourView::scroll_dialog_input));
    required_node<OptionButton>(window, "Content/Spells")
        .connect("item_selected",
                 presentation::guarded(this, &RolfTourView::scroll_spell_selected));
    presentation::dialog_button(window, "Content/Actions/Cast", i18n::text(N_("Cast")),
                                presentation::guarded(this, &RolfTourView::scroll_cast));
    presentation::dialog_button(window, "Content/Actions/Write",
                                i18n::text(N_("Write to Spellbook")),
                                presentation::guarded(this, &RolfTourView::scroll_write));
    presentation::dialog_button(window, "Content/Actions/Close", i18n::text(N_("Close")), close);
    required_node<PopupMenu>(window, "Content/Actions/Cast/Targets")
        .connect("id_pressed", presentation::guarded(this, &RolfTourView::scroll_cast_chosen));
}

void RolfTourView::show_scroll_dialog(std::uint64_t item)
{
    scroll_dialog_item_ = item;
    scroll_uses_ = campaign_->scroll_uses(inventory_holder(), item, dax() && shop_layout());
    scroll_dialog_opener_ = presentation::focused_control(*this);
    auto &window = required_node<Window>(*this, "ScrollDialog");
    window.set_title(
        i18n::format(N_("{name}: read a scroll"), {{"name", member_name(inventory_holder())}}));
    // A scroll of one spell names it; only one of several needs choosing.
    const bool one_spell = scroll_uses_.size() == 1;
    auto &spell = required_node<Label>(window, "Content/Spell");
    spell.set_visible(one_spell);
    spell.set_text(spell_name(scroll_uses_.front()));
    auto &spells = required_node<OptionButton>(window, "Content/Spells");
    spells.set_visible(!one_spell);
    {
        const presentation::SignalsBlocked refilling(spells);
        spells.clear();

        for (const auto &use : scroll_uses_)
        {
            spells.add_item(spell_name(use));
        }

        spells.select(0);
    }

    scroll_spell_selected(0);
    required_node<Node>(window, "Layout").call("fit");
    window.popup_centered();
    auto &cast = required_node<Button>(window, "Content/Actions/Cast");
    auto &write = required_node<Button>(window, "Content/Actions/Write");

    if (!one_spell)
    {
        spells.grab_focus();
    }
    else if (cast.is_visible() && !cast.is_disabled())
    {
        cast.grab_focus();
    }
    else if (!write.is_disabled())
    {
        write.grab_focus();
    }
    else
    {
        required_node<Button>(window, "Content/Actions/Close").grab_focus();
    }
}

const opengold::CampaignParty::ScrollUse &RolfTourView::selected_scroll_use() const
{
    const NodePath spells_path{"ScrollDialog/Content/Spells"};
    const auto selected = required_node<OptionButton>(*this, spells_path).get_selected();
    return scroll_uses_.at(static_cast<std::size_t>(std::max(selected, 0)));
}

void RolfTourView::scroll_spell_selected(std::int64_t)
{
    auto &window = required_node<Window>(*this, "ScrollDialog");
    const auto &use = selected_scroll_use();
    // Cast shows only for a spell with a use outside combat; Write to
    // Spellbook always shows, and the note says why either is refused.
    auto &cast = required_node<Button>(window, "Content/Actions/Cast");
    cast.set_visible(use.cast_refusal != ScrollCastRefusal::combat_only);
    cast.set_disabled(use.cast_refusal != ScrollCastRefusal::none);
    required_node<Button>(window, "Content/Actions/Write")
        .set_disabled(use.copy_refusal != ScrollCopyRefusal::none);
    const auto casting = cast_note(use);
    const auto writing = write_note(use, member_name(inventory_holder()),
                                    campaign_->rule_module().plays_original_records());
    required_node<Label>(window, "Content/Note")
        .set_text(casting.is_empty() ? writing : casting + String("\n") + writing);
}

void RolfTourView::scroll_cast()
{
    const auto &use = selected_scroll_use();

    if (use.casts.size() == 1)
    {
        cast_scroll_action(use.casts.front());
        return;
    }

    // A spell cast in more than one way, as Fire Shield's two flames.
    scroll_cast_needing_target_.reset();
    auto &menu = required_node<PopupMenu>(*this, "ScrollDialog/Content/Actions/Cast/Targets");
    menu.clear();

    for (std::size_t way = 0; way < use.casts.size(); ++way)
    {
        menu.add_item(i18n::render(use.casts[way].label), static_cast<std::int32_t>(way));
    }

    presentation::guarded(this, &RolfTourView::open_scroll_cast_menu).call_deferred();
}

void RolfTourView::cast_scroll_action(const opengold::rules::CampAction &cast)
{
    if (cast.whole_party || cast.on_caster || cast.on_shopkeeper)
    {
        read_scroll_spell(cast, inventory_holder());
        return;
    }

    scroll_cast_needing_target_ = cast;
    auto &menu = required_node<PopupMenu>(*this, "ScrollDialog/Content/Actions/Cast/Targets");
    menu.clear();
    menu.add_separator(i18n::text(N_("Cast on")));

    for (const auto slot : occupied_slots())
    {
        const auto member = campaign_->state().slots[slot];
        menu.add_item(member_name(member), static_cast<std::int32_t>(member));
    }

    presentation::guarded(this, &RolfTourView::open_scroll_cast_menu).call_deferred();
}

// Opens the filled menu below Cast. Callers defer it, since a way chosen in
// the menu may fill it again with targets while it is still closing.
void RolfTourView::open_scroll_cast_menu()
{
    auto &cast = required_node<Button>(*this, "ScrollDialog/Content/Actions/Cast");
    auto &menu = required_node<PopupMenu>(cast, "Targets");
    const auto below = cast.get_screen_position() + Vector2(0, cast.get_size().y);
    menu.popup(Rect2i(Vector2i(below), Vector2i()));
    menu.grab_focus();
}

void RolfTourView::scroll_cast_chosen(std::int64_t id)
{
    if (const auto cast = std::exchange(scroll_cast_needing_target_, std::nullopt))
    {
        read_scroll_spell(*cast, static_cast<opengold::MemberId>(id));
        return;
    }

    cast_scroll_action(selected_scroll_use().casts.at(static_cast<std::size_t>(id)));
}

void RolfTourView::read_scroll_spell(const opengold::rules::CampAction &cast,
                                     opengold::MemberId patient)
{
    try
    {
        if (cast.on_shopkeeper)
        {
            const auto result = dax_session().charm_shopkeeper_from_scroll(
                inventory_holder(), scroll_dialog_item_, cast.id);
            finish_scroll_use(i18n::text(result.worked
                                             ? N_("The shopkeeper offers half-price purchases.")
                                             : N_("The shopkeeper was not charmed.")));
            return;
        }

        finish_scroll_use(read_item_spell(scroll_dialog_item_, cast.id, patient,
                                          spell_name(selected_scroll_use())));
    }
    catch (const std::exception &e)
    {
        required_node<Label>(*this, "ScrollDialog/Content/Note").set_text(i18n::text(e.what()));
    }
}

void RolfTourView::scroll_write()
{
    try
    {
        const auto writer = inventory_holder();
        campaign_->copy_scroll_spell(writer, scroll_dialog_item_, selected_scroll_use().copy_entry);
        finish_scroll_use(i18n::format(campaign_->rule_module().plays_original_records()
                                           ? N_("{name} will scribe the spell at the next rest.")
                                           : N_("{name} copies the spell into the spellbook."),
                                       {{"name", member_name(writer)}}));
    }
    catch (const std::exception &e)
    {
        required_node<Label>(*this, "ScrollDialog/Content/Note").set_text(i18n::text(e.what()));
    }
}

void RolfTourView::finish_scroll_use(const String &result)
{
    refresh_inventory();
    refresh();
    set_inventory_status(result);
    close_scroll_dialog();
}

void RolfTourView::close_scroll_dialog()
{
    required_node<Window>(*this, "ScrollDialog").hide();
    // Back to the control that opened the dialog, or to the list when a used
    // scroll took that control with it. Either way the list keeps its row.
    auto &items = required_node<ItemList>(*this, "InventoryPanel/%Items");

    if (items.is_visible_in_tree())
    {
        items.grab_focus();
    }

    presentation::return_focus(scroll_dialog_opener_);
}

void RolfTourView::scroll_dialog_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "ScrollDialog").set_input_as_handled();
        close_scroll_dialog();
    }
}
