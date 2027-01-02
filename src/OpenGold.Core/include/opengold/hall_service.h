#ifndef OPENGOLD_HALL_SERVICE_H
#define OPENGOLD_HALL_SERVICE_H

#include "opengold/campaign_party.h"
#include "opengold/message.h"
#include "opengold/training_hall.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <string>
#include <vector>

namespace opengold::por
{
class TownServiceHost;

// The question a script asked just before it opened its hall, such as "DO YOU
// WANT TO TRAIN?", and the answer that opened it.
struct HallQuestion
{
    std::string dialogue;
    std::vector<std::pair<std::size_t, std::string>> authored_dialogue;
    std::vector<std::string> choices;
    std::size_t accepted{};
};

// A training hall's PROGRAM 0 (host_halls.cpp): the script waits on the
// visit's request while the party buys sessions of experience and skill
// lessons from the list, or under rules that train at halls (the original's)
// trains its members as the original's hall does.
class HallService
{
  public:
    // The hall the script names opens; the script's `request` is answered
    // when the party leaves. Cancel asks the script's `question` again, when
    // it asked one, and leaves the hall otherwise.
    void open_hall(TownServiceHost &host, std::uint64_t request,
                   std::optional<HallQuestion> question);
    // Curse's win (eclvm.pas, EclProgram 8, with TRAIN_MASK FFh): the hall
    // trains every class, a human's change of class included, at its usual
    // fee. Leaving it answers no script; finished_win_training() then names
    // the win's `request`.
    void open_hall_after_win(TownServiceHost &host, std::uint64_t request);

    // The class word a Pool of Radiance hall's script prints in its greeting
    // ("'WE TRAIN ONLY CLERICS HERE. DO YOU WANT TO TRAIN?'"), with the
    // Paladins the hall also trains under the party's rules
    // (CampaignParty::classes_trained). Any other text comes back unchanged.
    [[nodiscard]] static std::string greeting_classes(const opengold::CampaignParty &party,
                                                      std::string script_word);

    // The win's request once the party has left the win's training, once.
    [[nodiscard]] std::optional<std::uint64_t> finished_win_training() noexcept
    {
        return std::exchange(win_trained_, std::nullopt);
    }
    // The party chose the menu's `choice`.
    bool choose_at_hall(TownServiceHost &host, std::size_t choice);
    // J at a Pool of Radiance hall under the original rules, in a game
    // launched with --sting (chargen.pas, MainMenu): "I Understand,
    // master...", and for the rest of the visit the hall trains as the
    // original does under STING (CampaignParty::sting_training). False where
    // the hall has no such training. The visit alone keeps it, so no save
    // does.
    bool use_sting(TownServiceHost &host);

    [[nodiscard]] bool visiting() const noexcept
    {
        return hall_visit_.has_value();
    }

    // The menu's last choice where it goes back or leaves, which the view
    // shows below the list; none while a spell to learn must be chosen.
    [[nodiscard]] std::optional<std::size_t> exit_choice() const noexcept;

    // Forgets the visit, as a new run of the tour or a loaded save does.
    void close() noexcept
    {
        hall_visit_.reset();
        win_trained_.reset();
    }

  private:
    struct HallChoice
    {
        enum class Kind
        {
            session,
            lessons,
            petition,
            lesson,
            back,
            leave,
            // Under rules that train at halls (the original's): a member to
            // train, training it, and a magic-user's new spell.
            train,
            confirm,
            learn,
            // Curse's and Gateway's change of class for a human (classcal.pas,
            // ChangeClass): a member to change, and the new class, its slot
            // in `grant`.
            class_change,
            new_class
        };
        Kind kind{};
        opengold::MemberId member{};
        std::string grant; // a lesson's skill or Expertise grant, or a spell
    };

    struct HallVisit
    {
        std::uint64_t request{};
        opengold::TrainingHall hall{};
        opengold::MemberId member{}; // whose lessons are listed; 0 lists the services
        std::vector<HallChoice> choices;
        // The classes the original's hall trains (its script's class mask).
        unsigned class_mask{};
        // The win's training, which answers no script as the party leaves.
        bool after_win{};
        // J was pressed under STING (use_sting).
        bool sting{};
        // The question Cancel asks again, and whether it is asked now.
        std::optional<HallQuestion> question;
        bool asking{};
    };

    std::optional<HallVisit> hall_visit_;
    std::optional<std::uint64_t> win_trained_;
    void ask_again(TownServiceHost &host);
    // The party leaves the hall, and its script goes on.
    void leave_hall(TownServiceHost &host);
    void show_hall(TownServiceHost &host, std::vector<opengold::rules::Message> notice);
    // What the original's hall would do for a member now. Its list of members
    // and its training both ask this, so the list names no one it turns away.
    [[nodiscard]] opengold::CampaignParty::HallTraining training_offer(TownServiceHost &host,
                                                                       opengold::MemberId id) const;
    // The hall as the original runs it (chargen.pas, TrainingMenu): its
    // members, what one will become, and a magic-user's new spell.
    void show_original_hall(TownServiceHost &host, std::vector<opengold::rules::Message> notice);
    [[nodiscard]] bool choose_at_original_hall(TownServiceHost &host, const HallChoice &picked);
    [[nodiscard]] bool choose_class_change(TownServiceHost &host, const HallChoice &picked);
};
} // namespace opengold::por
#endif
