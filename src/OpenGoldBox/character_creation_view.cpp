#include "godot_text.h"
#include "opengold/path_text.h"
#include "cantrip_control.h"
#include "spell_choice_controls.h"
#include "training_control.h"
#include "godot_images.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include <godot_cpp/classes/texture_rect.hpp>
#include "character_creation_view.h"
#include "combat_icon_palette.h"
#include "character_sheet_data.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "spell_preparation.h"
#include "creation_race_page.h"
#include "creation_sheet.h"
#include "character_text.h"
#include "modify_character_dialog.h"
#include "opengold/srd5.h"
#include "opengold/original.h"
#include "opengold/buck_rogers_creation.h"
#include "buck_rogers_icons.h"
#include "godot_path.h"
#include "guarded_handlers.h"
#include "scoped_flag.h"
#include "sheet_format.h"
#include "godot_nodes.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/check_box.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>

using namespace godot;
using namespace opengold;
using namespace opengold::rules;
using presentation::required_node;
using presentation::signed_number;

namespace
{
using presentation::gs;

constexpr std::array<const char *, 11> steps{N_("Name, Race & Gender"),
                                             N_("Alignment"),
                                             N_("Attributes"),
                                             N_("Class"),
                                             N_("Training"),
                                             N_("Spell Choices"),
                                             N_("Portrait"),
                                             N_("Combat icon"),
                                             N_("Character sheet"),
                                             N_("Skills"),
                                             N_("Weapon specialization")};

// Label autowrap modes (TextServer::AutowrapMode).
constexpr int autowrap_off = 0, autowrap_words = 2;

CreationField choice_field(CreationStep step)
{
    switch (step)
    {
    case CreationStep::race:
        return CreationField::race;
    case CreationStep::alignment:
        return CreationField::alignment;
    case CreationStep::character_class:
        return CreationField::character_class;
    default:
        throw std::runtime_error("This step has no choice list");
    }
}

using presentation::combat_palette::colors;
using presentation::combat_palette::parts;

std::string selection(const CharacterDraft &d, CreationField f)
{
    switch (f)
    {
    case CreationField::race:
        return d.race;
    case CreationField::gender:
        return d.gender;
    case CreationField::character_class:
        return d.character_class;
    case CreationField::alignment:
        return d.alignment;
    case CreationField::background:
        return d.background;
    }
    return {};
}
} // namespace

void CharacterCreationView::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("start_check_fight"), &CharacterCreationView::start_check_fight);
    // Called by the asset pack installer (asset_jobs.gd) on the "asset_pack_hosts" group.
    ClassDB::bind_method(D_METHOD("may_change_art"), &CharacterCreationView::may_load);
    ClassDB::bind_method(D_METHOD("asset_pack_enabled", "game_folder"),
                         &CharacterCreationView::asset_pack_enabled);
}

void CharacterCreationView::_notification(int what)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_notification(what);
                              });
}

void CharacterCreationView::respond_to_notification(int what)
{
    // Rows of buttons size to their labels, which change with the language.
    if ((what == NOTIFICATION_RESIZED || what == NOTIFICATION_TRANSLATION_CHANGED) && ready_)
    {
        layout();
        queue_redraw();
    }
}

void CharacterCreationView::text_size_changed(std::int64_t)
{
    layout();
}

void CharacterCreationView::_ready()
{
    i18n::prepare_ui(*this);
    attach_game_menu();
    add_to_group("asset_pack_hosts");
    ready_ = true;
    required_node<Control>(*this, "Attributes")
        .connect("adjust", presentation::guarded(this, &CharacterCreationView::adjust_attribute));
    required_node<Control>(*this, "Attributes")
        .connect("store", presentation::guarded(this, &CharacterCreationView::store_attributes));
    required_node<Control>(*this, "Attributes")
        .connect("restore",
                 presentation::guarded(this, &CharacterCreationView::restore_attributes));
    // Larger text reflows the fields beside the step list.
    required_node<Node>(*this, "/root/DisplayLayout")
        .connect("text_size_changed",
                 presentation::guarded(this, &CharacterCreationView::text_size_changed));
    // All node pointers here and below are borrowed from the owning scene tree.
    required_node<Button>(*this, "Next")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::next));
    required_node<Button>(*this, "Back")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::back));
    required_node<Button>(*this, "Restart")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::restart));
    required_node<Button>(*this, "Roll")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::roll));
    required_node<Button>(*this, "ModifyRoll")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::modify_on_roll));
    required_node<ItemList>(*this, "Choices")
        .connect("item_selected",
                 presentation::guarded(this, &CharacterCreationView::choice_selected));
    required_node<OptionButton>(*this, "Gender")
        .connect("item_selected",
                 presentation::guarded(this, &CharacterCreationView::gender_selected));
    required_node<OptionButton>(*this, "Background")
        .connect("item_selected",
                 presentation::guarded(this, &CharacterCreationView::background_selected));
    for (int i = 0; i < 12; ++i)
    {
        required_node<CheckBox>(*this, gs("Targets/Rows/Class" + std::to_string(i)))
            .connect("toggled",
                     presentation::guarded(this, &CharacterCreationView::target_toggled).bind(i));
    }
    required_node<OptionButton>(*this, "Bonus")
        .connect("item_selected",
                 presentation::guarded(this, &CharacterCreationView::bonus_selected));
    required_node<Control>(*this, "PortraitScroll/PortraitSheet")
        .connect("portrait_chosen",
                 presentation::guarded(this, &CharacterCreationView::portrait_selected));
    for (const auto &[path, method, direction] :
         {std::tuple{"OriginalParts/HeadPrevious", &CharacterCreationView::original_head, -1},
          std::tuple{"OriginalParts/HeadNext", &CharacterCreationView::original_head, 1},
          std::tuple{"OriginalParts/BodyPrevious", &CharacterCreationView::original_body, -1},
          std::tuple{"OriginalParts/BodyNext", &CharacterCreationView::original_body, 1}})
    {
        required_node<Button>(*this, path)
            .connect("pressed", presentation::guarded(this, method).bind(direction));
    }
    required_node<LineEdit>(*this, "Name")
        .connect("text_changed", presentation::guarded(this, &CharacterCreationView::name_changed));
    for (int i = 0; i < 6; ++i)
    {
        required_node<Button>(*this, gs("Ability" + std::to_string(i)))
            .connect("pressed",
                     presentation::guarded(this, &CharacterCreationView::score_selected).bind(i));
        required_node<Control>(*this, gs("Dice" + std::to_string(i)))
            .set_drag_forwarding(
                presentation::guarded(this, &CharacterCreationView::drag_roll).bind(i), Callable(),
                Callable());
        required_node<Control>(*this, gs("Dice" + std::to_string(i)))
            .set_default_cursor_shape(Control::CURSOR_DRAG);
        required_node<Control>(*this, gs("Dice" + std::to_string(i)))
            .set_tooltip_text(i18n::text(
                N_("Drag this rolled result onto an attribute, or choose it and then the attribute.")));
        required_node<Control>(*this, gs("Dice" + std::to_string(i)))
            .connect("gui_input",
                     presentation::guarded(this, &CharacterCreationView::dice_input).bind(i));
        for (const char *stem : {"Ability", "Score", "BonusScore", "TotalScore"})
        {
            required_node<Control>(*this, gs(std::string(stem) + std::to_string(i)))
                .set_drag_forwarding(
                    Callable(),
                    presentation::guarded(this, &CharacterCreationView::can_drop_roll).bind(i),
                    presentation::guarded(this, &CharacterCreationView::drop_roll).bind(i));
        }
        auto *score = &required_node<Button>(*this, gs("Score" + std::to_string(i)));
        score->set_drag_forwarding(
            presentation::guarded(this, &CharacterCreationView::drag_roll).bind(i + 6),
            presentation::guarded(this, &CharacterCreationView::can_drop_roll).bind(i),
            presentation::guarded(this, &CharacterCreationView::drop_roll).bind(i));
        score->set_default_cursor_shape(Control::CURSOR_DRAG);
        score->connect("pressed",
                       presentation::guarded(this, &CharacterCreationView::score_selected).bind(i));
        score->set_tooltip_text(
            i18n::text(N_("Drop a roll here. Drag a filled box onto another ability to swap.")));
    }
    required_node<Button>(*this, "SavingThrows")
        .connect("pressed",
                 presentation::guarded(this, &CharacterCreationView::show_saving_throws));
    required_node<Button>(*this, "SavingThrowsModal/Close")
        .connect("pressed",
                 presentation::guarded(this, &CharacterCreationView::close_saving_throws));
    required_node<Window>(*this, "SavingThrowsModal")
        .connect("close_requested",
                 presentation::guarded(this, &CharacterCreationView::close_saving_throws));
    required_node<LineEdit>(*this, "SavingThrowsModal/DC")
        .connect("text_changed",
                 presentation::guarded(this, &CharacterCreationView::update_saving_throws));
    required_node<Button>(*this, "Modifiers")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::show_modifiers));
    required_node<Button>(*this, "ModifiersModal/Close")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::close_modifiers));
    required_node<Window>(*this, "ModifiersModal")
        .connect("close_requested",
                 presentation::guarded(this, &CharacterCreationView::close_modifiers));
    for (int direction : {-1, 1})
    {
        const auto *const suffix = direction < 0 ? "Previous" : "Next";
        required_node<Button>(*this, gs(std::string("CombatHead") + suffix))
            .connect("pressed", presentation::guarded(this, &CharacterCreationView::combat_part)
                                    .bind(0, direction));
        required_node<Button>(*this, gs(std::string("Body") + suffix))
            .connect("pressed", presentation::guarded(this, &CharacterCreationView::combat_part)
                                    .bind(1, direction));
    }
    required_node<OptionButton>(*this, "Size")
        .connect("item_selected",
                 presentation::guarded(this, &CharacterCreationView::size_selected));
    for (int bank = 0; bank < 2; ++bank)
    {
        for (int part = 0; part < 6; ++part)
        {
            required_node<Button>(*this,
                                  gs("Color" + std::to_string(bank) + "_" + std::to_string(part)))
                .connect("pressed",
                         presentation::guarded(this, &CharacterCreationView::color_selected)
                             .bind(bank, part));
        }
    }
    for (int i = 0; i < 16; ++i)
    {
        auto *button = &required_node<Button>(*this, gs("Palette" + std::to_string(i)));
        button->connect(
            "pressed",
            presentation::guarded(this, &CharacterCreationView::palette_selected).bind(i));
        button->set_tooltip_text(i18n::text(colors[i]));
        button->call("configure_palette_index", i);
    }
    setup_buck_rogers();
    layout();
    if (Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    const auto args = OS::get_singleton()->get_cmdline_user_args();
    portrait_check_ = args.has("--portrait-check");
    checking_ = args.has("--character-check") || portrait_check_;
    capture_ = args.has("--capture");
    bool loading_shared_art = true;
    try
    {
        const auto directory = application_settings(*this).game_path();
        art_ = por::CharacterArt::load(presentation::path_from_godot(directory));
        loading_shared_art = false;
        body_groups_ = art_->combat_body_groups();
        presentation::load_additional_portrait_heads(*art_);
        load_portraits();
        const auto seed =
            // --fixed-seed repeats the same rolls, so screenshots compare.
            (checking_ || args.has("--party-check") || args.has("--fixed-seed"))
                ? 42ULL
                : static_cast<std::uint64_t>(
                      std::chrono::high_resolution_clock::now().time_since_epoch().count());
        setup_party();
        creator_ = std::make_unique<CharacterCreator>(campaign_->character_rules(), seed);
        recommend_portrait();
        refresh();
        begin_chosen_start();
    }
    catch (const std::exception &e)
    {
        fatal_ = true;
        error_ = i18n::text(e.what());
        required_node<Label>(*this, "Instructions")
            .set_text(i18n::text(
                loading_shared_art
                    ? N_("Character art could not be loaded. Restart with --reset-game-path to choose your Pool of Radiance folder.")
                    : N_("Could not start character creation.")));
        required_node<Label>(*this, "Status").set_text(error_);
        required_node<Button>(*this, "Next").set_disabled(true);
        for (int i = 0; i < get_child_count(); ++i)
        {
            if (auto *c = Object::cast_to<Control>(get_child(i)))
            {
                if (c->get_name() != StringName("Title") &&
                    c->get_name() != StringName("Instructions") &&
                    c->get_name() != StringName("Status"))
                {
                    c->hide();
                }
            }
        }
    }
}

