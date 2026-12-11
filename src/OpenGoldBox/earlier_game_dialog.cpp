#include "earlier_game_dialog.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "game_encounters.h"
#include "game_folder_questions.h"
#include "game_monsters.h"
#include "game_resources.h"
#include "game_rules.h"
#include "game_wall_art.h"
#include "godot_nodes.h"
#include "godot_path.h"
#include "godot_text.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "save_slots.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/diagnostic_log.h"
#include "opengold/original.h"
#include "opengold/path_text.h"
#include "opengold/winner_bank.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>
using namespace godot;
using namespace opengold;
using presentation::required_node;

namespace
{
using presentation::gs;

std::filesystem::path game_folder_of(const settings::Settings &settings, GoldBoxGame game)
{
    return presentation::path_from_godot(settings.game_folder(game));
}

// Whether a save is the earlier game's under the original rules, whose
// characters the campaign can bring in. A file that cannot be read is not
// offered.
bool save_under_original_rules(const std::filesystem::path &file, GoldBoxGame earlier)
{
    try
    {
        const auto saved = saved_campaign_rules(read_campaign_file(file));
        return game_rules_of(saved).set == GameRules::Set::original &&
               original::game_of(saved.identity) == earlier;
    }
    catch (const std::exception &e)
    {
        log_diagnostic(LogPriority::warning, "save", e.what());
        return false;
    }
}

// An earlier game's save: its party under the rules it was made with, its
// world built from that game's folder, as loading it does; and, for
// Champions, its bank's lots of 100 steel (4C33h, which its scripts' bank
// keeps), none for a save that holds no world.
struct EarlierSave
{
    PartyState party;
    std::uint32_t champions_bank_lots{};
};

EarlierSave saved_party(const settings::Settings &settings, const std::filesystem::path &file,
                        GoldBoxGame earlier)
{
    const auto folder = game_folder_of(settings, earlier);
    const RulesFiles files{presentation::path_from_godot(game_rules_file()), folder, earlier};
    const auto &wall_art = game_wall_art();
    const auto monsters = game_monsters();
    auto loaded = load_campaign_under_its_rules(
        read_campaign_file(file), files, campaign_asset_identity(folder),
        [&]
        {
            return load_campaign(folder, earlier,
                                 earlier == GoldBoxGame::pool_of_radiance
                                     ? CampaignData{&game_encounters(), &wall_art, monsters}
                                     : CampaignData{});
        });
    std::uint32_t lots = 0;
    if (earlier == GoldBoxGame::champions_of_krynn && loaded.saved.town)
    {
        lots = loaded.saved.town->script_variable(por::EclAddress{0x4C33});
    }
    return {std::move(loaded.saved.party), lots};
}

// The original games whose saved characters a campaign's party screen
// offers: Curse's Add Character, From Where: Curse or Pool (its
// AddCharacterMenu; Hillsfar's are not read, docs/PROJECT-REFERENCE.md).
std::vector<GoldBoxGame> original_games_of(GoldBoxGame campaign)
{
    if (campaign == GoldBoxGame::curse_of_the_azure_bonds)
    {
        return {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds};
    }
    if (const auto predecessor = earlier_game_of(campaign))
    {
        return {*predecessor};
    }
    return {};
}

// A character the original `game` saved, as a player character of that
// game's party under the original rules shows it and the next game brings
// it in (bring_into_sequel).
PartyMember original_member(const settings::Settings &settings, const OriginalSavedCharacter &saved,
                            GoldBoxGame game)
{
    const RulesFiles files{presentation::path_from_godot(game_rules_file()),
                           game_folder_of(settings, game), game};
    const auto party = new_campaign_party({GameRules::Set::original}, files);
    return party->member(add_original_saved_character(*party, saved));
}

// "Tarl / Fighter / Level 2", the levels of each class as the original's
// sheet shows them ("2/3").
String member_row(const PartyMember &member)
{
    const auto &sheet = member.character.sheet();
    std::string levels;
    for (const int level : sheet.original->class_levels)
    {
        if (level > 0)
        {
            levels += (levels.empty() ? "" : "/") + std::to_string(level);
        }
    }
    // A Buck Rogers character has one career and its level.
    if (levels.empty())
    {
        levels = std::to_string(sheet.level);
    }
    const auto row = i18n::format("{name} / {class} / Level {levels}",
                                  {{"name", gs(sheet.name)},
                                   {"class", i18n::text(sheet.character_class)},
                                   {"levels", gs(levels)}});
    return member.npc_source.empty() ? row : i18n::format(N_("{member} (NPC)"), {{"member", row}});
}

// What the dialog says of each earlier game: its title, what to choose, that
// none was found, and what a character brings.
struct EarlierGameTexts
{
    const char *title;
    const char *choose;
    const char *none;
    const char *arrival;
};

EarlierGameTexts texts_of(GoldBoxGame earlier)
{
    switch (earlier)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:
        return {
            N_("Add character from Curse of the Azure Bonds"),
            N_("Choose a Curse of the Azure Bonds save, then a character to bring into the party."),
            N_("No Curse of the Azure Bonds game saved under the original rules was found."),
            N_("Brings its levels, experience and spells. Equipment and money stay in Curse.")};
    case GoldBoxGame::secret_of_the_silver_blades:
        return {
            N_("Add character from Secret of the Silver Blades"),
            N_("Choose a Secret of the Silver Blades save, then a character to bring into the party."),
            N_("No Secret of the Silver Blades game saved under the original rules was found."),
            N_("Brings its levels, experience, spells and items, and its share of the party's platinum, gems and jewelry.")};
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return {
            N_("Add character from Gateway to the Savage Frontier"),
            N_("Choose a Gateway to the Savage Frontier save, then a character to bring into the party."),
            N_("No Gateway to the Savage Frontier game saved under the original rules was found."),
            settings::gateway_money_kept()
                ? N_("Brings its levels, experience and the items Treasures knows, and its share of the party's platinum, gems and jewelry.")
                : N_("Brings its levels, experience and the items Treasures knows, and 200 platinum; its money stays behind.")};
    case GoldBoxGame::champions_of_krynn:
        return {
            N_("Add character from Champions of Krynn"),
            N_("Choose a Champions of Krynn save, then a character to bring into the party."),
            N_("No Champions of Krynn game saved under the original rules was found."),
            N_("Brings its earned levels, experience, wounds, spells, surviving items and share of all party money.")};
    case GoldBoxGame::death_knights_of_krynn:
        return {
            N_("Add character from Death Knights of Krynn"),
            N_("Choose a Death Knights of Krynn save, then a character to bring into the party."),
            N_("No Death Knights of Krynn game saved under the original rules was found."),
            N_("Brings its earned levels, experience, wounds, spells, surviving items and share of all party money.")};
    case GoldBoxGame::countdown_to_doomsday:
        return {
            N_("Add character from Countdown to Doomsday"),
            N_("Choose a Countdown to Doomsday save, then a character to bring into the party."),
            N_("No Countdown to Doomsday game saved under the original rules was found."),
            N_("Brings its whole record as it was: its level, experience, credits, skills and items.")};
    default:
        // Curse's: its own original saves besides Pool of Radiance's.
        return {
            N_("Add character from Pool of Radiance or Curse"),
            N_("Choose a Pool of Radiance save, or an original game's saved characters, then a character to bring into the party."),
            N_("No Pool of Radiance game saved under the original rules was found."),
            N_("Brings its levels, experience and items, and 300 platinum; its money stays behind.")};
    }
}
} // namespace

