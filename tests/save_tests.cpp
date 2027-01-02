#include "opengold/campaign_save.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/save_file.h"
#include "opengold/item_conversion.h"
#include "opengold/srd5.h"
#include "opengold/combat_demo.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_spells.h"
#include "opengold/ua_session.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <utility>
#include <filesystem>
#include <iostream>
#include <chrono>
#include <fstream>
#include <iterator>
using namespace opengold;

namespace
{
using opengold::test::check;
using opengold::test::rejects;

// The message f throws, or an empty string when f does not throw.
template <class F> std::string rejection_message(F f)
{
    try
    {
        f();
    }
    catch (const std::exception &e)
    {
        return e.what();
    }

    return {};
}

// The checksum line covers only the body, so rewriting the header number
// changes nothing but the claimed version.
std::string with_save_version(const std::string &saved, unsigned version)
{
    return "OPENGOLD-CAMPAIGN " + std::to_string(version) + saved.substr(saved.find('\n'));
}

std::string changed_identity(const std::string &saved, const std::string &identity,
                             const std::string &replacement = "incompatible")
{
    auto start = saved.find('\n', saved.find('\n') + 1) + 1;
    auto body = saved.substr(start);
    auto position = body.find('"' + identity + '"');
    check(position != body.npos, "Identity must be present");
    body.replace(position, identity.size() + 2, '"' + replacement + '"');
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : body)
    {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    return saved.substr(0, saved.find('\n') + 1) + std::to_string(hash) + '\n' + body;
}

auto module()
{
    return srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                      "data/rules/srd-5.2.1/combat.rules");
}

Character character(std::string klass)
{
    rules::CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = klass;
    d.alignment = "neutral_good";
    d.background = "soldier";
    if (klass == "wizard")
    {
        d.training["class:wizard"] = {"medicine", "nature"};
    }
    d.name = "Save test " + klass;
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    por::CharacterAppearance a;
    a.portrait = "human-male-fighter-01.png";
    return Character(*srd5::character_rules(), d, a);
}

auto prototype()
{
    std::vector<std::uint8_t> bytes{0, 0};
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    // Each LOOK increments a persistent cell, then completes.
    bytes.insert(bytes.end(), {4, 1, 0x10, 0x98, 0, 1, 1, 0x10, 0x98, 0});
    auto p =
        std::make_shared<const por::EclProgram>(por::EclProgram::decode(bytes, "save fixture"));
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs[0] = p;
    return por::RolfTourSession({}, p, {}, 0x9914, {}, resources);
}

void settle(por::RolfTourSession &town)
{
    for (int i = 0; i < 100 && town.snapshot().phase == por::TourPhase::running; ++i)
    {
        town.advance(1);
    }
    check(town.can_leave(), "Fixture must finish");
}

std::string campaign_payload(unsigned version, const std::string &body)
{
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : body)
    {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    return "OPENGOLD-CAMPAIGN " + std::to_string(version) + '\n' + std::to_string(hash) + '\n' +
           body;
}