void CharacterCreationView::layout()
{
    auto &form = required_node<Node>(*this, "LargeTextForm");
    const bool stacked = bool(form.call("handles_layout"));
    const bool on_alignment =
        !record_portrait_ && creator_ && creator_->step() == CreationStep::alignment;
    if (stacked)
    {
        required_node<Node>(*this, "CreationLayout").call("stop", true);
        required_node<Node>(*this, "AlignmentLayout").call("apply_layout", on_alignment, true);
        form.call("request_layout");
    }
    else
    {
        auto &creation_layout = required_node<Node>(*this, "CreationLayout");
        creation_layout.call("play", "normal");
        creation_layout.call("advance", 0);

        if (creator_ && !record_portrait_)
        {
            if (creator_->step() == CreationStep::race)
            {
                creation_layout.call("play", "race");
            }
            else if (creator_->step() == CreationStep::attributes)
            {
                creation_layout.call("play", "attributes");
            }
            else if (creator_->step() == CreationStep::sheet)
            {
                creation_layout.call("play", "sheet");
            }
            creation_layout.call("advance", 0);
        }

        required_node<Node>(*this, "ColumnLayout").call("apply_layout");
        required_node<Node>(*this, "AlignmentLayout").call("apply_layout", on_alignment, false);
        if (explains_classes())
        {
            required_node<Node>(*this, "ClassLayout").call("apply_layout");
        }
    }

    required_node<Node>(*this, "Sidebar").call("request_layout");
    required_node<Node>(*this, "ModifiersModal/WindowLayout").call("fit", Vector2i(get_size()));
    required_node<Node>(*this, "SavingThrowsModal/WindowLayout").call("fit", Vector2i(get_size()));
    if (campaign_)
    {
        party_layout();
    }
}

void CharacterCreationView::recommend_portrait()
{
    auto a = creator_->appearance();
    const auto &d = creator_->draft();
    if (!portrait_chosen_)
    {
        a.portrait = portraits_->recommended(d);
    }
    // A character that shows a new portrait never sees the original's head
    // and body, so its original portrait is chosen at random; one built on the
    // Portrait page starts at the first head and body. Either is chosen again
    // for another race or gender until the player builds one.
    const auto original_of = d.race + "/" + d.gender;
    if (!original_chosen_ && original_portrait_of_ != original_of)
    {
        const bool new_portraits = portraits_->shows_new(a, d);
        opengold::por::choose_original_portrait(
            a, portraits_->original_art(), d.race, d.gender,
            new_portraits ? static_cast<std::uint32_t>(UtilityFunctions::randi()) : 0);
        original_portrait_of_ = original_of;
    }
    creator_->appearance(a);
}

void CharacterCreationView::original_head(std::int64_t direction)
{
    step_original_part(presentation::OriginalPart::head, direction);
}

void CharacterCreationView::original_body(std::int64_t direction)
{
    step_original_part(presentation::OriginalPart::body, direction);
}

void CharacterCreationView::step_original_part(presentation::OriginalPart part,
                                               std::int64_t direction)
{
    if (added_to_party_ && !record_portrait_)
    {
        return;
    }
    perform(
        [&]
        {
            apply_portrait(presentation::stepped_original_part(portrait_appearance(),
                                                               portraits_->original_art(),
                                                               portrait_draft(), part, direction),
                           true);
        });
}

void CharacterCreationView::recommend_icon_size()
{
    // A short race (a Dwarf, a Gnome, a Halfling, or one that chose Size:
    // Small) starts Short, a Goliath Large. The SRD's Dwarf is Medium, but
    // looks short beside a human.
    auto a = creator_->appearance();
    const auto &d = creator_->draft();
    const auto size = d.training.find("species:" + d.race + ":size");
    const bool small =
        d.race == "dwarf" || d.race == "gnome" || d.race == "halfling" ||
        (size != d.training.end() && size->second == std::vector<std::string>{"small"});
    a.icon_size = small                 ? por::IconSize::small
                  : d.race == "goliath" ? por::IconSize::large
                                        : por::IconSize::regular;
    creator_->appearance(a);
}

void CharacterCreationView::show_race_portrait(bool again)
{
    const auto &d = creator_->draft();
    if (!again && race_portrait_.is_valid() && race_portrait_of_ == d.race &&
        race_portrait_gender_ == d.gender)
    {
        return;
    }
    if (buck_rogers())
    {
        // These games have no portraits: the race's starting body icon
        // (SetDefaultIcon), one of four at random for a Desert Runner.
        const auto chosen =
            original::buck_rogers_draft_choices(d, original::game_of(creator_->rules().identity()));
        RandomState pick{static_cast<std::uint64_t>(UtilityFunctions::randi())};
        race_portrait_ =
            presentation::buck_rogers_body_icon(
                application_settings(*this),
                original::default_icon(chosen.race, chosen.gender, chosen.career, pick))
                .ready;
        race_portrait_of_ = d.race;
        race_portrait_gender_ = d.gender;
        return;
    }
    auto a = creator_->appearance();
    a.portrait =
        portraits_->of_race_and_gender(d, static_cast<std::uint32_t>(UtilityFunctions::randi()));
    race_portrait_ = portraits_->texture(a, d, PortraitCatalog::View::creation);
    race_portrait_of_ = d.race;
    race_portrait_gender_ = d.gender;
    race_portrait_file_ = a.portrait;
}

unsigned CharacterCreationView::combat_preview_body() const
{
    if (!body_catalog_ || !campaign_ || buck_rogers() ||
        creator_->step() != CreationStep::combat_icon)
    {
        return 0;
    }
    const auto sheet = creator_->sheet();
    const auto &module = campaign_->rule_module();

    // Choose equipment purely for the palette preview. In particular, the
    // shield stays a color sample even for a class that cannot equip it.
    struct SampleWeapon
    {
        const char *definition;
        std::uint8_t pool_type, later_type;
    };

    // Base item types from the two original numbering families.
    static constexpr std::array weapons{SampleWeapon{"longsword", 36, 18},
                                        SampleWeapon{"mace", 23, 8}, SampleWeapon{"dagger", 8, 4},
                                        SampleWeapon{"quarterstaff", 33, 15}};
    const auto game = campaign_->game();
    // Dark Queen and the Unlimited Adventures kit keep these base weapon types.
    const bool later_types = renumbers_item_types(game) ||
                             game == GoldBoxGame::dark_queen_of_krynn ||
                             game == GoldBoxGame::unlimited_adventures;
    for (const auto &weapon : weapons)
    {
        std::string key = weapon.definition;
        if (original_dnd())
        {
            por::ItemRecord item{};
            item.type = later_types ? weapon.later_type : weapon.pool_type;
            item.write_item_fields();
            key = por::original_item_key(item);
        }
        try
        {
            if (!module.can_use_item(sheet, key))
            {
                continue;
            }
        }
        catch (const std::runtime_error &)
        {
            // Imported designs may omit a sample item type.
            continue;
        }
        const std::array<por::CombatEquipment, 2> sample{
            {{-1, {}, weapon.definition}, {-1, {}, "shield"}}};
        const auto look = body_catalog_->choose(sample, creator_->appearance().combat_body);
        if (look.matched)
        {
            return look.body;
        }
    }
    const std::array<por::CombatEquipment, 1> shield{{{-1, {}, "shield"}}};
    const auto look = body_catalog_->choose(shield, creator_->appearance().combat_body);
    return look.matched ? look.body : 0U;
}

void CharacterCreationView::refresh_art()
{
    if (!creator_ || !art_)
    {
        return;
    }
    const auto &a = creator_->appearance();
    const auto equipment_body = combat_preview_body();
    if (rendered_ == a && rendered_equipment_body_ == equipment_body)
    {
        return;
    }
    images_[0] = portraits_->texture(a, creator_->draft(), PortraitCatalog::View::creation);
    images_[1] =
        presentation::image_texture(art_->equipped_icon(a, equipment_body, por::IconPose::ready));
    images_[2] =
        presentation::image_texture(art_->equipped_icon(a, equipment_body, por::IconPose::action));
    rendered_ = a;
    rendered_equipment_body_ = equipment_body;
}

