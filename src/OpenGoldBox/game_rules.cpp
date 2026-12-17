#include "game_rules.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/srd5.h"
#include "opengold/ua_session.h"
#include <map>
#include <mutex>
#include <stdexcept>

namespace
{
// The original rules' monsters and item types from the game's folder, read
// once: they do not change while the game runs.
const opengold::original::Content &original_content(const RulesFiles &files)
{
    static std::mutex guard;
    static std::map<std::filesystem::path, opengold::original::Content> loaded;
    const std::scoped_lock lock(guard);
    // A design's monsters are its own: each design is read once.
    const auto design = files.game == opengold::GoldBoxGame::unlimited_adventures;
    const auto &folder = design ? files.design : files.original_game;
    if (const auto found = loaded.find(folder); found != loaded.end())
    {
        return found->second;
    }
    return loaded
        .emplace(folder, design ? opengold::ua::load_design_content(
                                      opengold::ua::DesignFiles(files.original_game, files.design))
                                : opengold::load_original_content(folder, files.game))
        .first->second;
}

// The item definitions a new character's equipment is copied from, read from
// the game's folder once: The Dark Queen's come from its whole campaign.
const std::map<unsigned, opengold::por::Equipment> &item_definitions(const RulesFiles &files)
{
    static std::mutex guard;
    static std::map<std::filesystem::path, std::map<unsigned, opengold::por::Equipment>> loaded;
    const std::scoped_lock lock(guard);
    if (const auto found = loaded.find(files.original_game); found != loaded.end())
    {
        return found->second;
    }
    return loaded
        .emplace(files.original_game,
                 opengold::load_item_definitions(files.original_game, files.game))
        .first->second;
}

std::shared_ptr<const opengold::rules::CharacterRules> character_rules(const GameRules &rules,
                                                                       const RulesFiles &files)
{
    if (rules.set != GameRules::Set::original)
    {
        return opengold::srd5::character_rules();
    }
    if (files.game != opengold::GoldBoxGame::unlimited_adventures)
    {
        return opengold::original::character_rules(rules.aging, files.game);
    }
    // A design's characters start as its game record says.
    const opengold::ua::DesignFiles design(files.original_game, files.design);
    const auto record = design.data("GAME", 1);
    const auto game = record ? opengold::ua::decode_game_settings(*record) : std::nullopt;
    if (!game)
    {
        throw std::runtime_error("The design's game record does not decode");
    }
    return opengold::original::design_character_rules(rules.aging,
                                                      opengold::ua::starting_stock(*game));
}
} // namespace

void outfit_for_game(opengold::CampaignParty &party, opengold::MemberId id, const RulesFiles &files)
{
    if (files.game == opengold::GoldBoxGame::unlimited_adventures)
    {
        opengold::ua::outfit_new_character(
            party, id, opengold::ua::DesignFiles(files.original_game, files.design));
    }
    if (opengold::is_buck_rogers(files.game))
    {
        opengold::outfit_buck_rogers_character(party, id, buck_rogers_stock(files));
        return;
    }
    const auto *definitions = original_starting_definitions(files);
    if (definitions && game_rules_of(party).set == GameRules::Set::original)
    {
        opengold::outfit_original_character(party, id, *definitions);
    }
}

const std::map<unsigned, opengold::por::Equipment> *
original_starting_definitions(const RulesFiles &files)
{
    // These games supply equipment during native character creation.
    const bool equips = files.game == opengold::GoldBoxGame::pools_of_darkness ||
                        files.game == opengold::GoldBoxGame::treasures_of_the_savage_frontier ||
                        files.game == opengold::GoldBoxGame::champions_of_krynn ||
                        files.game == opengold::GoldBoxGame::death_knights_of_krynn ||
                        files.game == opengold::GoldBoxGame::dark_queen_of_krynn;
    return equips ? &item_definitions(files) : nullptr;
}

const std::vector<opengold::original::ItemKind> &original_item_kinds(const RulesFiles &files)
{
    static std::mutex guard;
    static std::map<std::filesystem::path, std::vector<opengold::original::ItemKind>> loaded;
    const std::scoped_lock lock(guard);
    // A design's items are its own: each design is read once.
    const auto design = files.game == opengold::GoldBoxGame::unlimited_adventures;
    const auto &folder = design ? files.design : files.original_game;
    if (const auto found = loaded.find(folder); found != loaded.end())
    {
        return found->second;
    }
    if (!design)
    {
        return loaded.emplace(folder, opengold::load_item_kinds(folder, files.game)).first->second;
    }
    const auto items =
        opengold::ua::load_design_items(opengold::ua::DesignFiles(files.original_game, folder));
    std::vector<opengold::por::Equipment> catalogue;
    for (unsigned number = 1; number <= items.items.size(); ++number)
    {
        if (auto item = opengold::ua::design_item(items, number, true))
        {
            catalogue.push_back(std::move(*item));
        }
    }
    return loaded
        .emplace(folder, opengold::item_kinds(items.types, catalogue, items.words, files.game))
        .first->second;
}

const opengold::BuckRogersStock &buck_rogers_stock(const RulesFiles &files)
{
    static std::mutex guard;
    static std::map<std::filesystem::path, opengold::BuckRogersStock> loaded;
    const std::scoped_lock lock(guard);
    if (const auto found = loaded.find(files.original_game); found != loaded.end())
    {
        return found->second;
    }
    return loaded
        .emplace(files.original_game,
                 opengold::load_buck_rogers_stock(files.original_game, files.game))
        .first->second;
}

std::unique_ptr<opengold::rules::RulesModule> make_rules_module(const GameRules &rules,
                                                                const RulesFiles &files)
{
    if (rules.set == GameRules::Set::original)
    {
        return opengold::original::rules_module(original_content(files));
    }
    return opengold::srd5::load(files.srd_pack);
}

std::shared_ptr<opengold::CampaignParty> new_campaign_party(const GameRules &rules,
                                                            const RulesFiles &files)
{
    return std::make_shared<opengold::CampaignParty>(make_rules_module(rules, files),
                                                     character_rules(rules, files));
}

GameRules game_rules_of(const opengold::CampaignRules &saved)
{
    // Any other module is the SRD's: decoding refuses a module this build does
    // not play.
    if (saved.identity.module != opengold::original::identity().module)
    {
        return {};
    }
    const auto aging = opengold::original::aging_named(saved.setting);
    if (!aging)
    {
        throw std::runtime_error("Unknown aging setting in the campaign save");
    }
    return {GameRules::Set::original, *aging};
}

GameRules game_rules_of(const opengold::CampaignParty &party)
{
    return game_rules_of(opengold::CampaignRules{party.identity(), party.game_setting()});
}

LoadedCampaign
load_campaign_under_its_rules(std::string_view bytes, const RulesFiles &files,
                              std::string_view assets,
                              const std::function<opengold::por::RolfTourSession()> &make_town)
{
    const auto rules = game_rules_of(opengold::saved_campaign_rules(bytes));
    auto module = make_rules_module(rules, files);
    auto creation = character_rules(rules, files);
    auto saved = opengold::decode_campaign(bytes, *creation, *module, assets, make_town);
    return {std::make_shared<opengold::CampaignParty>(std::move(module), std::move(creation)),
            std::move(saved)};
}

opengold::SavedCampaign
decode_under_party_rules(std::string_view bytes, const opengold::CampaignParty &party,
                         std::string_view assets,
                         const opengold::por::RolfTourSession *town_template)
{
    return opengold::decode_campaign(bytes, *party.character_rules(), party.rule_module(), assets,
                                     town_template);
}