void fog_saves(const std::filesystem::path &directory)
{
    // Two authored resource banks. CAMP is a test travel trigger; ordinary
    // movement/search entries exit. Entry 4 selects the destination map.
    const auto travel_program = [](unsigned area, unsigned destination)
    {
        std::vector<std::uint8_t> bytes{0, 0};
        for (unsigned slot = 0; slot < 5; ++slot)
        {
            const unsigned address = slot == 2 ? 0x9915 : slot == 4 ? 0x9919 : 0x9914;
            bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(address & 255),
                                       static_cast<std::uint8_t>(address >> 8)});
        }
        bytes.insert(bytes.end(),
                     {0, 32, 0, static_cast<std::uint8_t>(destination), 0, 33, 0,
                      static_cast<std::uint8_t>(area), 0, static_cast<std::uint8_t>(area ? 2 : 0),
                      0, static_cast<std::uint8_t>(area ? 255 : 0), 0});
        return std::make_shared<const por::EclProgram>(
            por::EclProgram::decode(bytes, "fog travel fixture"));
    };
    auto resources = std::make_shared<por::PhlanResources>();
    resources->map = por::GeoMap{};
    resources->programs[0] = travel_program(0, 20);
    resources->programs[20] = travel_program(20, 0);
    auto district = std::make_shared<por::PhlanResources>();
    district->map = por::GeoMap{};
    district->script = 20; // the Slums script loads it
    district->bank = 2;
    resources->districts[20] = district;
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    por::RolfTourSession town({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle(town);
    town.explore(por::ExplorationCommand::turn_right);
    town.explore(por::ExplorationCommand::forward);
    settle(town);
    (void)town.observe_view();
    const auto city = town.snapshot();
    check(city.visited.count() == 2 && city.seen.test(3),
          "City tracks both walked squares and forward sight");
    town.explore(por::ExplorationCommand::camp);
    settle(town);
    check(town.snapshot().area_id == 20 && town.snapshot().seen.count() == 1 &&
              !town.snapshot().seen.test(3),
          "A new district does not inherit knowledge from matching coordinates in the city");
    town.explore(por::ExplorationCommand::turn_around);
    (void)town.observe_view();
    const auto slums = town.snapshot();
    check(slums.seen != city.seen && slums.visited.count() == 1,
          "Districts retain independent seen and visited histories");

    const auto saved = encode_campaign(*party, &town, "fog-fixture");
    const auto path = directory / "fog.ogs";
    write_campaign_file(path, saved);
    por::RolfTourSession base({}, resources->programs.at(0), {}, 0x9914, {}, resources);
    auto rules = module();
    auto loaded = decode_campaign(read_campaign_file(path), *srd5::character_rules(), *rules,
                                  "fog-fixture", &base);
    auto replacement = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    replacement->restore(std::move(loaded.party));
    auto &restored = *loaded.town;
    restored.attach_restored_party(replacement);
    check(restored.snapshot().seen == slums.seen && restored.snapshot().visited == slums.visited,
          "Disk reload restores the active district's exact knowledge");
    check(encode_campaign(*replacement, &restored, "fog-fixture") == saved,
          "All district knowledge round trips canonically");
    restored.explore(por::ExplorationCommand::camp);
    settle(restored);
    check(restored.snapshot().area_id == 0 && restored.snapshot().seen == city.seen &&
              restored.snapshot().visited == city.visited,
          "Returning after reload recovers the inactive district's exact history");
    restored.explore(por::ExplorationCommand::camp);
    settle(restored);
    check(restored.snapshot().area_id == 20 && restored.snapshot().seen == slums.seen,
          "Revisiting retains the other district's history too");

    auto single = prototype();
    single.campaign_party(party);
    settle(single);
    single.explore(por::ExplorationCommand::turn_right);
    (void)single.observe_view();
    const auto current = encode_campaign(*party, &single, "fog-fixture");
    auto body = current.substr(current.find('\n', current.find('\n') + 1) + 1);
    // Split the body around the active area's knowledge record so malformed
    // records can be spliced in while every other field stays current.
    const auto seen = single.snapshot().seen.to_string();
    // Released games retain their exact 256-character format-53 field.
    const auto knowledge = "1 0 \"" + seen.substr(seen.size() - 256) + "\" ";
    const auto knowledge_at = body.rfind(knowledge);
    check(knowledge_at != body.npos, "The town fixture records its sight knowledge");
    const auto after_knowledge = body.substr(knowledge_at + knowledge.size());
    body.resize(knowledge_at);
    auto town_base = prototype();
    const auto decode_with_knowledge = [&](const std::string &fields)
    {
        return decode_campaign(campaign_payload(save_version, body + fields + after_knowledge),
                               *srd5::character_rules(), *rules, "fog-fixture", &town_base);
    };
    check(decode_with_knowledge(knowledge).town->snapshot().seen == single.snapshot().seen,
          "The reassembled fixture loads its exact knowledge");
    for (const auto &invalid :
         {std::string("0 "), "1 0 \"" + std::string(256, '0') + "\" ",
          "1 99 \"" + std::string(256, '1') + "\" ", "1 0 \"" + std::string(255, '1') + "x\" "})
    {
        rejects(
            [&]
            {
                (void)decode_with_knowledge(invalid);
            });
    }
    check(encode_campaign(*party, &single, "fog-fixture") == current,
          "Malformed fog saves leave the live campaign untouched");
}

void file_safety(const std::filesystem::path &directory)
{
    const auto path = directory / "storage.save";
    auto temporary = path;
    temporary += ".tmp";
    auto backup = path;
    backup += ".bak";
    const auto has_temporary = [&]
    {
        for (const auto &entry : std::filesystem::directory_iterator(directory))
        {
            if (entry.path().filename().string().starts_with("storage.save.tmp"))
            {
                return true;
            }
        }
        return false;
    };
    const std::string first("first\0checkpoint", 16);
    write_save_file(path, first, 64);
    check(read_save_file(path, 64) == first, "Storage preserves binary checkpoint bytes");
    check(!has_temporary(), "Successful save consumes its temporary file");
    write_save_file(path, "second", 64);
    check(read_save_file(backup, 64) == first, "Storage retains the preceding checkpoint");
    rejects(
        [&]
        {
            write_save_file(path, "oversized", 4);
        });
    rejects(
        [&]
        {
            (void)read_save_file(path, 4);
        });
    check(read_save_file(path, 64) == "second" && !has_temporary(),
          "Size rejection leaves the current save intact");

    // Force failure after the temporary file is written and verified.
    std::filesystem::remove(backup);
    std::filesystem::create_directory(backup);
    rejects(
        [&]
        {
            write_save_file(path, "third", 64);
        });
    check(read_save_file(path, 64) == "second",
          "Failed backup/replacement preserves the current save");
    check(!has_temporary(), "Failed replacement removes its owned temporary file");
    std::filesystem::remove(backup);
    write_save_file(path, "third", 64);
    check(read_save_file(path, 64) == "third" && read_save_file(backup, 64) == "second",
          "Retry succeeds after replacement failure");

    // Files left by interrupted or concurrent writes are not ours to remove.
    {
        std::ofstream held(temporary, std::ios::binary);
        held << "another writer";
    }
    write_save_file(path, "fourth", 64);
    check(read_save_file(temporary, 64) == "another writer" && read_save_file(path, 64) == "fourth",
          "Unowned temporary file survives and does not block a save");
    std::filesystem::remove(temporary);
    write_save_file(path, {}, 64);
    check(read_save_file(path, 64).empty(), "Empty checkpoints round trip");
    rejects(
        [&]
        {
            (void)read_save_file(directory / "missing.save", 64);
        });
}

// The current and explicitly registered prior layouts load. An unknown version
// is refused with a message naming it and the current version. A different rules
// version or content alone refuses nothing; only another rules module does.
void check_save_version(const std::string &saved, const rules::RulesModule &rules,
                        const por::RolfTourSession &town_template)
{
    const auto decode_error = [&](const std::string &bytes)
    {
        return rejection_message(
            [&]
            {
                (void)decode_campaign(bytes, *srd5::character_rules(), rules, "fixture-v1",
                                      &town_template);
            });
    };
    check(saved.starts_with("OPENGOLD-CAMPAIGN " + std::to_string(save_version) + "\n"),
          "The writer emits the save version at the start of the file");
    check(decode_error(saved).empty(), "The current writer's campaign loads");
    auto damaged = saved;
    damaged.back() ^= 1;
    check(decode_error(damaged) == "Campaign save checksum mismatch",
          "The campaign body must pass checksum validation");
    for (const unsigned other : {58U, save_version + 1, 45U})
    {
        const auto refusal = decode_error(with_save_version(saved, other));
        check(refusal == "This save is version " + std::to_string(other) +
                             ". OpenGoldBox cannot load it. The current save version is " +
                             std::to_string(save_version) + ".",
              "A save of version " + std::to_string(other) + " is refused naming both versions");
        check(refused_save_version(refusal) == std::to_string(other),
              "A refusal names the save's version for the host to translate");
        check(rejection_message(
                  [&]
                  {
                      (void)saved_campaign_rules(with_save_version(saved, other));
                  }) == refusal,
              "Reading only a save's rules refuses another version first");
    }
    check(!refused_save_version("Campaign save checksum mismatch") &&
              !refused_save_version(save_version_message),
          "Only a refusal of another version names a version");
    check(decode_error(changed_identity(saved, rules.identity().version, "0.6.61")).empty() &&
              decode_error(changed_identity(saved, rules.identity().content, "other-content"))
                  .empty(),
          "A campaign from another rules version or content loads");
    check(decode_error(changed_identity(saved, rules.identity().module)) ==
              "Campaign rules module mismatch",
          "A campaign from another rules module is refused");
}

void migrate_frozen_buck_save_and_vault()
{
    constexpr auto game = GoldBoxGame::countdown_to_doomsday;
    const auto fixtures = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "tests/fixtures";
    const auto bytes = read_campaign_file(fixtures / "v59-buck.ogs");
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    original::Content content;
    content.game = game;
    CampaignParty party(original::rules_module(content), creation);
    const auto load = [&](const std::string &input)
    {
        return decode_campaign(input, *creation, party.rule_module(), "migration-v59", nullptr);
    };
    const auto migrated = load(bytes);
    const auto &member = migrated.party.roster.at(0);
    for (const auto &text : {member.character.creation_data().rules_data, member.vitals.resources})
    {
        const auto record = original::buck_rogers_record_of(text);
        check(
            text.starts_with(original::ground_record_format) && record && record->effects.empty() &&
                record->creature.name == "Veteran" && record->creature.credits == 4567 &&
                record->creature.hit_points == 4 && record->items.at(0).type == 15 &&
                record->items.at(0).quantity == 3 && record->alternate_items.at(0).type == 31 &&
                record->alternate_items.at(0).quantity == 2,
            "The frozen v59 draft and live record migrate with both equipment lists and no invented effects");
    }
    party.restore(migrated.party);
    const auto upgraded = encode_campaign(party, nullptr, "migration-v59", game);
    party.restore(load(upgraded).party);
    check(encode_campaign(party, nullptr, "migration-v59", game) == upgraded,
          "Migrating the prior writer is idempotent");
    const auto old_vault = read_campaign_file(fixtures / "v59-vault.ogs");
    const auto vault = por::decode_vault(old_vault);
    const auto upgraded_vault = por::encode_vault(vault);
    check(vault.money[4] == 57 &&
              por::encode_vault(por::decode_vault(upgraded_vault)) == upgraded_vault,
          "The separate version 59 vault migrates without changing its balance");
    auto damaged = old_vault;
    damaged.back() ^= 1;
    rejects(
        [&]
        {
            (void)por::decode_vault(damaged);
        });
    auto future = old_vault;
    future.replace(future.find("59"), 2, "99");
    rejects(
        [&]
        {
            (void)por::decode_vault(future);
        });
}

// The layout of every save this build writes is committed for its version
// (docs/save-schema/v<version>.txt): any change to what a save holds fails
// here until the save version is raised and the new layout committed. The
// records the rules modules and an Unlimited Adventures design keep as text
// are listed by the tags that name their layouts.
void schema_matches_its_version()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    auto town = prototype();
    town.campaign_party(party);
    settle(town);
    auto schema = campaign_save_schema(*party, town);
    schema += "records kept as text, by their tags:\n";
    for (const auto &formats : {srd5::saved_record_formats(), original::saved_record_formats(),
                                std::vector<std::string_view>{ua::UaSession::saved_state_format}})
    {
        for (const auto format : formats)
        {
            schema += "  " + std::string(format) + "\n";
        }
    }
    const auto name = "v" + std::to_string(save_version) + ".txt";
    std::ifstream in(std::filesystem::path(OPENGOLD_SOURCE_DIR) / "docs/save-schema" / name,
                     std::ios::binary);
    const std::string committed{std::istreambuf_iterator<char>(in),
                                std::istreambuf_iterator<char>()};
    if (committed != schema)
    {
        // Beside the test's working directory, which outlives the test.
        const auto generated = std::filesystem::current_path() / ("save-schema-" + name);
        std::ofstream(generated, std::ios::binary) << schema;
        check(false, "The save layout differs from docs/save-schema/" + name +
                         ": raise save_version (opengold/save_version.h) and commit the new "
                         "layout, written to " +
                         generated.string());
    }
}