void CharacterCreationView::refresh()
{
    if (!creator_)
    {
        return;
    }
    const presentation::ScopedFlag refreshing(refreshing_);
    if (record_portrait_)
    {
        refresh_record_portrait();
        return;
    }
    if (training_open_)
    {
        refresh_buck_rogers_training();
        return;
    }
    if (buck_rogers())
    {
        keep_spending_current();
    }
    const auto step = creator_->step();
    // A stacked page scrolls; each step opens at its top, not where the step
    // before it was left.
    if (shown_step_ != step)
    {
        shown_step_ = step;
        required_node<Node>(*this, "LargeTextForm").call("show_top");
    }
    const bool point_page = step == CreationStep::attributes && !buck_rogers() &&
                            (rolls_in_place() || adjusting_assigned_);
    auto &attributes = required_node<Control>(*this, "Attributes");
    if (!point_page && attributes.is_visible())
    {
        attributes.call("leave");
    }
    // The D&D games' sheet is a classic character sheet; Buck Rogers keeps
    // its text sheet.
    // The original D&D games' is the character sheet the party's members have.
    const bool shows_sheet = step == CreationStep::sheet && !buck_rogers();
    const bool original_sheet = shows_sheet && original_dnd();
    const bool classic_sheet = shows_sheet && !original_sheet;
    auto &sheet_page = required_node<Control>(*this, "Sheet");
    if (!classic_sheet && sheet_page.is_visible())
    {
        sheet_page.call("leave");
    }
    auto &original_sheet_page = required_node<Control>(*this, "OriginalSheet");
    if (!original_sheet && original_sheet_page.is_visible())
    {
        original_sheet_page.call("leave");
    }
    const auto &d = creator_->draft();
    const auto &a = creator_->appearance();
    const auto show = [&](const String &node, bool visible)
    {
        required_node<Control>(*this, node).set_visible(visible);
    };
    const bool choosing = step == CreationStep::race || step == CreationStep::alignment ||
                          step == CreationStep::character_class,
               stats = step == CreationStep::attributes, icon = step == CreationStep::combat_icon,
               portrait = step == CreationStep::portrait;
    // The original rules roll the character whole, scores in place, with no
    // background, bonuses or class goals.
    const bool in_place = rolls_in_place();
    for (const auto *n : {"Choices"})
    {
        show(n, choosing);
    }
    if (!explains_classes())
    {
        required_node<Node>(*this, "ClassLayout").call("leave");
    }
    show("GenderLabel", step == CreationStep::race);
    show("Gender", step == CreationStep::race);
    show("Description", choosing || (step == CreationStep::sheet && !shows_sheet));
    // The SRD's modifiers and ability saves; the original's sheet shows its own.
    show("Modifiers", step == CreationStep::sheet && !in_place);
    show("SavingThrows", step == CreationStep::sheet && !in_place);
    required_node<Label>(*this, "FooterScroll/Footer")
        .set_text(i18n::text(
            in_place
                ? N_("Game art from the original, portraits from OpenGoldBox, rules from the original game")
                : N_("Game art from the original, portraits from OpenGoldBox, rules from SRD 5.2.1")));
    for (const auto *n :
         {"Columns", "BaseHeader", "BonusHeader", "TotalHeader", "Roll", "SwapHint"})
    {
        show(n, stats);
    }
    for (const auto *n : {"BackgroundLabel", "Background", "BonusLabel", "Bonus", "DiceHeader",
                          "DiceHint", "TargetsTitle", "Targets", "TargetHint"})
    {
        show(n, stats && !in_place);
    }
    const auto faith_choices = creator_->rules().choices(CreationField::background);
    const bool choosing_deity =
        step == CreationStep::alignment && in_place &&
        std::ranges::any_of(faith_choices,
                            [&](const auto &choice)
                            {
                                return creator_->rules().allows(d, CreationField::background,
                                                                choice.id);
                            });
    if (choosing_deity)
    {
        show("BackgroundLabel", true);
        show("Background", true);
        required_node<Label>(*this, "BackgroundLabel").set_text(i18n::text(N_("Deity")));
        auto &list = required_node<OptionButton>(*this, "Background");
        list.clear();
        for (std::size_t at = 0; at < faith_choices.size(); ++at)
        {
            const auto &choice = faith_choices[at];
            list.add_item(i18n::text(choice.label));
            list.set_item_disabled(
                static_cast<int>(at),
                !creator_->rules().allows(d, CreationField::background, choice.id));
            if (choice.id == d.background)
            {
                list.select(static_cast<int>(at));
            }
        }
    }
    else
    {
        required_node<Label>(*this, "BackgroundLabel").set_text(i18n::text(N_("Background")));
    }
    show("Instructions", true);
    show("ModifyRoll", buck_rogers() && stats && in_place &&
                           creator_->rules().modify_while_made() && d.rolled);
    for (unsigned i = 0; i < 6; ++i)
    {
        show(gs("Warning" + std::to_string(i)),
             stats && rules::unmet_targets(creator_->rules(), d)[rules::all_abilities[i]]);
    }
    for (const auto *n : {"BaseHeader", "BonusHeader", "TotalHeader"})
    {
        show(n, false);
    }
    show("NameLabel", step == CreationStep::race);
    show("RaceSelection", step == CreationStep::race);
    if (step == CreationStep::race)
    {
        show_race_portrait(false);
    }
    show("Name", step == CreationStep::race);
    show("SpellChoices", step == CreationStep::spell_choices);
    show("TrainingFixed", step == CreationStep::training);
    show("TrainingFixedTitle", step == CreationStep::training);
    show("Training", step == CreationStep::training);
    show("SpeciesChoices", step == CreationStep::race && creator_->has_species_choices());
    // The new portraits to pick from, else the original's head and body.
    const bool new_portraits = portraits_->shows_new(a, d);
    for (const auto *n :
         {"PortraitGender", "PortraitClass", "PortraitRace", "PortraitFilters", "PortraitScroll"})
    {
        show(n, portrait && new_portraits);
    }
    // The original D&D games name the character in the step list instead.
    show("PortraitIdentity", portrait && !original_dnd());
    show("OriginalParts", portrait && !new_portraits);
    for (const auto *n : {"OriginalParts/HeadPrevious", "OriginalParts/HeadNext",
                          "OriginalParts/BodyPrevious", "OriginalParts/BodyNext"})
    {
        required_node<Button>(*this, n).set_disabled(added_to_party_);
    }
    // The original rules' sheet shows the portrait itself.
    show("PortraitPreview", portrait || (step == CreationStep::sheet && !original_sheet));
    if (!portrait)
    {
        show("PortraitZoom", false);
    }
    for (const auto *n : {"PortraitGender", "PortraitClass", "PortraitRace"})
    {
        required_node<Button>(*this, n).set_disabled(added_to_party_);
    }
    for (const auto *n : {"CombatHeadPrevious", "CombatHeadNext", "CombatHeadLabel", "BodyPrevious",
                          "BodyNext", "BodyLabel", "Size", "ColorTitle", "Color1Title",
                          "Color2Title", "PaletteHint", "ReadyLabel", "ActionLabel"})
    {
        show(n, icon);
    }
    for (int i = 0; i < 6; ++i)
    {
        for (const auto &stem : {std::string("Ability"), std::string("Dice"), std::string("Score"),
                                 std::string("BonusScore"), std::string("TotalScore")})
        {
            const bool srd_only = stem == "Dice" || stem == "BonusScore";
            required_node<Control>(*this, gs(stem + std::to_string(i)))
                .set_visible(stats && !(in_place && srd_only));
        }
        required_node<Control>(*this, gs("TotalScore" + std::to_string(i))).hide();
        required_node<Control>(*this, gs("Part" + std::to_string(i))).set_visible(icon);
        for (int bank = 0; bank < 2; ++bank)
        {
            required_node<Control>(*this,
                                   gs("Color" + std::to_string(bank) + "_" + std::to_string(i)))
                .set_visible(icon);
        }
    }
    for (int i = 0; i < 16; ++i)
    {
        required_node<Control>(*this, gs("Palette" + std::to_string(i))).set_visible(icon);
    }
    required_node<Label>(*this, "PageTitle")
        .set_text(i18n::text(steps[static_cast<unsigned>(step)]));
    std::string progress;
    unsigned ordinal = 0;
    const auto pages = creator_->pages();
    bool next_is_sheet = false;
    for (const auto page : pages)
    {
        progress += (page == step ? "> " : "  ") + std::to_string(++ordinal) + ". " +
                    i18n::utf8(page == CreationStep::character_class && buck_rogers()
                                   ? N_("Career")
                                   : steps[static_cast<unsigned>(page)]) +
                    "\n\n";
        if (page == step && ordinal < pages.size())
        {
            next_is_sheet = pages[ordinal] == CreationStep::sheet;
        }
    }
    required_node<Label>(*this, "PlainSteps/Steps").set_text(gs(progress));
    // Buck Rogers keeps its plain list; the D&D games number the steps on a line.
    required_node<Control>(*this, "PlainSteps").set_visible(buck_rogers());
    auto &step_list = required_node<Control>(*this, "StepList");
    step_list.set_visible(!buck_rogers());
    step_list.call("show_steps", steps_title(), steps_rules(), gs(progress), steps_name(),
                   steps_identity());
    // A character in the party is no longer the one these pages edit.
    required_node<Button>(*this, "Back")
        .set_disabled(step == CreationStep::race || added_to_party_);
    required_node<Button>(*this, "Back").set_text(i18n::text(N_("Back")));
    show("Next", step != CreationStep::sheet);
    if (campaign_)
    {
        auto &add = required_node<Button>(*this, "AddParty");
        add.set_visible(step == CreationStep::sheet && !added_to_party_);
        add.set_disabled(!creator_->reincarnating() && !campaign_->has_room_for_player_character());
        auto &save = required_node<Button>(*this, "AddPool");
        save.set_visible(step == CreationStep::sheet && !creator_->reincarnating());
        save.set_disabled(saved_to_pool_);
        const bool review = step == CreationStep::sheet && completed_ && !creator_->reincarnating();
        required_node<Control>(*this, "ReviewActions").set_visible(review);
        required_node<Button>(*this, "ReviewActions/Spells")
            .set_visible(review && presentation::has_spell_preparation(campaign_->rule_module(),
                                                                       completed_->sheet()));
        if (review)
        {
            required_node<Button>(*this, "Back").set_text(i18n::text(N_("Close")));
        }
    }
    required_node<Button>(*this, "Next")
        .set_text(i18n::text(next_is_sheet ? N_("Show character sheet") : N_("Next")));
    required_node<Button>(*this, "Next")
        .set_disabled((stats && !creator_->scores_assigned()) ||
                      (step == CreationStep::character_class &&
                       !rules::class_eligible(creator_->rules(), d, d.character_class)) ||
                      (step == CreationStep::training && !creator_->training_complete()) ||
                      (step == CreationStep::spell_choices && !creator_->spell_choices_complete()));
    update_name_feedback();
    required_node<Label>(*this, "Status").set_text(error_);
    std::string instructions;
    if (choosing)
    {
        const auto field = choice_field(step);
        const auto choices = listed_choices(field);
        auto *list = &required_node<ItemList>(*this, "Choices");
        list->clear();
        // Rendered empty, so a change of text size does not bring back the
        // Alignment step's text on another step.
        required_node<RichTextLabel>(*this, "Description").call("render", String());
        for (unsigned i = 0; i < choices.size(); ++i)
        {
            list->add_item(i18n::text(choices[i].label));
            // The original's race limits its classes, and its class the
            // alignments.
            if (in_place && step != CreationStep::race)
            {
                list->set_item_disabled(i, !creator_->rules().allows(d, field, choices[i].id));
            }
            else if (step == CreationStep::character_class)
            {
                list->set_item_disabled(
                    i, !rules::class_eligible(creator_->rules(), d, choices[i].id));
                list->set_item_tooltip(
                    i, i18n::format("Requires {requirements}",
                                    {{"requirements",
                                      i18n::requirements(
                                          creator_->rules().class_requirements(choices[i].id))}}));
            }
            // A class left over from earlier scores that no longer qualify is not chosen.
            if (choices[i].id == selection(d, field) && !list->is_item_disabled(i))
            {
                list->select(i);
                required_node<RichTextLabel>(*this, "Description")
                    .set_text(i18n::text(choices[i].description));
                if (step == CreationStep::race && !buck_rogers())
                {
                    show_race_page(choices[i]);
                }
            }
        }
        if (step == CreationStep::alignment)
        {
            required_node<RichTextLabel>(*this, "Description")
                .call("render", alignment_page_text());
        }
        if (explains_classes())
        {
            show_class_step();
        }
        instructions =
            step == CreationStep::character_class && in_place
                ? N_("Choose a class. The list shows the classes open to your race.")
            : step == CreationStep::alignment && in_place
                ? N_("Choose an alignment. Alignments in gray are not open to your class.")
            : step == CreationStep::character_class
                ? N_("Choose one starting class. The classes you checked on the last page are future goals, not extra levels.")
            : step == CreationStep::race
                ? N_("Name your character (up to 40 characters), then choose a race and gender.")
                : N_("Select an option, then continue.");
    }
    if (step == CreationStep::race)
    {
        auto *gender = &required_node<OptionButton>(*this, "Gender");
        gender->clear();
        const auto choices = creator_->rules().choices(CreationField::gender);
        for (unsigned i = 0; i < choices.size(); ++i)
        {
            gender->add_item(i18n::text(choices[i].label));
            if (choices[i].id == d.gender)
            {
                gender->select(i);
            }
        }
    }
    if (stats && in_place)
    {
        required_node<Button>(*this, "Roll")
            .set_text(i18n::text(d.rolled ? N_("Roll again") : N_("Roll")));
        instructions =
            N_("Roll the character. Roll again until you have one to keep, then continue.");
    }
    if (stats && !in_place)
    {
        const auto targets = creator_->rules().choices(CreationField::character_class);
        for (unsigned i = 0; i < targets.size(); ++i)
        {
            auto *check =
                &required_node<CheckBox>(*this, gs("Targets/Rows/Class" + std::to_string(i)));
            const auto requirements = creator_->rules().class_requirements(targets[i].id);
            check->set_text(i18n::text(targets[i].label));
            required_node<Label>(*this, gs("Targets/Rows/Requirements" + std::to_string(i)))
                .set_text(i18n::requirements(requirements));
            check->set_tooltip_text(
                i18n::text(targets[i].description) + "\n" +
                i18n::text(rules::class_eligible(creator_->rules(), d, targets[i].id)
                               ? N_("Requirements met.")
                               : N_("Not yet qualified. You may still plan for this class.")));
            check->set_pressed_no_signal(std::find(d.target_classes.begin(), d.target_classes.end(),
                                                   targets[i].id) != d.target_classes.end());
        }
        auto *background = &required_node<OptionButton>(*this, "Background");
        background->clear();
        const auto choices = creator_->rules().choices(CreationField::background);
        for (unsigned i = 0; i < choices.size(); ++i)
        {
            background->add_item(i18n::text(choices[i].label));
            if (choices[i].id == d.background)
            {
                background->select(i);
            }
        }
        auto *bonus = &required_node<OptionButton>(*this, "Bonus");
        bonus->clear();
        for (const auto &option : creator_->rules().adjustments(d.background))
        {
            bonus->add_item(i18n::adjustment(option));
        }
        bonus->select(d.adjustment);
        required_node<Button>(*this, "Roll")
            .set_text(i18n::text(d.rolled ? N_("Reroll all six") : N_("Roll all six")));
        required_node<Label>(*this, "SwapHint").set("autowrap_mode", autowrap_words);
        required_node<Label>(*this, "SwapHint")
            .set_text(i18n::text(
                N_("Fill all six boxes to continue.\nAssigned scores include bonuses.")));
        instructions =
            point_page
                ? N_("Adjust your scores within the point budget, then continue.")
                : N_("Choose a background and its bonuses, then assign each roll to an attribute.");
    }
    // The finished character's sheet, or one worked out from the draft.
    std::optional<CharacterSheet> drafted;
    const CharacterSheet *s = nullptr;
    if (completed_)
    {
        s = &completed_->sheet();
    }
    else if (creator_->scores_assigned())
    {
        s = &drafted.emplace(creator_->sheet());
    }
    if (stats && in_place)
    {
        show_rolled_character(s);
    }
    if (stats && !in_place)
    {
        // The assignment page shows only the dice and background adjustment.
        const auto assigned = creator_->unadjusted_roll();
        for (unsigned i = 0; i < 6; ++i)
        {
            const auto ability = rules::all_abilities[i];
            auto *b = &required_node<Button>(*this, gs("Ability" + std::to_string(i)));
            b->set_text(String(std::cmp_equal(selected_score_, i) ? "> " : "") +
                        i18n::text(i18n::ability_names[i]));
            b->set_disabled(!d.rolled);
            std::string dice;
            const bool unassigned =
                d.rolled &&
                std::find(d.assignment.begin(), d.assignment.end(), i) == d.assignment.end();
            if (unassigned)
            {
                // A chosen result is marked as a chosen attribute is.
                dice = (std::cmp_equal(selected_roll_, i) ? "> " : "") +
                       std::to_string(d.rolls[i].total());
            }
            auto &die = required_node<RichTextLabel>(*this, gs("Dice" + std::to_string(i)));
            die.set_text(gs("[center]" + dice + "[/center]"));
            // Only a result still to assign can be chosen with the keyboard.
            die.set_focus_mode(unassigned ? Control::FOCUS_ALL : Control::FOCUS_NONE);
            const auto score = creator_->rules().ability_score(assigned, ability);
            auto *score_box = &required_node<Button>(*this, gs("Score" + std::to_string(i)));
            score_box->set_text(score ? gs(std::to_string(*score)) : String());
            const bool unmet = rules::unmet_targets(creator_->rules(), assigned)[ability];
            const int change = score ? *score - d.rolls[d.assignment[ability]].total() : 0;
            score_box->call("configure_score", unmet, change);
            std::string modifier;
            if (score && change)
            {
                const auto backgrounds = creator_->rules().choices(CreationField::background);
                const auto found = std::find_if(backgrounds.begin(), backgrounds.end(),
                                                [&](const auto &choice)
                                                {
                                                    return choice.id == d.background;
                                                });
                modifier = i18n::utf8(found->label) + " (" + signed_number(change) + ")";
            }
            required_node<Label>(*this, gs("BonusScore" + std::to_string(i)))
                .set_text(gs(modifier));
            required_node<Label>(*this, gs("TotalScore" + std::to_string(i)))
                .set_text(s ? gs(std::to_string(s->scores[ability])) : String("--"));
        }
    }
    if (step == CreationStep::race && creator_->has_species_choices())
    {
        presentation::refresh_training_controls(
            *this, *creator_, presentation::guarded(this, &CharacterCreationView::training_toggled),
            {}, true);
    }
    if (step == CreationStep::training)
    {
        presentation::refresh_training_controls(
            *this, *creator_,
            presentation::guarded(this, &CharacterCreationView::training_toggled));
        instructions = N_("Choose the required training options. Back preserves your selections.");
    }
    static const opengold::rules::SpellChoices no_spells;
    if (step == CreationStep::spell_choices)
    {
        presentation::refresh_cantrip_controls(
            *this, *creator_, presentation::guarded(this, &CharacterCreationView::cantrip_toggled));
        auto *book = presentation::spell_rows(
            required_node<VBoxContainer>(*this, "SpellChoices/Rows"), "BookChoices");
        presentation::refresh_spell_groups(
            *book, creator_->spell_choice_options(), d.spells ? *d.spells : no_spells,
            presentation::guarded(this, &CharacterCreationView::creation_spell_toggled));
        presentation::equalize_choice_widths(required_node<Control>(*this, "SpellChoices"));
        instructions =
            d.spells && (d.character_class == "paladin" || d.character_class == "ranger")
                ? N_("Choose prepared spells. Unfilled choices remain pending; Back preserves your choices.")
            : d.spells && (d.character_class == "cleric" || d.character_class == "sorcerer" ||
                           d.character_class == "warlock" || d.character_class == "bard" ||
                           d.character_class == "druid")
                ? N_("Choose cantrips and prepared spells. Unfilled choices remain pending; Back preserves your choices.")
            : d.spells && d.character_class == "wizard"
                ? N_("Choose cantrips, spellbook entries and prepared spells. Back preserves your choices.")
            : d.spells
                ? N_("Choose the spells Magic Initiate teaches. Unfilled choices remain pending; Back preserves your choices.")
                : N_("Choose your available cantrips. Unfilled choices remain pending; Back preserves your selections.");
    }
    if (icon)
    {
        instructions = N_(
            "Select a part's Color-1 or Color-2, then a swatch. Watch both poses change. Absent parts are disabled.");
    }
    if (portrait)
    {
        instructions = new_portraits ? N_("Choose a portrait. Change a filter to see others.")
                                     : N_("Choose a head and a body for your portrait.");
    }
    refresh_portraits();
    // Counted as the portrait page counts its heads and bodies.
    required_node<Label>(*this, "CombatHeadLabel")
        .set_text(i18n::format(
            N_("Head {number} of {count}"),
            {{"number", a.combat_head + 1}, {"count", presentation::combat_palette::head_count}}));
    const auto body_group = combat_body_group(a.combat_body);
    required_node<Label>(*this, "BodyLabel")
        .set_text(i18n::format(N_("Body {number} of {count}"),
                               {{"number", static_cast<std::uint64_t>(body_group + 1)},
                                {"count", static_cast<std::uint64_t>(body_groups_.size())}}));
    auto *size = &required_node<OptionButton>(*this, "Size");
    size->clear();
    for (const auto *label : {N_("Size: Short"), N_("Size: Regular"), N_("Size: Large")})
    {
        size->add_item(i18n::text(label));
    }
    size->select(static_cast<int>(a.icon_size));
    refresh_art();
    if (icon)
    {
        const auto usage = art_->color_usage(a);
        // Equipment colors also apply to gear equipped later in the campaign.
        constexpr int weapon_part = 0, shield_part = 3;
        if (!usage.contains(color_bank_, color_part_) && color_part_ != weapon_part &&
            color_part_ != shield_part)
        {
            for (unsigned i = 0; i < 12; ++i)
            {
                if (usage.contains(i / 6, i % 6))
                {
                    color_bank_ = i / 6;
                    color_part_ = i % 6;
                    break;
                }
            }
        }
        required_node<Label>(*this, "PaletteHint")
            .set_text(i18n::format(
                "{part} / Color-{bank}: choose a color",
                {{"part", i18n::text(parts[color_part_])}, {"bank", color_bank_ + 1}}));
        for (int bank = 0; bank < 2; ++bank)
        {
            for (int part = 0; part < 6; ++part)
            {
                auto *button = &required_node<Button>(
                    *this, gs("Color" + std::to_string(bank) + "_" + std::to_string(part)));
                const bool selected = bank == color_bank_ && part == color_part_;
                const bool equipment = part == weapon_part || part == shield_part;
                const bool present = equipment || usage.contains(bank, part);
                button->set_disabled(!present);
                button->set_tooltip_text(i18n::text(
                    equipment && rendered_equipment_body_ == 0
                        ? N_("Choose a swatch to recolor this part when it is equipped in combat.")
                    : present
                        ? N_("Choose a swatch to recolor this part in the combat preview.")
                        : N_("This part is not present in either pose. Choose another head or body to use it.")));
                button->set_text(present ? String(selected ? "> " : "") +
                                               i18n::text(colors[a.colors[bank][part]])
                                         : i18n::text("Not present"));
                button->call("configure_part_index", a.colors[bank][part], selected);
            }
        }
    }
    // Stacked, the page scrolls, so the sheet and a race's facts show all
    // their rows rather than scrolling in a box of their own
    // (large_text_form.gd).
    required_node<RichTextLabel>(*this, "Description")
        .set_meta("form_full_height",
                  step == CreationStep::sheet || step == CreationStep::alignment ||
                      (step == CreationStep::race && !buck_rogers()));
    // The original D&D games show nothing beside a race's facts, which take
    // the page's width (creation_column_layout.gd).
    required_node<RichTextLabel>(*this, "Description")
        .set_meta("race_full_width", step == CreationStep::race && original_dnd());
    if (step == CreationStep::sheet)
    {
        instructions = N_("Review your character before adding it to the party.");
        if (original_sheet)
        {
            original_sheet_page.call("present", presentation::character_sheet_data(
                                                    presentation::character_sheet::character_sheet(
                                                        campaign_->rule_module(), *completed_),
                                                    images_[0], images_[1], images_[2]));
        }
        else if (classic_sheet)
        {
            sheet_page.call("present", presentation::creation_sheet_data(campaign_->rule_module(),
                                                                         *completed_));
        }
        else
        {
            required_node<RichTextLabel>(*this, "Description")
                .call("render", presentation::sheet_text(application_settings(*this),
                                                          campaign_->rule_module(), *completed_));
        }
    }
    required_node<Label>(*this, "Instructions").set_text(i18n::text(instructions));
    // The party waits while a new body is made.
    required_node<Button>(*this, "Party").set_visible(!creator_->reincarnating());
    if (creator_->reincarnating())
    {
        // Only the species' choices change on the race page.
        auto *list = &required_node<ItemList>(*this, "Choices");
        const auto races = creator_->rules().choices(CreationField::race);
        for (unsigned i = 0; i < races.size() && step == CreationStep::race; ++i)
        {
            list->set_item_disabled(i, races[i].id != d.race);
        }
        required_node<OptionButton>(*this, "Gender").set_disabled(true);
        auto *name = &required_node<LineEdit>(*this, "Name");
        name->set_text(String::utf8(d.name.c_str()));
        name->set_editable(false);
        required_node<Button>(*this, "Restart").set_text(i18n::text(N_("Cancel")));
        required_node<Button>(*this, "AddParty").set_text(i18n::text(N_("Reincarnate")));
        String species;
        for (const auto &race : races)
        {
            if (race.id == d.race)
            {
                species = i18n::text(race.label);
            }
        }
        if (step == CreationStep::race)
        {
            required_node<Label>(*this, "Instructions")
                .set_text(i18n::format(
                    N_("{name} returns in a new body: {species}. Make the species' choices, then continue."),
                    {{"name", String::utf8(d.name.c_str())}, {"species", species}}));
        }
        else if (step == CreationStep::spell_choices)
        {
            required_node<Label>(*this, "Instructions")
                .set_text(i18n::text(N_("Choose the spells Magic Initiate teaches.")));
        }
        else if (step == CreationStep::sheet)
        {
            required_node<Label>(*this, "Instructions")
                .set_text(i18n::text(N_("Review the new body, then cast Reincarnate.")));
        }
    }
    // The portrait page names the character's race, gender and class so a
    // matching portrait is easy to find.
    required_node<Label>(*this, "PortraitIdentity")
        .set_text(i18n::format("Your character: {race} / {gender} / {class}",
                               {{"race", chosen_label(CreationField::race)},
                                {"gender", chosen_label(CreationField::gender)},
                                {"class", chosen_label(CreationField::character_class)}}));
    if (stats && !in_place && !point_page)
    {
        required_node<Button>(*this, "Next").set_text(i18n::text(N_("Adjust scores")));
    }
    if (point_page)
    {
        if (!d.rolled)
        {
            creation_difficulty_ = settings::difficulty();
        }
        required_node<Button>(*this, "Next").set_disabled(!creator_->allocation_complete());
        show_attributes(s);
    }
    refresh_buck_rogers(step);
    layout();
    queue_redraw();
}