std::optional<GoldBoxGame> earlier_game_of(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::curse_of_the_azure_bonds:
        return GoldBoxGame::pool_of_radiance;
    case GoldBoxGame::secret_of_the_silver_blades:
        return GoldBoxGame::curse_of_the_azure_bonds;
    case GoldBoxGame::matrix_cubed:
        return GoldBoxGame::countdown_to_doomsday;
    case GoldBoxGame::treasures_of_the_savage_frontier:
        return GoldBoxGame::gateway_to_the_savage_frontier;
    case GoldBoxGame::pools_of_darkness:
        return GoldBoxGame::secret_of_the_silver_blades;
    case GoldBoxGame::death_knights_of_krynn:
        return GoldBoxGame::champions_of_krynn;
    case GoldBoxGame::dark_queen_of_krynn:
        return GoldBoxGame::death_knights_of_krynn;
    default:
        return std::nullopt;
    }
}

void EarlierGameDialog::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void EarlierGameDialog::connect_controls()
{
    required_node<ItemList>(*this, "Margin/Rows/Lists/SaveColumn/Saves")
        .connect("item_selected", presentation::guarded(this, &EarlierGameDialog::select_save));
    required_node<ItemList>(*this, "Margin/Rows/Lists/MemberColumn/Members")
        .connect("item_selected", presentation::guarded(this, &EarlierGameDialog::select_member));
    required_node<Button>(*this, "Margin/Rows/Buttons/Add")
        .connect("pressed", presentation::guarded(this, &EarlierGameDialog::add));
    required_node<Button>(*this, "Margin/Rows/Buttons/Load")
        .connect("pressed", presentation::guarded(this, &EarlierGameDialog::load_party));
    required_node<Window>(*this, "Replace")
        .connect("confirmed", presentation::guarded(this, &EarlierGameDialog::replace_party));
    required_node<Button>(*this, "Margin/Rows/Buttons/Close")
        .connect("pressed", presentation::guarded(this, &EarlierGameDialog::close));
    connect("close_requested", presentation::guarded(this, &EarlierGameDialog::close));
}