void read_old_town(std::string_view version)
{
    const auto name = "v" + std::string(version) + "-town.ogs";
    const auto path = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "tests/fixtures" / name;
    const auto bytes = read_campaign_file(path);
    auto base = prototype();
    const auto rules = module();
    auto loaded = decode_campaign(bytes, *srd5::character_rules(), *rules, "fixture-v1", &base);
    check(loaded.town && loaded.town->can_leave() && loaded.party.roster.size() == 1 &&
              loaded.party.roster.front().character.sheet().name == "Save test fighter",
          "A frozen exploration save restores its party and idle script: " + name);
    check(!loaded.party.exit_only_save, "A save predating version 72 allows ordinary saving");
    check(std::ranges::none_of(loaded.party.roster.front().equipment_sets,
                               [](const auto &set)
                               {
                                   return set.has_value();
                               }),
          "Older saves start with both equipment slots empty: " + name);
}

void legacy_appraisal_quotes_roundtrip()
{
    const auto path = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "tests/fixtures/v72-town.ogs";
    auto town = prototype();
    const auto rules = module();
    auto loaded = decode_campaign(read_campaign_file(path), *srd5::character_rules(), *rules,
                                  "fixture-v1", &town);
    check(coins(loaded.party.wealth, Coin::gems) == 2 &&
              coins(loaded.party.wealth, Coin::jewelry) == 1 &&
              loaded.party.pooled_appraisal_quotes == std::array<unsigned, 2>{},
          "A version 72 save retains its legacy pooled valuables without creating a quote");
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    party.restore(std::move(loaded.party));
    const auto value = party.appraise_gem(Coin::gems, GoldBoxGame::pool_of_radiance, true);
    const auto bytes = encode_campaign(party, nullptr, "fixture-v1");
    auto resumed = decode_campaign(bytes, *srd5::character_rules(), *rules, "fixture-v1", nullptr);
    const auto random_state = resumed.party.random_state;
    party.restore(std::move(resumed.party));
    check(value > 0 &&
              party.appraise_gem(Coin::gems, GoldBoxGame::pool_of_radiance, true) == value &&
              party.state().random_state == random_state &&
              coins(party.state().wealth, Coin::gems) == 2,
          "The pending appraisal survives the save without consuming the gem or any extra dice");
    check(party.appraise_gem(Coin::gems, GoldBoxGame::pool_of_radiance) == value &&
              coins(party.state().wealth, Coin::gems) == 1 &&
              party.state().pooled_appraisal_quotes[0] == 0,
          "Taking or selling the recorded gem consumes just its stored quote");
}

void lasting_spell_grant_roundtrip()
{
    const auto path = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "tests/fixtures/v73-town.ogs";
    auto town = prototype();
    const auto rules = module();
    auto loaded = decode_campaign(read_campaign_file(path), *srd5::character_rules(), *rules,
                                  "fixture-v1", &town);
    check(!loaded.party.roster.front().vitals.spells_always_ready,
          "A version 73 save's characters have no lasting spell grant");

    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto granted = party.add_pc(character("fighter")),
               other = party.add_pc(character("fighter"));
    auto state = party.checkpoint();
    state.roster.front().vitals.spells_always_ready = true;
    party.restore(std::move(state));
    const auto resumed = decode_campaign(encode_campaign(party, nullptr, "fixture-v1"),
                                         *srd5::character_rules(), *rules, "fixture-v1", nullptr);

    for (const auto &member : resumed.party.roster)
    {
        check(member.vitals == party.member(member.id).vitals &&
                  member.vitals.spells_always_ready == (member.id == granted),
              "A lasting spell grant is saved with its own character");
    }

    check(resumed.party.roster.size() == 2 && resumed.party.roster.back().id == other,
          "Both characters load");
}