void CharacterCreationView::modify_on_roll()
{
    if (!creator_ || !buck_rogers() || !creator_->rules().modify_while_made() ||
        !creator_->draft().rolled)
    {
        return;
    }
    // The kit's roll shows no name: creation asks for it next (create.c).
    required_node<ModifyCharacterDialog>(*this, "ModifyModal")
        .open({campaign_->character_rules(),
               creator_->draft(),
               false,
               {},
               [this](const rules::CharacterDraft &draft)
               {
                   creator_->modify(draft);
                   refresh();
               }});
}

bool CharacterCreationView::rolls_in_place() const
{
    return creator_ &&
           creator_->rules().ability_generation() == rules::AbilityGeneration::rolled_in_place;
}

bool CharacterCreationView::original_dnd() const
{
    return rolls_in_place() && !buck_rogers();
}

void CharacterCreationView::show_race_page(const rules::CreationChoice &race)
{
    auto &description = required_node<RichTextLabel>(*this, "Description");
    if (!original_dnd())
    {
        description.call("render", presentation::srd_species_page(race.description, race.id));
        return;
    }
    const auto &rules = creator_->rules();
    const auto named = original::race_of_choice(race.id);
    const auto aging = original::aging_named(rules.game_setting());
    if (named && aging)
    {
        description.call("render",
                         presentation::original_race_page(race.description, *named,
                                                          original::game_of(rules.identity()),
                                                          *aging));
    }
}