void EarlierGameDialog::connect_host(CampaignAccess campaign, std::function<void()> member_added,
                                     GameFolderQuestions &folder_questions)
{
    if (!campaign || !member_added)
    {
        throw std::logic_error("The earlier game's dialog needs its campaign and a follow-up");
    }
    campaign_ = std::move(campaign);
    member_added_ = std::move(member_added);
    folder_questions_ = &folder_questions;
}

void EarlierGameDialog::report_failure(const std::exception &failure)
{
    required_node<Label>(*this, "Margin/Rows/Status").set_text(i18n::text(failure.what()));
}

GoldBoxGame EarlierGameDialog::earlier_game() const
{
    const auto earlier = earlier_game_of(original::game_of(campaign_().identity()));
    if (!earlier)
    {
        throw std::logic_error("This campaign brings no characters from an earlier game");
    }
    return *earlier;
}

void EarlierGameDialog::open()
{
    saves_.clear();
    members_.clear();
    brought_.clear();
    original_characters_.clear();
    chosen_original_.reset();
    const auto earlier = earlier_game();
    const auto texts = texts_of(earlier);
    required_node<Label>(*this, "Margin/Rows/Title").set_text(i18n::text(texts.title));
    const auto directory = campaign_save_directory(earlier);
    if (std::filesystem::exists(directory))
    {
        for (const auto &entry : std::filesystem::directory_iterator(directory))
        {
            const auto &file = entry.path();
            if (entry.is_regular_file() && file.extension() == ".ogs" &&
                !campaign_save_name(file).empty() && save_under_original_rules(file, earlier))
            {
                saves_.push_back(file);
            }
        }
    }
    std::ranges::sort(saves_);
    // The party that won the game, banked at its win, comes first.
    const auto winning_party = winning_party_file(earlier);
    if (std::filesystem::exists(winning_party) && save_under_original_rules(winning_party, earlier))
    {
        saves_.insert(saves_.begin(), winning_party);
    }
    auto &saves = required_node<ItemList>(*this, "Margin/Rows/Lists/SaveColumn/Saves");
    saves.clear();
    for (const auto &file : saves_)
    {
        saves.add_item(file == winning_party ? i18n::text(N_("Winning party (banked at the win)"))
                                             : gs(campaign_save_name(file)));
    }
    const auto campaign_game = original::game_of(campaign_().identity());
    original_games_ = original_games_of(campaign_game);
    original_parties_.clear();
    whole_original_party_ = false;
    auto &load = required_node<Button>(*this, "Margin/Rows/Buttons/Load");
    load.hide();
    load.set_disabled(true);
    for (const auto game : original_games_)
    {
        if (campaign_game != GoldBoxGame::curse_of_the_azure_bonds)
        {
            saves.add_item(i18n::text(N_("Removed DOS characters")));
            continue;
        }
        saves.add_item(i18n::text(game == GoldBoxGame::pool_of_radiance
                                      ? N_("Saved in the original Pool of Radiance")
                                      : N_("Saved in the original Curse of the Azure Bonds")));
    }
    if (campaign_game != GoldBoxGame::curse_of_the_azure_bonds &&
        campaign_game != GoldBoxGame::secret_of_the_silver_blades &&
        GameFolderQuestions::folder_chosen(application_settings(*this), earlier))
    {
        const auto folder = game_folder_of(application_settings(*this), earlier);
        original_parties_ = original_party_files(original_save_folder(folder), earlier);
        for (const auto &file : original_parties_)
        {
            const char slot = static_cast<char>(
                std::toupper(static_cast<unsigned char>(path_text(file.stem()).back())));
            saves.add_item(i18n::format(N_("DOS saved party {letter}"),
                                        {{"letter", gs(std::string(1, slot))}}));
        }
    }
    required_node<ItemList>(*this, "Margin/Rows/Lists/MemberColumn/Members").clear();
    required_node<Button>(*this, "Margin/Rows/Buttons/Add").set_disabled(true);
    required_node<Label>(*this, "Margin/Rows/Status")
        .set_text(i18n::text(saves.get_item_count() == 0 ? texts.none : texts.choose));
    popup_centered();
}