void exit_only_save_roundtrip()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    for (const bool restricted : {false, true})
    {
        party->set_exit_only_save(restricted);
        const auto bytes = encode_campaign(*party, nullptr, "fixture-v1");
        const auto loaded = decode_campaign(bytes, *srd5::character_rules(), party->rule_module(),
                                            "fixture-v1", nullptr);
        check(loaded.party.exit_only_save == restricted,
              "The campaign retains its own Exit Only Save choice");
    }
}

void dialogue_roundtrip()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("fighter"));
    auto town = prototype();
    town.campaign_party(party);
    settle(town);
    const auto state = encode_campaign(*party, &town, "fixture-v1");
    const auto decode = [&](const std::string &bytes)
    {
        return decode_campaign(bytes, *srd5::character_rules(), party->rule_module(), "fixture-v1",
                               &town);
    };
    const std::u8string_view utf8 = u8"Met \u00c9lo\u00efse. \u65e5\u672c\u8a9e. \U0001f9d9";
    const std::string passage(reinterpret_cast<const char *>(utf8.data()), utf8.size());
    const CampaignDialogue dialogue{"Read a proclamation.\n" + passage, passage};
    const auto saved = append_campaign_dialogue(state, dialogue);
    auto loaded = decode(saved);
    check(loaded.dialogue && loaded.dialogue->history == dialogue.history &&
              loaded.dialogue->passage == dialogue.passage,
          "The exact UTF-8 scrollback and active text survive one portable save");
    check(!decode(state).dialogue, "A save without dialogue restores only its campaign state");

    const auto intact_campaign = [&](const std::string &bytes)
    {
        auto restored = decode(bytes);
        check(!restored.dialogue && restored.town && restored.party.slots == loaded.party.slots &&
                  restored.town->snapshot().pose.x == loaded.town->snapshot().pose.x,
              "A damaged transcript is discarded while the campaign state still loads");
    };
    auto damaged = saved;
    damaged.back() ^= 1;
    intact_campaign(damaged);
    damaged.resize(damaged.size() - 8);
    intact_campaign(damaged);

    const auto state_start = state.find('\n', state.find('\n') + 1) + 1;
    const auto framed_state_start = saved.find('\n', state_start) + 1;
    const auto history_start = framed_state_start + state.size() - state_start;
    const auto history_size_end = saved.find('\n', history_start);
    auto oversized = saved;
    oversized.replace(history_start, history_size_end - history_start,
                      std::to_string(campaign_dialogue_limit + 1));
    intact_campaign(oversized);
    auto corrupt_state = saved;
    corrupt_state[framed_state_start] ^= 1;
    rejects(
        [&]
        {
            (void)decode(corrupt_state);
        },
        "Adding dialogue never bypasses the state checksum");
}

void legacy_converted_equipment_retains_usable_items()
{
    constexpr auto game = GoldBoxGame::champions_of_krynn;
    CampaignParty party(module(), srd5::character_rules(), game);
    const auto fighter = party.add_pc(character("fighter"));
    const auto cleric = party.add_pc(character("cleric"));
    por::Equipment later_leather;
    later_leather.stored.type = 31;
    later_leather.stored.stored_name = "Leather Armor";
    const auto earlier = earlier_conversion(later_leather);
    check(earlier.definition == "spear" && equipment_conversion(later_leather, game) == "leather",
          "The legacy conversion confused Krynn's leather with a Pool of Radiance spear");

    auto legacy = party.state();
    std::vector<std::uint64_t> converted;
    std::vector<std::uint64_t> spares;
    std::uint64_t original_armor{};
    for (auto &member : legacy.roster)
    {
        auto inventory = member.character.inventory();
        const auto id = inventory.add({.definition_id = earlier.definition,
                                       .name = "Leather Armor",
                                       .quantity = 1,
                                       .original_type = later_leather.stored.type});
        const auto spare = inventory.add({.definition_id = "club", .name = "Club", .quantity = 1});
        converted.push_back(id);
        spares.push_back(spare);
        member.item_sources.emplace(id, later_leather);
        member.equipped = {id};
        if (member.id == cleric)
        {
            original_armor =
                inventory.add({.definition_id = "chain_mail", .name = "Chain Mail", .quantity = 1});
            member.equipped.push_back(original_armor);
        }
        member.character.replace_inventory(std::move(inventory));
    }
    party.restore(std::move(legacy));
    const auto saved = encode_campaign(party, nullptr, "legacy-armor", game);
    party.restore(decode_campaign(saved, *party.character_rules(), party.rule_module(),
                                  "legacy-armor", nullptr)
                      .party);
    const auto &restored_fighter = party.member(fighter);
    const auto &restored_cleric = party.member(cleric);
    const auto fighter_armor = restored_fighter.character.inventory().find(converted[0]);
    const auto cleric_pack = restored_cleric.character.inventory().find(converted[1]);
    check(restored_fighter.equipped == std::vector{converted[0]} && fighter_armor &&
              fighter_armor->get().definition_id == "leather",
          "Reload keeps the same equipped instance when its corrected slot is available");
    check(restored_cleric.equipped == std::vector{original_armor} && cleric_pack &&
              cleric_pack->get().definition_id == "leather",
          "Reload keeps the unchanged armor when the migrated item conflicts");
    check(restored_fighter.character.inventory().find(spares[0]) &&
              restored_cleric.character.inventory().find(spares[1]),
          "Reload keeps each member's unequipped spare");
}