String CharacterCreationView::chosen_label(CreationField field) const
{
    const auto &d = creator_->draft();
    for (const auto &choice : creator_->rules().choices(field))
    {
        if (choice.id == selection(d, field))
        {
            return i18n::text(choice.label);
        }
    }
    return String();
}

// The original D&D games name the character in the step list on every step:
// its name, race and gender, plus its class once the player reaches it.
String CharacterCreationView::steps_name() const
{
    return original_dnd() ? gs(creator_->draft().name) : String();
}

String CharacterCreationView::steps_identity() const
{
    if (!original_dnd())
    {
        return String();
    }
    const auto &pages = creator_->pages();
    const auto reached = [&](CreationStep page)
    {
        const auto at = std::ranges::find(pages, page);
        return at != pages.end() &&
               at <= std::ranges::find(pages, creator_->step());
    };
    const auto race = chosen_label(CreationField::race);
    const auto gender = chosen_label(CreationField::gender);
    const auto identity =
        reached(CreationStep::character_class)
            ? i18n::format(
                  N_("{race} {class}"),
                  {{"race", race}, {"class", chosen_label(CreationField::character_class)}})
            : race;
    return i18n::format(N_("{identity} · {gender}"), {{"identity", identity}, {"gender", gender}});
}

// The original rules' roll: each score where it fell, Strength's percentile
// at 18, and the Hit Points, age and gold that came with it.
void CharacterCreationView::show_rolled_character(const CharacterSheet *sheet)
{
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto ability = rules::all_abilities[i];
        auto &name = required_node<Button>(*this, gs("Ability" + std::to_string(i)));
        name.set_text(i18n::text(i18n::ability_names[i]));
        name.set_disabled(true);
        auto &score = required_node<Button>(*this, gs("Score" + std::to_string(i)));
        score.set_text(sheet ? i18n::original_score(*sheet, ability) : String());
        score.set_tooltip_text(String());
        score.call("configure_score", false, 0);
    }
    const bool rolled = sheet && sheet->original;
    // One line beside Roll; the SRD's hint wraps by words (refresh()). By name:
    // the game's Godot class list leaves TextServer out.
    required_node<Label>(*this, "SwapHint").set("autowrap_mode", autowrap_off);
    String summary;
    if (rolled)
    {
        const auto rates = campaign_->coin_rates();
        const Purse coins{0,
                          0,
                          0,
                          static_cast<std::uint32_t>(std::max(sheet->original->gold, 0)),
                          static_cast<std::uint32_t>(std::max(sheet->original->platinum, 0)),
                          0,
                          0};
        summary = i18n::format(krynn_game(original::game_of(sheet->identity))
                                   ? N_("Hit Points {hp}   Age {age}   Steel {amount}")
                                   : N_("Hit Points {hp}   Age {age}   Gold {amount}"),
                               {{"hp", sheet->hit_points},
                                {"age", sheet->original->age},
                                {"amount", gold_value(coins, rates)}});
    }
    required_node<Label>(*this, "SwapHint").set_text(summary);
}

void CharacterCreationView::_draw()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  draw_view();
                              });
}

void CharacterCreationView::report_failure(const std::exception &failure)
{
    error_ = i18n::text(failure.what());
    required_node<Label>(*this, "Status").set_text(error_);
}

void CharacterCreationView::draw_view()
{
    const auto step = record_portrait_ ? CreationStep::portrait
                      : creator_       ? creator_->step()
                                       : CreationStep::race;
    required_node<Control>(*this, "CreationCanvas")
        .call("set_images", images_[1], images_[2],
              creator_ && step == CreationStep::attributes && !rolls_in_place(),
              creator_ && step == CreationStep::combat_icon && !buck_rogers(),
              creator_ && step == CreationStep::race && !original_dnd() ? race_portrait_
                                                                         : Ref<ImageTexture>(),
              creator_ && creator_->appearance().icon_size == por::IconSize::large);
}

void CharacterCreationView::redraw_after_refusal()
{
    const auto refusal = error_;
    try
    {
        refresh();
    }
    catch (const std::exception &)
    {
        // The page cannot be drawn from the character either; the refusal's
        // message stays.
    }
    error_ = refusal;
    required_node<Label>(*this, "Status").set_text(error_);
}

void CharacterCreationView::target_toggled(bool selected, int index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->target_class(
                creator_->rules().choices(CreationField::character_class).at(index).id, selected);
        });
}

void CharacterCreationView::creation_spell_toggled(bool selected, String group, String option)
{
    if (refreshing_ || !creator_)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->spell_choice({.group = group.utf8().get_data(),
                                    .option = option.utf8().get_data(),
                                    .selected = selected});
        });
}

void CharacterCreationView::cantrip_toggled(bool selected, String option)
{
    if (refreshing_ || !creator_ || creator_->step() != CreationStep::spell_choices)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->cantrip_choice(option.utf8().get_data(), selected);
        });
}

void CharacterCreationView::training_toggled(bool selected, String group, String option)
{
    // The training page, or a species' choices on the race page.
    if (refreshing_ || !creator_ ||
        (creator_->step() != CreationStep::training && creator_->step() != CreationStep::race))
    {
        return;
    }
    // A radio button turning off only means another of its group was chosen,
    // and that choice replaces it.
    if (!selected)
    {
        const auto groups = creator_->training_options();
        const auto found = std::find_if(groups.begin(), groups.end(),
                                        [&](const auto &g)
                                        {
                                            return g.id == group.utf8().get_data();
                                        });
        if (found != groups.end() &&
            found->control == opengold::rules::TrainingChoiceControl::single_selection)
        {
            return;
        }
    }
    perform(
        [&]
        {
            creator_->training_choice({.group = group.utf8().get_data(),
                                       .option = option.utf8().get_data(),
                                       .selected = selected});
            if (group.ends_with(":size"))
            {
                recommend_icon_size();
            }
        });
}

void CharacterCreationView::next()
{
    if (skill_points_unspent())
    {
        ask_to_leave_skills();
        return;
    }
    if (training_open_)
    {
        perform(
            [&]
            {
                if (!training_on_skills_)
                {
                    training_on_skills_ = true;
                    return;
                }
                finish_buck_rogers_training();
            });
        return;
    }
    perform(
        [&]
        {
            if (creator_->step() == CreationStep::attributes && !rolls_in_place() &&
                !adjusting_assigned_ && creator_->uses_attribute_points() &&
                creator_->scores_assigned())
            {
                adjusting_assigned_ = true;
                return;
            }
            creator_->next();
            adjusting_assigned_ = false;
            if (creator_->step() == CreationStep::sheet)
            {
                completed_ = creator_->create_character();
                completed_spell_plan_.reset();
                saved_to_pool_ = false;
            }
            selected_score_ = -1;
            selected_roll_ = -1;
        });
}

void CharacterCreationView::back()
{
    if (record_portrait_)
    {
        return_to_character_record();
        return;
    }
    perform(
        [&]
        {
            if (training_open_)
            {
                training_on_skills_ = false;
                return;
            }
            if (adjusting_assigned_)
            {
                adjusting_assigned_ = false;
                return;
            }
            creator_->back();
            adjusting_assigned_ = !rolls_in_place() &&
                                  creator_->step() == CreationStep::attributes &&
                                  creator_->uses_attribute_points();
            completed_.reset();
            selected_score_ = -1;
            selected_roll_ = -1;
        });
}

void CharacterCreationView::restart()
{
    // While reincarnating, the button cancels the spell.
    if (reincarnation_)
    {
        perform(
            [&]
            {
                leave_reincarnation();
            });
        return;
    }
    perform(
        [&]
        {
            creator_->restart();
            adjusting_assigned_ = false;
            completed_.reset();
            added_to_party_ = false;
            portrait_chosen_ = false;
            original_chosen_ = false;
            original_portrait_of_.clear();
            recommend_portrait();
            required_node<LineEdit>(*this, "Name").set_text("");
            selected_score_ = -1;
            selected_roll_ = -1;
        });
}

void CharacterCreationView::choice_selected(std::int64_t index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            const auto f = choice_field(creator_->step());
            creator_->select(f, listed_choices(f).at(index).id);
            if (f == CreationField::race || f == CreationField::character_class)
            {
                recommend_portrait();
            }
            if (f == CreationField::race)
            {
                show_race_portrait(true);
                recommend_icon_size();
            }
        });
}

void CharacterCreationView::gender_selected(std::int64_t index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->select(CreationField::gender,
                             creator_->rules().choices(CreationField::gender).at(index).id);
            recommend_portrait();
            show_race_portrait(true);
        });
}

void CharacterCreationView::background_selected(std::int64_t index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->select(CreationField::background,
                             creator_->rules().choices(CreationField::background).at(index).id);
        });
}

void CharacterCreationView::bonus_selected(std::int64_t index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            creator_->select_adjustment(static_cast<unsigned>(index));
        });
}

void CharacterCreationView::roll()
{
    perform(
        [&]
        {
            if (!buck_rogers() && !creator_->draft().rolled)
            {
                creation_difficulty_ = settings::difficulty();
                creator_->enable_attribute_points(creation_difficulty_);
            }
            creator_->roll();
            adjusting_assigned_ = false;
            selected_score_ = -1;
            selected_roll_ = -1;
        });
}

void CharacterCreationView::score_selected(int index)
{
    // The original rules keep each roll in its place; nothing is placed before the roll.
    if (rolls_in_place() || !creator_->draft().rolled)
    {
        return;
    }
    perform(
        [&]
        {
            if (selected_roll_ >= 0)
            {
                creator_->assign_roll(static_cast<unsigned>(selected_roll_),
                                      static_cast<rules::Ability>(index));
                selected_roll_ = -1;
                selected_score_ = -1;
            }
            else if (selected_score_ < 0)
            {
                selected_score_ = index;
            }
            else
            {
                creator_->swap_scores(static_cast<rules::Ability>(selected_score_),
                                      static_cast<rules::Ability>(index));
                selected_score_ = -1;
            }
        });
}

// A rolled result is chosen by clicking it, or with Enter or Space while it
// has focus; a drag that starts on it is not a click.
void CharacterCreationView::dice_input(const Ref<InputEvent> &event, int index)
{
    const Ref<InputEventMouseButton> click = event;
    const bool clicked = click.is_valid() &&
                         click->get_button_index() == MouseButton::MOUSE_BUTTON_LEFT &&
                         !click->is_pressed();
    if (!clicked && !event->is_action_pressed("ui_accept"))
    {
        return;
    }
    required_node<Control>(*this, gs("Dice" + std::to_string(index))).accept_event();
    roll_selected(index);
}

