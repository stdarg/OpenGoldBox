#ifndef OPENGOLD_TEST_FORWARDING_MODULE_H
#define OPENGOLD_TEST_FORWARDING_MODULE_H
#include "opengold/character_rules.h"
#include "opengold/rules.h"
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace opengold::test
{
// A test double that changes a few rules derives from this and overrides only
// those; every other operation goes to the wrapped module, the ones with a
// default implementation in RulesModule too, so a double never falls back to
// that default by omission (Effective C++ Item 34). A new virtual in
// RulesModule gets its forwarding here. The rest resources are forwarded too,
// when the wrapped module has them.
class ForwardingModule : public rules::RulesModule, public rules::RestResourceRules
{
  public:
    explicit ForwardingModule(std::unique_ptr<rules::RulesModule> rules) : rules_(std::move(rules))
    {
    }

    std::unique_ptr<rules::RulesModule> clone() const override
    {
        return rules_->clone();
    }

    const rules::RestResourceRules *rest_resources() const override
    {
        return rules_->rest_resources() ? this : nullptr;
    }

    const rules::SheetDisplayRules *sheet_display() const override
    {
        return rules_->sheet_display();
    }

    rules::Identity identity() const override
    {
        return rules_->identity();
    }

    std::unique_ptr<rules::CombatSession> create(rules::Encounter encounter,
                                                 std::uint64_t seed) const override
    {
        return rules_->create(std::move(encounter), seed);
    }

    std::unique_ptr<rules::CombatSession> restore(std::string_view checkpoint) const override
    {
        return rules_->restore(checkpoint);
    }

    void switch_off_abilities(std::vector<std::string> abilities) override
    {
        rules_->switch_off_abilities(std::move(abilities));
    }

    rules::CharacterProfile character_profile(const rules::CharacterSheet &sheet,
                                              std::span<const std::string> gear) const override
    {
        return rules_->character_profile(sheet, gear);
    }

    rules::EquipmentInfo equipment_info(std::string_view key) const override
    {
        return rules_->equipment_info(key);
    }

    unsigned carrying_capacity_pounds(const rules::CharacterSheet &sheet) const override
    {
        return rules_->carrying_capacity_pounds(sheet);
    }

    bool can_use_item(const rules::CharacterSheet &sheet, std::string_view key) const override
    {
        return rules_->can_use_item(sheet, key);
    }

    rules::GearRating gear_rating(const rules::CharacterSheet &sheet,
                                  std::span<const std::string> gear,
                                  int target_armor_class) const override
    {
        return rules_->gear_rating(sheet, gear, target_armor_class);
    }

    std::optional<rules::WeaponAttackView> weapon_attack(const rules::CharacterSheet &sheet,
                                                         std::span<const std::string> gear,
                                                         int target_armor_class) const override
    {
        return rules_->weapon_attack(sheet, gear, target_armor_class);
    }

    bool suits(const rules::CharacterSheet &sheet, std::string_view key) const override
    {
        return rules_->suits(sheet, key);
    }

    std::vector<rules::EquipmentChoice> equipment_choices(const rules::CharacterSheet &sheet,
                                                          std::span<const std::string> gear,
                                                          unsigned selected) const override
    {
        return rules_->equipment_choices(sheet, gear, selected);
    }

    rules::EquipmentChange equipment_change(const rules::CharacterSheet &sheet,
                                            std::span<const std::string> candidates,
                                            unsigned selected,
                                            rules::EquipmentOperation operation) const override
    {
        return rules_->equipment_change(sheet, candidates, selected, operation);
    }

    rules::WielderRebuff wielder_rebuff(const rules::CharacterSheet &sheet,
                                        const rules::VitalState &state,
                                        std::span<const std::string> gear,
                                        std::string_view item) const override
    {
        return rules_->wielder_rebuff(sheet, state, gear, item);
    }

    bool stones_wielder(std::string_view item) const override
    {
        return rules_->stones_wielder(item);
    }

    rules::SpellAccess spell_access(const rules::CharacterSheet &sheet) const override
    {
        return rules_->spell_access(sheet);
    }

    rules::SpellChoiceOptions spell_choice_options(const rules::CharacterSheet &sheet,
                                                   rules::SpellChoiceContext context) const override
    {
        return rules_->spell_choice_options(sheet, context);
    }

    void validate_rest_preparations(const rules::CharacterSheet &sheet,
                                    const rules::SpellChoices &choices,
                                    rules::SpellChoiceContext context) const override
    {
        rules_->validate_rest_preparations(sheet, choices, context);
    }

    void apply_spell_choices(rules::CharacterSheet &sheet, const rules::SpellChoices &choices,
                             rules::SpellChoiceContext context,
                             rules::ChoiceCompleteness completeness) const override
    {
        rules_->apply_spell_choices(sheet, choices, context, completeness);
    }

    rules::AbilityCheckModifier ability_check(const rules::CharacterSheet &sheet,
                                              std::span<const std::string> gear,
                                              rules::Ability ability,
                                              std::string_view skill) const override
    {
        return rules_->ability_check(sheet, gear, ability, skill);
    }

    unsigned climbing_chance(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                             std::span<const std::string> gear) const override
    {
        return rules_->climbing_chance(sheet, state, gear);
    }

    unsigned check_chance(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                          std::span<const std::string> gear, rules::Ability ability,
                          std::string_view skill, int difficulty) const override
    {
        return rules_->check_chance(sheet, state, gear, ability, skill, difficulty);
    }

    rules::AbilityCheckRoll roll_ability_check(const rules::CharacterSheet &sheet,
                                               const rules::VitalState &state,
                                               std::span<const std::string> gear,
                                               rules::Ability ability, std::string_view skill,
                                               RandomState &random_state) const override
    {
        return rules_->roll_ability_check(sheet, state, gear, ability, skill, random_state);
    }

    unsigned experience_for_level(unsigned level) const override
    {
        return rules_->experience_for_level(level);
    }

    rules::CreatureStats creature_stats(const rules::Participant &creature) const override
    {
        return rules_->creature_stats(creature);
    }

    std::vector<rules::TrainingReplacementOptions>
    rest_training_options(const rules::CharacterSheet &sheet, rules::RestKind kind) const override
    {
        return rules_->rest_training_options(sheet, kind);
    }

    rules::TrainingChoices
    replace_rest_training(rules::CharacterSheet &sheet,
                          std::span<const std::string> selected) const override
    {
        return rules_->rest_resources()->replace_rest_training(sheet, selected);
    }

    std::vector<rules::TrainingChoiceGroup>
    training_options(const rules::CharacterSheet &sheet) const override
    {
        return rules_->training_options(sheet);
    }

    rules::TrainingChoiceGroup
    hall_training_options(const rules::CharacterSheet &sheet,
                          std::span<const std::string> class_ids) const override
    {
        return rules_->hall_training_options(sheet, class_ids);
    }

    void train_at_hall(rules::CharacterSheet &sheet, std::string_view grant) const override
    {
        rules_->train_at_hall(sheet, grant);
    }

    std::vector<rules::AdvancementOption>
    advancement_classes(const rules::CharacterSheet &sheet) const override
    {
        return rules_->advancement_classes(sheet);
    }

    rules::AdvancementOptions advancement_options(const rules::CharacterSheet &sheet) const override
    {
        return rules_->advancement_options(sheet);
    }

    rules::AdvancementOptions
    advancement_options(const rules::CharacterSheet &sheet,
                        const rules::AdvancementChoice &choice) const override
    {
        return rules_->advancement_options(sheet, choice);
    }

    rules::AdvancementChoice default_advancement(const rules::CharacterSheet &sheet) const override
    {
        return rules_->default_advancement(sheet);
    }

    rules::CharacterSheet spell_choice_sheet(const rules::CharacterSheet &sheet,
                                             const rules::AdvancementChoice &choice) const override
    {
        return rules_->spell_choice_sheet(sheet, choice);
    }

    bool advance_character(rules::CharacterSheet &sheet, rules::VitalState &state,
                           const rules::AdvancementChoice &choice) const override
    {
        return rules_->advance_character(sheet, state, choice);
    }

    bool replay_advancement(rules::CharacterSheet &sheet, rules::VitalState &state,
                            const rules::AdvancementChoice &choice) const override
    {
        return rules_->replay_advancement(sheet, state, choice);
    }

    void recover(rules::VitalState &state, const rules::CharacterSheet &sheet) const override
    {
        rules_->recover(state, sheet);
    }

    rules::RecoveryInfo recovery_info(const rules::CharacterSheet &sheet,
                                      const rules::VitalState &state) const override
    {
        return rules_->recovery_info(sheet, state);
    }

    void grant_temporary_hit_points(rules::VitalState &state, const rules::CharacterSheet &sheet,
                                    const rules::TemporaryHitPoints &offered,
                                    rules::TemporaryHpChoice choice) const override
    {
        rules_->rest_resources()->grant_temporary_hit_points(state, sheet, offered, choice);
    }

    void recover_short_rest(rules::VitalState &state,
                            const rules::CharacterSheet &sheet) const override
    {
        rules_->rest_resources()->recover_short_rest(state, sheet);
    }

    rules::Message recover_rest_choice(rules::VitalState &state, const rules::CharacterSheet &sheet,
                                       std::string_view choice) const override
    {
        return rules_->rest_resources()->recover_rest_choice(state, sheet, choice);
    }

    rules::HitDieResult spend_hit_die(rules::VitalState &state, const rules::CharacterSheet &sheet,
                                      RandomState &random_state) const override
    {
        return rules_->rest_resources()->spend_hit_die(state, sheet, random_state);
    }

    void elapse(std::span<rules::Participant> participants, std::chrono::milliseconds elapsed,
                RandomState &random_state) const override
    {
        rules_->elapse(participants, elapsed, random_state);
    }

    void validate_character_state(const rules::CharacterSheet &sheet,
                                  const rules::VitalState &state) const override
    {
        rules_->validate_character_state(sheet, state);
    }

    rules::RestPolicy long_rest_policy() const override
    {
        return rules_->long_rest_policy();
    }

    rules::RestPolicy short_rest_policy() const override
    {
        return rules_->short_rest_policy();
    }

    void set_hit_points(rules::VitalState &state, const rules::CharacterSheet &sheet,
                        int hit_points) const override
    {
        rules_->set_hit_points(state, sheet, hit_points);
    }

    bool temple_service_helps(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                              rules::TempleService service) const override
    {
        return rules_->temple_service_helps(sheet, state, service);
    }

    void temple_service(rules::VitalState &state, const rules::CharacterSheet &sheet,
                        rules::TempleService service, RandomState &random_state) const override
    {
        rules_->temple_service(state, sheet, service, random_state);
    }

    rules::HazardAttackResult hazard_attack(rules::VitalState &state,
                                            const rules::CharacterSheet &sheet,
                                            std::span<const std::string> gear,
                                            const rules::HazardAttack &attack,
                                            RandomState &random_state) const override
    {
        return rules_->hazard_attack(state, sheet, gear, attack, random_state);
    }

    int hit_point_maximum(const rules::CharacterSheet &sheet,
                          const rules::VitalState &state) const override
    {
        return rules_->hit_point_maximum(sheet, state);
    }

    std::vector<rules::StatusEffectView>
    status_effects(const rules::CharacterSheet &sheet,
                   const rules::VitalState &state) const override
    {
        return rules_->status_effects(sheet, state);
    }

    std::vector<rules::StatusEffectView>
    gear_effects(const rules::CharacterSheet &sheet,
                 std::span<const std::string> gear) const override
    {
        return rules_->gear_effects(sheet, gear);
    }

    bool camp_action_needs_confirmation(const rules::CharacterSheet &sheet,
                                        const rules::VitalState &state,
                                        std::string_view action) const override
    {
        return rules_->camp_action_needs_confirmation(sheet, state, action);
    }

    std::vector<rules::CampAction> camp_actions(const rules::CharacterSheet &sheet,
                                                const rules::VitalState &state) const override
    {
        return rules_->camp_actions(sheet, state);
    }

    void drink_potion(const rules::CharacterSheet &sheet, rules::VitalState &state,
                      std::string_view item, RandomState &random_state) const override
    {
        rules_->drink_potion(sheet, state, item, random_state);
    }

    std::vector<rules::CampAction> scroll_actions(const rules::CharacterSheet &sheet,
                                                  const rules::VitalState &state,
                                                  std::string_view scroll) const override
    {
        return rules_->scroll_actions(sheet, state, scroll);
    }

    bool use_scroll(const rules::CharacterSheet &user, rules::VitalState &user_state,
                    const rules::CharacterSheet &target, rules::VitalState &target_state,
                    std::string_view scroll, std::string_view action,
                    RandomState &random_state) const override
    {
        return rules_->rest_resources()->use_scroll(user, user_state, target, target_state, scroll,
                                                    action, random_state);
    }

    bool use_party_scroll(const rules::CharacterSheet &user, rules::VitalState &user_state,
                          std::span<rules::CampTarget> party, std::string_view scroll,
                          std::string_view action, RandomState &random_state) const override
    {
        return rules_->rest_resources()->use_party_scroll(user, user_state, party, scroll, action,
                                                          random_state);
    }

    std::optional<unsigned> copyable_spell_level(const rules::CharacterSheet &sheet,
                                                 std::string_view spell) const override
    {
        return rules_->copyable_spell_level(sheet, spell);
    }

    std::vector<rules::ScrollWriting>
    writable_spells(const rules::CharacterSheet &sheet) const override
    {
        return rules_->writable_spells(sheet);
    }

    rules::CampMiscast camp_miscast(const rules::CharacterSheet &user,
                                    std::span<const std::string> gear,
                                    RandomState &random_state) const override
    {
        return rules_->camp_miscast(user, gear, random_state);
    }

    void use_camp_action(const rules::CharacterSheet &user, rules::VitalState &user_state,
                         const rules::CharacterSheet &target, rules::VitalState &target_state,
                         std::string_view action, RandomState &random_state) const override
    {
        rules_->use_camp_action(user, user_state, target, target_state, action, random_state);
    }

    void use_party_camp_action(const rules::CharacterSheet &user, rules::VitalState &user_state,
                               std::span<rules::CampTarget> party, std::string_view action,
                               RandomState &random_state) const override
    {
        rules_->use_party_camp_action(user, user_state, party, action, random_state);
    }

    unsigned camp_action_gold(const rules::CharacterSheet &target,
                              std::string_view action) const override
    {
        return rules_->camp_action_gold(target, action);
    }

    unsigned camp_action_gold(const rules::CharacterSheet &target,
                              const rules::VitalState &target_state,
                              std::string_view action) const override
    {
        return rules_->camp_action_gold(target, target_state, action);
    }

    rules::VitalState simulacrum_state(const rules::CharacterSheet &original) const override
    {
        return rules_->simulacrum_state(original);
    }

    std::string reincarnation_species(RandomState &random_state) const override
    {
        return rules_->reincarnation_species(random_state);
    }

    rules::VitalState fitted_state(const rules::CharacterSheet &before,
                                   const rules::VitalState &state,
                                   const rules::CharacterSheet &after) const override
    {
        return rules_->fitted_state(before, state, after);
    }

    bool keeps_away(std::span<const rules::CampTarget> party,
                    std::span<const std::string> definitions) const override
    {
        return rules_->keeps_away(party, definitions);
    }

    bool can_cast_exploration_spell(const rules::CharacterSheet &sheet,
                                    const rules::VitalState &state,
                                    std::string_view spell) const override
    {
        return rules_->can_cast_exploration_spell(sheet, state, spell);
    }

    void cast_exploration_spell(const rules::CharacterSheet &caster, rules::VitalState &state,
                                std::string_view spell) const override
    {
        rules_->cast_exploration_spell(caster, state, spell);
    }

    void play_unplayed_gazes(bool played) override
    {
        rules_->play_unplayed_gazes(played);
    }

    void move_as_the_original(bool on) override
    {
        rules_->move_as_the_original(on);
    }

    void spare_elves_from_ghouls(bool on) override
    {
        rules_->spare_elves_from_ghouls(on);
    }

    void harm_stone_golem_only_by_plus_two(bool on) override
    {
        rules_->harm_stone_golem_only_by_plus_two(on);
    }

    void limit_party_area_spells(const rules::AreaSpellLimits &limits) override
    {
        rules_->limit_party_area_spells(limits);
    }

    void forget_spells_past_worn_slots(bool on) override
    {
        rules_->forget_spells_past_worn_slots(on);
    }

    void forget_spells_lost_with_gear(rules::VitalState &state, const rules::CharacterSheet &sheet,
                                      std::span<const std::string> gear_before,
                                      std::span<const std::string> gear_after) const override
    {
        rules_->forget_spells_lost_with_gear(state, sheet, gear_before, gear_after);
    }

    rules::CharacterSheet sheet_as_worn(const rules::CharacterSheet &sheet,
                                        std::span<const std::string> gear) const override
    {
        return rules_->sheet_as_worn(sheet, gear);
    }

    rules::CharacterSheet spell_target_as_worn(const rules::CharacterSheet &sheet,
                                               std::span<const std::string> gear) const override
    {
        return rules_->spell_target_as_worn(sheet, gear);
    }

    std::string equipment_note(const rules::CharacterSheet &sheet,
                               std::string_view item) const override
    {
        return rules_->equipment_note(sheet, item);
    }

    bool usable_outside_combat(std::string_view item) const override
    {
        return rules_->usable_outside_combat(item);
    }

    bool cursed_item(std::string_view item) const override
    {
        return rules_->cursed_item(item);
    }

    rules::CursedItemRelief cursed_item_relief() const override
    {
        return rules_->cursed_item_relief();
    }

    bool shoots(std::string_view weapon, std::string_view ammunition) const override
    {
        return rules_->shoots(weapon, ammunition);
    }

    bool plays_original_records() const override
    {
        return rules_->plays_original_records();
    }

    bool original_scroll_item(unsigned type, unsigned slot) const override
    {
        return rules_->original_scroll_item(type, slot);
    }

    std::size_t price_coin() const override
    {
        return rules_->price_coin();
    }

    std::array<std::uint64_t, 5> coin_worth() const override
    {
        return rules_->coin_worth();
    }

    rules::AbilityCheckRoll roll_ability_check_against(const rules::CharacterSheet &sheet,
                                                       const rules::VitalState &state,
                                                       std::span<const std::string> gear,
                                                       rules::Ability ability,
                                                       std::string_view skill, int difficulty,
                                                       RandomState &random_state) const override
    {
        return rules_->roll_ability_check_against(sheet, state, gear, ability, skill, difficulty,
                                                  random_state);
    }

    std::optional<bool> script_has_effect(const rules::CharacterProfile &profile,
                                          const rules::VitalState &state,
                                          unsigned effect) const override
    {
        return rules_->script_has_effect(profile, state, effect);
    }

    bool trains_at_halls() const override
    {
        return rules_->trains_at_halls();
    }

    std::vector<std::string> classes_to_train(const rules::CharacterSheet &sheet,
                                              unsigned experience) const override
    {
        return rules_->classes_to_train(sheet, experience);
    }

    bool ready_to_advance(const rules::CharacterSheet &sheet, unsigned experience) const override
    {
        return rules_->ready_to_advance(sheet, experience);
    }

    void roll_advancement(const rules::CharacterSheet &sheet, unsigned experience,
                          rules::AdvancementChoice &choice,
                          RandomState &random_state) const override
    {
        rules_->roll_advancement(sheet, experience, choice, random_state);
    }

    unsigned experience_after_advance(const rules::CharacterSheet &before,
                                      unsigned experience) const override
    {
        return rules_->experience_after_advance(before, experience);
    }

    std::optional<rules::VitalState> imported_state(const rules::CharacterSheet &from,
                                                    const rules::VitalState &state,
                                                    const rules::CharacterSheet &to) const override
    {
        return rules_->imported_state(from, state, to);
    }

    std::optional<rules::AdvancementChoice> scripted_level_drain(const rules::CharacterSheet &sheet,
                                                                 RandomState &random) const override
    {
        return rules_->scripted_level_drain(sheet, random);
    }

    std::vector<rules::AdvancementChoice>
    lasting_changes(const rules::CharacterSheet &sheet,
                    const rules::VitalState &after_fight) const override
    {
        return rules_->lasting_changes(sheet, after_fight);
    }

    unsigned experience_after_lasting_change(const rules::CharacterSheet &after,
                                             const rules::AdvancementChoice &change,
                                             unsigned experience) const override
    {
        return rules_->experience_after_lasting_change(after, change, experience);
    }

    std::vector<rules::AdvancementChoice> clock_changes(const rules::CharacterSheet &sheet,
                                                        const rules::VitalState &state,
                                                        std::uint64_t from,
                                                        std::uint64_t to) const override
    {
        return rules_->clock_changes(sheet, state, from, to);
    }

    std::vector<rules::AdvancementChoice> revival_changes(const rules::CharacterSheet &sheet,
                                                          rules::Revival by,
                                                          rules::VitalState &state) const override
    {
        return rules_->revival_changes(sheet, by, state);
    }

    bool receives_experience(const rules::CharacterSheet &sheet,
                             const rules::VitalState &state) const override
    {
        return rules_->receives_experience(sheet, state);
    }

    unsigned experience_share(const rules::CharacterSheet &sheet, unsigned award) const override
    {
        return rules_->experience_share(sheet, award);
    }

    bool rests_any_length() const override
    {
        return rules_->rests_any_length();
    }

    void recover_days(rules::VitalState &state, const rules::CharacterSheet &sheet,
                      unsigned days) const override
    {
        rules_->recover_days(state, sheet, days);
    }

    void end_rest(rules::VitalState &state, const rules::CharacterSheet &sheet) const override
    {
        rules_->end_rest(state, sheet);
    }

    std::vector<std::string> memorized_spells(const rules::CharacterSheet &sheet,
                                              const rules::VitalState &state) const override
    {
        return rules_->memorized_spells(sheet, state);
    }

    std::vector<rules::MemorizedAnew>
    memorizing_anew(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                    const rules::SpellChoices &choices) const override
    {
        return rules_->memorizing_anew(sheet, state, choices);
    }

    std::optional<rules::AdvancementChoice> join_calendar(const rules::CharacterSheet &sheet,
                                                          std::uint64_t minute) const override
    {
        return rules_->join_calendar(sheet, minute);
    }

    void pass_time(rules::VitalState &state, const rules::CharacterSheet &sheet, std::uint64_t from,
                   std::uint64_t to) const override
    {
        rules_->pass_time(state, sheet, from, to);
    }

    bool item_lasts(const rules::VitalState &state, const rules::CharacterSheet &sheet,
                    std::string_view definition) const override
    {
        return rules_->item_lasts(state, sheet, definition);
    }

    void turn_to_stone(rules::VitalState &state, const rules::CharacterSheet &sheet) const override
    {
        rules_->turn_to_stone(state, sheet);
    }

    std::optional<int> saving_throw_bonus(const rules::CharacterSheet &sheet,
                                          std::span<const std::string> gear,
                                          rules::Ability ability) const override
    {
        return rules_->saving_throw_bonus(sheet, gear, ability);
    }

    bool reveals_scroll(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                        unsigned slot) const override
    {
        return rules_->reveals_scroll(sheet, state, slot);
    }

    bool use_original_scroll(const rules::CharacterSheet &user, rules::VitalState &user_state,
                             const rules::CharacterSheet &target, rules::VitalState &target_state,
                             std::string_view scroll, std::string_view action,
                             RandomState &random_state, bool underwater) const override
    {
        return rules_->use_original_scroll(user, user_state, target, target_state, scroll, action,
                                           random_state, underwater);
    }

    bool use_original_party_scroll(const rules::CharacterSheet &user, rules::VitalState &user_state,
                                   std::span<rules::CampTarget> party, std::string_view scroll,
                                   std::string_view action,
                                   RandomState &random_state) const override
    {
        return rules_->use_original_party_scroll(user, user_state, party, scroll, action,
                                                 random_state);
    }

    int friends_bonus(const rules::CharacterSheet &sheet,
                      const rules::VitalState &state) const override
    {
        return rules_->friends_bonus(sheet, state);
    }

    rules::CampSpellOutcome camp_spell_outcome(const rules::CharacterSheet &caster,
                                               std::string_view action,
                                               const rules::VitalState &state) const override
    {
        return rules_->camp_spell_outcome(caster, action, state);
    }

    std::vector<rules::ScrollCopy>
    scroll_copies(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                  std::string_view scroll, std::optional<unsigned> bundle_name_flags) const override
    {
        return rules_->scroll_copies(sheet, state, scroll, bundle_name_flags);
    }

    std::vector<rules::ScrollCopy>
    scroll_readings(const rules::CharacterSheet &sheet, const rules::VitalState &state,
                    std::string_view scroll,
                    std::optional<unsigned> bundle_name_flags) const override
    {
        return rules_->scroll_readings(sheet, state, scroll, bundle_name_flags);
    }

    std::chrono::minutes copying_time(unsigned level) const override
    {
        return rules_->copying_time(level);
    }

    std::vector<rules::ScrollCopy> pending_scribing(const rules::CharacterSheet &sheet,
                                                    std::string_view scroll) const override
    {
        return rules_->pending_scribing(sheet, scroll);
    }

    std::vector<std::chrono::minutes>
    preparation_finishes(std::span<const unsigned> levels) const override
    {
        return rules_->preparation_finishes(levels);
    }

    bool offers_temple_repair() const override
    {
        return rules_->offers_temple_repair();
    }

    std::optional<rules::AdvancementChoice>
    repair_temple_member(const rules::CharacterSheet &sheet,
                         rules::VitalState &state) const override
    {
        return rules_->repair_temple_member(sheet, state);
    }

    bool offers_temple_service(rules::TempleService service) const override
    {
        return rules_->offers_temple_service(service);
    }

  private:
    std::unique_ptr<rules::RulesModule> rules_;
};
} // namespace opengold::test
#endif