void planned_spell_preparation_roundtrips()
{
    using namespace std::chrono;
    auto creation = std::shared_ptr(original::character_rules());
    CampaignParty party(original::rules_module(), creation, GoldBoxGame::pool_of_radiance);
    rules::CharacterDraft draft;
    draft.name = "Camp healer";
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = "cleric";
    draft.alignment = "lawful_good";
    RandomState random{54};
    creation->roll_in_place(draft, random);
    const auto member = party.add_pc(Character(*creation, draft, {}));
    const std::vector planned{original::spell_id(3)};
    party.set_spell_plan(member, planned);
    check(party.memorized_spells(member).empty(), "Planning a spell does not memorize it");
    const auto bytes = encode_campaign(party, nullptr, "spell-plan");
    party.restore(
        decode_campaign(bytes, *creation, party.rule_module(), "spell-plan", nullptr).party);
    check(party.spell_plan(member) == planned && party.memorized_spells(member).empty(),
          "Loading retains the spell plan independently of current memorization");
    const auto short_rest = party.rest_at_camp({.duration = minutes{5}}, 0);
    check(short_rest.duration == minutes{5} && party.memorized_spells(member).empty() &&
              party.spell_plan(member) == planned,
          "With the checkbox off, a short rest retains the saved plan for later");
    const auto rest = party.rest_at_camp({.duration = minutes{5}, .until_memorized = true}, 5);
    check(rest.duration > minutes{5} && party.memorized_spells(member) == planned,
          "With the checkbox on, Camp extends the rest and memorizes the saved plan");
}

void roundtrip(const std::filesystem::path &directory)
{
    for (const auto *filename : {"../portrait.png", "a/b.png", "a\\b.png", "portrait.jpg"})
    {
        rejects(
            [&]
            {
                por::CharacterAppearance a;
                a.portrait = filename;
                por::validate_character_appearance(a);
            });
    }
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    auto fighter = party->add_pc(character("fighter"));
    auto wizard = character("wizard");
    auto large = wizard.appearance();
    large.icon_size = por::IconSize::large;
    wizard.appearance(large);
    auto mage = party->add_pc(wizard);
    auto reserve = party->add_pc(character("bard"));
    party->remove(reserve);

    // Version 68 changed the world payload only. This party-only record uses
    // the same serialized roster and reserve fields as version 67.
    const auto older_save = with_save_version(encode_campaign(*party, nullptr, "reserve"), 67);
    auto legacy =
        decode_campaign(older_save, *srd5::character_rules(), *module(), "reserve", nullptr);
    CampaignParty old_party(module(), GoldBoxGame::pool_of_radiance);
    old_party.restore(std::move(legacy.party));
    check(std::ranges::find(old_party.state().slots, reserve) == old_party.state().slots.end() &&
              old_party.member(reserve).character.sheet().name ==
                  party->member(reserve).character.sheet().name,
          "A version 67 save still restores its reserve member");
    old_party.rejoin(reserve);
    check(std::ranges::find(old_party.state().slots, reserve) != old_party.state().slots.end(),
          "The reserve member can rejoin after migration");

    party->set_wealth({0, 0, 0, 500, 0, 0, 2});
    por::Equipment sword;
    sword.stored.type = 36;
    sword.stored.stack_size = 1;
    sword.stored.value = 10;
    party->purchase(fighter, sword);
    party->equip(fighter, 1);
    party->award_experience(300, "save:encounter");
    party->advance(fighter, party->default_advancement(fighter));
    party->advance(mage, party->default_advancement(mage));
    check(party->rest(), "Initial rest");
    party->keep_rest_spells(mage);
    auto state = party->checkpoint();
    state.roster[0].vitals.hit_points = 1;
    // A single level-one slot remains; every other pool is full.
    const std::string spent_slot =
        "SRD13 0 1 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 0 1 0 0 0 0 FX9 1 0 0";
    state.roster[1].vitals.resources = spent_slot;
    // The module rewrites the description whenever it touches the vitals, so
    // keep this hand-built state consistent with what it would write.
    state.roster[1].vitals.description =
        "Level-one spell slots: 1 / 3\nArcane Recovery uses: 1 / 1";
    party->restore(state);
    party->temple_service(fighter, rules::TempleService::cure_light_wounds, 100);
    auto town = prototype();
    town.campaign_party(party);
    settle(town);
    town.explore(por::ExplorationCommand::look);
    settle(town);
    auto path = directory / std::filesystem::path(u8"named save \u00FC.ogs");
    const auto saved = encode_campaign(*party, &town, "fixture-v1");
    write_campaign_file(path, saved);
    auto base = prototype();
    auto rules = module();
    auto loaded = decode_campaign(read_campaign_file(path), *srd5::character_rules(), *rules,
                                  "fixture-v1", &base);
    auto replacement = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    replacement->restore(std::move(loaded.party));
    loaded.town->attach_restored_party(replacement);
    check(encode_campaign(*replacement, &*loaded.town, "fixture-v1") == saved,
          "Complete serialized state round trips");
    check_save_version(saved, *rules, base);
    const auto encounter = [](const CampaignParty &p)
    {
        rules::Encounter e{{8, 8, std::vector<rules::Terrain>(64)}, p.participants()};
        e.participants.push_back({99, "bandit", "Bandit", rules::Side::opposition, {6, 6}});
        return e;
    };
    auto combat_a = rules->create(encounter(*party), 42),
         combat_b = rules->create(encounter(*replacement), 42);
    for (int i = 0; i < 30 && combat_a->snapshot().outcome == rules::Outcome::ongoing; ++i)
    {
        auto command = choose_demo_command(*combat_a);
        check(combat_a->submit(command) && combat_b->submit(command) &&
                  combat_a->save() == combat_b->save(),
              "Next combat continues deterministically after disk reload");
    }
    check(replacement->state().wealth[3] == 390, "Temple charge survives load");
    check(replacement->member(mage).vitals.resources == spent_slot,
          "Spent caster slots survive load");
    replacement->award_experience(300, "save:encounter");
    check(replacement->member(fighter).experience == 300, "No duplicate XP after reload");
    check(replacement->member(mage).character.appearance().icon_size == por::IconSize::large,
          "A Large combat icon survives load");
    check(!replacement->rest(), "Reload must not reset rest timer");
    const auto fighter_rest = replacement->member(fighter).last_rest_minutes;
    const auto mage_vitals = replacement->member(mage).vitals;
    replacement->rejoin(reserve);
    check(replacement->rest(), "A newly eligible reserve can rest after rejoining");
    check(replacement->member(fighter).last_rest_minutes == fighter_rest &&
              replacement->member(mage).vitals == mage_vitals,
          "The rejoined member does not bypass other members' cooldowns or refill their resources");
    replacement->remove(reserve);
    auto wounded = replacement->checkpoint();
    wounded.roster[0].vitals.hit_points = 1;
    replacement->restore(wounded);
    party->restore(std::move(wounded));
    replacement->temple_service(fighter, rules::TempleService::cure_light_wounds, 100);
    party->temple_service(fighter, rules::TempleService::cure_light_wounds, 100);
    check(replacement->member(fighter).vitals == party->member(fighter).vitals &&
              replacement->state().random_state == party->state().random_state,
          "Service RNG continuation matches");
    loaded.town->explore(por::ExplorationCommand::look);
    town.explore(por::ExplorationCommand::look);
    settle(*loaded.town);
    settle(town);
    check(loaded.town->script_variable(por::EclAddress{0x9810}) ==
              town.script_variable(por::EclAddress{0x9810}),
          "Script continuation matches");
    auto next = encode_campaign(*replacement, &*loaded.town, "fixture-v1");
    write_campaign_file(path, next);
    auto backup = path;
    backup += ".bak";
    check(read_campaign_file(backup) == saved, "Overwrite retains previous save");
    write_campaign_file(path, saved);
    check(read_campaign_file(backup) == next, "Second overwrite rotates previous save");
    auto truncated = saved.substr(0, saved.size() / 2);
    write_campaign_file(directory / "truncated.ogs", truncated);
    rejects(
        [&]
        {
            (void)decode_campaign(read_campaign_file(directory / "truncated.ogs"),
                                  *srd5::character_rules(), *rules, "fixture-v1", &base);
        });
    auto corrupt = saved;
    corrupt.back() ^= 1;
    rejects(
        [&]
        {
            (void)decode_campaign(corrupt, *srd5::character_rules(), *rules, "fixture-v1", &base);
        });
    rejects(
        [&]
        {
            (void)decode_campaign(saved, *srd5::character_rules(), *rules, "different-assets",
                                  &base);
        });
    rejects(
        [&]
        {
            (void)decode_campaign(changed_identity(saved, rules->identity().module),
                                  *srd5::character_rules(), *rules, "fixture-v1", &base);
        });
#ifdef _WIN32
    {
        std::ifstream held(path, std::ios::binary);
        rejects(
            [&]
            {
                write_campaign_file(path, next);
            });
        check(read_campaign_file(path) == saved, "Failed file replacement preserves existing save");
    }
#endif
    auto version = saved;
    version.replace(18, 1, "99");
    rejects(
        [&]
        {
            (void)decode_campaign(version, *srd5::character_rules(), *rules, "fixture-v1", &base);
        });
    auto invalid = party->checkpoint();
    invalid.roster[0].vitals.resources =
        "SRD13 999 0 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 \"\" 0 1 0 0 0 0 0 FX9 1 0 0";
    party->restore(std::move(invalid));
    auto malformed = encode_campaign(*party, nullptr, "fixture-v1");
    rejects(
        [&]
        {
            (void)decode_campaign(malformed, *srd5::character_rules(), *rules, "fixture-v1",
                                  nullptr);
        });
    party->begin_combat();
    rejects(
        [&]
        {
            (void)encode_campaign(*party, nullptr, "fixture-v1");
        });
    party->end_combat();
    auto busy = prototype();
    rejects(
        [&]
        {
            (void)encode_campaign(*party, &busy, "fixture-v1");
        });
}
} // namespace

