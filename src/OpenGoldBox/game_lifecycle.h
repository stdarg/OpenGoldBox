#ifndef OPENGOLDBOX_GAME_LIFECYCLE_H
#define OPENGOLDBOX_GAME_LIFECYCLE_H

#include <cstdint>
#include "application_settings.h"
#include "campaign_save_worker.h"
#include "game_log.h"
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <exception>

class GameLifecycle : public godot::Node
{
    GDCLASS(GameLifecycle, godot::Node)
  public:
    // A failed handler is already in the log, and this view has no status
    // line to show it; called by presentation::run_guarded.
    void report_failure(const std::exception &) noexcept
    {
    }

    // The application's settings, which the views read and change: the
    // lifecycle outlives every scene.
    [[nodiscard]] settings::Settings &settings()
    {
        return settings_;
    }

    static std::int64_t dialogue_history_limit_bytes();
    void _ready() override;
    void _exit_tree() override;
    void _process(double delta) override;
    void queue_campaign_save(presentation::CampaignSaveJob job);
    [[nodiscard]] bool campaign_save_pending(const std::filesystem::path &path) const;
    // True until every queued save is written and its result delivered.
    [[nodiscard]] bool saving_campaigns() const;
    [[nodiscard]] bool exit_save_requested() const noexcept;
    void _input(const godot::Ref<godot::InputEvent> &event) override;

  protected:
    static void _bind_methods();

  private:
    void start_lifecycle();
    void respond_to_input(const godot::Ref<godot::InputEvent> &event);
    bool quitting_{};
    bool exit_requested_{};
    void watch_window(godot::Node *node);
    // The game's log records each control the player uses (game_log.h).
    void watch_control(godot::Node *node);
    void log_pressed(godot::Node *control);
    void log_selected(int64_t index, godot::Node *control);
    void log_submitted(const godot::String &text, godot::Node *control);
    void window_input(const godot::Ref<godot::InputEvent> &event, godot::Node *node);
    void shortcut(const godot::Ref<godot::InputEvent> &event, godot::Viewport &viewport);
    void request_quit();
    void finish_quit();
    void show_exit_save_error(std::string_view failure);
    void hold_save_worker_for_check(bool hold);

    presentation::CampaignSaveWorker saves_;
    settings::Settings settings_;
    GameLog log_;
};

// The lifecycle's settings (the ApplicationLifecycle autoload), for a node in
// the scene tree.
[[nodiscard]] settings::Settings &application_settings(const godot::Node &node);

#endif