// Choosing a result readies it for the next attribute chosen; choosing it
// again puts it back.
void CharacterCreationView::roll_selected(int index)
{
    if (rolls_in_place() || !creator_->draft().rolled)
    {
        return;
    }
    perform(
        [&]
        {
            selected_roll_ = selected_roll_ == index ? -1 : index;
            selected_score_ = -1;
        });
}

void CharacterCreationView::update_name_feedback()
{
    auto &name = required_node<LineEdit>(*this, "Name");
    auto &next_button = required_node<Button>(*this, "Next");
    const bool on_name_page = creator_->step() == CreationStep::race;
    const bool missing_name = on_name_page && creator_->draft().name.empty();
    name.set_theme_type_variation(missing_name ? "RequiredLineEdit" : "");
    next_button.set_tooltip_text(missing_name ? i18n::text(N_("Enter a character name"))
                                              : String());
    if (on_name_page)
    {
        next_button.set_disabled(missing_name || !creator_->species_complete());
    }
}

void CharacterCreationView::name_changed(String value)
{
    if (!creator_ || fatal_ || refreshing_)
    {
        return;
    }
    try
    {
        creator_->name(value.utf8().get_data());
        // Keep Godot in charge of the active edit, including the caret,
        // selection and input composition. Only redraw the name's dependents.
        error_ = "";
        update_name_feedback();
        required_node<Control>(*this, "StepList").call("show_name", steps_name());
        required_node<Label>(*this, "Status").set_text(error_);
    }
    catch (const std::exception &e)
    {
        report_failure(e);
    }
}

void CharacterCreationView::combat_part(int part, int direction)
{
    perform(
        [&]
        {
            auto a = creator_->appearance();
            if (part == 0)
            {
                constexpr auto heads = presentation::combat_palette::head_count;
                a.combat_head = static_cast<unsigned>(
                    (static_cast<int>(a.combat_head) + direction + heads) % heads);
            }
            else
            {
                // Bodies that differ only in their weapon or shield are one choice.
                const auto groups = static_cast<int>(body_groups_.size());
                const auto next =
                    (static_cast<int>(combat_body_group(a.combat_body)) + direction + groups) %
                    groups;
                a.combat_body = body_groups_[static_cast<std::size_t>(next)].front();
            }
            creator_->appearance(a);
        });
}

std::size_t CharacterCreationView::combat_body_group(unsigned body) const
{
    const auto found =
        std::find_if(body_groups_.begin(), body_groups_.end(),
                     [&](const auto &group)
                     {
                         return std::find(group.begin(), group.end(), body) != group.end();
                     });
    if (found == body_groups_.end())
    {
        throw std::runtime_error("Unknown combat body");
    }
    return static_cast<std::size_t>(found - body_groups_.begin());
}

void CharacterCreationView::size_selected(std::int64_t index)
{
    if (refreshing_)
    {
        return;
    }
    perform(
        [&]
        {
            auto a = creator_->appearance();
            a.icon_size = static_cast<por::IconSize>(index);
            creator_->appearance(a);
        });
}

void CharacterCreationView::color_selected(int bank, int part)
{
    perform(
        [&]
        {
            color_bank_ = bank;
            color_part_ = part;
        });
}

void CharacterCreationView::palette_selected(int index)
{
    perform(
        [&]
        {
            auto a = creator_->appearance();
            a.colors[color_bank_][color_part_] = index;
            creator_->appearance(a);
        });
}

void CharacterCreationView::capture(const char *name)
{
    if (!capture_)
    {
        return;
    }
    const auto path = presentation::path_from_godot(
        ProjectSettings::get_singleton()->globalize_path(gs(std::string("user://checks/") + name)));
    std::filesystem::create_directories(path.parent_path());
    const auto image = get_viewport()->get_texture()->get_image();
    if (image.is_null() || image->save_png(gs(opengold::path_text(path))) != OK)
    {
        throw std::runtime_error("Character capture failed");
    }
}