// Level-four characters keep every class and feat choice, and their spent
// feature uses, across a save file. A Fighter Acolyte with Magic Initiate
// (Cleric) took Magic Initiate (Druid) at level four and spent one free cast.
void level_four_roundtrip(const std::filesystem::path &directory)
{
    const auto rules = module();
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    rules::CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "fighter";
    d.alignment = "neutral_good";
    d.background = "acolyte";
    d.name = "Save test initiate";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    d.training = {{"class:fighter", {"acrobatics", "history"}},
                  {"class:fighter:fighting_style", {"defense"}}};
    d.spells =
        rules::SpellChoices{{{"feat:magic_initiate_cleric:ability", {"wisdom"}},
                             {"feat:magic_initiate_cleric:cantrips", {"sacred_flame", "guidance"}},
                             {"feat:magic_initiate_cleric:spell", {"cure_wounds"}}},
                            {},
                            {},
                            {}};
    por::CharacterAppearance look;
    look.portrait = "human-male-fighter-01.png";
    const auto initiate = party->add_pc(Character(*srd5::character_rules(), d, look));
    std::vector<MemberId> others;
    for (const auto *klass : {"cleric", "warlock", "monk", "sorcerer", "wizard"})
    {
        others.push_back(party->add_pc(character(klass)));
    }
    party->award_experience(2700, "save:level-four");
    for (unsigned level = 1; level < 4; ++level)
    {
        for (const auto id : others)
        {
            party->advance(id, party->default_advancement(id));
        }
        auto choice = party->default_advancement(initiate);
        if (level == 3)
        {
            choice.feat = "magic_initiate_druid";
            choice.abilities = {};
            choice.spell_learning = rules::TrainingChoices{
                {"feat:magic_initiate_druid:ability", {"wisdom"}},
                {"feat:magic_initiate_druid:cantrips", {"produce_flame", "starry_wisp"}},
                {"feat:magic_initiate_druid:spell", {"entangle"}}};
        }
        party->advance(initiate, choice);
    }
    auto state = party->checkpoint();
    auto &fighter = state.roster.front();
    check(fighter.character.sheet().level == 4, "The Fighter reaches level four");
    rules->set_hit_points(fighter.vitals, fighter.character.sheet(), 5);
    RandomState random{3};
    rules->use_camp_action(fighter.character.sheet(), fighter.vitals, fighter.character.sheet(),
                           fighter.vitals, "cure_wounds_initiate", random);
    party->restore(std::move(state));
    const auto path = directory / "level four.ogs";
    const auto saved = encode_campaign(*party, nullptr, "fixture-v1");
    write_campaign_file(path, saved);
    auto loaded = decode_campaign(read_campaign_file(path), *srd5::character_rules(), *rules,
                                  "fixture-v1", nullptr);
    auto replacement = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    replacement->restore(std::move(loaded.party));
    check(encode_campaign(*replacement, nullptr, "fixture-v1") == saved,
          "Level-four parties round trip through a save file");
    for (const auto &member : party->state().roster)
    {
        const auto &copy = replacement->member(member.id);
        check(copy.character.sheet().grants == member.character.sheet().grants &&
                  copy.character.sheet().prepared_spells ==
                      member.character.sheet().prepared_spells &&
                  copy.vitals == member.vitals,
              "Every class and feat choice and every spent use survives reload");
    }
    const auto pools = rules
                           ->recovery_info(replacement->member(initiate).character.sheet(),
                                           replacement->member(initiate).vitals)
                           .resources;
    const auto pool = [&](std::string_view id)
    {
        for (const auto &p : pools)
        {
            if (p.id == id)
            {
                return static_cast<int>(p.remaining);
            }
        }
        return -1;
    };
    check(pool("magic_initiate:cure_wounds") == 0 && pool("magic_initiate:entangle") == 1,
          "A spent free cast stays spent and the other stays ready after reload");
    const auto encounter = [](const CampaignParty &p)
    {
        rules::Encounter e{{12, 8, std::vector<rules::Terrain>(96)}, p.participants()};
        e.participants.push_back({99, "bandit", "Bandit", rules::Side::opposition, {10, 6}});
        return e;
    };
    auto combat_a = rules->create(encounter(*party), 17),
         combat_b = rules->create(encounter(*replacement), 17);
    for (int i = 0; i < 30 && combat_a->snapshot().outcome == rules::Outcome::ongoing; ++i)
    {
        const auto command = choose_demo_command(*combat_a);
        check(combat_a->submit(command) && combat_b->submit(command) &&
                  combat_a->save() == combat_b->save(),
              "A level-four fight continues identically after reload");
    }
}

