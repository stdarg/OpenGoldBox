#include "godot_text.h"
#include "game_lifecycle.h"
#include "application_settings.h"
#include "game_rules.h"
#include "game_resources.h"
#include "buck_rogers_icons.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/original_game.h"
#include "class_text.h"
#include "character_pool_dialog.h"
#include "character_sheet_data.h"
#include "party_room_text.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "spell_preparation.h"
#include "godot_images.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "opengold/character_pool.h"
#include "opengold/diagnostic_log.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
using namespace godot;
using namespace opengold;
using presentation::required_node;

namespace
{
using presentation::gs;

std::filesystem::path pool_folder()
{
    return ProjectSettings::get_singleton()
        ->globalize_path("user://character-pool")
        .utf8()
        .get_data();
}
} // namespace

void CharacterPoolDialog::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void CharacterPoolDialog::connect_controls()
{
    required_node<ItemList>(*this, "List")
        .connect("item_selected", presentation::guarded(this, &CharacterPoolDialog::select));
    required_node<Button>(*this, "Add")
        .connect("pressed", presentation::guarded(this, &CharacterPoolDialog::add));
    required_node<Button>(*this, "Spells")
        .connect("pressed", presentation::guarded(this, &CharacterPoolDialog::preview_spells));
    required_node<Button>(*this, "Close")
        .connect("pressed", presentation::guarded(this, &CharacterPoolDialog::close));
    connect("close_requested", presentation::guarded(this, &CharacterPoolDialog::close));
}

void CharacterPoolDialog::connect_host(const por::CharacterArt &art, PortraitCatalog &portraits,
                                       CampaignAccess campaign, std::function<void()> member_added,
                                       FailureReport report)
{
    if (!campaign || !member_added || !report)
    {
        throw std::logic_error("The character pool needs its campaign, a follow-up and a report");
    }
    art_ = &art;
    portraits_ = &portraits;
    campaign_ = std::move(campaign);
    member_added_ = std::move(member_added);
    report_ = std::move(report);
}

void CharacterPoolDialog::report_failure(const std::exception &failure)
{
    report_(failure);
}

void CharacterPoolDialog::fit(Vector2 view_size)
{
    view_size_ = view_size;
    required_node<Node>(*this, "WindowLayout").call("fit", Vector2i(view_size));
}

void CharacterPoolDialog::_unhandled_input(const Ref<InputEvent> &event)
{
    if (!event->is_action_pressed("ui_cancel"))
    {
        return;
    }
    presentation::run_guarded(*this,
                              [&]
                              {
                                  set_input_as_handled();
                                  close();
                              });
}

void CharacterPoolDialog::open()
{
    const auto &rules = campaign_().character_rules();
    // A new save may also have a different design's starting stock.
    if (pool_.empty() || pool_rules_ != rules)
    {
        pool_ = character_pool(*rules, *art_);
        pool_rules_ = rules;
        pool_index_ = 0;
    }
    read_saved(campaign_());
    mark_added(campaign_());
    auto *list = &required_node<ItemList>(*this, "List");
    list->clear();
    for (const auto &character : pool_)
    {
        list->add_item(i18n::class_summary(character.sheet()) + " / " +
                       gs(character.sheet().name));
    }
    for (const auto &entry : saved_)
    {
        const auto &sheet = entry.record.member.character.sheet();
        list->add_item(i18n::class_summary(sheet) + " / " + gs(sheet.name));
    }
    if (const auto *parent = get_parent())
    {
        opener_ = presentation::focused_control(*parent);
    }
    if (pool_index_ >= pool_.size() + saved_.size())
    {
        pool_index_ = 0;
    }
    list->select(pool_index_);
    select(pool_index_);
    // Not popup_centered: Godot clamps that to the physical screen, which can
    // be narrower than the stretched view the wide sheet is fitted to.
    move_to_center();
    popup();
    list->grab_focus();
}

