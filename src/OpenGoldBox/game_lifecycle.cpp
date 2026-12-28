#include "game_lifecycle.h"
#include "application_settings.h"
#include "crash_reports.h"
#include "game_log.h"
#include "localization.h"
#include "screenshot_service.h"
#include "guarded_handlers.h"
#include "godot_nodes.h"
#include "opengold/diagnostic_log.h"
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <string>

using namespace godot;
using presentation::required_node;

namespace
{
// Godot's own font lacks the arrows, triangles, diamond, circle, and star the
// interface draws, and the narrow no-break space the French text sets before
// its punctuation. Without a fallback that has them, Godot asks the operating
// system for a font each time it shapes one. The bundled font holds only those
// characters, so every other one is drawn as before. It is a subset of DejaVu
// Sans Bold. See godot/fonts/README.md for the source and rebuild steps.
void add_symbol_font()
{
    constexpr const char *path = "res://fonts/ui_symbols.ttf";
    auto *loader = ResourceLoader::get_singleton();
    Ref<Font> symbols;
    if (loader->exists(path))
    {
        symbols = loader->load(path);
    }

    if (symbols.is_null())
    {
        opengold::log_diagnostic(opengold::LogPriority::warning, "ui",
                                 std::string("Cannot load ") + path + "; using system fallback");
        return;
    }

    const auto font = ThemeDB::get_singleton()->get_fallback_font();
    auto fallbacks = font->get_fallbacks().duplicate();
    fallbacks.push_back(symbols);
    font->set_fallbacks(fallbacks);
}
} // namespace

void GameLifecycle::_bind_methods()
{
    ClassDB::bind_static_method("GameLifecycle", D_METHOD("dialogue_history_limit_bytes"),
                                &GameLifecycle::dialogue_history_limit_bytes);
    ClassDB::bind_static_method("GameLifecycle", D_METHOD("text_size_percent"),
                                &settings::text_size_percent);
    ClassDB::bind_static_method("GameLifecycle", D_METHOD("save_text_size", "percent"),
                                &settings::save_text_size);
    // For the asset pack installer (asset_jobs.gd), which runs from startup on.
    ClassDB::bind_static_method("GameLifecycle", D_METHOD("asset_pack_root"),
                                &settings::asset_pack_root);
    ClassDB::bind_static_method("GameLifecycle", D_METHOD("new_art_directory"),
                                &settings::new_art_directory);
}

std::int64_t GameLifecycle::dialogue_history_limit_bytes()
{
    return static_cast<std::int64_t>(settings::dialogue_history_size_kib()) * 1024;
}

settings::Settings &application_settings(const Node &node)
{
    return required_node<GameLifecycle>(node, "/root/ApplicationLifecycle").settings();
}

void GameLifecycle::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  start_lifecycle();
                              });
}

void GameLifecycle::_exit_tree()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  crash_reports::end_session();
                                  log_.close();
                              });
}

void GameLifecycle::start_lifecycle()
{
    crash_reports::install_terminate_handler();
    crash_reports::begin_session();
    log_.open(settings_);
    if (settings::flag("--crash-check"))
    {
        crash_reports::crash_for_check();
    }
    i18n::initialize(settings_);
    add_symbol_font();
    set_process_mode(PROCESS_MODE_ALWAYS);
    auto *tree = get_tree(); // borrowed; SceneTree owns this autoload
    tree->set_auto_accept_quit(false);
    tree->get_root()->connect("close_requested",
                              presentation::guarded(this, &GameLifecycle::request_quit));
    watch_window(tree->get_root());
    tree->connect("node_added", presentation::guarded(this, &GameLifecycle::watch_window));
    tree->connect("node_added", presentation::guarded(this, &GameLifecycle::watch_control));
}