void EarlierGameDialog::select_save(std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >=
                         saves_.size() + original_games_.size() + original_parties_.size())
    {
        return;
    }
    if (const auto game = folder_to_ask())
    {
        ask_folder(*game, index);
        return;
    }
    list_members(index);
}

// The earlier game's folder, whose save is read, then the campaign's own,
// whose item lists the characters' items are matched against.
std::optional<GoldBoxGame> EarlierGameDialog::folder_to_ask() const
{
    for (const auto game : {earlier_game(), original::game_of(campaign_().identity())})
    {
        if (!GameFolderQuestions::folder_chosen(application_settings(*this), game))
        {
            return game;
        }
    }
    return std::nullopt;
}

// A folder the search found, or none, is asked about before the import reads
// from it, as at startup (the user's decision, 2026-11-20). The dialog steps
// aside while the questions show, both being exclusive, and comes back when
// they close: with the save's characters once the folders are known, without
// them when the player goes back.
void EarlierGameDialog::ask_folder(GoldBoxGame game, std::int64_t save_index)
{
    hide();
    folder_questions_->ask(
        {game},
        [this, save_index]
        {
            popup_centered();
            presentation::run_guarded(*this,
                                      [&]
                                      {
                                          // The directory picker may have revealed DOS party slots.
                                          open();
                                          required_node<ItemList>(
                                              *this, "Margin/Rows/Lists/SaveColumn/Saves")
                                              .select(static_cast<int>(save_index));
                                          select_save(save_index);
                                      });
        },
        [this]
        {
            required_node<ItemList>(*this, "Margin/Rows/Lists/SaveColumn/Saves").deselect_all();
            popup_centered();
        });
}

void EarlierGameDialog::list_members(std::int64_t index)
{
    auto &members = required_node<ItemList>(*this, "Margin/Rows/Lists/MemberColumn/Members");
    members.clear();
    members_.clear();
    brought_.clear();
    original_characters_.clear();
    chosen_original_.reset();
    whole_original_party_ = false;
    auto &load = required_node<Button>(*this, "Margin/Rows/Buttons/Load");
    load.hide();
    load.set_disabled(true);
    required_node<Button>(*this, "Margin/Rows/Buttons/Add").set_disabled(true);
    if (static_cast<std::size_t>(index) >= saves_.size() + original_games_.size())
    {
        list_original_members(earlier_game(),
                              original_parties_.at(static_cast<std::size_t>(index) - saves_.size() -
                                                   original_games_.size()));
        return;
    }
    if (static_cast<std::size_t>(index) >= saves_.size())
    {
        list_original_members(original_games_.at(static_cast<std::size_t>(index) - saves_.size()));
        return;
    }
    const auto earlier = earlier_game();
    const auto &file = saves_[static_cast<std::size_t>(index)];
    auto save = saved_party(application_settings(*this), file, earlier);
    auto &party = save.party;
    source_wealth_ = party.wealth;
    champions_bank_lots_ = save.champions_bank_lots;
    // A winning party offers its winners, its permanent NPCs after its
    // player characters; another save its player characters.
    std::vector<MemberId> offered;
    if (file == winning_party_file(earlier))
    {
        offered = winners(party);
    }
    else
    {
        for (const auto &member : party.roster)
        {
            if (member.npc_source.empty())
            {
                offered.push_back(member.id);
            }
        }
    }
    player_characters_ = 0;
    for (const auto id : offered)
    {
        auto &member = *std::ranges::find(party.roster, id, &PartyMember::id);
        player_characters_ += member.npc_source.empty() ? 1 : 0;
        members.add_item(member_row(member));
        members_.push_back(std::move(member));
    }
    brought_.assign(members_.size(), false);
    required_node<Label>(*this, "Margin/Rows/Status")
        .set_text(i18n::text(members_.empty() ? N_("This save holds no player characters.")
                                              : N_("Choose a character to bring into the party.")));
}