// A game under the original rules keeps their aging setting in its saves, and
// loads only with the character rules for it.
void original_rules_saves_keep_their_aging()
{
    using original::Aging;
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(), std::shared_ptr(original::character_rules(Aging::add)));
    rules::CharacterDraft draft;
    draft.name = "Tester";
    draft.race = "dwarf";
    draft.gender = "male";
    draft.character_class = "fighter";
    draft.alignment = "lawful_good";
    RandomState random{7};
    party->character_rules()->roll_in_place(draft, random);
    (void)party->add_pc(Character(*party->character_rules(), draft, {}));
    const auto saved = encode_campaign(*party, nullptr, "fixture-v1");
    const auto saved_rules = saved_campaign_rules(saved);
    check(saved_rules.identity == original::identity() && saved_rules.setting == "add",
          "An original-rules save names its rules and their aging");
    check(saved_rules.game == GoldBoxGame::pool_of_radiance &&
              saved_campaign_rules(encode_campaign(*party, nullptr, "fixture-v1",
                                                   GoldBoxGame::curse_of_the_azure_bonds))
                      .game == GoldBoxGame::curse_of_the_azure_bonds,
          "A save's header names its game, so loading it can start that game");
    const auto module = original::rules_module();
    const auto loaded = decode_campaign(saved, *original::character_rules(Aging::add), *module,
                                        "fixture-v1", nullptr);
    check(loaded.party.roster.size() == 1 &&
              loaded.party.roster.front().character.creation_data().rules_data == draft.rules_data,
          "An original-rules save loads under the same rules and aging");
    check(rejection_message(
              [&]
              {
                  (void)decode_campaign(saved, *original::character_rules(Aging::original), *module,
                                        "fixture-v1", nullptr);
              }) == "Campaign rules setting mismatch",
          "An original-rules save is refused under another aging");
}

void migrate_original_friends()
{
    const auto creation = std::shared_ptr(original::character_rules(original::Aging::original));
    CampaignParty party(original::rules_module(), creation);
    rules::CharacterDraft draft;
    draft.name = "Original caster";
    draft.race = "human";
    draft.gender = "male";
    draft.character_class = "fighter";
    draft.alignment = "lawful_good";
    RandomState random{7};
    creation->roll_in_place(draft, random);
    const auto id = party.add_pc(Character(*creation, draft, {}));
    auto old = party.state();
    old.time_minutes = 200;
    old.friends_member = id;
    old.friends_bonus = 6;
    old.friends_until = 204;
    const original::Effect other{8, 20, 3, true};
    old.roster[0].vitals.resources = original::rested_state(std::span(&other, 1));
    const auto migrate = [&](const PartyState &state)
    {
        party.restore(state);
        auto bytes = with_save_version(encode_campaign(party, nullptr, "friends"), 59);
        return decode_campaign(bytes, *creation, party.rule_module(), "friends", nullptr).party;
    };
    auto migrated = migrate(old);
    const auto conditions = [](const PartyState &state)
    {
        return original::carried_state(state.roster[0].vitals.resources,
                                       GoldBoxGame::pool_of_radiance)
            .conditions;
    };
    check(migrated.friends_member == 0 && migrated.friends_bonus == 0 &&
              migrated.friends_until == 0 &&
              conditions(migrated) ==
                  std::vector<original::Effect>{other, {original::friends_effect, 4, 6, true}},
          "Only the version 59 Friends caster receives the saved bonus for the remaining minutes");
    party.restore(migrated);
    auto updated = encode_campaign(party, nullptr, "friends");
    party.restore(
        decode_campaign(updated, *creation, party.rule_module(), "friends", nullptr).party);
    check(encode_campaign(party, nullptr, "friends") == updated,
          "The migrated Friends spell is written just once");
    party.advance_time(std::chrono::minutes{4});
    check(conditions(party.state()) == std::vector<original::Effect>{{8, 16, 3, true}},
          "The individual Friends spell expires at the original minute");
    old.friends_until = old.time_minutes;
    check(conditions(migrate(old)) == std::vector<original::Effect>{other},
          "Expired old Friends is cleared");
    old.friends_until = std::numeric_limits<std::uint64_t>::max();
    rejects(
        [&]
        {
            (void)migrate(old);
        });
    CampaignParty srd(module(), srd5::character_rules());
    const auto srd_id = srd.add_pc(character("fighter"));
    auto legacy = srd.state();
    legacy.friends_member = srd_id;
    legacy.friends_bonus = 3;
    legacy.friends_until = 7;
    srd.restore(legacy);
    const auto untouched =
        decode_campaign(with_save_version(encode_campaign(srd, nullptr, "srd"), 59),
                        *srd5::character_rules(), srd.rule_module(), "srd", nullptr);
    check(untouched.party.friends_member == srd_id && untouched.party.friends_bonus == 3 &&
              untouched.party.friends_until == 7,
          "A legacy SRD party retains its own Friends fields");
}

