// =============================================================================
// EH3D-NODE-HMI-GUI - main/ui.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - main/ui.hpp: the screens of the touch display. GPL-3.0-or-later.
#pragma once

#include <string>
#include <vector>

#include "../core/gate.hpp"
#include "../core/hmi_config.hpp"
#include "../core/job_tools.hpp"
#include "../core/orientation.hpp"
#include "../core/quality.hpp"
#include "../core/sdfiles.hpp"
#include "../core/server_link.hpp"
#include "../core/settings_page.hpp"
#include "../core/status.hpp"
#include "../core/workflow.hpp"

namespace ui {

/// What the screens need to know about the machine, refreshed by the application.
struct State {
    bool armed = false;
    bool stop_pressed = false;
    bool stop_latched = true;
    bool stop_wired = false;
    bool server_ok = false;
    hmi::Link link = hmi::Link::Unknown;  // connected, no connection or another server
    bool stale = false;                   // the data shown are older than `stale_after_s`
    std::uint32_t age_s = 0;              // how old they are
    int percent = 0;
    std::string note;  // the line under the buttons: why something was refused, what the server answered
    std::string stop_lost;  // the red line that stays while the last emergency stop did not reach the controller of the machine; empty when there is none
    std::string position;   // the line of the bar of the position (`hmi::position_line`)
};

enum class What { Action, AckRelease, Confirm, Cancel, SetOrientation, SetLanguage, OpenCard, SendJob, RefreshCard, LightSet, InspectRun, InspectPreset, InspectCalibrate, ToggleTool, Resume, SetSpindleOver, SetDrillFormat, SettingOpen, SettingAsk };

/// What the operator did on the screen; the application runs it through the gate.
struct Request {
    What what = What::Action;
    hmi::Action action;
    hmi::Orientation orientation = hmi::Orientation::Auto;
    hmi::Lang language = hmi::Lang::En;  // SetLanguage: the language the operator chose
    char file[64] = {0};  // the name of the file of the card for OpenCard
    int light = 0;        // LightSet and InspectRun: the index in hmi::kLightLevels
    int hole = 0;         // InspectRun: the index in hmi::kHoleWidths
    int preset = 0;       // InspectPreset: 0 standard, 1 fine pitch, 2 prototype
    int tool = 0;         // ToggleTool: the number of the tool (the pen of a routing file) to switch off or on
    int format = 0;       // SetDrillFormat: the place of the format in hmi::kDrillFormats
    bool refuse = false;  // SetSpindleOver: true = refuse an order beyond the spindle, false = cut it to the top speed
    char setting[48] = {0};  // SettingOpen and SettingAsk: the key of the setting of the server the operator touched
    long long number = 0;    // SettingAsk: the whole number typed on the pad
    bool flag = false;       // SettingAsk: the choice of a switch
};

/// Builds the screens for a layout (with the LVGL lock taken). `post` is called, in the LVGL task, for each request of the operator.
void build(const hmi::Settings& settings, const hmi::Layout& layout, void (*post)(const Request&));
/// Shows the state (with the LVGL lock taken).
void show(const State& state, const hmi::Settings& settings);
/// Shows the question of the gate with the order in the language of the operator and the seconds left before it aborts by itself, or hides it when `action` is null.
void ask(const hmi::Action* action, const hmi::Settings& settings, std::uint32_t remaining_ms = 0);
/// Updates the countdown of the question that is showing.
void ask_tick(std::uint32_t remaining_ms, const hmi::Settings& settings);
/// The version of the firmware, shown in the title bar and in the settings (set it before `build`).
void set_version(const std::string& version);
/// The line of the settings file that could not be used, or that hmi.cfg is missing (empty: all is well); it stays on the screen under the top bar.
void show_config_issue(const std::string& text);
/// Shows why the gate refused.
void refused(hmi::Why why, const hmi::Settings& settings);
/// Shows the machines of the server, each with its state and its job; when the data are old each row says so.
void show_fleet(const hmi::FleetView& fleet, const hmi::Settings& settings, bool stale = false);
/// Shows the quality check: the verdict of the last one, the ring of LEDs, and whether a check is running now.
void show_quality(const hmi::QualityView& quality, const hmi::LightView& light, bool running, const hmi::Settings& settings);
/// Shows what the chosen file holds: a chip for each tool (a tap switches it off or on), how many holes or cuts stay in the job, and the spindle of the machine.
/// Under the tools it says when the board does not fit the table (it does not block the job) and what the server noted about the job it made.
void show_job(const hmi::ToolSwitch& tools, const hmi::SpindleView& spindle, const hmi::JobAdvice& advice, const hmi::Settings& settings);
/// Where the job is, for the job page: a job stopped part way (and whether it can go on from there), the holes (cuts) already done, and the program that comes next.
struct FlowState {
    bool stopped = false;
    bool failed = false;     // the stopped job failed (the server's reason is in `message`) instead of being cancelled
    bool can_resume = false;
    bool held = false;       // the job is held by the operator (pause): the button that lets it go on
    bool power_wait = false;   // that job waits a second time, before the spindle or the laser goes on again
    bool held_clear = false;   // a held drilling or routing job: the head waits clear of the work
    bool plunge_wait = false;  // that job waits with the head over the point, before the tool goes down into the work
    bool resume_wait = false;  // the job goes on after a stop and waits before its first move: what letting it go does is said
    bool tool_wait = false;  // the job waits at a tool change: the button that answers it
    bool route = false;     // the program in turn is a routing one
    bool gcode = false;     // the program in turn is a G-code one: its counts are lines, shown without a unit
    int done = 0;           // stopped: the holes (paths) the stopped job did
    int total = 0;          // stopped: the holes (paths) it had
    int skipped = 0;        // the holes (paths) already done before the job in turn
    std::string next;       // the name of the file of the program that comes next, empty when none
    std::string message;    // why the job stopped, as the server says it
    std::string resumed_from;  // the id of the stopped job that the job in turn goes on from, empty when none
};
/// Shows where the job is: what a stopped job did and the button to go on from there, and the program that comes next.
void show_flow(const FlowState& flow, const hmi::Settings& settings);
/// Shows the settings of the server drawn from its contract (see core/settings_page.hpp): where the values come from, why the copy of the screen is shown instead of the live contract,
/// the lines about what the server says and hmi.cfg says do not fit, and every setting by group with its value in force (the ones that differ from the default in amber). The
/// rows that the screen may change (the seven of core/settings_page.hpp, only for an administrator with the switches of hmi.cfg on) are marked and open the editor when touched; every other
/// row stays read only. Written and tested on a computer; not seen on a module.
void show_server_settings(const hmi::PageView& page, const hmi::Settings& settings);
/// Opens the editor of one setting of the server (the page offers it only for the seven the screen may change): a numeric pad inside the range of the contract, or On and Off for a switch,
/// with the value in force. Its OK button sends `What::SettingAsk`; nothing is sent to the server before the question that follows is confirmed.
void open_setting_editor(const hmi::EditorSpec& spec, const hmi::Settings& settings);
/// Closes the editor (the stop, the end of the question, another page).
void close_setting_editor();
/// Shows the question of a change of a setting in the dialog of the gate, with the seconds left; the text is drawn again only when it changes. `ask(nullptr, ...)` hides it.
void ask_text(const std::string& question, const hmi::Settings& settings, std::uint32_t remaining_ms);
/// Shows the files of the card.
void show_card(const std::vector<hmi::Entry>& files, const hmi::Settings& settings);

}  // namespace ui