// Curse's Add Character looks for every game's characters in its own save
// folder, where the player copied them; OpenGoldBox also looks in the game's
// own.
void EarlierGameDialog::list_original_members(GoldBoxGame game,
                                              const std::filesystem::path &party_file)
{
    const auto &settings = application_settings(*this);
    const auto campaign_game = original::game_of(campaign_().identity());
    const auto game_folder = game_folder_of(settings, game);
    std::vector<std::filesystem::path> save_folders{original_save_folder(game_folder)};
    chosen_original_ = game;
    source_wealth_ = {};
    champions_bank_lots_.reset();
    whole_original_party_ = !party_file.empty();
    if (whole_original_party_)
    {
        auto saved = read_original_party(party_file, game_folder, game);
        original_characters_ = std::move(saved.members);
        champions_bank_lots_ = saved.champions_bank_lots;
    }
    else if (campaign_game == GoldBoxGame::curse_of_the_azure_bonds)
    {
        if (game != campaign_game)
        {
            save_folders.push_back(original_save_folder(game_folder_of(settings, campaign_game)));
        }
        for (const auto &folder : save_folders)
        {
            for (auto &saved : read_original_saved_characters(folder, game_folder, game))
            {
                original_characters_.push_back(std::move(saved));
            }
        }
    }
    else
    {
        original_characters_ = read_removed_characters(save_folders.front(), game_folder, game);
    }
    auto &members = required_node<ItemList>(*this, "Margin/Rows/Lists/MemberColumn/Members");
    auto candidates = std::move(original_characters_);
    original_characters_.clear();
    const bool exclude_active = !whole_original_party_ &&
                                campaign_game != GoldBoxGame::curse_of_the_azure_bonds &&
                                campaign_game != GoldBoxGame::dark_queen_of_krynn;
    const auto &party = campaign_();
    for (auto &saved : candidates)
    {
        auto member = original_member(settings, saved, game);
        // The Pascal ScanSaveFiles checks the active party by name. Dark Queen
        // compares addresses instead, so a previously added name appears again.
        if (exclude_active &&
            std::ranges::any_of(party.state().slots,
                                [&](MemberId id)
                                {
                                    return id && party.member(id).character.sheet().name ==
                                                     member.character.sheet().name;
                                }))
        {
            continue;
        }
        const auto row = member_row(member);
        members.add_item(
            saved.saved_game && !whole_original_party_
                ? i18n::format(N_("{member}, saved game {letter}"),
                               {{"member", row}, {"letter", gs(std::string(1, *saved.saved_game))}})
                : row);
        members_.push_back(std::move(member));
        original_characters_.push_back(std::move(saved));
    }
    player_characters_ = members_.size();
    brought_.assign(members_.size(), false);
    if (whole_original_party_)
    {
        auto &load = required_node<Button>(*this, "Margin/Rows/Buttons/Load");
        load.show();
        load.set_disabled(members_.empty());
        required_node<Label>(*this, "Margin/Rows/Status")
            .set_text(i18n::text(members_.empty()
                                     ? N_("This DOS save has no eligible party members.")
                                     : N_("Load this roster into the new game.")));
        return;
    }
    required_node<Label>(*this, "Margin/Rows/Status")
        .set_text(members_.empty()
                      ? i18n::format(
                            N_("No characters saved by the original game were found in {folder}."),
                            {{"folder", gs(path_text(save_folders.front()))}})
                      : i18n::text(N_("Choose a character to bring into the party.")));
}