void CharacterPoolDialog::store(const CampaignParty &source, MemberId id, const Purse &money)
{
    const auto design = game_rules_files(application_settings(*this)).design.generic_string();
    const auto bytes = encode_pooled_character(source, id, money, design);
    const auto folder = pool_folder();
    std::filesystem::create_directories(folder);
    std::random_device random;
    for (unsigned attempt = 0; attempt < 16; ++attempt)
    {
        const auto key = (static_cast<std::uint64_t>(random()) << 32) | random();
        const auto directory = folder / std::to_string(key);
        if (!std::filesystem::create_directory(directory))
        {
            continue;
        }
        try
        {
            write_campaign_file(directory / "character.ogc", bytes);
        }
        catch (...)
        {
            std::error_code ignored;
            std::filesystem::remove(directory, ignored);
            throw;
        }
        return;
    }
    throw std::runtime_error(N_("Could not create a Character Pool entry."));
}

void CharacterPoolDialog::read_saved(const CampaignParty &party)
{
    saved_.clear();
    const auto folder = pool_folder();
    if (!std::filesystem::exists(folder))
    {
        return;
    }
    const auto design = game_rules_files(application_settings(*this)).design.generic_string();
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        const auto file = entry.path() / "character.ogc";
        if (!std::filesystem::is_regular_file(file))
        {
            continue;
        }
        try
        {
            if (auto record = decode_pooled_character(read_campaign_file(file), party, design))
            {
                saved_.push_back(
                    {"pool:saved:" + entry.path().filename().string(), std::move(*record)});
            }
        }
        catch (const std::exception &failure)
        {
            log_diagnostic(LogPriority::warning, "character-pool", failure.what());
        }
    }
    std::ranges::sort(saved_, {}, &SavedEntry::identity);
}

void CharacterPoolDialog::mark_added(const CampaignParty &campaign)
{
    pool_added_.clear();
    for (unsigned i = 0; i < pool_.size(); ++i)
    {
        for (const auto &m : campaign.state().roster)
        {
            if (m.creation_source == "pool:v1:" + std::to_string(i))
            {
                pool_added_.push_back(i);
            }
        }
    }
    for (unsigned index = 0; index < saved_.size(); ++index)
    {
        if (std::ranges::find(campaign.state().roster, saved_[index].identity,
                              &PartyMember::creation_source) != campaign.state().roster.end())
        {
            pool_added_.push_back(static_cast<unsigned>(pool_.size()) + index);
        }
    }
}

void CharacterPoolDialog::select(std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= pool_.size() + saved_.size())
    {
        return;
    }
    pool_index_ = static_cast<unsigned>(index);
    const bool saved = pool_index_ >= pool_.size();
    const auto &character =
        saved ? saved_[pool_index_ - pool_.size()].record.member.character : pool_[pool_index_];
    if (const auto crew = original::buck_rogers_record_of(character.creation_data().rules_data))
    {
        const auto body =
            presentation::buck_rogers_body_icon(application_settings(*this), crew->creature.icon);
        required_node<TextureRect>(*this, "Ready").set_texture(body.ready);
        required_node<TextureRect>(*this, "Action").set_texture(body.action);
    }
    else
    {
        for (unsigned i = 1; i < 3; ++i)
        {
            const auto source = art_->icon(character.appearance(),
                                           i == 2 ? por::IconPose::action : por::IconPose::ready);
            required_node<TextureRect>(*this, i == 1 ? "Ready" : "Action")
                .set_texture(presentation::image_texture(source));
        }
    }
    required_node<Button>(*this, "Spells")
        .set_visible(
            presentation::has_spell_preparation(campaign_().rule_module(), character.sheet()));
    // The ready-made characters are new; a saved one may have a level waiting.
    show_character(character, saved && campaign_().level_due(
                                           saved_[pool_index_ - pool_.size()].record.member));
    const bool added =
        std::find(pool_added_.begin(), pool_added_.end(), pool_index_) != pool_added_.end();
    const bool full = !campaign_().has_room_for_player_character();
    auto &add = required_node<Button>(*this, "Add");
    add.set_text(i18n::text(saved ? N_("Import character") : N_("Add to party")));
    add.set_disabled(added || full);
    auto &status = required_node<Label>(*this, "Status");
    const auto game = original::game_of(campaign_().identity());
    if (added || full)
    {
        status.set_text(
            i18n::text(added ? N_("Already added. Use Rejoin party for a reserved member.")
                             : i18n::party_full_reason(campaign_())));
    }
    else if (saved)
    {
        status.set_text(i18n::text(N_("Saved to the Character Pool.")));
    }
    else if (is_buck_rogers(game))
    {
        status.set_text(i18n::text("Starts with 1,000 credits and two free items."));
    }
    else if (const auto &start = character.sheet().original)
    {
        const auto rates = campaign_().coin_rates();
        const Purse purse{0,
                          0,
                          0,
                          static_cast<std::uint32_t>(std::max(start->gold, 0)),
                          static_cast<std::uint32_t>(std::max(start->platinum, 0)),
                          0,
                          0};
        status.set_text(i18n::format(krynn_game(game) ? N_("Starts with {amount} steel.")
                                                      : N_("Starts with {amount} gold."),
                                     {{"amount", gold_value(purse, rates)}}));
    }
    else
    {
        status.set_text(i18n::text(
            "Starts with 3d6 x 10 gp to buy its gear. Preview portraits and both combat poses before adding."));
    }
}