// Curse of the Azure Bonds once let a cleric memorize Animate Dead, which its
// table gives no class: a save that holds it loads without that spell alone.
void forgotten_animate_dead()
{
    constexpr auto game = GoldBoxGame::curse_of_the_azure_bonds;
    original::Content content;
    content.game = game;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    const auto module = original::rules_module(content);
    rules::CharacterDraft draft;
    draft.name = "Cleric";
    draft.race = "human";
    draft.gender = "male";
    draft.character_class = "cleric";
    draft.alignment = "lawful_good";
    RandomState random{7};
    creation->roll_in_place(draft, random);
    const Character fresh(*creation, draft, {});
    const auto level = static_cast<unsigned>(fresh.sheet().level);
    const std::string cure = "cleric:cure_light_wounds", raising = "cleric:animate_dead";
    const std::vector<SpellChoiceEdit> edits{
        {level, 1, {{}, std::vector<std::string>{cure, raising}, {}, {}}}};
    Character old(*creation, draft, {});
    old.replay(*module, {}, edits, {}, {});
    check(old.sheet().prepared_spells == std::vector<std::string>{cure},
          "Only the spell no class has is forgotten");

    CampaignParty party(original::rules_module(content), creation);
    const auto id = party.add_pc(std::move(old));
    auto rested = party.state();
    rested.next_rest_session = 2;
    party.restore(rested);
    CampaignParty restored(original::rules_module(content), creation);
    restored.restore(decode_campaign(encode_campaign(party, nullptr, "animate", game), *creation,
                                     *module, "animate", nullptr)
                         .party);
    check(restored.member(id).character.sheet().prepared_spells == std::vector<std::string>{cure},
          "A save that holds it loads");
    rejects(
        [&]
        {
            Character now = fresh;
            now.choose_spells(*module, edits.front().choices, 1);
        },
        "Animate Dead cannot be memorized anew");
}

// A later Sword petition can return an imported Crown knight to its starting
// level. Its first divine preparation belongs after that chronological grant.
void original_knight_petition_preparation_roundtrips()
{
    constexpr auto game = GoldBoxGame::dark_queen_of_krynn;
    original::Content content;
    content.game = game;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    rules::CharacterSheet source;
    source.identity = original::identity(GoldBoxGame::death_knights_of_krynn);
    source.name = "Imported Crown knight";
    source.gender = "Male";
    source.level = 13;
    source.hit_points = 126;
    source.level_classes.assign(13, "knight");
    for (const auto ability : rules::all_abilities)
    {
        source.base[ability] = source.scores[ability] = 18;
    }
    source.original = rules::CharacterSheet::Original{};
    source.original->race = static_cast<int>(original::Race::krynn_human);
    source.original->profession = static_cast<int>(original::Profession::knight);
    source.original->alignment = static_cast<int>(original::Alignment::lawful_good);
    source.original->class_levels[7] = 13;
    source.original->knight_order = 1;
    source.original->rolled_hit_points = 86;
    source.original->age = 30;
    const auto imported = creation->imported_draft(source, 1'800'000);
    check(imported.has_value(), "Import the previous game's earned Crown knight");
    auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    const auto hero = party->add_pc(Character(*creation, *imported, {}));
    party->train_at_hall_level(hero, 255U, {});
    party->award_experience(300'000, "fixture:earned-knight-reward");
    party->train_at_hall_level(hero, 255U, {});
    check(party->member(hero).character.sheet().level == 15,
          "The imported Crown knight visits higher levels through ordinary hall training");
    const auto before = party->member(hero);
    const auto lesson = party->hall_lessons(hero, 255U);
    check(lesson.options.size() == 1 &&
              lesson.options.front().label == "Petition for the Order of the Sword",
          "The hall offers the earned Sword petition");
    party->train_hall_lesson(hero, 255U, lesson.options.front().id);
    const auto promoted = party->member(hero);
    check(promoted.character.sheet().level == 13 &&
              promoted.character.sheet().original->knight_order == 2 &&
              promoted.character.sheet().hit_points == before.character.sheet().hit_points - 4 &&
              promoted.experience == before.experience,
          "The actual petition loses the required levels and HP while retaining earned XP");
    check(party->rest(RestKind::long_rest).has_value(), "Rest the newly promoted knight");
    const auto offered = party->spell_choice_options(hero);
    const auto cure = std::ranges::find(
        offered.preparation, std::string("cleric:cure_light_wounds"), &rules::CreationChoice::id);
    check(cure != offered.preparation.end(), "Sword opens a real offered divine preparation");
    party->choose_spells(hero, {{}, std::vector<std::string>{cure->id}});
    const auto bytes = encode_campaign(*party, nullptr, "native-petition", game);
    const auto module = original::rules_module(content);
    const auto loaded = decode_campaign(bytes, *creation, *module, "native-petition", nullptr);
    auto restored = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    restored->restore(loaded.party);
    check(restored->member(hero).character.sheet().original->knight_order == 2 &&
              restored->member(hero).character.sheet().level == 13,
          "The independent reader retains the actual Sword order and level");
    check(restored->member(hero).experience == promoted.experience,
          "The independent reader retains the knight's earned XP");
    check(restored->memorized_spells(hero) == party->memorized_spells(hero),
          "The independent reader retains the actual offered divine preparation");
    check(encode_campaign(*restored, nullptr, "native-petition", game) == bytes,
          "The promoted knight's actual preparation resaves byte for byte");

    const auto &character = party->member(hero).character;
    auto invalid = character.spell_edits();
    invalid.back().choices.prepared =
        std::vector<std::string>{"cleric:cure_light_wounds", "cleric:cure_light_wounds"};
    Character corrupted(*creation, *imported, {});
    rejects(
        [&]
        {
            corrupted.replay(*module, character.advancements(), invalid, character.training_edits(),
                             character.hall_training());
        },
        "Deferring a Crown preparation never accepts invalid divine choices");
    auto unreached = character.spell_edits();
    unreached.back().level = 12;
    Character missing(*creation, *imported, {});
    rejects(
        [&]
        {
            missing.replay(*module, character.advancements(), unreached, character.training_edits(),
                           character.hall_training());
        },
        "A petition history cannot silently drop a preparation at an unvisited level");
}

int main()
{
    try
    {
        original_rules_saves_keep_their_aging();
        original_knight_petition_preparation_roundtrips();
        forgotten_animate_dead();
        const opengold::test::TemporaryDirectory directory("opengold-save-test");
        schema_matches_its_version();
        migrate_frozen_buck_save_and_vault();
        migrate_original_friends();
        read_old_town("64");
        read_old_town("65");
        read_old_town("66");
        read_old_town("67");
        read_old_town("68");
        read_old_town("69");
        read_old_town("70");
        read_old_town("71");
        read_old_town("73");
        exit_only_save_roundtrip();
        lasting_spell_grant_roundtrip();
        legacy_appraisal_quotes_roundtrip();
        dialogue_roundtrip();
        planned_spell_preparation_roundtrips();
        legacy_converted_equipment_retains_usable_items();
        roundtrip(directory.path());
        level_four_roundtrip(directory.path());
        fog_saves(directory.path());
        file_safety(directory.path());
        std::cout << "Campaign file save tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
