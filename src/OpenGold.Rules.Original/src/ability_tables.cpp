#include "opengold/ability_tables.h"
#include "opengold/original_rules.h"
#include <cstddef>

namespace opengold::original
{
namespace
{
constexpr int lowest_score = 3;

// A row of a table that starts at a score of 3, or nothing past its end.
template <typename Row, std::size_t Count>
std::optional<Row> row_for(const std::array<Row, Count> &table, int score) noexcept
{
    if (score < lowest_score || score >= lowest_score + static_cast<int>(Count))
    {
        return std::nullopt;
    }
    return table[static_cast<std::size_t>(score - lowest_score)];
}
} // namespace

std::optional<StrengthFeats> strength_feats(int strength, int exceptional_strength) noexcept
{
    // By strength_scale: 3 to 17, then 18, 18/01-50, 18/51-75, 18/76-90,
    // 18/91-99 and 18/00.
    static constexpr std::array<StrengthFeats, 21> by_scale{{{1, 0},
                                                             {1, 0},
                                                             {1, 0},
                                                             {1, 0},
                                                             {1, 0},
                                                             {2, 1},
                                                             {2, 1},
                                                             {2, 2},
                                                             {2, 2},
                                                             {2, 4},
                                                             {2, 4},
                                                             {2, 7},
                                                             {2, 7},
                                                             {3, 10},
                                                             {3, 13},
                                                             {3, 16},
                                                             {3, 20},
                                                             {4, 25},
                                                             {4, 30},
                                                             {4, 35},
                                                             {5, 40}}};
    if (strength > 18)
    {
        return std::nullopt;
    }
    return row_for(by_scale, strength_scale(strength, exceptional_strength));
}

std::optional<int> additional_languages(int intelligence) noexcept
{
    static constexpr std::array<int, 17> by_score{0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 6, 7, 8};
    return row_for(by_score, intelligence);
}

std::optional<SpellLearning> spell_learning(int intelligence) noexcept
{
    // 19 is left out: OSRIC's 90% and 22 spells and the 95% and every spell
    // remembered from the books disagree, and neither could be checked.
    static constexpr std::array<SpellLearning, 10> from_nine{{{35, 4, 6},
                                                              {45, 5, 7},
                                                              {45, 5, 7},
                                                              {45, 5, 7},
                                                              {55, 6, 9},
                                                              {55, 6, 9},
                                                              {65, 7, 11},
                                                              {65, 7, 11},
                                                              {75, 8, 14},
                                                              {85, 9, 18}}};
    constexpr int magic_user_minimum = 9;
    if (intelligence < magic_user_minimum)
    {
        return std::nullopt;
    }
    return row_for(from_nine, intelligence - magic_user_minimum + lowest_score);
}

std::optional<int> magic_defense_adjustment(int wisdom) noexcept
{
    static constexpr std::array<int, 17> by_score{-3, -2, -1, -1, -1, 0, 0, 0, 0,
                                                  0,  0,  0,  1,  2,  3, 4, 5};
    return row_for(by_score, wisdom);
}

std::array<int, 4> wisdom_bonus_spells(int wisdom) noexcept
{
    return {(wisdom > 12 ? 1 : 0) + (wisdom > 13 ? 1 : 0),
            (wisdom > 14 ? 1 : 0) + (wisdom > 15 ? 1 : 0), wisdom > 16 ? 1 : 0,
            wisdom > 17 ? 1 : 0};
}

std::optional<int> spell_failure_percent(int wisdom) noexcept
{
    constexpr int no_failure_from = 13;
    if (wisdom < no_failure_from)
    {
        return std::nullopt;
    }
    return 0;
}

std::optional<Survival> constitution_survival(int constitution) noexcept
{
    static constexpr std::array<Survival, 17> by_score{{{35, 40},
                                                        {40, 45},
                                                        {45, 50},
                                                        {50, 55},
                                                        {55, 60},
                                                        {60, 65},
                                                        {65, 70},
                                                        {70, 75},
                                                        {75, 80},
                                                        {80, 85},
                                                        {85, 90},
                                                        {88, 92},
                                                        {91, 94},
                                                        {95, 96},
                                                        {97, 98},
                                                        {99, 100},
                                                        {99, 100}}};
    return row_for(by_score, constitution);
}

std::optional<Following> charisma_following(int charisma) noexcept
{
    static constexpr std::array<Following, 17> by_score{{{1, -30},
                                                          {1, -25},
                                                          {2, -20},
                                                          {2, -15},
                                                          {3, -10},
                                                          {3, -5},
                                                          {4, 0},
                                                          {4, 0},
                                                          {4, 0},
                                                          {5, 0},
                                                          {5, 0},
                                                          {6, 5},
                                                          {7, 15},
                                                          {8, 20},
                                                          {10, 30},
                                                          {15, 40},
                                                          {20, 50}}};
    return row_for(by_score, charisma);
}
} // namespace opengold::original