void CharacterCreationView::_process(double delta)
{
    if (equipment_art_check_)
    {
        try
        {
            if (++check_frames_ % 4 == 0)
            {
                equipment_art_check();
            }
            if (check_frames_ > 160)
            {
                throw std::runtime_error("Equipment artwork check timed out");
            }
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr("Equipment artwork check failed: ", gs(e.what()));
            equipment_art_check_ = false;
            get_tree()->quit(1);
        }
        return;
    }
    if (advancement_check_ || advancement_review_)
    {
        try
        {
            advancement_check();
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr("Advancement check failed: ", gs(e.what()));
            advancement_check_ = advancement_review_ = false;
            get_tree()->quit(1);
        }
        return;
    }
    if (save_capture_frames_)
    {
        try
        {
            capture_save_ui();
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr(gs(e.what()));
            get_tree()->quit(1);
        }
        return;
    }
    if (save_read_check_)
    {
        try
        {
            load_checkpoint_check();
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr("Save restart check failed: ", gs(e.what()));
            get_tree()->quit(1);
        }
        save_read_check_ = false;
        return;
    }
    try
    {
        if (campaign_)
        {
            update_party_navigation();
            refresh_advancement_arrows();
            update_autosave(delta);
        }
        if (expedition_check_)
        {
            expedition_check();
            return;
        }
        if (reincarnate_check_)
        {
            reincarnate_check();
            return;
        }
    }
    catch (const std::exception &e)
    {
        error_ = i18n::text(e.what());
        UtilityFunctions::push_error(error_);
        if (expedition_check_ || party_check_ || defeat_check_ || reincarnate_check_)
        {
            get_tree()->quit(1);
            return;
        }
        required_node<Button>(*this, "ReturnParty").set_tooltip_text(error_);
        return;
    }
    if (defeat_check_ && !Engine::get_singleton()->is_editor_hint())
    {
        try
        {
            defeat_check();
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr("Defeat check failed: ", gs(e.what()));
            defeat_check_ = false;
            get_tree()->quit(1);
        }
        return;
    }
    if (party_check_ && !Engine::get_singleton()->is_editor_hint())
    {
        try
        {
            if (++check_frames_ % 4 == 0)
            {
                party_check();
            }
            if (check_frames_ > 3000)
            {
                throw std::runtime_error("Party check timed out");
            }
        }
        catch (const std::exception &e)
        {
            UtilityFunctions::printerr("Party check failed: ", gs(e.what()));
            party_check_ = false;
            get_tree()->quit(1);
        }
        return;
    }
    if (!checking_ || Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    try
    {
        if (fatal_ || !error_.is_empty())
        {
            throw std::runtime_error(error_.utf8().get_data());
        }
        if (++check_frames_ % 4 == 0)
        {
            check_run();
        }
        if (check_frames_ > 400 + portraits_->entries().size() * 4)
        {
            throw std::runtime_error("Character UI check timed out");
        }
    }
    catch (const std::exception &e)
    {
        UtilityFunctions::printerr("Character UI check failed at stage ", check_stage_, ": ",
                                   gs(e.what()));
        checking_ = false;
        get_tree()->quit(1);
    }
}

void CharacterCreationView::check_run()
{
    if (check_stage_ == 7 && drag_check_stage_ < 12)
    {
        const auto group = drag_check_stage_ / 4, phase = drag_check_stage_ % 4;
        const auto source = required_node<Control>(*this, group == 0   ? "Dice0"
                                                          : group == 1 ? "Dice1"
                                                                       : "Score3")
                                .get_global_rect()
                                .get_center();
        const auto target = required_node<Control>(*this, group == 0 ? "Score3" : "Score1")
                                .get_global_rect()
                                .get_center();
        if (phase == 0 || phase == 2)
        {
            Ref<InputEventMouseButton> event;
            event.instantiate();
            const auto p = phase == 0 ? source : target;
            event->set_position(p);
            event->set_global_position(p);
            event->set_button_index(MouseButton::MOUSE_BUTTON_LEFT);
            event->set_pressed(phase == 0);
            get_viewport()->push_input(event, true);
        }
        else if (phase == 1)
        {
            Ref<InputEventMouseMotion> event;
            event.instantiate();
            event->set_position(target);
            event->set_global_position(target);
            event->set_relative(target - source);
            event->set_button_mask(MouseButtonMask::MOUSE_BUTTON_MASK_LEFT);
            get_viewport()->push_input(event, true);
        }
        else
        {
            const auto &assigned = creator_->draft().assignment;
            if (group == 0 &&
                (assigned[Ability::intelligence] != 0 || assigned[Ability::strength] != 6))
            {
                throw std::runtime_error("Mouse drag did not fill only the target ability box");
            }
            if (group == 0)
            {
                const auto raw = creator_->draft().rolls[0].total();
                required_node<OptionButton>(*this, "Background").emit_signal("item_selected", 0);
                if (required_node<Button>(*this, "Score3").get_text() !=
                    gs(std::to_string(raw + 2)))
                {
                    throw std::runtime_error(
                        "Background selector did not refresh the assigned score");
                }
                required_node<OptionButton>(*this, "Bonus").emit_signal("item_selected", 2);
                if (required_node<Button>(*this, "Score3").get_text() !=
                        gs(std::to_string(raw + 1)) ||
                    !required_node<Button>(*this, "Score0").get_text().is_empty())
                {
                    throw std::runtime_error(
                        "Bonus selector did not refresh partial scores correctly");
                }
                required_node<OptionButton>(*this, "Background").emit_signal("item_selected", 3);
                required_node<OptionButton>(*this, "Bonus").emit_signal("item_selected", 1);
            }
            if (group == 1 && assigned[Ability::dexterity] != 1)
            {
                throw std::runtime_error("Second dice assignment failed");
            }
            if (group == 2 &&
                (assigned[Ability::dexterity] != 0 || assigned[Ability::intelligence] != 1))
            {
                throw std::runtime_error("Dragging between filled boxes failed to swap scores");
            }
            if (can_drop_roll({}, String("invalid"), 0))
            {
                throw std::runtime_error("Invalid drag data accepted");
            }
            if (group == 2)
            {
                for (unsigned i : {0u, 2u, 4u, 5u})
                {
                    Dictionary data;
                    data["opengold_ability_roll"] = i == 0 ? 2 : i == 2 ? 3 : i;
                    drop_roll({}, data, i);
                }
            }
        }
        ++drag_check_stage_;
        return;
    }
    if (check_stage_ == 14 && modal_check_stage_ < 7)
    {
        if (modal_check_stage_ == 0)
        {
            required_node<Button>(*this, "Modifiers").emit_signal("pressed");
            if (!required_node<Window>(*this, "ModifiersModal").is_visible() ||
                !required_node<RichTextLabel>(*this, "ModifiersModal/Text")
                     .get_text()
                     .contains("Dwarven Toughness"))
            {
                throw std::runtime_error("Modifier modal failed");
            }
            const auto text = required_node<RichTextLabel>(*this, "ModifiersModal/Text").get_text();
            if (text.contains("(Score - 10)") || !text.contains("Ability score adjustments"))
            {
                throw std::runtime_error("Ability adjustments still include derived save bonuses");
            }
            for (unsigned i = 0; i < 6; ++i)
            {
                const auto &s = completed_->sheet();
                const auto ability = rules::all_abilities[i];
                const auto heading = "[b]" + std::string(i18n::ability_names[i]) + "[/b]\n";
                if (s.bonuses[ability] == 0)
                {
                    if (text.contains(gs(heading)))
                    {
                        throw std::runtime_error("Unadjusted ability shown in modifiers");
                    }
                }
                else if (!text.contains(gs(
                             heading + "Rolled score: " + std::to_string(s.base[ability]) + "\n" +
                             s.background + " background (" + signed_number(s.bonuses[ability]) +
                             ")\nFinal score: " + std::to_string(s.scores[ability]))))
                {
                    throw std::runtime_error("Adjustment lines do not match approved format");
                }
            }
        }
        else if (modal_check_stage_ == 1)
        {
            if (capture_)
            {
                const auto image =
                    required_node<Window>(*this, "ModifiersModal").get_texture()->get_image();
                if (image.is_valid())
                {
                    image->save_png(ProjectSettings::get_singleton()->globalize_path(
                        "user://checks/character-modifiers.png"));
                }
            }
            required_node<Button>(*this, "ModifiersModal/Close").emit_signal("pressed");
        }
        else if (modal_check_stage_ == 2)
        {
            if (required_node<Window>(*this, "ModifiersModal").is_visible())
            {
                throw std::runtime_error("Modifier modal did not close");
            }
        }
        else if (modal_check_stage_ == 3)
        {
            required_node<Button>(*this, "SavingThrows").emit_signal("pressed");
            const auto text =
                required_node<RichTextLabel>(*this, "SavingThrowsModal/Text").get_text();
            if (!required_node<Window>(*this, "SavingThrowsModal").is_visible() ||
                !text.contains("Strength save:") ||
                !text.contains("Fighter saving throw proficiency"))
            {
                throw std::runtime_error("Saving throw modal omitted sources");
            }
        }
        else if (modal_check_stage_ == 4)
        {
            if (capture_)
            {
                const auto image =
                    required_node<Window>(*this, "SavingThrowsModal").get_texture()->get_image();
                if (image.is_valid())
                {
                    image->save_png(ProjectSettings::get_singleton()->globalize_path(
                        "user://checks/character-saving-throws.png"));
                }
            }
            auto *dc = &required_node<LineEdit>(*this, "SavingThrowsModal/DC");
            const auto edit = [&](const char *value)
            {
                dc->set_text(value);
                dc->emit_signal("text_changed", String(value));
                return required_node<RichTextLabel>(*this, "SavingThrowsModal/Text").get_text();
            };
            if (!edit("999").contains("Cannot reach this DC") ||
                !edit("1").contains("Any d20 roll saves") ||
                !edit("").contains("Enter a whole-number") ||
                !edit("abc").contains("Enter a whole-number") ||
                !edit("0").contains("Enter a whole-number"))
            {
                throw std::runtime_error("Saving throw DC changes failed");
            }
            const int needed =
                srd5::minimum_save_roll(15, completed_->sheet().saving_throws[Ability::strength]);
            if (!edit("15").contains(gs("Roll " + std::to_string(needed) + " or higher")))
            {
                throw std::runtime_error("Saving throw DC did not restore");
            }
        }
        else if (modal_check_stage_ == 5)
        {
            required_node<Button>(*this, "SavingThrowsModal/Close").emit_signal("pressed");
        }
        else if (required_node<Window>(*this, "SavingThrowsModal").is_visible())
        {
            throw std::runtime_error("Saving throw modal did not close");
        }
        ++modal_check_stage_;
        return;
    }
    const auto click = [&](Vector2 position)
    {
        for (bool pressed : {true, false})
        {
            Ref<InputEventMouseButton> event;
            event.instantiate();
            event->set_position(position);
            event->set_global_position(position);
            event->set_button_index(MouseButton::MOUSE_BUTTON_LEFT);
            event->set_pressed(pressed);
            get_viewport()->push_input(event, true);
        }
    };
    const auto press = [&](const char *name)
    {
        auto *button = &required_node<Button>(*this, name);
        if (!button->is_visible_in_tree() || button->is_disabled())
        {
            throw std::runtime_error(std::string("Unavailable button: ") + name);
        }
        required_node<Node>(*this, "LargeTextForm").call("reveal", button);
        click(button->get_global_rect().get_center());
    };
    const auto select_size = [&](por::IconSize size)
    {
        auto *sizes = &required_node<OptionButton>(*this, "Size");
        if (!sizes->is_visible_in_tree())
        {
            throw std::runtime_error("Size must be on Combat appearance");
        }
        sizes->select(static_cast<int>(size));
        sizes->emit_signal("item_selected", static_cast<int>(size));
    };
    const auto choose = [&](CreationField field, const char *id)
    {
        const auto choices = listed_choices(field);
        if (field == CreationField::gender)
        {
            auto *gender = &required_node<OptionButton>(*this, "Gender");
            if (!gender->is_visible_in_tree())
            {
                throw std::runtime_error("Gender must be on Race & Gender");
            }
            for (unsigned i = 0; i < choices.size(); ++i)
            {
                if (choices[i].id == id)
                {
                    gender->emit_signal("item_selected", i);
                    return;
                }
            }
        }
        for (unsigned i = 0; i < choices.size(); ++i)
        {
            if (choices[i].id == id)
            {
                auto *list = &required_node<ItemList>(*this, "Choices");
                click(list->get_global_position() + list->get_item_rect(i).get_center());
                return;
            }
        }
        throw std::runtime_error("Missing UI choice");
    };
    // The portrait picker is checked on its own page, after combat appearance.
    const bool on_portraits = creator_->step() == CreationStep::portrait;
    if (on_portraits && check_head_ < portraits_->entries().size())
    {
        if (check_head_ == 0)
        {
            // Arriving here, the filters show the character's gender and race,
            // of every class; the walk below clears them to step through all.
            const auto &d = creator_->draft();
            if (filtered_portraits_.empty() ||
                required_node<OptionButton>(*this, "PortraitClass").get_selected() != 0)
            {
                throw std::runtime_error(
                    "Portrait filters must start at the character's gender and race");
            }
            for (const auto index : filtered_portraits_)
            {
                const auto &shown = portraits_->entries().at(index);
                if (!PortraitCatalog::same(shown.gender, d.gender) ||
                    !PortraitCatalog::same(shown.race, d.race))
                {
                    throw std::runtime_error(
                        "Portrait filters must start at the character's gender and race");
                }
            }
            for (const auto *name : {"PortraitGender", "PortraitRace"})
            {
                auto *filter = &required_node<OptionButton>(*this, name);
                filter->select(0);
                filter->emit_signal("item_selected", 0);
            }
            portrait_selected(0);
        }
        const auto &p = portraits_->entries()[check_head_];
        const auto file = portraits_->file_path(p.filename);
        const bool has_small_copy = !PortraitCatalog::small_copy(file).is_empty();
        // The checkout has small copies. Installed packs can already supply
        // smaller images whose actual size the zoom needs to preserve.
        if (creator_->appearance().portrait != p.filename || images_[0].is_null() ||
            images_[0]->get_width() <= 0 ||
            (has_small_copy && images_[0]->get_width() != PortraitCatalog::small_copy_size))
        {
            throw std::runtime_error("Portrait navigation or its picture failed");
        }

        if (check_head_ == 0)
        {
            auto &zoom = required_node<Control>(*this, "PortraitZoom");
            zoom.call("open", file, String());
            const Ref<Texture2D> shown =
                required_node<TextureRect>(*this, "PortraitZoom/Image").get_texture();
            const auto full = godot::Image::load_from_file(file);
            if (shown.is_null() || full.is_null() || shown->get_size() != Vector2(full->get_size()))
            {
                throw std::runtime_error("The portrait zoom must show the full-size file");
            }
            zoom.hide();
        }
        ++check_head_;
        // The walk already decodes every file at full size, so the sheet's
        // thumbnails of them would decode each a second time. Its first ones
        // are enough to show that it makes them.
        constexpr std::size_t first_thumbnails = 8;
        auto &sheet = required_node<Control>(*this, "PortraitScroll/PortraitSheet");
        sheet.set_process(check_head_ < first_thumbnails);
        portrait_part(1);
        return;
    }
    if (on_portraits && check_default_ == 0)
    {
        // Whatever ended the walk above, the sheet makes thumbnails again.
        required_node<Control>(*this, "PortraitScroll/PortraitSheet").set_process(true);

        const auto before = creator_->appearance();
        const auto draft = creator_->draft();
        auto *gender_filter = &required_node<OptionButton>(*this, "PortraitGender");
        auto *class_filter = &required_node<OptionButton>(*this, "PortraitClass");
        auto *race_filter = &required_node<OptionButton>(*this, "PortraitRace");
        if (gender_filter->get_item_count() != 4 || class_filter->get_item_count() != 13 ||
            race_filter->get_item_count() != 10)
        {
            throw std::runtime_error("Portrait filters do not list every gender, class and race");
        }
        for (int gender = 1; gender < gender_filter->get_item_count(); ++gender)
        {
            for (int klass = 1; klass < class_filter->get_item_count(); ++klass)
            {
                for (int race = 1; race < race_filter->get_item_count(); ++race)
                {
                    for (const auto &[filter, index] :
                         {std::pair{gender_filter, gender}, std::pair{class_filter, klass},
                          std::pair{race_filter, race}})
                    {
                        filter->select(index);
                        filter->emit_signal("item_selected", index);
                    }
                    const auto gender_value = String(gender_filter->get_item_metadata(gender));
                    const auto class_value = String(class_filter->get_item_metadata(klass));
                    const auto race_value = String(race_filter->get_item_metadata(race));
                    std::size_t count = 0;
                    for (const auto &p : portraits_->entries())
                    {
                        if (gs(p.gender) == gender_value && gs(p.klass) == class_value &&
                            gs(p.race) == race_value)
                        {
                            ++count;
                        }
                    }
                    if (count == 0 || filtered_portraits_.size() != count ||
                        !bool(required_node<Control>(*this, "PortraitScroll/PortraitSheet")
                                  .get("enabled")))
                    {
                        throw std::runtime_error(
                            "Portrait intersection is missing or cannot be selected");
                    }
                    for (const auto index : filtered_portraits_)
                    {
                        const auto &portrait = portraits_->entries().at(index);
                        if (gs(portrait.gender) != gender_value ||
                            gs(portrait.klass) != class_value || gs(portrait.race) != race_value)
                        {
                            throw std::runtime_error(
                                "Portrait filter returned the wrong character");
                        }
                    }
                    if (creator_->appearance() != before || creator_->draft().race != draft.race ||
                        creator_->draft().gender != draft.gender ||
                        creator_->draft().character_class != draft.character_class)
                    {
                        throw std::runtime_error("Filters changed the character");
                    }
                }
            }
        }
        for (const auto *name : {"PortraitGender", "PortraitClass", "PortraitRace"})
        {
            auto *filter = &required_node<OptionButton>(*this, name);
            filter->select(0);
            filter->emit_signal("item_selected", 0);
        }
        if (filtered_portraits_.size() != portraits_->entries().size())
        {
            throw std::runtime_error("Clearing filters failed");
        }
        // With no enabled portraits, the page uses the original head and body.
        auto replacements = std::move(*portraits_);
        fill_portrait_filters(PortraitCatalog::load(application_settings(*this), {}));
        refresh();
        if (!required_node<Control>(*this, "OriginalParts").is_visible() ||
            required_node<Control>(*this, "PortraitScroll").is_visible())
        {
            throw std::runtime_error(
                "The original portrait picker does not offer the original head and body");
        }
        const auto head = creator_->appearance().portrait_head;
        required_node<Button>(*this, "OriginalParts/HeadNext").emit_signal("pressed");
        const Ref<Texture2D> preview =
            required_node<TextureRect>(*this, "PortraitPreview").get_texture();
        const auto expected =
            "original-head-" + std::to_string(creator_->appearance().portrait_head) + "-";
        if (creator_->appearance().portrait_head == head || preview.is_null() ||
            !preview->get_name().begins_with(gs(expected)))
        {
            throw std::runtime_error("The Portrait page does not change the original head");
        }
        fill_portrait_filters(std::move(replacements));
        refresh();
        ++check_default_;
        if (portrait_check_)
        {
            UtilityFunctions::print("Portrait picker check passed: ",
                                    static_cast<std::int64_t>(portraits_->entries().size()),
                                    " portraits and all gender, class and race combinations");
            checking_ = false;
            get_tree()->quit(0);
        }
        return;
    }
    if (check_stage_ == 9 && adjusting_assigned_)
    {
        if (!creator_->allocation_complete())
        {
            adjust_attribute(0, true);
        }
        else
        {
            press("Next");
        }
        return;
    }
    switch (check_stage_++)
    {
    case 0:
        capture("character-race-columns.png");
        if (!required_node<Button>(*this, "Next").is_disabled())
        {
            throw std::runtime_error("Empty name accepted");
        }
        required_node<LineEdit>(*this, "Name").grab_focus();
        for (char c : std::string("Mira Stoneward"))
        {
            for (bool pressed : {true, false})
            {
                Ref<InputEventKey> event;
                event.instantiate();
                event->set_unicode(c);
                event->set_keycode(static_cast<Key>(c >= 'a' && c <= 'z' ? c - 32 : c));
                event->set_pressed(pressed);
                get_viewport()->push_input(event, true);
            }
        }
        break; // LineEdit publishes text_changed on the next idle turn.
    case 1:
        choose(CreationField::race, "dwarf");
        break;
    case 2:
    {
        const auto shown_portrait = [&]
        {
            const auto &entries = portraits_->entries();
            const auto shown = std::find_if(entries.begin(), entries.end(),
                                            [&](const auto &p)
                                            {
                                                return p.filename == race_portrait_file_;
                                            });
            return shown == entries.end() ? nullptr : &*shown;
        };
        // The first page shows a portrait of the chosen race beside its traits.
        const auto *shown = shown_portrait();
        if (!required_node<Label>(*this, "RaceSelection").is_visible() || !shown ||
            shown->race != "Dwarf" || race_portrait_of_ != "dwarf" ||
            !required_node<RichTextLabel>(*this, "Description")
                 .get_text()
                 .contains("Racial traits"))
        {
            throw std::runtime_error(
                "The race page must show a portrait and the traits of the chosen race");
        }
        // Changing gender shows a portrait of the race and the new gender.
        choose(CreationField::gender, "female");
        shown = shown_portrait();
        if (!shown || shown->race != "Dwarf" || shown->gender != "Female")
        {
            throw std::runtime_error("The race page must show a portrait of the chosen gender");
        }
    }
        press("Next");
        break;
    case 3:
        choose(CreationField::alignment, "neutral_good");
        press("Next");
        break;
    case 4:
        if (creator_->step() != CreationStep::attributes)
        {
            throw std::runtime_error("Attributes must precede Class");
        }
        for (unsigned i = 0; i < 12; ++i)
        {
            required_node<CheckBox>(*this, gs("Targets/Rows/Class" + std::to_string(i)))
                .set_pressed(true);
        }
        if (creator_->draft().target_classes.size() != 12 ||
            !required_node<Label>(*this, "Warning3").is_visible())
        {
            throw std::runtime_error(
                "Target checkboxes must accept future goals and show unmet requirements");
        }
        break;
    case 5:
        if (!required_node<Button>(*this, "Next").is_disabled())
        {
            throw std::runtime_error("Unrolled scores accepted");
        }
        capture("character-empty-rolls.png");
        press("Roll");
        if (!required_node<Button>(*this, "Next").is_disabled() ||
            !required_node<Button>(*this, "Score0").get_text().is_empty())
        {
            throw std::runtime_error("Dice were automatically assigned");
        }
        break;
    case 6:
    {
        capture("character-unassigned-rolls.png");
        const auto old = creator_->draft().rolls;
        press("Roll");
        if (old == creator_->draft().rolls)
        {
            throw std::runtime_error("Reroll did not replace dice");
        }
        required_node<OptionButton>(*this, "Background").emit_signal("item_selected", 3);
        required_node<OptionButton>(*this, "Bonus").emit_signal("item_selected", 1);
        break;
    }
    case 7:
    {
        const auto old = creator_->draft().assignment;
        press("Ability0");
        press("Ability2");
        if (creator_->draft().assignment[Ability::strength] != old[Ability::constitution])
        {
            throw std::runtime_error("UI swap failed");
        }
        break;
    }
    case 8:
        for (unsigned i = 0; i < 6; ++i)
        {
            const auto ability = rules::all_abilities[i];
            const bool unmet = rules::unmet_targets(creator_->rules(), creator_->draft())[ability];
            if (required_node<Label>(*this, gs("Warning" + std::to_string(i))).is_visible() !=
                unmet)
            {
                throw std::runtime_error("Target warnings did not follow score assignment");
            }
            const Ref<StyleBoxFlat> style =
                required_node<Button>(*this, gs("Score" + std::to_string(i)))
                    .get_theme_stylebox("normal");
            if (style->get_bg_color() !=
                get_theme_color(unmet ? "score_unmet_bg" : "creation_field", "OpenGoldPalette"))
            {
                throw std::runtime_error("Target score background is stale");
            }
        }
        required_node<CheckBox>(*this, "Targets/Rows/Class11").set_pressed(false);
        if (required_node<Label>(*this, "Warning3").is_visible())
        {
            throw std::runtime_error("Removing Wizard target must clear Intelligence warning");
        }
        required_node<CheckBox>(*this, "Targets/Rows/Class11").set_pressed(true);
        for (unsigned i = 0; i < 6; ++i)
        {
            if (required_node<Button>(*this, gs("Score" + std::to_string(i))).get_text() !=
                gs(std::to_string(creator_->sheet().scores[rules::all_abilities[i]])))
            {
                throw std::runtime_error(
                    "Displayed ability score differs from the character sheet");
            }
        }
        capture("character-attributes.png");
        press("Next");
        break;
    case 9:
        if (creator_->step() != CreationStep::character_class)
        {
            throw std::runtime_error("Attributes must advance to Class");
        }
        choose(CreationField::character_class, "fighter");
        press("Next");
        if (creator_->step() != CreationStep::training ||
            !required_node<Button>(*this, "Next").is_disabled())
        {
            throw std::runtime_error("Qualified Fighter must complete Training first");
        }
        required_node<CheckBox>(*this, "Training/Rows/Group1/perception").set_pressed(true);
        required_node<CheckBox>(*this, "Training/Rows/Group1/history").set_pressed(true);
        required_node<CheckBox>(*this, "Training/Rows/Group0/archery").set_pressed(true);
        // A Fighter also masters three weapons.
        for (const char *weapon : {"dagger", "longsword", "greataxe"})
        {
            required_node<CheckBox>(*this, gs(std::string("Training/Rows/Group2/") + weapon))
                .set_pressed(true);
        }
        press("Next");
        if (creator_->step() != CreationStep::portrait)
        {
            throw std::runtime_error("Completed training must advance to Portrait");
        }
        break;
    case 10:
    {
        required_node<Control>(*this, "PortraitScroll/PortraitSheet")
            .emit_signal("portrait_chosen", 0);
        const auto chosen = creator_->appearance().portrait;
        press("Back");
        press("Next");
        if (chosen != creator_->appearance().portrait)
        {
            throw std::runtime_error("Manual portrait changed on Back/Next");
        }
        capture("character-portrait.png");
        press("Next");
        if (creator_->step() != CreationStep::combat_icon)
        {
            throw std::runtime_error("Portrait must advance to Combat Icon");
        }
        break;
    }
    case 11:
    {
        const std::array<por::CombatEquipment, 2> fighter_sample{
            {{-1, {}, "longsword"}, {-1, {}, "shield"}}};
        if (!body_catalog_)
        {
            throw std::runtime_error("Missing combat preview equipment catalog");
        }
        const auto sample =
            body_catalog_->choose(fighter_sample, creator_->appearance().combat_body);
        if (!sample.matched || rendered_equipment_body_ != sample.body)
        {
            throw std::runtime_error("The Fighter combat preview must show a sword and shield");
        }
        for (int bank = 0; bank < 2; ++bank)
        {
            for (int part : {0, 3})
            {
                if (required_node<Button>(
                        *this, gs("Color" + std::to_string(bank) + "_" + std::to_string(part)))
                        .is_disabled())
                {
                    throw std::runtime_error("Weapon and shield colors must stay choosable");
                }
            }
        }
        press("CombatHeadNext");
        for (int i = 0; i < 4; ++i)
        {
            press("BodyNext");
        }
        if (creator_->appearance().combat_body != body_groups_.at(4).front() ||
            required_node<Label>(*this, "BodyLabel").get_text() !=
                String("Body 5 of ") + String::num_uint64(body_groups_.size()))
        {
            throw std::runtime_error("Body buttons must step through the bodies without weapons");
        }
        select_size(por::IconSize::small);
        break;
    }
    case 12:
    {
        capture("character-before-colors.png");
        std::array<bool, 2> weapon_recolored{}, shield_recolored{};
        for (int bank = 0; bank < 2; ++bank)
        {
            for (int part = 0; part < 6; ++part)
            {
                const auto before = creator_->appearance();
                const auto chosen = (before.colors[bank][part] + 3) % 16;
                const auto portrait = images_[0]->get_image()->get_data();
                const std::array old_pixels{images_[1]->get_image()->get_data(),
                                            images_[2]->get_image()->get_data()};
                press(("Color" + std::to_string(bank) + "_" + std::to_string(part)).c_str());
                press(("Palette" + std::to_string(chosen)).c_str());
                if (creator_->appearance().colors[bank][part] != chosen)
                {
                    throw std::runtime_error("Color input did not change the requested region");
                }
                if (images_[0]->get_image()->get_data() != portrait)
                {
                    throw std::runtime_error("Combat colors changed the portrait");
                }
                for (unsigned pose = 0; pose < 2; ++pose)
                {
                    const auto pixels = images_[pose + 1]->get_image()->get_data();
                    const auto expected = art_->equipped_icon(
                        creator_->appearance(), rendered_equipment_body_,
                        pose != 0 ? por::IconPose::action : por::IconPose::ready);
                    if (part == 0 && pixels != old_pixels[pose])
                    {
                        weapon_recolored[pose] = true;
                    }
                    if (part == 3 && pixels != old_pixels[pose])
                    {
                        shield_recolored[pose] = true;
                    }
                    if (std::cmp_not_equal(pixels.size(), expected.rgba.size()) ||
                        !std::equal(expected.rgba.begin(), expected.rgba.end(), pixels.ptr()))
                    {
                        throw std::runtime_error("Preview texture is stale after palette input");
                    }
                }
            }
        }
        if (weapon_recolored != std::array{true, true} ||
            shield_recolored != std::array{true, true})
        {
            throw std::runtime_error("Both poses must show weapon and shield recoloring");
        }
        break;
    }
    case 13:
        capture("character-appearance.png");
        press("Next");
        if (creator_->step() != CreationStep::sheet)
        {
            throw std::runtime_error("Combat Icon must advance to the character sheet");
        }
        break;
    case 14:
        if (creator_->step() != CreationStep::sheet || !completed_ ||
            completed_->sheet().name != "Mira Stoneward" || !completed_->inventory().empty() ||
            completed_->appearance() != creator_->appearance() ||
            completed_->appearance().portrait.empty())
        {
            throw std::runtime_error("Character not completed with the selected portrait");
        }
        capture("character-sheet.png");
        press("Back");
        break;
    case 15:
    {
        const auto a = creator_->appearance();
        select_size(por::IconSize::regular);
        press("CombatHeadNext");
        if (!required_node<Button>(*this, "Color0_2").is_disabled())
        {
            throw std::runtime_error("Helmet-covered hair control enabled");
        }
        press("CombatHeadPrevious");
        select_size(a.icon_size);
        press("Next");
        if (a != creator_->appearance() || !completed_ || a != completed_->appearance())
        {
            throw std::runtime_error("Appearance lost on part changes or review");
        }
        press("Restart");
        break;
    }
    case 16:
        if (completed_ || creator_->draft().rolled || !creator_->draft().name.empty() ||
            creator_->step() != CreationStep::race)
        {
            throw std::runtime_error("Start over did not clear the character");
        }
        if (creator_->appearance().portrait != portraits_->recommended(creator_->draft()))
        {
            throw std::runtime_error("Restart did not restore the default race's recommended head");
        }
        UtilityFunctions::print(
            "Godot C++ character check passed: choices, mouse drag assignment, swaps, background, HP, name, complete portraits, race/gender defaults, live texture recolors, saving throws, modifier modal, character/inventory, sheet, edit, restart");
        checking_ = false;
        get_tree()->quit(0);
        break;
    }
}
