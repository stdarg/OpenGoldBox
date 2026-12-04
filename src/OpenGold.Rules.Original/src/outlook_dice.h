#ifndef OPENGOLD_ORIGINAL_OUTLOOK_DICE_H
#define OPENGOLD_ORIGINAL_OUTLOOK_DICE_H
#include <cstddef>
#include <vector>

// The dice behind an outlook: every way a rule that draws dice can go, and
// the chances of what dice total.
namespace opengold::original::detail
{
// The dice a run of a rule draws, served from a script of outcomes, so that
// each_way can try every way the run can go. The first die the script does
// not cover is noted, and any it does not cover falls as a 1 for a run whose
// result is set aside.
class ScriptedDice
{
  public:
    explicit ScriptedDice(const std::vector<int> &script) : script_(script)
    {
    }

    int operator()(int sides)
    {
        if (drawn_ < script_.size())
        {
            return script_[drawn_++];
        }
        if (unscripted_sides_ == 0)
        {
            unscripted_sides_ = sides;
        }
        ++drawn_;
        return 1;
    }

    // The sides of the first die the script did not cover, 0 for none.
    [[nodiscard]] int unscripted_sides() const noexcept
    {
        return unscripted_sides_;
    }

  private:
    const std::vector<int> &script_;
    std::size_t drawn_{};
    int unscripted_sides_{};
};

// each_way's walk below the dice `script` has already settled, which have
// this chance. It leaves the script as it found it.
template <typename Result, typename Run, typename Take>
void each_way_after(std::vector<int> &script, double chance, const Run &run, const Take &take)
{
    ScriptedDice dice(script);
    const Result result = run(dice);
    const int sides = dice.unscripted_sides();
    if (sides == 0)
    {
        take(chance, result);
        return;
    }
    // From the highest face down: callers add chances up in this order, and a
    // sum of doubles depends on it.
    script.push_back(sides);
    for (int outcome = sides; outcome >= 1; --outcome)
    {
        script.back() = outcome;
        each_way_after<Result>(script, chance / sides, run, take);
    }
    script.pop_back();
}

// Every way a run of a rule that draws dice can go, each with its chance:
// `run` (given the dice to draw from) is run again for each outcome of each
// die it draws, and `take` given each way's chance and the run's result.
// The run must change nothing but its dice, as the rule's const parts do.
template <typename Result, typename Run, typename Take>
void each_way(const Run &run, const Take &take)
{
    std::vector<int> script;
    each_way_after<Result>(script, 1.0, run, take);
}

// The chance of each total of `count` dice of `sides`, plus `bonus`, by the total.
[[nodiscard]] std::vector<double> dice_chances(int count, int sides, int bonus);
// The chance of each sum of two amounts that fall apart from each other.
[[nodiscard]] std::vector<double> sum_chances(const std::vector<double> &first,
                                              const std::vector<double> &second);
} // namespace opengold::original::detail
#endif