void CharacterPoolDialog::preview_spells()
{
    const auto index = pool_index_;
    const auto &rules = campaign_().rule_module();
    if (index < pool_.size())
    {
        const auto &sheet = pool_[index].sheet();
        presentation::show_spell_preparation(
            *this, presentation::spell_preparation_data(rules, sheet, {}, sheet.prepared_spells),
            {});
    }
    else if (index - pool_.size() < saved_.size())
    {
        const auto &record = saved_[index - pool_.size()].record;
        const auto &sheet = record.member.character.sheet();
        const auto &plan = record.planned_spells ? *record.planned_spells : sheet.prepared_spells;
        presentation::show_spell_preparation(
            *this, presentation::spell_preparation_data(rules, sheet, record.member.vitals, plan),
            {});
    }
}

void CharacterPoolDialog::show_character(const Character &character, bool level_due)
{
    const auto &rules = campaign_().rule_module();
    const bool character_sheet = presentation::has_character_sheet(
        rules, character, character.creation_data().rules_data);
    const auto portrait = portraits_->texture(character.appearance(), character.creation_data());
    auto &text = required_node<RichTextLabel>(*this, "Text");
    auto &portrait_beside_text = required_node<TextureRect>(*this, "Portrait");
    auto &sheet = required_node<Control>(*this, "Sheet");
    text.set_visible(!character_sheet);
    portrait_beside_text.set_visible(!character_sheet);
    sheet.set_visible(character_sheet);
    // The character sheet takes the view's width, as a party member's does.
    auto &layout = required_node<Node>(*this, "WindowLayout");
    const String kind = character_sheet ? "wide_sheet" : "sheet";
    if (String(layout.get("layout_kind")) != kind)
    {
        layout.set("layout_kind", kind);
        if (view_size_ != Vector2())
        {
            layout.call("fit", Vector2i(view_size_));
            if (is_visible())
            {
                move_to_center();
            }
        }
    }
    if (character_sheet)
    {
        auto data = presentation::character_sheet_data(
            presentation::character_sheet::character_sheet(rules, character), portrait,
            required_node<TextureRect>(*this, "Ready").get_texture(),
            required_node<TextureRect>(*this, "Action").get_texture());
        data["level_up_badge"] = level_due;
        sheet.call("present", data);
    }
    else
    {
        text.call("render",
                  presentation::sheet_text(application_settings(*this), rules, character));
        portrait_beside_text.set_texture(portrait);
        portrait_beside_text.set("level_up_badge", level_due);
    }
    required_node<Node>(*this, "SheetLayout").call("arrange", character_sheet);
}

void CharacterPoolDialog::add()
{
    try
    {
        if (std::find(pool_added_.begin(), pool_added_.end(), pool_index_) != pool_added_.end())
        {
            return;
        }
        if (pool_index_ >= pool_.size())
        {
            const auto &entry = saved_.at(pool_index_ - pool_.size());
            import_pooled_character(campaign_(), entry.record, entry.identity);
        }
        else
        {
            (void)add_pool_member(
                campaign_(), pool_.at(pool_index_), pool_index_,
                [&](MemberId id)
                {
                    outfit_for_game(campaign_(), id, game_rules_files(application_settings(*this)));
                });
        }
        pool_added_.push_back(pool_index_);
        member_added_();
        select(pool_index_);
    }
    catch (const std::exception &e)
    {
        required_node<Label>(*this, "Status").set_text(i18n::text(e.what()));
    }
}

void CharacterPoolDialog::close()
{
    hide();
    presentation::return_focus(opener_);
}