void EarlierGameDialog::select_member(std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= members_.size())
    {
        return;
    }
    member_index_ = static_cast<std::size_t>(index);
    show_member_state();
}

void EarlierGameDialog::show_member_state()
{
    if (whole_original_party_)
    {
        return;
    }
    // A player character takes one of the six PC positions, an NPC one of the
    // two NPC positions.
    const auto &slots = campaign_().state().slots;
    const bool npc = chosen_is_npc();
    const auto first = slots.begin() + (npc ? 6 : 0);
    const bool full = std::none_of(first, first + (npc ? 2 : 6),
                                   [](auto id)
                                   {
                                       return !id;
                                   });
    const bool brought = brought_.at(member_index_);
    required_node<Button>(*this, "Margin/Rows/Buttons/Add").set_disabled(brought || full);
    const bool own_game = chosen_original_ == original::game_of(campaign_().identity());
    const auto *const arrival =
        npc ? N_("Joins in an NPC position with its levels and experience. Its money stays behind.")
        : own_game ? N_("Joins as it was saved: its levels, experience, spells, items and money.")
                   : texts_of(earlier_game()).arrival;
    required_node<Label>(*this, "Margin/Rows/Status")
        .set_text(i18n::text(brought ? N_("Brought into the party.")
                             : full  ? (npc ? N_("Both NPC positions are occupied.")
                                            : N_("All six PC positions are occupied."))
                                     : arrival));
}

void EarlierGameDialog::add()
{
    if (whole_original_party_ || member_index_ >= members_.size() || brought_.at(member_index_))
    {
        return;
    }
    bring_in(campaign_(), member_index_);
    brought_[member_index_] = true;
    member_added_();
    show_member_state();
}

void EarlierGameDialog::bring_in(CampaignParty &party, std::size_t index)
{
    const auto &member = members_.at(index);
    // A character the original of the campaign's own game saved joins as it
    // was saved, as the original adds it.
    if (chosen_original_ == original::game_of(campaign_().identity()))
    {
        (void)add_original_saved_character(party, original_characters_.at(index));
        return;
    }
    const auto earlier = earlier_game();
    auto purse = source_wealth_;
    auto place = index, count = player_characters_;
    if (chosen_original_ &&
        original::game_of(party.identity()) != GoldBoxGame::curse_of_the_azure_bonds)
    {
        // In a DOS save the purse already belongs to this individual.
        const auto &money = original_characters_.at(index).creature.stored.wealth;
        std::ranges::copy(money, purse.begin());
        place = 0;
        count = 1;
    }
    (void)bring_into_sequel(
        party, member,
        {.earlier = earlier,
         .sequel_folder =
             game_folder_of(application_settings(*this), original::game_of(campaign_().identity())),
         .source_wealth = purse,
         .player_character = place,
         .player_characters = count,
         .gateway_money_kept = settings::gateway_money_kept(),
         .champions_bank_lots = champions_bank_lots_,
         .roster = whole_original_party_ ? CampaignParty::TransferRoster::saved_party
                                         : CampaignParty::TransferRoster::individual});
}

void EarlierGameDialog::load_party()
{
    if (!whole_original_party_ || members_.empty())
    {
        return;
    }
    if (!campaign_().state().roster.empty())
    {
        auto &confirmation = required_node<Window>(*this, "Replace");
        confirmation.set("dialog_text",
                         i18n::text(N_("Replace the assembled party with this DOS party?")));
        confirmation.popup_centered();
        return;
    }
    replace_party();
}

void EarlierGameDialog::replace_party()
{
    if (!whole_original_party_ || members_.empty())
    {
        return;
    }
    auto &destination = campaign_();
    const auto game = original::game_of(destination.identity());
    const RulesFiles files{presentation::path_from_godot(game_rules_file()),
                           game_folder_of(application_settings(*this), game), game};
    auto replacement = new_campaign_party(game_rules_of(destination), files);
    for (std::size_t index = 0; index < members_.size(); ++index)
    {
        bring_in(*replacement, index);
    }
    // Commit only after every eligible member and its records have converted.
    destination.restore(replacement->state());
    member_added_();
    close();
}

void EarlierGameDialog::close()
{
    hide();
}