namespace
{
// "CampaignTown/%Continue", where a control sits in the scene. A control with a
// scene-unique name is named by it, as the code finds it, rather than by the
// containers that place it, which a layout change moves.
std::string control_name(Node &control)
{
    auto *anchor = &control;
    String unique;
    if (control.is_unique_name_in_owner() && control.get_owner())
    {
        anchor = control.get_owner();
        unique = "/%" + String(control.get_name());
    }
    auto path = String(anchor->get_path());
    if (auto *scene = control.get_tree()->get_current_scene())
    {
        path = String(scene->get_path_to(anchor));
    }
    if (!unique.is_empty() && path == ".")
    {
        return unique.trim_prefix("/").utf8().get_data();
    }
    return (path + unique).utf8().get_data();
}

void log_ui(const std::string &what)
{
    opengold::log_diagnostic(opengold::LogPriority::info, "ui", what);
}

// The tree announces a node again each time it moves to a new parent, as a
// page does when it reparents a row; the first connection serves it for life.
void connect_once(Node &node, const StringName &signal, const Callable &callable)
{
    if (!node.is_connected(signal, callable))
    {
        node.connect(signal, callable);
    }
}
} // namespace

void GameLifecycle::watch_control(Node *node)
{
    if (Object::cast_to<BaseButton>(node))
    {
        connect_once(*node, "pressed",
                     presentation::guarded(this, &GameLifecycle::log_pressed).bind(node));
    }
    if (Object::cast_to<ItemList>(node) || Object::cast_to<OptionButton>(node))
    {
        connect_once(*node, "item_selected",
                     presentation::guarded(this, &GameLifecycle::log_selected).bind(node));
    }
    if (Object::cast_to<LineEdit>(node))
    {
        connect_once(*node, "text_submitted",
                     presentation::guarded(this, &GameLifecycle::log_submitted).bind(node));
    }
}

void GameLifecycle::log_pressed(Node *control)
{
    auto *button = Object::cast_to<BaseButton>(control);
    const auto *labelled = Object::cast_to<Button>(control);
    log_ui("pressed " + control_name(*control) +
           (labelled && !labelled->get_text().is_empty()
                ? " \"" + std::string(labelled->get_text().utf8().get_data()) + "\""
                : "") +
           (button->is_toggle_mode() ? (button->is_pressed() ? " (on)" : " (off)") : ""));
}

void GameLifecycle::log_selected(int64_t index, Node *control)
{
    String item;
    if (auto *list = Object::cast_to<ItemList>(control))
    {
        item = list->get_item_text(static_cast<int32_t>(index));
    }
    else if (auto *options = Object::cast_to<OptionButton>(control))
    {
        item = options->get_item_text(static_cast<int32_t>(index));
    }
    log_ui("selected " + control_name(*control) + " \"" + item.utf8().get_data() + "\"");
}

void GameLifecycle::log_submitted(const String &text, Node *control)
{
    log_ui("entered " + control_name(*control) + " \"" + text.utf8().get_data() + "\"");
}

void GameLifecycle::watch_window(Node *node)
{
    // Windows remain scene-owned. Signal connections are removed with their objects.
    if (auto *window = Object::cast_to<Window>(node))
    {
        connect_once(*window, "window_input",
                     presentation::guarded(this, &GameLifecycle::window_input).bind(window));
    }
}

void GameLifecycle::_input(const Ref<InputEvent> &event)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_input(event);
                              });
}

void GameLifecycle::respond_to_input(const Ref<InputEvent> &event)
{
    shortcut(event, *get_viewport());
}

void GameLifecycle::window_input(const Ref<InputEvent> &event, Node *node)
{
    // The signal's emitting window owns the bound node for the connection's lifetime.
    if (auto *window = Object::cast_to<Window>(node))
    {
        shortcut(event, *window);
    }
}

void GameLifecycle::shortcut(const Ref<InputEvent> &event, Viewport &viewport)
{
    const Ref<InputEventKey> key = event;
    if (key.is_null() || !key->is_pressed() || key->is_echo() || !key->is_ctrl_pressed())
    {
        return;
    }
    if (key->get_keycode() != KEY_X && key->get_keycode() != KEY_S)
    {
        return;
    }
    viewport.set_input_as_handled();
    if (key->get_keycode() == KEY_X)
    {
        request_quit();
    }
    else
    {
        required_node<ScreenshotService>(*this, "/root/Screenshots").request_capture();
    }
}

void GameLifecycle::request_quit()
{
    if (quitting_)
    {
        return;
    }
    quitting_ = true;
    UtilityFunctions::print("OpenGoldBox: graceful shutdown requested\r");
    // Finish this iteration, then let Godot free the tree and native RAII owners.
    get_tree()->quit(0);
}
