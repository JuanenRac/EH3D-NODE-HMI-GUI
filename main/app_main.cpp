// =============================================================================
// EH3D-NODE-HMI-GUI - main/app_main.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - main/app_main.cpp: reads the settings, starts the module, and runs every request of the operator, from a touch or
// from the voice, through the gate (core/gate.hpp). A second task is the client of EH3D-SERVER: it reads the fleet every few seconds and
// sends what the operator asked (a job made of a file of the microSD card, its start, its confirmation), so the desktop programs and the
// node see the same jobs at the same time. This has not been built or run on a module yet. GPL-3.0-or-later.
#include <atomic>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "esp_system.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "../core/head_status.hpp"
#include "../core/hmi_config.hpp"
#include "../core/job_card.hpp"
#include "../core/job_memory.hpp"
#include "../core/loop_round.hpp"
#include "../core/jog_panel.hpp"
#include "../core/jog_send.hpp"
#include "../core/orientation.hpp"
#include "../core/quality.hpp"
#include "../core/restart.hpp"
#include "../core/sdfiles.hpp"
#include "../core/server_errors.hpp"
#include "../core/settings_page.hpp"
#include "../core/stage_notice.hpp"
#include "../core/stop_latch.hpp"
#include "../core/status.hpp"
#include "../core/ui_text.hpp"
#include "../core/voice.hpp"
#include "../core/wav.hpp"
#include "../core/machine_position.hpp"
#include "../core/workflow.hpp"
#include "board.hpp"
#include "image_confirm.hpp"
#include "screen_net.hpp"
#include "server_link.hpp"
#include "ui.hpp"

static const char* TAG = "hmi";
static hmi::Settings g_settings;
static QueueHandle_t g_requests = nullptr;  // from the screens to the application task: ui::Request
static QueueHandle_t g_to_server = nullptr; // from the application task to the link task: ServerJob
static QueueHandle_t g_say = nullptr;       // the notices to say: hmi::Cue
static SemaphoreHandle_t g_lock = nullptr;  // guards what the link task shares: the fleet, the note, the workflow
static TaskHandle_t g_stop_task = nullptr;  // the task that sends a stop to the server, apart from the queue of the link
static TaskHandle_t g_pause_task = nullptr;  // the task that sends a pause, apart from the queue of the link too
static TaskHandle_t g_say_task = nullptr;   // the task of the notices
static TaskHandle_t g_link_task = nullptr;  // the task of the link
static hmi::StopLatch g_stop_latch;            // the stop asked, read by the stop task (it never travels in the queue of the touches)
static std::atomic<bool> g_touch_dropped{false};  // a touch did not fit in the queue
static TaskHandle_t g_card_task = nullptr;        // the task that reads a file of the card
static char g_card_file[sizeof(ui::Request::file)] = {0};  // the file it is asked to open (guarded by g_lock)
static std::atomic<bool> g_card_busy{false};      // a file is being read: no job is made or started until it is in
static std::atomic<bool> g_card_loaded{false};    // a file was taken: the screen draws its tools
static std::atomic<std::uint32_t> g_loop_beats{0};  // rounds of the loop of the screen and of the task of the link: a new image is confirmed only while both go round
static std::atomic<std::uint32_t> g_link_beats{0};

// what the link task is asked to do
struct ServerJob {
    enum class Do { Create, Start, Confirm, ResumeFrom, Release, SettingWrite, Jog, Light, Inspect, Preset, Calibrate, Last } what = Do::Create;
    std::uint32_t stops = 0;  // the stops asked when the operator gave the order (core/stop_latch.hpp)
};

// The orders of the job: the ones that are not sent when a stop was asked while they waited. A pause only holds the machine and has a task of its own; a jog has its own halt.
static bool is_job_order(ServerJob::Do what) {
    return what == ServerJob::Do::Create || what == ServerJob::Do::Start || what == ServerJob::Do::Confirm || what == ServerJob::Do::ResumeFrom || what == ServerJob::Do::Release;
}
// The ones that set the machine moving: when one was already on its way as the stop was asked, the stop is asked again behind it.
static bool moves_the_machine(ServerJob::Do what) { return what == ServerJob::Do::Start || what == ServerJob::Do::Confirm || what == ServerJob::Do::Release; }

// The one way into the queue of the link: an order that does not fit is told to the operator, and the caller undoes what it had marked as on its way. Never with g_lock taken (the note takes it).
static void note(hmi::ScreenNote n, const std::string& detail = "");
static bool queue_job(const ServerJob& job) {
    if (xQueueSend(g_to_server, &job, 0) == pdTRUE) return true;
    note(hmi::ScreenNote::Busy);
    return false;
}

static hmi::FleetView g_fleet;
static bool g_fleet_new = false;
static hmi::PositionView g_position;  // where the CNC machine is, as the task of the link last read it (guarded by g_lock)
static std::uint32_t g_position_seq = 0;    // the number of that reading (guarded by g_lock)
static std::uint32_t g_position_after = 0;  // the first reading that was taken after the last jog was answered (guarded by g_lock): an earlier one is not where the head is now
static bool g_server_ok = false;
static hmi::LinkTracker g_link;                    // the state of the link and the age of the data (guarded by g_lock)
static hmi::Link g_link_said = hmi::Link::Unknown; // the state the operator was last told about
static hmi::Answer g_answer_said = hmi::Answer::Fresh;
static std::string g_version;                      // the version of this firmware, shown on the screen
static std::vector<hmi::Problem> g_problems;       // the lines of hmi.cfg that were not used
static bool g_cfg_missing = false;                 // hmi.cfg is not there
static std::string g_note;
static std::string g_stop_lost;         // the red line of an emergency stop that the server answered but that did not reach the controller of the machine; it stays until a stop gets there (guarded by g_lock)
static std::string g_shown_question;    // the identifier of what the job asks, as the buttons on the screen show it (guarded by g_lock)
static std::string g_pressed_question;  // the one that was on the screen when Continue or "Tool changed" was pressed (guarded by g_lock)
static hmi::Workflow g_flow;
static hmi::SpindleView g_spindle;  // the spindle of the machine, as the server says it (asked now and then)
static bool g_spindle_new = false;
// the settings of the server: the contract the link last read (or the copy of the screen), the role of the login that read it and whether the screen has not drawn it yet (guarded by g_lock)
static hmi::ContractPoller g_poller;
static hmi::Loaded g_contract;
static std::string g_contract_role;
static bool g_contract_new = false;
static hmi::Loaded shown_contract;  // what the page shows now and the role it was read with (the application task only)
static std::string shown_role;
// the change of a setting of the server: the editor (the application task only), the request the link sends, and what came of it (guarded by g_lock)
static hmi::SettingsEditor g_editor;
static hmi::Request g_write_request;
static hmi::Setting g_write_setting;
static hmi::SaveResult g_write_result;
static bool g_write_ready = false;
static std::atomic<bool> g_reread{false};       // the contract is read again soon: a change was saved
static std::atomic<bool> g_cancel_edit{false};  // a stop was touched: a change that waits for its question is given up
static hmi::TableSize g_table;  // the table of the machine, as the server says it (asked with the spindle)
static hmi::JogPanel* g_jog = nullptr;  // the panel that moves the machine by hand (only the application task touches it)
static std::string g_jog_note;          // why the last press did not move the machine
static bool g_data_old = false;         // the data of the server are older than `stale_after_s` (the application task only)
// The moves of the panel that go to the server (setting `jog_send`): the application task leaves the moves and the panel that will hold them if they went, the task of the link sends them one
// request at a time (never again after a failure) and leaves what came of it, and the application task takes it. The moves in `g_jog_moves` and the answer text are guarded by g_lock;
// `g_jog_state` is the hand-over between the two tasks.
static std::vector<hmi::JogOrder> g_jog_moves;
static std::string g_jog_answer;
static std::atomic<int> g_jog_state{static_cast<int>(hmi::JogSent::Idle)};
static hmi::JogHalt g_jog_halt;                   // a stop was asked: the jog on its way sends no more requests, and none starts until the operator acknowledges
static hmi::JogSync g_jog_sync;                   // brings the place of the head from the readings of the server (the application task only)
static std::atomic<bool> g_gate_stop{false};      // a stop of the screen or the voice: the application task latches the gate with it
static bool g_halt_release_due = false;           // the operator acknowledged the stop: the halt of the jogs ends once no jog is on its way (the application task only)
static hmi::JogPanel* g_jog_trial = nullptr;  // the panel as it will be when the moves have gone (only the application task touches it)
static hmi::JogPick g_jog_asked;                  // the choices of the panel when the last move was asked (the application task only)
static bool g_finger_down = false;      // an arrow of the panel is under a finger now
static bool g_estop_now = true;         // the hardware stop is pressed or not yet acknowledged (set by the application loop)
static std::vector<hmi::WorkMachine> g_work;  // the machines of the plugins, read now and then by the task of the link (only that task touches it)
static hmi::EndWatcher g_end;           // tells once when a stage is done or the whole job is over
static hmi::HeadView g_head;            // the head node of a pick and place machine, its dispenser and actuators, read only (guarded by g_lock)

// the quality check: what the server last said, the ring of LEDs, and what the operator chose for the next request
static hmi::QualityView g_quality;
static hmi::LightView g_light;
static bool g_quality_new = false;
static bool g_quality_running = false;
static int g_arg_light = 0;
static int g_arg_hole = 0;
static int g_arg_preset = 0;


// ------------------------------------------------------------------------------------------------------------------------------ the job that this screen follows
// The job lives in the server. The screen keeps only which one is its own (its id, the machine, its name) in the flash, from the moment the operator starts it until it
// is over, so that after a power cut or a reset it follows the same job again: the next reading of the fleet says if it still runs, waits for the operator or is over.

static const char* kMemoryKey = "job";
static bool g_remembered = false;

static void memory_save(const hmi::JobMemory& m) {
    nvs_handle_t h;
    if (nvs_open("eh3d_hmi", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_str(h, kMemoryKey, hmi::memory_text(m).c_str()) == ESP_OK) nvs_commit(h);
    nvs_close(h);
    g_remembered = true;
}

static void memory_clear() {
    nvs_handle_t h;
    if (nvs_open("eh3d_hmi", NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_key(h, kMemoryKey);
        nvs_commit(h);
        nvs_close(h);
    }
    g_remembered = false;
}

static bool memory_load(hmi::JobMemory& m) {
    nvs_handle_t h;
    if (nvs_open("eh3d_hmi", NVS_READONLY, &h) != ESP_OK) return false;
    std::size_t n = 0;
    bool ok = false;
    if (nvs_get_str(h, kMemoryKey, nullptr, &n) == ESP_OK && n > 1 && n < 512) {
        std::string text(n, '\0');
        if (nvs_get_str(h, kMemoryKey, &text[0], &n) == ESP_OK) {
            text.resize(std::strlen(text.c_str()));
            ok = hmi::memory_parse(text, m);
        }
    }
    nvs_close(h);
    return ok;
}

// ------------------------------------------------------------------------------------------------------------------------------ the notices
// A notice is off, the tone of the screen or a recorded voice (voices/LANG/f|m/<name>.wav on the card); a voice that is not there, or is not 16-bit mono, plays the tone instead of
// nothing. They are said by a task of their own, because playing takes a second or two and the screen and the gate must not wait for it.

static void say_task(void*) {
    for (;;) {
        hmi::Cue cue;
        if (xQueueReceive(g_say, &cue, portMAX_DELAY) != pdTRUE) continue;
        const hmi::NoticeSetting* setting = nullptr;
        switch (cue) {
            case hmi::Cue::Finished: setting = &g_settings.sound_finish; break;
            case hmi::Cue::ToolChange: setting = &g_settings.sound_tool_change; break;
            case hmi::Cue::CheckOk: setting = &g_settings.sound_check_ok; break;
            case hmi::Cue::CheckNotOk: setting = &g_settings.sound_check_bad; break;
            case hmi::Cue::Stage: setting = &g_settings.sound_stage; break;
        }
        if (setting == nullptr || setting->kind == hmi::NoticeSetting::Kind::Off) continue;
        const unsigned volume = g_settings.volume_percent;
        if (setting->kind == hmi::NoticeSetting::Kind::Voice) {
            std::string bytes;
            hmi::WavInfo info;
            if (board::read_file(hmi::notice_file("/sdcard", *setting, cue), bytes, 400 * 1024) && hmi::parse_wav(bytes, info)) {
                std::vector<std::int16_t> samples = hmi::wav_samples(bytes, info);
                hmi::scale_samples(samples, volume);
                board::play(samples.data(), samples.size(), info.rate);
                continue;
            }
        }
        const std::vector<std::int16_t> tone = hmi::tone_samples(cue, 22050, volume);
        board::play(tone.data(), tone.size(), 22050);
    }
}

static void say(hmi::Cue cue) {
    if (g_say != nullptr) xQueueSend(g_say, &cue, 0);
}

static std::string read_file(const char* path) {
    std::string text;
    if (FILE* f = std::fopen(path, "rb")) {
        char buf[256];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
        std::fclose(f);
    }
    return text;
}

static void set_note(const std::string& s) {
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_note = s;
    xSemaphoreGive(g_lock);
}

static void set_stop_lost(const std::string& s) {
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_stop_lost = s;
    xSemaphoreGive(g_lock);
}

// A note in the language of the operator (the texts are in core/status.hpp, never literals here).
static void note(hmi::ScreenNote n, const std::string& detail) { set_note(hmi::note_with(n, detail, g_settings.language)); }
static std::string said(hmi::CallError e) { return hmi::call_error_text(e, g_settings, g_settings.language); }

// called by the screens in the LVGL task. A stop never waits in the queue of the touches (eight places, which a busy task leaves full): it is a flag that the task of the stop reads, and
// the task is woken. Any other request is queued; one that does not fit is remembered, and the application task tells the operator that a touch was not taken.
static void post(const ui::Request& r) {
    if (r.what == ui::What::Action && r.action.kind == hmi::Kind::Stop) {
        g_jog_halt.ask();
        g_gate_stop.store(true);
        g_stop_latch.ask();
        g_cancel_edit.store(true);
        if (g_stop_task != nullptr) xTaskNotifyGive(g_stop_task);
        return;
    }
    ui::Request stamped = r;
    stamped.stops = g_stop_latch.count();
    if (g_requests != nullptr && xQueueSend(g_requests, &stamped, 0) != pdTRUE) g_touch_dropped.store(true);
}

// What the screen says about hmi.cfg: it is missing, or the first line that could not be used and why.
static std::string config_issue() {
    if (g_cfg_missing) return hmi::text(hmi::T::CfgNoFile, g_settings.language);
    return hmi::cfg_report(g_problems, g_settings.language);
}

// A reading of the fleet came back as `answer`: the link tracker takes it, and the operator is told once when the link changes into a state that is not connected (this is
// also the check of the server at the start) or when the server refuses with its own error.
static void link_update(hmi::Answer answer, bool machine_found, const hmi::Response& r) {
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_link.update(answer, machine_found, board::now_ms());
    const hmi::Link now = g_link.state();
    const bool changed = now != g_link_said;
    const bool refused = answer == hmi::Answer::ServerError && g_answer_said != hmi::Answer::ServerError;
    g_link_said = now;
    g_answer_said = answer;
    xSemaphoreGive(g_lock);
    if (changed && now != hmi::Link::Connected) set_note(hmi::link_note(now, g_settings, g_settings.language));
    else if (refused) set_note(hmi::error_note(r, g_settings.language));
}

// A request of the quality check: the ring of LEDs, a check, a preset of the profile, the calibration of the scale, or the last check. Everything goes through the server of
// the machine, which holds the token of the node of the drill head.
static void quality_job(const ServerJob& job) {
    if (!hmi::controls_for(g_settings.machine).quality_check) return;  // a laser or a pick and place machine has no camera for the visual check
    if (g_settings.server_machine.empty()) {
        set_note(hmi::quality_text(hmi::Q::NeedServer, g_settings.language));
        return;
    }
    int light = 0, hole = 0, preset = 0;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    light = g_arg_light;
    hole = g_arg_hole;
    preset = g_arg_preset;
    xSemaphoreGive(g_lock);
    hmi::Request req;
    switch (job.what) {
        case ServerJob::Do::Light: req = hmi::light_request(g_settings.server_machine, hmi::kLightLevels[light]); break;
        case ServerJob::Do::Inspect: req = hmi::inspect_request(g_settings.server_machine, hmi::kLightLevels[light], hmi::kHoleWidths[hole]); break;
        case ServerJob::Do::Preset: req = hmi::preset_request(g_settings.server_machine, preset); break;
        case ServerJob::Do::Calibrate: req = hmi::calibrate_request(g_settings.server_machine); break;
        case ServerJob::Do::Last: req = hmi::inspect_last_request(g_settings.server_machine); break;
        default: return;
    }
    hmi::Response r;
    hmi::CallError error = hmi::CallError::None;
    const bool reached = srvlink::call(g_settings, req, r, error);
    xSemaphoreTake(g_lock, portMAX_DELAY);
    if (job.what == ServerJob::Do::Inspect) g_quality_running = false;
    bool say_ok = false, say_bad = false;
    if (!reached) {
        g_note = said(error);
    } else if (r.status == 200) {
        hmi::QualityView q;
        hmi::LightView l;
        if ((job.what == ServerJob::Do::Inspect || job.what == ServerJob::Do::Last) && hmi::parse_quality(r.body, q)) {
            g_quality = q;
            // only a check that was just made is said, never the last one that is shown when the page opens; "cannot judge" is neither correct nor not correct
            if (job.what == ServerJob::Do::Inspect) {
                say_ok = q.verdict == hmi::QualityVerdict::Ok;
                say_bad = q.verdict == hmi::QualityVerdict::NotOk;
            }
        }
        if (job.what == ServerJob::Do::Light && hmi::parse_light(r.body, l)) g_light = l;
        if (job.what == ServerJob::Do::Preset || job.what == ServerJob::Do::Calibrate) g_note = hmi::note_text(hmi::ScreenNote::Ok, g_settings.language);
        g_quality_new = true;
    } else if (job.what != ServerJob::Do::Last) {
        g_note = hmi::error_note(r, g_settings.language);  // the screen that has never been checked has no last check: that is not an error to show
    }
    xSemaphoreGive(g_lock);
    if (say_ok) say(hmi::Cue::CheckOk);
    if (say_bad) say(hmi::Cue::CheckNotOk);
}

// The stop does not wait in the queue of the link, behind a file being sent or a reading of the fleet, nor in the queue of the touches: it is a flag (`g_stop_latch`) that this task reads. It has
// a task of its own, short timeouts and three tries in each round; when the server cannot be reached the note says so (the operator knows to use the hardware stop) and the stop is tried
// again after `stop_retry_ms`, up to `stop_retries` more times, so a stop that did not get through is not forgotten. It cancels the job the fleet shows on the machine, whoever started it.
static void stop_task(void*) {
    std::uint32_t round = 0;
    hmi::StopLine line;  // the red line: what may clear it
    for (;;) {
        if (!g_stop_latch.pending()) {
            round = 0;
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        }
        if (!g_stop_latch.take()) continue;
        std::vector<hmi::Request> reqs;
        // a laser is stopped through the emergency stop of its plugin, with a job or without one
        const bool laser = g_settings.machine == hmi::MachineKind::Laser;
        xSemaphoreTake(g_lock, portMAX_DELAY);
        reqs = g_flow.stop_requests(g_fleet, g_settings.server_machine, laser, g_settings.machine == hmi::MachineKind::Cnc);
        xSemaphoreGive(g_lock);
        if (reqs.empty()) {
            round = 0;
            note(hmi::ScreenNote::NoJobToStop);
            continue;
        }
        // what the screen says is worked out from all the answers of the round (core/server_link.hpp): the server taking a request is not the machine stopping
        hmi::StopRound said_round;
        std::string lost_detail, refused_detail, silent_detail;
        for (const hmi::Request& req : reqs) {
            hmi::Response r;
            hmi::CallError error = hmi::CallError::None;
            bool reached = false;
            for (int attempt = 0; attempt < 3 && !reached; ++attempt) reached = srvlink::call(g_settings, req, r, error, 1500, 0);
            // a login that ran out is renewed now and the stop asked once more: it does not wait for the next reading of the fleet
            if (reached && r.status == 401) {
                srvlink::keep_login(g_settings, board::now_ms());
                reached = srvlink::call(g_settings, req, r, error, 1500, 0);
            }
            if (!reached) {
                said_round.unanswered(req);
                silent_detail = said(error);
                continue;
            }
            std::string detail;
            const hmi::StopAnswer answer = hmi::stop_answer(req, r.status, r.body, detail);
            if (answer == hmi::StopAnswer::NotReached) lost_detail = detail;
            if (answer == hmi::StopAnswer::Refused || answer == hmi::StopAnswer::NoRoute) refused_detail = hmi::error_note(r, g_settings.language);
            if (answer == hmi::StopAnswer::Again) silent_detail = hmi::error_note(r, g_settings.language);
            said_round.answered(req, answer);
        }
        const hmi::StopVerdict verdict = said_round.verdict();
        const bool delivered = said_round.delivered();
        const std::string& why = verdict == hmi::StopVerdict::NotReached ? lost_detail : verdict == hmi::StopVerdict::Refused ? refused_detail : silent_detail;
        const hmi::StopLine::Do red = line.after(verdict);
        if (red == hmi::StopLine::Do::Show) set_stop_lost(hmi::stop_lost_text(why, g_settings.language));
        else if (red == hmi::StopLine::Do::Clear) set_stop_lost("");
        switch (verdict) {
            case hmi::StopVerdict::Sent: note(hmi::ScreenNote::StopSent); break;
            case hmi::StopVerdict::Idle: note(hmi::ScreenNote::NoJobToStop); break;
            case hmi::StopVerdict::NotReached: set_note(hmi::stop_lost_text(why, g_settings.language)); break;
            case hmi::StopVerdict::Unanswered: note(hmi::ScreenNote::StopFail, why); break;
            case hmi::StopVerdict::Refused: note(hmi::ScreenNote::StopRefused, why); break;
        }
        const hmi::StopRetry again = hmi::stop_retry_after(delivered, ++round, g_settings.stop_retries, g_settings.stop_retry_ms);
        if (again.retry) {
            vTaskDelay(pdMS_TO_TICKS(again.wait_ms));
            g_stop_latch.give_back();
        } else {
            round = 0;
        }
    }
}

// A stop from the voice or the hardware input (the touch screen sets the flag itself, in `post`): asks the stop task to cancel the job of the machine at once.
static void request_stop() {
    g_jog_halt.ask();
    g_gate_stop.store(true);
    g_stop_latch.ask();
    if (g_stop_task != nullptr) xTaskNotifyGive(g_stop_task);
}

// A pause does not wait in the queue of the link either: there it sat behind a file being sent and every reading, each with its own timeout and tries. It has a task of its own (not the one of
// the stop, so it never holds a stop back) and the same short timeout.
static void pause_task(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        xSemaphoreTake(g_lock, portMAX_DELAY);
        const hmi::Request req = g_flow.pause_request();
        xSemaphoreGive(g_lock);
        if (req.path.empty()) {
            note(hmi::ScreenNote::NothingToSend);
            continue;
        }
        hmi::Response r;
        hmi::CallError error = hmi::CallError::None;
        if (!srvlink::call(g_settings, req, r, error, 1500)) set_note(said(error));
        else if (r.status == 200 || r.status == 202) note(hmi::ScreenNote::Ok);
        else set_note(hmi::reason_note(hmi::error_line(r), g_settings.language));
    }
}

// ------------------------------------------------------------------------------------------------------------------------------ the panel that moves the machine by hand
static const hmi::JogDir kJogDirs[6] = {hmi::JogDir::XMinus, hmi::JogDir::XPlus, hmi::JogDir::YMinus, hmi::JogDir::YPlus, hmi::JogDir::ZDown, hmi::JogDir::ZUp};

static void refresh_jog() {
    if (g_jog == nullptr) return;
    ui::JogView v;
    v.steps = g_jog->steps();
    v.step = static_cast<int>(g_jog->step_index());
    v.continuous = g_jog->continuous();
    v.speed = g_jog->speed() == hmi::JogSpeed::Slow ? 0 : (g_jog->speed() == hmi::JogSpeed::Medium ? 1 : 2);
    v.feeds[0] = g_jog->feed_of(hmi::JogSpeed::Slow);
    v.feeds[1] = g_jog->feed_of(hmi::JogSpeed::Medium);
    v.feeds[2] = g_jog->feed_of(hmi::JogSpeed::Fast);
    for (int i = 0; i < 4; ++i) v.has_place[i] = g_jog->has_place(static_cast<std::size_t>(i));
    // the place of the head is shown only when it is known: a panel that has just started, or whose last move is not known, shows dashes until the server says where the head is
    v.pos_known = hmi::jog_place_shown(g_jog->known(), g_data_old);
    v.x = g_jog->pos().x;
    v.y = g_jog->pos().y;
    v.z = g_jog->pos().z;
    v.note = g_jog_note;
    ui::show_jog(v, g_settings);
}

static const char* jog_refusal_text(hmi::JogRefusal r) {
    switch (r) {
        case hmi::JogRefusal::Job: return hmi::why_text(hmi::Why::JobRunning, g_settings.language);
        case hmi::JogRefusal::Estop: return hmi::why_text(hmi::Why::HardwareStop, g_settings.language);
        case hmi::JogRefusal::Limit: return hmi::text(hmi::T::JogLimit, g_settings.language);
        case hmi::JogRefusal::RaiseZ: return hmi::text(hmi::T::JogRaise, g_settings.language);
        case hmi::JogRefusal::Unknown: return hmi::text(hmi::T::JogUnknown, g_settings.language);
        case hmi::JogRefusal::NoTable: return hmi::text(hmi::T::JogNoTable, g_settings.language);
        case hmi::JogRefusal::None: break;
    }
    return "";
}

// The stretches of a held arrow are never sent: a held arrow needs a link that stops the machine when the finger lifts, and a request to the server answers after the move. Nothing is sent, so
// the position the panel keeps is not changed either.
static bool send_jog_orders(const std::vector<hmi::JogOrder>& orders) {
    for (const hmi::JogOrder& o : orders) ESP_LOGI(TAG, "jog %.3f %.3f %.3f at %.0f (not sent: a held arrow is not sent)", o.dx, o.dy, o.dz, o.feed);
    return false;
}

// The moves of one press, to the server (setting `jog_send`): they are left for the task of the link and the panel that will hold them if they went is kept aside; the position the panel shows
// changes only when the link says they went (`take_jog_answer`). False when the moves cannot be left (another set is on its way, the queue is full).
static bool queue_jog(const std::vector<hmi::JogOrder>& orders, const hmi::JogPanel& after) {
    if (g_jog_state.load() == static_cast<int>(hmi::JogSent::Waiting) || g_jog_halt.asked()) return false;
    delete g_jog_trial;
    g_jog_trial = new hmi::JogPanel(after);
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_jog_moves = orders;
    g_jog_answer.clear();
    xSemaphoreGive(g_lock);
    g_jog_state.store(static_cast<int>(hmi::JogSent::Waiting));
    ServerJob job;
    job.what = ServerJob::Do::Jog;
    if (!queue_job(job)) {
        g_jog_state.store(static_cast<int>(hmi::JogSent::Idle));
        return false;
    }
    return true;
}

// What the link said about the moves left for it: they went (the panel takes the new position), none went (the position is kept and the reason is shown) or only a part went (where the head
// is is not known: the panel forgets its position and the person is told).
static void take_jog_answer() {
    const int state = g_jog_state.load();
    if (state != static_cast<int>(hmi::JogSent::Done) && state != static_cast<int>(hmi::JogSent::Refused) && state != static_cast<int>(hmi::JogSent::Partial)) return;
    std::string answer;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    answer = g_jog_answer;
    xSemaphoreGive(g_lock);
    if (g_jog != nullptr) {
        if (state == static_cast<int>(hmi::JogSent::Done) && g_jog_trial != nullptr) {
            g_jog->take_position(*g_jog_trial);  // the step, the speed and the places chosen while the move was on its way stay
            g_jog_note.clear();
        } else if (state == static_cast<int>(hmi::JogSent::Partial)) {
            g_jog->forget();  // some of the moves went and some did not, or one was not answered: where the head is is not known until the server says it
            g_jog_sync.reset();
            g_jog_note = answer.empty() ? std::string(hmi::note_with(hmi::ScreenNote::MoveNoLink, "", g_settings.language)) : answer;
        } else {
            g_jog_note = answer.empty() ? std::string(hmi::note_with(hmi::ScreenNote::MoveNoLink, "", g_settings.language)) : answer;
        }
    }
    delete g_jog_trial;
    g_jog_trial = nullptr;
    g_jog_state.store(static_cast<int>(hmi::JogSent::Idle));
    board::lvgl_lock();
    refresh_jog();
    board::lvgl_unlock();
}

// The task of the link sends the moves the panel left for it: each request once, in order, and the first one that is not answered with a 200 ends it. A request is never sent again after a
// failure (whether the head moved is not known); the answer of the server is shown in the language of the operator.
static void jog_job() {
    std::vector<hmi::JogOrder> moves;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    moves = g_jog_moves;
    xSemaphoreGive(g_lock);
    std::vector<hmi::Request> requests;
    std::string answer;
    hmi::JogRun run;
    const bool built = hmi::jog_requests(g_settings.server_machine, moves, static_cast<double>(g_settings.jog_max_mm), requests);
    if (!built) {
        answer = hmi::note_with(hmi::ScreenNote::MoveNoLink, "", g_settings.language);
    } else {
        // before each request the stop is looked at (a jog on its way is cut by the stop of the screen, the voice or the input); a request that was written and not answered is not known
        // to have failed: the place of the head is forgotten, also when it was the first one
        run = hmi::jog_run(
            requests,
            [&answer](const hmi::Request& req) {
                hmi::Response r;
                hmi::CallError error = hmi::CallError::None;
                const bool reached = srvlink::call(g_settings, req, r, error, 0, 0);
                if (!reached) answer = said(error);
                else if (r.status != 200) answer = hmi::error_note(r, g_settings.language);
                return hmi::jog_reply(reached, error, reached ? r.status : 0);
            },
            [] { return g_jog_halt.asked(); });
        if (run.halted) answer = hmi::why_text(hmi::Why::HardwareStop, g_settings.language);
    }
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_jog_answer = answer;
    g_position_after = g_position_seq + 1;  // a reading of the position taken before this moment is not where the head is now
    xSemaphoreGive(g_lock);
    g_jog_state.store(static_cast<int>(built ? hmi::jog_finish(run, requests.size()) : hmi::JogSent::Refused));
}

// A confirmed order of the panel: the moves it makes are worked out on a copy, and the copy is kept only if the moves went.
static void run_jog(const hmi::Action& go) {
    const hmi::JogAsk ask = hmi::parse_jog_command(go.what);
    if (g_jog == nullptr || ask.command == hmi::JogCommand::None) {
        note(hmi::ScreenNote::MoveNoLink);
        return;
    }
    bool running = false;
    hmi::TableSize table;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    running = g_flow.stage() == hmi::Stage::Running || g_flow.stage() == hmi::Stage::Waiting;
    table = g_table.known() ? g_table : hmi::TableSize{static_cast<double>(g_settings.table_width_mm), static_cast<double>(g_settings.table_depth_mm)};
    xSemaphoreGive(g_lock);
    g_jog->set_limits(hmi::make_jog_limits(table.width, table.depth, g_settings));
    hmi::JogPanel trial = *g_jog;
    const hmi::JogPick chosen = trial.pick();
    trial.use(g_jog_asked);  // the step, the speed and the mode the question was asked with, not the ones touched since
    const bool mode = trial.continuous();
    const hmi::JogGate jg{running, g_estop_now};
    std::vector<hmi::JogOrder> orders;
    hmi::JogRefusal r = hmi::JogRefusal::None;
    if (ask.command == hmi::JogCommand::Press) {
        // an arrow already let go before the confirmation cannot be held: it makes one step
        if (mode && !g_finger_down) trial.set_continuous(false);
        r = trial.press(ask.dir, jg, orders);
        trial.set_continuous(mode);
    } else if (ask.command == hmi::JogCommand::Home) {
        r = trial.home(jg, orders);
    } else {
        r = trial.goto_place(static_cast<std::size_t>(ask.place), jg, orders);
    }
    if (r != hmi::JogRefusal::None) {
        g_jog_note = jog_refusal_text(r);
        refresh_jog();
        return;
    }
    if (!orders.empty() && g_settings.jog_send) {
        // to the server: the position the panel shows changes when the link says the moves went (take_jog_answer), not now
        g_jog_note = queue_jog(orders, trial) ? std::string() : std::string(hmi::note_with(hmi::ScreenNote::Busy, "", g_settings.language));
        refresh_jog();
        return;
    }
    if (!orders.empty() && !send_jog_orders(orders)) {
        g_jog_note = hmi::note_with(hmi::ScreenNote::MoveNoLink, "", g_settings.language);
        refresh_jog();
        return;
    }
    trial.use(chosen);
    *g_jog = trial;
    g_jog_note.clear();
    refresh_jog();
}

// What the operator asked, once the gate lets it go: the job of the screen is started, held, let go on or answered at a tool change.
static void run_action(const hmi::Action& go, std::uint32_t stops) {
    if (go.kind == hmi::Kind::Jog) {
        run_jog(go);
        return;
    }
    if (go.op == hmi::Op::Pause) {
        if (g_pause_task != nullptr) xTaskNotifyGive(g_pause_task);
        return;
    }
    ServerJob job;
    job.stops = stops;
    if (go.op == hmi::Op::StartJob) job.what = ServerJob::Do::Start;
    else if (go.op == hmi::Op::ResumeJob) job.what = ServerJob::Do::Release;
    else if (go.op == hmi::Op::ToolChanged) job.what = ServerJob::Do::Confirm;
    else {
        note(hmi::ScreenNote::MoveNoLink);
        return;
    }
    queue_job(job);
}

// The change of a setting of the server that the operator confirmed: the request is checked once more (only one of the seven settings of the screen, only through the route of server.cfg), sent
// once (no tries again: the operator decides whether to ask again) and the answer is kept for the application task, which tells the editor and the operator.
static void setting_write_job() {
    hmi::Request req;
    hmi::Setting setting;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    req = g_write_request;
    setting = g_write_setting;
    xSemaphoreGive(g_lock);
    hmi::Response r;
    hmi::CallError error = hmi::CallError::None;
    bool reached = false;
    if (hmi::guard_request(req)) reached = srvlink::call(g_settings, req, r, error, 0, 0);
    const hmi::SaveResult result = hmi::finish_write(setting, req, reached, error, r);
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_write_result = result;
    g_write_ready = true;
    xSemaphoreGive(g_lock);
}

// The task of the link: asks for the fleet every `poll_s` seconds and does what the operator asked, one request at a time.
static void link_task(void*) {
    TickType_t next_poll = 0;
    unsigned polls = 0;
    unsigned work_round = 0;  // the machines of the plugins: every fifth reading, every one when the machine of the screen is one of them
    unsigned head_round = 0;  // the head of a pick and place machine is asked every third reading
    hmi::PositionWatch position;
    for (;;) {
        ++g_link_beats;
        ServerJob job;
        const bool asked = xQueueReceive(g_to_server, &job, pdMS_TO_TICKS(200)) == pdTRUE;
        hmi::CallError error = hmi::CallError::None;
        hmi::Response r;
        if (asked && job.what == ServerJob::Do::SettingWrite) {
            setting_write_job();
        } else if (asked && job.what == ServerJob::Do::Jog) {
            jog_job();
        } else if (asked && job.what >= ServerJob::Do::Light) {
            quality_job(job);
        } else if (asked && is_job_order(job.what) && g_stop_latch.asked_since(job.stops)) {
            note(hmi::ScreenNote::StopDropped);  // a stop was asked while this order waited: it is not sent
        } else if (asked) {
            // asked before every try: an order whose connection could not be made is not tried again after a stop
            const auto stopped = [&job] { return is_job_order(job.what) && g_stop_latch.asked_since(job.stops); };
            bool may_have_arrived = false;
            hmi::Request req;
            xSemaphoreTake(g_lock, portMAX_DELAY);
            switch (job.what) {
                case ServerJob::Do::Create: req = g_flow.create_request(g_settings.server_machine); break;
                case ServerJob::Do::Start: req = g_flow.start_request(); break;
                case ServerJob::Do::Confirm: req = g_flow.confirm_request(g_pressed_question); break;
                case ServerJob::Do::ResumeFrom: req = g_flow.resume_request(); break;
                case ServerJob::Do::Release: req = g_flow.release_request(g_pressed_question); break;
                // the quality check has its own function (quality_job) and the change of a setting has setting_write_job: they never get here
                case ServerJob::Do::SettingWrite:
                case ServerJob::Do::Jog:
                case ServerJob::Do::Light:
                case ServerJob::Do::Inspect:
                case ServerJob::Do::Preset:
                case ServerJob::Do::Calibrate:
                case ServerJob::Do::Last: break;
            }
            xSemaphoreGive(g_lock);
            if (req.path.empty()) {
                note(hmi::ScreenNote::NothingToSend);
            } else if (!srvlink::call(g_settings, req, r, error, 0, -1, "", nullptr, stopped)) {
                may_have_arrived = error == hmi::CallError::Broke || error == hmi::CallError::Send || error == hmi::CallError::TooLong;
                if (job.what == ServerJob::Do::ResumeFrom) {
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    g_flow.resume_failed();
                    xSemaphoreGive(g_lock);
                }
                if (error == hmi::CallError::None) note(hmi::ScreenNote::StopDropped); else set_note(said(error));
            } else if (job.what == ServerJob::Do::ResumeFrom) {
                // the server makes the new job from the request it kept; an old one has no such route and the screen sends the file it keeps
                std::string why;
                xSemaphoreTake(g_lock, portMAX_DELAY);
                const hmi::ResumeStep step = g_flow.on_resume_from(r, why);
                xSemaphoreGive(g_lock);
                if (step == hmi::ResumeStep::Fallback) {
                    ServerJob again;
                    again.what = ServerJob::Do::Create;
                    again.stops = job.stops;
                    if (queue_job(again)) note(hmi::ScreenNote::OldServer);
                } else {
                    if (step == hmi::ResumeStep::Made) note(hmi::ScreenNote::GoingOn); else set_note(hmi::resume_note(why, g_settings.language));
                }
            } else {
                std::string why;
                xSemaphoreTake(g_lock, portMAX_DELAY);
                bool ok = true;
                bool retry_plain = false;
                if (job.what == ServerJob::Do::Create) {
                    ok = g_flow.on_created(r, why);
                    retry_plain = !ok && g_flow.take_rack_retry();  // the server turned the bar of the tool changer down: the job is sent again without it
                }
                else if (job.what == ServerJob::Do::Start) ok = g_flow.on_started(r, why);
                else if (r.status != 200 && r.status != 202) { ok = false; why = hmi::error_line(r); }
                const std::string base = g_flow.report_base();
                const std::string name = g_flow.name();
                const std::string job_id = g_flow.job_id();
                xSemaphoreGive(g_lock);
                if (ok && job.what == ServerJob::Do::Start) memory_save({job_id, g_settings.server_machine, name});
                if (retry_plain) {
                    ServerJob again;
                    again.what = ServerJob::Do::Create;
                    again.stops = job.stops;
                    if (queue_job(again)) set_note(hmi::text(hmi::T::RackNotChained, g_settings.language));
                } else if (ok) {
                    note(hmi::ScreenNote::Ok);
                } else {
                    set_note(hmi::reason_note(why, g_settings.language));
                }
                if (ok && job.what == ServerJob::Do::Create) {
                    // the answer of the server is kept on the card, without replacing an older report
                    const std::string file = hmi::free_name(base, "txt", [](const std::string& n) {
                        std::string tmp;
                        return board::sd_read(n, tmp, 1);
                    });
                    board::sd_write(file, "job " + name + "\n" + r.body + "\n");
                }
                may_have_arrived = true;
            }
            if (req.path.empty()) may_have_arrived = false;
            // a start, a "continue" or a "tool changed" that was already on its way when STOP was pressed may have reached the server after the stop: the stop is asked again
            if (may_have_arrived && moves_the_machine(job.what) && g_stop_latch.asked_since(job.stops)) {
                g_stop_latch.ask();
                if (g_stop_task != nullptr) xTaskNotifyGive(g_stop_task);
            }
        }
        if (xTaskGetTickCount() >= next_poll || srvlink::code_ready()) {  // a code lives for a short time: its login does not wait for the next poll
            next_poll = xTaskGetTickCount() + pdMS_TO_TICKS(g_settings.poll_s * 1000);
            const std::uint32_t poll_stops = g_stop_latch.count();
            hmi::Response fr;
            hmi::FleetView view;
            // After a start or a loss of the link the first request is the health check (open to anyone, no token goes with it): it tells "nobody answers" from "something answers that is not
            // an EH3D server" before the fleet is asked for. A server that answers it (well or degraded) goes on to the fleet as before.
            hmi::Health health = hmi::Health::Ok;
            if (g_link_said != hmi::Link::Connected) health = hmi::classify_health(srvlink::call(g_settings, hmi::health_request(), fr, error, 0, 0), fr);
            srvlink::set_verdict(health);   // after nobody or something that is not an EH3D server, nothing with the token or a body is sent to the address (the stop still is)
            if (health == hmi::Health::Degraded) set_note(hmi::text(hmi::T::SrvDegraded, g_settings.language));   // it answers and says it is not well: the operator is told, and the fleet is asked for all the same
            // the login: with a name and a password in the settings the screen logs in as the application hmi and renews the login; only to a server that answered the health check
            if (health == hmi::Health::Ok || health == hmi::Health::Degraded) {
                const std::string login_issue = srvlink::keep_login(g_settings, board::now_ms());
                if (!login_issue.empty()) set_note(login_issue);
            }
            const bool reached = health == hmi::Health::Silent ? false : health == hmi::Health::NotEh3d ? true : srvlink::call(g_settings, hmi::fleet_request(), fr, error);
            const bool parsed = reached && health != hmi::Health::NotEh3d && fr.status == 200 && hmi::parse_fleet(fr.body, view);
            // the machines of the plugins (a laser, a printer...) with their detail, before the link is judged: the machine of the screen may be only there. Asked WITHOUT the lock the stop
            // needs (core/server_link.hpp says when, and what a failed reading keeps)
            if (parsed) {
                if (hmi::work_machines_due(work_round++, view.machines, g_settings.server_machine)) {
                    hmi::Response wr;
                    const bool got = srvlink::call(g_settings, hmi::work_machines_request(), wr, error, 0, 0);
                    hmi::hold_work_machines(g_work, got, wr.status, wr.body);
                }
                view.work = g_work;
            }
            link_update(hmi::classify_fleet(reached, fr, parsed), !parsed || hmi::fleet_has_machine(view, g_settings.server_machine), fr);
            // the position of a CNC machine, read only: asked with the fleet, and forgotten when the fleet could not be read
            if (!parsed) position.forget();
            else if (hmi::PositionWatch::wanted(g_settings.machine == hmi::MachineKind::Cnc, g_settings.server_machine) && position.due()) {
                hmi::Response pr;
                const bool got = srvlink::call(g_settings, hmi::work_position_request(g_settings.server_machine), pr, error, 0, 0);
                position.on_answer(got, pr);
            }
            xSemaphoreTake(g_lock, portMAX_DELAY);
            g_position = position.view();
            g_position_seq = position.readings();
            xSemaphoreGive(g_lock);
            if (parsed) {
                xSemaphoreTake(g_lock, portMAX_DELAY);
                g_fleet = view;
                g_fleet_new = true;
                g_server_ok = true;
                g_flow.on_fleet(view, g_settings.server_machine);
                const hmi::Request ended = g_flow.report_request();
                xSemaphoreGive(g_lock);
                // a job that left the machine: the server says if it was done or stopped (a stopped one can go on from the holes it did)
                if (!ended.path.empty()) {
                    hmi::Response rr;
                    const bool got = srvlink::call(g_settings, ended, rr, error);
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    if (got) g_flow.on_report(rr);
                    const bool end_unknown = g_flow.take_end_unknown();
                    // the drilling is done and the routing comes after it (or the other way round for the files chosen): its job is made and waits for the operator
                    const bool next = got && g_flow.advance();
                    const std::string next_name = g_flow.name();
                    xSemaphoreGive(g_lock);
                    if (end_unknown) set_note(hmi::text(hmi::T::JobEndUnknown, g_settings.language));
                    if (next) {
                        ServerJob again;
                        again.what = ServerJob::Do::Create;
                        again.stops = poll_stops;
                        if (queue_job(again)) set_note(std::string(hmi::text(hmi::T::Next, g_settings.language)) + ": " + next_name);
                    }
                }
                // the spindle of the machine: asked at the first reading and then every tenth
                if (!g_settings.server_machine.empty() && (polls++ % 10) == 0) {
                    hmi::Response sr;
                    hmi::SpindleView sv;
                    if (srvlink::call(g_settings, hmi::spindle_request(g_settings.server_machine), sr, error) && sr.status == 200 && hmi::parse_spindle(sr.body, sv)) {
                        xSemaphoreTake(g_lock, portMAX_DELAY);
                        g_spindle = sv;
                        g_spindle_new = true;
                        xSemaphoreGive(g_lock);
                    }
                    // the table of the machine, for the warning of a board that does not fit
                    hmi::Response mr;
                    hmi::TableSize ts;
                    if (srvlink::call(g_settings, hmi::machine_request(g_settings.server_machine), mr, error) && mr.status == 200 && hmi::parse_machine_table(mr.body, ts)) {
                        xSemaphoreTake(g_lock, portMAX_DELAY);
                        g_table = ts;
                        g_spindle_new = true;
                        xSemaphoreGive(g_lock);
                    }
                }
                // the head of a pick and place machine, READ ONLY: the health of its node and, while the server gives them, its dispenser and actuators. A server without the nodes (403, 404, 501) shows nothing
                if (g_settings.machine == hmi::MachineKind::PickAndPlace && !g_settings.server_machine.empty() && (head_round++ % 3) == 0) {
                    hmi::Response nr;
                    const bool answered = srvlink::call(g_settings, hmi::pnp_nodes_request(), nr, error, 0, 0);
                    hmi::HeadView head = hmi::head_after_reading(answered, nr.status, nr.body, g_settings.server_machine);  // not read is not the same as no head
                    if (head.ready) {
                        hmi::Response outr;
                        if (srvlink::call(g_settings, hmi::head_outputs_request(head.id), outr, error, 0, 0) && outr.status == 200) hmi::parse_head_outputs(outr.body, head.outputs);
                    }
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    g_head = head;
                    g_fleet_new = true;  // the machine page is drawn again
                    xSemaphoreGive(g_lock);
                }
                // the settings of the server: its contract is read now and then (one answer of some 250 KB, so rarely); a server that refuses it (the login is not an administrator) leaves the copy
                // of the screen, read only. A change the operator confirmed is written by setting_write_job, and the contract is read again soon after a saved one.
                // A login that is not an administrator reads the light view instead (GET /api/v1/settings/values, a few KB, any login) with the ETag of the last answer: a 304 changes nothing on
                // the page. Its values are in force, its texts are the copy of the screen; the hash of the contract of the server is compared with the copy's.
                if (g_reread.exchange(false)) g_poller.again();
                if (g_poller.due(g_settings.settings_contract, board::now_ms())) {
                    static hmi::LightCache light_cache;
                    static std::string light_role;
                    const std::string role = srvlink::role();
                    if (role != light_role) {  // another login: the answer held is not asked for by tag
                        light_cache.clear();
                        light_role = role;
                    }
                    const hmi::Fetch fetch = [](const hmi::Request& rq, hmi::Response& rs, hmi::CallError& err, hmi::Conditional& cond) { return srvlink::call(g_settings, rq, rs, err, 0, 0, cond.if_none_match, &cond.etag); };
                    hmi::ReadResult read = hmi::read_settings(fetch, role, g_settings, light_cache);
                    g_poller.done(read.loaded.live || read.loaded.light, hmi::read_interval_s(read.loaded, g_settings), board::now_ms());
                    if (read.changed) {
                        xSemaphoreTake(g_lock, portMAX_DELAY);
                        g_contract = std::move(read.loaded);
                        g_contract_role = role;
                        g_contract_new = true;
                        xSemaphoreGive(g_lock);
                    }
                }
            } else {
                xSemaphoreTake(g_lock, portMAX_DELAY);
                g_server_ok = false;
                if (g_head.known) g_fleet_new = true;
                g_head = {};  // an old state of the head is never shown as the current one
                head_round = 0;
                xSemaphoreGive(g_lock);
            }
        }
    }
}

// Shows the lines of the machine page about the work in hand (the LVGL lock is taken by the caller).
static void refresh_hud() {
    xSemaphoreTake(g_lock, portMAX_DELAY);
    std::string text;
    if (g_settings.machine == hmi::MachineKind::Cnc && g_settings.tool_bar) text = hmi::hud_text(g_flow.bar(), g_settings.language, g_flow.model(), g_flow.route(), g_flow.tool_wait(), g_flow.pause_tool());
    if (g_settings.machine == hmi::MachineKind::PickAndPlace) text = hmi::head_text(g_head, g_settings.language);
    // the card of the work in hand: the machine as the fleet reports it, and the wall clock (the system's when it is set, else the server's)
    const hmi::JobBar bar = g_flow.bar();
    const hmi::MachineRow* row = nullptr;
    for (const hmi::MachineRow& m : g_fleet.machines)
        if (m.id == g_settings.server_machine) row = &m;
    long now = static_cast<long>(std::time(nullptr));
    if (now < hmi::kClockSetAfter) now = g_fleet.server_time_s;
    const int current_tool = bar.current >= 0 ? bar.tools[static_cast<std::size_t>(bar.current)].number : 0;
    const hmi::JobCard card = hmi::make_job_card(bar, row, g_flow.route(), now, g_settings.clock_utc_offset_min, current_tool > 0 ? g_flow.rack_slot(g_flow.route(), current_tool) : 0);
    // the bar of the tool changer
    ui::RackView rack;
    rack.atc = g_flow.atc();
    rack.tools = g_flow.rack_bar();
    rack.places = g_flow.rack_places();
    rack.problems = hmi::rack_problem_text(g_flow.rack_problems(), g_settings.language);
    if (g_flow.rack_reply() == hmi::Workflow::RackReply::NotApplied) rack.not_chained = hmi::text(hmi::T::RackNotChained, g_settings.language);
    xSemaphoreGive(g_lock);
    ui::show_hud(text);
    ui::show_job_card(hmi::card_text(card, g_settings.language));
    ui::show_rack(rack, g_settings);
    refresh_jog();
}

// Shows the tools of the chosen file and the spindle of the machine (the LVGL lock is taken by the caller).
static void refresh_job() {
    xSemaphoreTake(g_lock, portMAX_DELAY);
    g_shown_question = g_flow.question();
    const hmi::ToolSwitch tools = g_flow.tool_switch();
    const hmi::SpindleView spindle = g_spindle;
    ui::FlowState flow;
    flow.stopped = g_flow.stage() == hmi::Stage::Stopped;
    flow.failed = g_flow.outcome() == hmi::Outcome::Failed;
    // the table: the server's, or the one of the settings when the server does not say it
    const hmi::TableSize table = g_table.known() ? g_table : hmi::TableSize{static_cast<double>(g_settings.table_width_mm), static_cast<double>(g_settings.table_depth_mm)};
    const hmi::JobAdvice advice = g_flow.advice(table);
    flow.can_resume = g_flow.can_resume();
    flow.route = g_flow.route();
    flow.gcode = g_flow.gcode();
    flow.done = g_flow.done();
    flow.total = g_flow.total();
    flow.skipped = g_flow.skipped();
    flow.next = g_flow.next_name();
    flow.message = g_flow.message();
    flow.resumed_from = g_flow.resumed_from();
    flow.held = g_flow.held();
    flow.resume_wait = g_flow.resume_wait();
    flow.power_wait = g_flow.power_wait();
    flow.held_clear = g_flow.held_clear();
    flow.plunge_wait = g_flow.plunge_wait();
    flow.tool_wait = g_flow.tool_wait();
    xSemaphoreGive(g_lock);
    ui::show_job(tools, spindle, advice, g_settings);
    ui::show_flow(flow, g_settings);
    refresh_hud();
}

// A file of the card is read by a task of its own, with no lock taken: a slow or failing card held the screen, its stop button, the stop input and the task of the stop for as long as the
// reading lasted. Only the taking of the text that was read needs the lock.
static void card_task(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        std::string file, text, tools, why, format;
        xSemaphoreTake(g_lock, portMAX_DELAY);
        file = g_card_file;
        format = g_flow.drill_format();
        xSemaphoreGive(g_lock);
        const bool read = board::sd_read(file, text, 512 * 1024);
        if (read && hmi::kind_of_file(file) != hmi::FileKind::Gcode) {
            // the tool table of the same name, when the card has one
            std::string base = file;
            const std::size_t dot = base.rfind('.');
            if (dot != std::string::npos) base.resize(dot);  // a name with no dot (a card that lists one) is kept whole
            board::sd_read(base + (hmi::kind_of_file(file) == hmi::FileKind::Route ? ".rtd" : ".dtd"), tools, 64 * 1024);
        }
        // the file is gone through with no lock held either: the stop and the screen do not wait for it
        const hmi::FileSummary summary = read ? hmi::Workflow::tools_of(file, text, format) : hmi::FileSummary{};
        xSemaphoreTake(g_lock, portMAX_DELAY);
        // a number format changed meanwhile: the file is read again with the new one
        const bool ok = read && (format == g_flow.drill_format() ? g_flow.choose(file, text, why, summary) : g_flow.choose(file, text, why));
        if (ok) g_flow.set_tools(tools);
        xSemaphoreGive(g_lock);
        if (ok) note(hmi::ScreenNote::File, file); else if (why.empty()) note(hmi::ScreenNote::Unreadable); else set_note(hmi::reason_note(why, g_settings.language));
        if (ok) g_card_loaded.store(true);
        g_card_busy.store(false);
    }
}

// Whether the screen works, asked by the task that confirms a new image: both loops went round since the last look and a stored network is joined.
static bool image_ready() {
    static std::uint32_t loop_seen = 0, link_seen = 0;
    const std::uint32_t loop_now = g_loop_beats.load(), link_now = g_link_beats.load();
    const bool loop_alive = loop_now != loop_seen, link_alive = link_now != link_seen;
    loop_seen = loop_now;
    link_seen = link_now;
    std::string name, address;
    const hmi::net::Status net = screen_net::status(name, address);
    const bool stored = net != hmi::net::Status::NoRadio && net != hmi::net::Status::NotSet;
    return hmi::net::image_may_be_confirmed(loop_alive, link_alive, stored, net == hmi::net::Status::Joined);
}

// The stack each task has left, as the lowest it has ever been (bytes): logged now and then, and a warning when one is short, so an overflow shows on the bench before it corrupts memory.
static void stack_report() {
    struct Entry {
        const char* name;
        TaskHandle_t handle;
    };
    const Entry tasks[] = {{"main", xTaskGetCurrentTaskHandle()}, {"say", g_say_task}, {"link", g_link_task}, {"stop", g_stop_task}, {"pause", g_pause_task}, {"card", g_card_task}};
    for (const Entry& t : tasks) {
        if (t.handle == nullptr) continue;
        const unsigned left = static_cast<unsigned>(uxTaskGetStackHighWaterMark(t.handle));
        if (left < CONFIG_HMI_STACK_WARN_BYTES) ESP_LOGW(TAG, "task %s has only %u bytes of stack left", t.name, left);
        else ESP_LOGI(TAG, "task %s: %u bytes of stack left", t.name, left);
    }
}

static void rebuild(bool mounted_portrait) {
    const hmi::Layout layout = hmi::layout_for(g_settings.orientation, mounted_portrait);
    board::lvgl_lock();
    board::set_rotation(layout.rotation);
    ui::build(g_settings, layout, post);
    ui::show_config_issue(config_issue());
    ui::show_card(board::sd_list(), g_settings);
    refresh_job();
    board::lvgl_unlock();
}

// Why this start happened, as the chip tells it: a fault, a watchdog or a drop of the supply is said on the screen.
static hmi::Restart restart_of(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_PANIC: return hmi::Restart::Fault;
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT: return hmi::Restart::Hung;
        case ESP_RST_BROWNOUT: return hmi::Restart::Power;
        default: return hmi::Restart::Ordinary;
    }
}

extern "C" void app_main() {
    {
        const esp_err_t e = nvs_flash_init();
        if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
            nvs_flash_erase();
            nvs_flash_init();
        }
    }
    esp_vfs_spiffs_conf_t fs = {"/config", "config", 4, false};
    if (esp_vfs_spiffs_register(&fs) != ESP_OK) ESP_LOGW(TAG, "no config partition: the defaults are used");
    g_cfg_missing = [] {
        FILE* f = std::fopen(CONFIG_HMI_CONFIG_PATH, "rb");
        if (f == nullptr) return true;
        std::fclose(f);
        return false;
    }();
    g_settings = hmi::parse_settings(read_file(CONFIG_HMI_CONFIG_PATH), g_problems);
    srvlink::set_pin(g_settings.server_pin);
    for (const auto& p : g_problems) ESP_LOGW(TAG, "settings line %d (%s): %s", p.line, p.key.c_str(), p.what.c_str());
    {
        // who this firmware is: shown on the screen and sent to the server in every request
        const esp_app_desc_t* app = esp_app_get_description();
        g_version = app->version;
        srvlink::set_client(hmi::client_id(app->project_name, app->version));
        ui::set_version(g_version);
    }
    const hmi::Restart restart = restart_of(esp_reset_reason());
    ui::set_restart(restart);
    if (restart != hmi::Restart::Ordinary) ESP_LOGW(TAG, "the last start was not an ordinary one (reason %d)", static_cast<int>(esp_reset_reason()));
    {
    }

    if (!board::display_start()) {
        ESP_LOGE(TAG, "the display does not start");
        imgconfirm::display_failed();
        return;
    }
    imgconfirm::start(image_ready);   // an image on probation is confirmed once the screen works
    board::set_brightness(g_settings.brightness_percent);
    if (!board::audio_start()) ESP_LOGW(TAG, "no sound: the alerts are only shown");
    if (!board::sd_mount()) ESP_LOGW(TAG, "no microSD card: files cannot be opened or saved");

    screen_net::start();   // before the tasks that ask the server: a request with no network stack stops the program

    g_requests = xQueueCreate(8, sizeof(ui::Request));
    g_to_server = xQueueCreate(4, sizeof(ServerJob));
    g_say = xQueueCreate(4, sizeof(hmi::Cue));
    xTaskCreate(say_task, "say", 8192, nullptr, 3, &g_say_task);
    g_lock = xSemaphoreCreateMutex();
    // the page of the settings of the server starts with the copy the screen carries (read only) until the link has read the live contract
    g_contract.contract = hmi::embedded_contract();
    g_contract_new = g_settings.settings_contract;
    // a job that was running when the screen went down: follow it again; the operator can leave it with the cancel button
    {
        hmi::JobMemory m;
        if (memory_load(m) && m.machine == g_settings.server_machine && g_flow.adopt(m.job_id, m.name)) {
            g_remembered = true;
            note(hmi::ScreenNote::Following, m.name);
        } else {
            memory_clear();  // what was kept is not for this machine, or it is damaged
        }
    }
    if (restart != hmi::Restart::Ordinary) set_note(hmi::restart_text(restart, g_settings.language));
    xTaskCreate(link_task, "link", 10240, nullptr, 4, &g_link_task);
    xTaskCreate(stop_task, "stop", 10240, nullptr, 6, &g_stop_task);  // above the link and the screen: a stop is not queued behind anything
    xTaskCreate(pause_task, "pause", 10240, nullptr, 5, &g_pause_task);
    xTaskCreate(card_task, "card", 8192, nullptr, 3, &g_card_task);
    rebuild(false);
    if (hmi::controls_for(g_settings.machine).quality_check) {
        // the last check of the machine, so the screen shows what the desktop program found too
        ServerJob last;
        last.what = ServerJob::Do::Last;
        queue_job(last);
    }

    g_flow.configure_rack(g_settings);
    if (g_settings.machine == hmi::MachineKind::Cnc) g_jog = new hmi::JogPanel(g_settings, hmi::make_jog_limits(static_cast<double>(g_settings.table_width_mm), static_cast<double>(g_settings.table_depth_mm), g_settings));
    board::lvgl_lock();
    refresh_job();  // the panel and the bar show their first state
    board::lvgl_unlock();
    hmi::Gate gate(g_settings);
    ui::State state;
    hmi::Stage last_stage = hmi::Stage::Nothing;
    std::string last_question;
    bool last_ended_well = false;
    int last_stages = 0;
    bool fleet_stale_shown = false;
    std::uint32_t next_stack_report = board::now_ms() + 5000;
    bool machine_busy = false;  // a job of another program runs on the machine of the screen (the fleet says it): no move by hand is sent
    for (;;) {
        ++g_loop_beats;
        // a stop of the screen or the voice latches the gate as the hardware stop does: until the operator acknowledges, no move, no jog and no start passes
        if (g_gate_stop.exchange(false)) {
            gate.software_stop();
            g_halt_release_due = false;
        }
        bool wired = false, closed = false;
        const bool readable = board::read_hardware_stop(g_settings.hw_stop_gpio, wired, closed);
        const bool pressed = wired && hmi::stop_input_pressed(readable, closed, g_settings.hw_stop_normally_open);
        // `armed` follows the job of the server; until a job runs the gate refuses every move. The order of the round is in core/loop_round.hpp, where the host tests run it
        if (hmi::gate_round(gate, {wired, pressed, machine_busy, state.armed, board::now_ms()})) request_stop();  // the stop input pressed: the job of the machine is stopped on the server too
        {
            // the top speed of the spindle the machine carries (the server says it): an order for more turns is cut to it or refused
            xSemaphoreTake(g_lock, portMAX_DELAY);
            gate.machine_spindle_max(g_spindle.known ? g_spindle.max_rpm : 0);
            xSemaphoreGive(g_lock);
        }

        g_estop_now = gate.latched() || pressed;
        take_jog_answer();  // the moves the link sent to the server: the panel takes the new position, or shows why they did not go
        // the halt of the jogs ends only after the acknowledgement of a stop, and not while a jog is on its way (it must still see the stop)
        if (g_halt_release_due && !gate.latched() && g_jog_state.load() != static_cast<int>(hmi::JogSent::Waiting)) {
            g_jog_halt.clear();
            g_halt_release_due = false;
        }
        if (g_jog != nullptr) {
            // the place of the head comes from the server: a reading taken after the last jog was answered, the same twice in a row; the panel forgets a place the server does not confirm
            hmi::PositionView reading;
            std::uint32_t reading_seq = 0, reading_after = 0;
            xSemaphoreTake(g_lock, portMAX_DELAY);
            reading = g_position;
            reading_seq = g_position_seq;
            reading_after = g_position_after;
            xSemaphoreGive(g_lock);
            const bool known_before = g_jog->known();
            const hmi::JogPos pos_before = g_jog->pos();
            const bool idle = g_jog_state.load() == static_cast<int>(hmi::JogSent::Idle) && !g_jog->held();
            g_jog_sync.offer(*g_jog, reading, reading_seq, reading_seq >= reading_after, idle);
            if (known_before != g_jog->known() || !(pos_before == g_jog->pos())) {
                board::lvgl_lock();
                refresh_jog();
                board::lvgl_unlock();
            }
        }
        if (g_jog != nullptr && g_jog->held()) {
            // the stretches of a held arrow, worked out on a copy that is kept only if they went; a stop, a job or the end of the travel ends the hold
            hmi::JogPanel trial = *g_jog;
            std::vector<hmi::JogOrder> stretches;
            const bool running = state.armed;
            const hmi::JogRefusal ended = trial.tick(0.05, hmi::JogGate{running, g_estop_now}, stretches);
            if (ended != hmi::JogRefusal::None) {
                g_jog->release();
                g_jog_note = jog_refusal_text(ended);
            } else if (!stretches.empty() && send_jog_orders(stretches)) {
                *g_jog = trial;
            } else if (!stretches.empty()) {
                g_jog->release();
            }
        }
        if (g_card_loaded.exchange(false)) {
            board::lvgl_lock();
            refresh_job();
            board::lvgl_unlock();
        }
        if (g_touch_dropped.exchange(false)) note(hmi::ScreenNote::Busy);   // a touch did not fit in the queue: the operator is told, not left to guess
        ui::Request r;
        while (xQueueReceive(g_requests, &r, 0) == pdTRUE) {
            board::lvgl_lock();
            if (g_gate_stop.exchange(false)) {
                gate.software_stop();
                g_halt_release_due = false;
            }
            // a press on the panel, the home button and a place to go to are orders like any other: they go through the gate
            if (g_jog != nullptr) {
                if (r.what == ui::What::JogPress && r.index >= 0 && r.index < 6) {
                    g_finger_down = true;
                    r.action = {hmi::Kind::Jog, hmi::jog_order_id(kJogDirs[r.index], g_jog->step_mm(), g_jog->continuous())};
                    r.what = ui::What::Action;
                } else if (r.what == ui::What::JogHome) {
                    r.action = {hmi::Kind::Jog, hmi::jog_home_id()};
                    r.what = ui::What::Action;
                } else if (r.what == ui::What::JogPlace && r.index >= 0 && r.index < hmi::JogPanel::kPlaces) {
                    if (r.save) {
                        // keeping a place moves nothing; a place the panel does not know is not kept
                        g_jog_note = g_jog->save_place(static_cast<std::size_t>(r.index)) ? std::string() : std::string(jog_refusal_text(hmi::JogRefusal::Unknown));
                        refresh_jog();
                    } else if (g_jog->has_place(static_cast<std::size_t>(r.index))) {
                        r.action = {hmi::Kind::Jog, hmi::jog_goto_id(r.index)};
                        r.what = ui::What::Action;
                    }
                }
            }
            switch (r.what) {
                case ui::What::JogPress:
                case ui::What::JogHome:
                case ui::What::JogPlace:
                    break;
                case ui::What::JogRelease:
                    g_finger_down = false;
                    if (g_jog != nullptr) g_jog->release();
                    break;
                case ui::What::JogStep:
                    if (g_jog != nullptr) g_jog->set_step(static_cast<std::size_t>(r.index));
                    refresh_jog();
                    break;
                case ui::What::JogMode:
                    if (g_jog != nullptr) g_jog->set_continuous(!g_jog->continuous());
                    refresh_jog();
                    break;
                case ui::What::JogSpeed:
                    if (g_jog != nullptr) g_jog->set_speed(r.index == 0 ? hmi::JogSpeed::Slow : (r.index == 1 ? hmi::JogSpeed::Medium : hmi::JogSpeed::Fast));
                    refresh_jog();
                    break;
                case ui::What::RackSet: {
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    g_flow.set_rack_place(r.route_tool, r.tool, r.slot);
                    xSemaphoreGive(g_lock);
                    refresh_job();
                    break;
                }
                case ui::What::AckRelease:
                    if (gate.acknowledge_release()) g_halt_release_due = true;
                    break;
                case ui::What::LoginCode:
                    srvlink::give_code(r.setting);
                    break;
                case ui::What::LoginCodeCancel:
                    srvlink::dismiss_code(board::now_ms());
                    break;
                case ui::What::Cancel:
                    g_editor.cancel();  // the question of a change of a setting, when that is the one on the screen
                    gate.cancel();
                    ui::ask(nullptr, g_settings);
                    break;
                case ui::What::Confirm: {
                    if (g_editor.busy() && g_settings.settings_block_running && (state.armed || machine_busy)) {
                        g_editor.cancel();  // a job started while the question was open
                        set_note(hmi::settings_text(hmi::ST::RoRunning, g_settings.language));
                        break;
                    }
                    if (g_editor.busy()) {
                        // the answer to the question of a change of a setting of the server: the request goes to the task of the link only when the editor gives it and it passes its last check
                        hmi::Request to_send;
                        if (hmi::take_write(g_editor, board::now_ms(), to_send)) {
                            xSemaphoreTake(g_lock, portMAX_DELAY);
                            g_write_request = to_send;
                            g_write_setting = g_editor.setting();
                            xSemaphoreGive(g_lock);
                            ServerJob job;
                            job.what = ServerJob::Do::SettingWrite;
                            if (!queue_job(job)) g_editor.cancel();
                        } else if (!g_editor.busy()) {
                            set_note(hmi::settings_text(hmi::ST::GaveUp, g_settings.language));  // the time of the question was over: nothing was sent
                        }
                        break;
                    }
                    hmi::Action go;
                    if (gate.confirm(hmi::Origin::Touch, board::now_ms(), go)) {
                        ESP_LOGI(TAG, "confirmed: %s", go.what.c_str());
                        run_action(go, r.stops);
                    }
                    ui::ask(nullptr, g_settings);
                    break;
                }
                case ui::What::Action:
                    if (g_editor.busy()) g_editor.cancel();  // an order to the machine comes first: a change of a setting that waits for its question is given up
                    ui::close_setting_editor();
                    if (r.action.kind == hmi::Kind::Stop) request_stop();  // a stop always goes, by the task of its own
                    {
                        // a start with no job ready is answered here, before the gate asks anything
                        if (r.action.kind == hmi::Kind::Start) {
                            if (g_card_busy.load()) {
                                note(hmi::ScreenNote::Busy);
                                break;
                            }
                            xSemaphoreTake(g_lock, portMAX_DELAY);
                            const bool ready = !g_flow.start_request().path.empty();
                            xSemaphoreGive(g_lock);
                            if (!ready) {
                                note(hmi::ScreenNote::NoJobReady);
                                break;
                            }
                            // on a machine with the tool changer, a tool with no place, a place the machine does not have or two tools in one place stop the start and say so
                            xSemaphoreTake(g_lock, portMAX_DELAY);
                            const std::string bad = hmi::rack_problem_text(g_flow.rack_problems(), g_settings.language);
                            xSemaphoreGive(g_lock);
                            if (!bad.empty()) {
                                set_note(bad);
                                refresh_job();
                                break;
                            }
                        }
                        // what is answered is what the screen showed when it was pressed, also when the gate asks first and the job moves on meanwhile
                        if (r.action.op == hmi::Op::ResumeJob || r.action.op == hmi::Op::ToolChanged) {
                            xSemaphoreTake(g_lock, portMAX_DELAY);
                            g_pressed_question = g_shown_question;
                            xSemaphoreGive(g_lock);
                        }
                        if (r.action.kind == hmi::Kind::Jog && g_jog != nullptr) g_jog_asked = g_jog->pick();
                        hmi::Decision d = gate.request(r.action, hmi::Origin::Touch, board::now_ms());
                        if (d.verdict == hmi::Verdict::NeedConfirm) {
                            // the confirmation shows the turns the spindle will really get; when they were cut the screen says so
                            // the start of a job also shows the plan the server made: the estimated time and what looks wrong in the work
                            std::string plan;
                            if (r.action.kind == hmi::Kind::Start) {
                                xSemaphoreTake(g_lock, portMAX_DELAY);
                                const hmi::TableSize table = g_table.known() ? g_table : hmi::TableSize{static_cast<double>(g_settings.table_width_mm), static_cast<double>(g_settings.table_depth_mm)};
                                plan = hmi::plan_text(g_flow.advice(table).plan, g_settings.language);
                                xSemaphoreGive(g_lock);
                            }
                            ui::ask(&gate.pending_action(), g_settings, gate.remaining_ms(board::now_ms()), plan);
                            if (d.clipped) set_note(std::string(hmi::text(hmi::T::SpindleCut, g_settings.language)) + ": " + std::to_string(d.asked_rpm) + " > " + std::to_string(d.rpm) + " rpm");
                        } else if (d.verdict == hmi::Verdict::Refused) {
                            ui::refused(d.why, g_settings);
                        } else {
                            // the bench setting without the question: the order goes now (a stop and a question have nothing more to do)
                            if (d.clipped) set_note(std::string(hmi::text(hmi::T::SpindleCut, g_settings.language)) + ": " + std::to_string(d.asked_rpm) + " > " + std::to_string(d.rpm) + " rpm");
                            if (r.action.kind != hmi::Kind::Stop && r.action.kind != hmi::Kind::Info) run_action(r.action, r.stops);
                        }
                    }
                    break;
                case ui::What::SettingOpen: {
                    // a touch on a row of the page: the editor opens only for a setting the screen may change now (the same rules as the page, and the ceiling of the seven)
                    const hmi::Setting* st = shown_contract.contract.find(r.setting);
                    if (gate.pending() || g_editor.busy()) {
                        note(hmi::ScreenNote::Busy);
                    } else if (st == nullptr) {
                        set_note(hmi::settings_text(hmi::ST::RoUnknown, g_settings.language));
                    } else {
                        const hmi::ReadOnlyWhy why = hmi::edit_blocked_by(*st, shown_contract, g_settings, shown_role, state.armed || machine_busy);
                        if (why != hmi::ReadOnlyWhy::None) set_note(hmi::settings_text(hmi::read_only_text(why), g_settings.language));
                        else ui::open_setting_editor(hmi::editor_spec(*st, shown_contract, g_settings.language), g_settings);
                    }
                    break;
                }
                case ui::What::SettingAsk: {
                    // the value the operator chose: checked against the contract and asked about; nothing is sent until the touch that answers the question
                    const hmi::Setting* st = shown_contract.contract.find(r.setting);
                    if (st == nullptr) {
                        set_note(hmi::settings_text(hmi::ST::RoUnknown, g_settings.language));
                        break;
                    }
                    const hmi::SValue chosen = st->type == hmi::SType::Boolean ? hmi::SValue::of_bool(r.flag) : hmi::SValue::of_int(r.number);
                    const hmi::EditStartResult began = hmi::start_edit(g_editor, shown_contract, g_settings, shown_role, state.armed || machine_busy, r.setting, chosen, board::now_ms());
                    if (began.result == hmi::EditStart::ReadOnly) set_note(hmi::settings_text(hmi::read_only_text(began.why), g_settings.language));
                    else if (began.result == hmi::EditStart::BadValue) set_note(hmi::problem_text(began.guard == hmi::WriteGuard::WrongType ? hmi::InputProblem::Whole : hmi::InputProblem::Number, *st, g_settings.language));
                    else if (began.result == hmi::EditStart::Busy) note(hmi::ScreenNote::Busy);
                    else if (began.result != hmi::EditStart::Started) set_note(hmi::settings_text(hmi::ST::RoUnknown, g_settings.language));
                    break;
                }
                case ui::What::SetSpindleOver:
                    g_settings.spindle_over = r.refuse ? hmi::SpindleOver::Refuse : hmi::SpindleOver::Clip;  // kept until the next start: hmi.cfg (spindle_over = ...) holds the lasting choice
                    break;
                case ui::What::SetDrillFormat:
                    g_settings.drill_format = hmi::kDrillFormats[static_cast<std::size_t>(r.format) % hmi::kDrillFormatCount];  // kept until the next start: hmi.cfg (drill_format = ...) holds the lasting choice
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    g_flow.set_drill_format(g_settings.drill_format);
                    xSemaphoreGive(g_lock);
                    refresh_job();  // the size of a drilling file that declares no format depends on the choice
                    break;
                case ui::What::Resume: {
                    std::string why;
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    // the server makes the new job from the request it kept (it works after a reset, with no file); an old server is answered with the file the screen keeps
                    const bool by_server = g_flow.can_resume() && g_flow.resumes_by_server();
                    const bool ok = by_server || g_flow.resume(why);
                    xSemaphoreGive(g_lock);
                    if (ok) {
                        ServerJob job;
                        job.what = by_server ? ServerJob::Do::ResumeFrom : ServerJob::Do::Create;
                        job.stops = r.stops;
                        if (queue_job(job)) {
                            note(hmi::ScreenNote::GoingOn);
                        } else if (by_server) {
                            xSemaphoreTake(g_lock, portMAX_DELAY);
                            g_flow.resume_failed();
                            xSemaphoreGive(g_lock);
                        }
                        refresh_job();
                    } else {
                        set_note(hmi::reason_note(why, g_settings.language));
                    }
                    break;
                }
                case ui::What::SetOrientation:
                    g_settings.orientation = r.orientation;  // kept until the next start: hmi.cfg holds the lasting choice
                    board::lvgl_unlock();
                    rebuild(false);
                    board::lvgl_lock();
                    break;
                case ui::What::SetLanguage:
                    g_settings.language = r.language;  // kept until the next start: hmi.cfg (language = ...) holds the lasting choice
                    board::lvgl_unlock();
                    rebuild(false);
                    board::lvgl_lock();
                    break;
                case ui::What::RefreshCard:
                    ui::show_card(board::sd_list(), g_settings);
                    break;
                case ui::What::OpenCard: {
                    if (g_card_busy.exchange(true)) {
                        note(hmi::ScreenNote::Busy);
                        break;
                    }
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    std::snprintf(g_card_file, sizeof g_card_file, "%s", r.file);
                    xSemaphoreGive(g_lock);
                    if (g_card_task != nullptr) xTaskNotifyGive(g_card_task);
                    break;
                }
                case ui::What::ToggleTool: {
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    g_flow.toggle_tool(r.tool);
                    xSemaphoreGive(g_lock);
                    refresh_job();
                    break;
                }
                case ui::What::LightSet:
                case ui::What::InspectRun:
                case ui::What::InspectPreset:
                case ui::What::InspectCalibrate: {
                    if (!hmi::controls_for(g_settings.machine).quality_check) break;
                    ServerJob job;
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    if (r.what == ui::What::LightSet) { g_arg_light = r.light; job.what = ServerJob::Do::Light; }
                    else if (r.what == ui::What::InspectRun) { g_arg_light = r.light; g_arg_hole = r.hole; g_quality_running = true; job.what = ServerJob::Do::Inspect; }
                    else if (r.what == ui::What::InspectPreset) { g_arg_preset = r.preset; job.what = ServerJob::Do::Preset; }
                    else job.what = ServerJob::Do::Calibrate;
                    xSemaphoreGive(g_lock);
                    if (!queue_job(job) && job.what == ServerJob::Do::Inspect) {
                        xSemaphoreTake(g_lock, portMAX_DELAY);
                        g_quality_running = false;  // no check is on its way
                        g_quality_new = true;
                        xSemaphoreGive(g_lock);
                    }
                    break;
                }
                case ui::What::SendJob: {
                    if (g_card_busy.load()) {  // the job would be the one of the file before
                        note(hmi::ScreenNote::Busy);
                        break;
                    }
                    xSemaphoreTake(g_lock, portMAX_DELAY);
                    // a drilling file with every tool off while a routing file waits: the routing is the job
                    const bool moved_on = g_flow.nothing_to_do() && g_flow.skip_empty();
                    const std::string moved_to = g_flow.name();
                    const bool nothing = g_flow.nothing_to_do();
                    xSemaphoreGive(g_lock);
                    if (moved_on) {
                        set_note(std::string(hmi::text(hmi::T::Next, g_settings.language)) + ": " + moved_to);
                        refresh_job();
                    }
                    if (nothing) {
                        note(hmi::ScreenNote::AllOff);
                        break;
                    }
                    ServerJob job;
                    job.what = ServerJob::Do::Create;
                    job.stops = r.stops;
                    queue_job(job);
                    break;
                }
            }
            board::lvgl_unlock();
        }

        // a change of a setting of the server: given up by a stop, the answer of the write, and the time of the question
        if (g_cancel_edit.exchange(false) && g_editor.busy()) g_editor.cancel();
        {
            hmi::SaveResult write_result;
            hmi::Setting write_setting;
            bool write_ready = false;
            xSemaphoreTake(g_lock, portMAX_DELAY);
            if (g_write_ready) {
                write_ready = true;
                write_result = g_write_result;
                write_setting = g_write_setting;
                g_write_ready = false;
            }
            xSemaphoreGive(g_lock);
            if (write_ready) {
                g_editor.on_result(write_result, board::now_ms());
                set_note(hmi::save_text(write_result, write_setting, g_settings.language, g_settings));  // saved, refused (not an administrator, writing off, a bad value) or not sent (no answer)
                if (write_result.kind == hmi::SaveKind::Saved || write_result.kind == hmi::SaveKind::Unknown) g_reread.store(true);
            }
            if (g_editor.tick(board::now_ms())) set_note(hmi::settings_text(hmi::ST::GaveUp, g_settings.language));
        }

        // what the link task found out: the fleet, the note and the stage of the job
        xSemaphoreTake(g_lock, portMAX_DELAY);
        const bool fleet_new = g_fleet_new;
        const bool spindle_new = g_spindle_new;
        g_spindle_new = false;
        // the settings of the server, drawn again when the link read the contract or the operator changed the language
        static int shown_lang = -1;
        bool contract_changed = false;
        if (g_contract_new) {
            shown_contract = g_contract;
            shown_role = g_contract_role;
            g_contract_new = false;
            contract_changed = true;
        }
        const hmi::FleetView fleet = g_fleet;
        g_fleet_new = false;
        const hmi::QualityView quality = g_quality;
        const hmi::LightView light = g_light;
        const bool quality_new = g_quality_new || g_quality_running;
        const bool quality_running = g_quality_running;
        g_quality_new = false;
        state.server_ok = g_server_ok;
        {
            // the link and the age of the data: an old value is never shown as a current one
            const std::uint32_t now = board::now_ms();
            state.link = g_link.state();
            state.stale = g_link.stale(now, g_settings.stale_after_s);
            state.age_s = g_link.age_s(now);
        }
        state.position = hmi::position_line(state.stale ? hmi::PositionView{} : g_position);  // an old position is never shown as the current one
        state.note = g_note;
        state.stop_lost = g_stop_lost;
        state.percent = g_flow.percent();
        // the machine counts as armed while the job of this screen runs or waits for the operator
        state.armed = g_flow.stage() == hmi::Stage::Running || g_flow.stage() == hmi::Stage::Waiting;
        // a job of another program on the machine (the fleet shows a job on it, or it is busy or waiting) also blocks the moves by hand
        machine_busy = hmi::machine_has_job(fleet, g_settings.server_machine);
        // over for good: finished well, or stopped or failed (kept to go on from). A job that left the machine and that the server has not been asked about is neither
        const bool over = g_flow.settled();
        const bool ended_well = g_flow.ended_well();
        const hmi::Stage stage_now = g_flow.stage();
        const std::string question_now = g_flow.question();
        const int stages_done = g_flow.stages_done();
        const bool job_complete = g_flow.job_complete();
        const std::string stage_next = g_flow.stage_next_name();
        xSemaphoreGive(g_lock);
        if (over && g_remembered) memory_clear();
        // the notices of the job, once each time the stage changes into them
        bool stage_changed = false;
        if (question_now != last_question) {  // the job asks something else without having been seen running: the buttons are drawn again
            last_question = question_now;
            stage_changed = true;
        }
        if (stage_now != last_stage) {
            if (stage_now == hmi::Stage::Waiting) say(hmi::Cue::ToolChange);
            last_stage = stage_now;
            stage_changed = true;
        }
        // the end of a program is not always the end of the job: a drilling that ends with the routing still to come is a stage of its own (its notice and its window), and the
        // sound of the end and the order to take the board out wait until the whole job is done, and only when the server said it did all its work
        std::string stage_window;
        switch (g_end.update(stages_done, job_complete)) {
            case hmi::EndNotice::StageDone:
                say(hmi::Cue::Stage);
                stage_window = hmi::stage_text(stage_next, g_settings.language);
                break;
            case hmi::EndNotice::BoardOut:
                say(hmi::Cue::Finished);
                if (g_settings.machine == hmi::MachineKind::Cnc) set_note(hmi::text(hmi::T::BoardOut, g_settings.language));
                break;
            case hmi::EndNotice::None: break;
        }
        if (ended_well != last_ended_well) {
            last_ended_well = ended_well;
            stage_changed = true;
        }
        if (stages_done != last_stages) {
            last_stages = stages_done;
            stage_changed = true;
        }
        state.stop_wired = wired;
        state.stop_pressed = pressed;
        state.stop_latched = gate.latched();
        const bool contract_redraw = g_settings.settings_contract && (contract_changed || static_cast<int>(g_settings.language) != shown_lang);
        hmi::PageView contract_page;
        if (contract_redraw) {
            contract_page = hmi::build_page(shown_contract, g_settings, g_settings.language, shown_role, state.armed || machine_busy, &hmi::screen_writable_keys());
            shown_lang = static_cast<int>(g_settings.language);
        }
        board::lvgl_lock();
        if (state.stale != g_data_old) {
            g_data_old = state.stale;
            refresh_jog();
        }
        if (!stage_window.empty()) ui::show_stage(stage_window, g_settings);
        ui::show(state, g_settings);
        if (fleet_new || state.stale != fleet_stale_shown) ui::show_fleet(fleet, g_settings, state.stale);
        fleet_stale_shown = state.stale;
        if (spindle_new || stage_changed) refresh_job();
        else if (fleet_new) refresh_hud();  // the progress and the model change with every reading; the tool chips are not rebuilt for them
        if (contract_redraw) ui::show_server_settings(contract_page, g_settings);
        if (srvlink::code_asked()) ui::show_code_pad(g_settings);  // the login waits for the code of the second step
        else ui::hide_code_pad();
        if (quality_new && hmi::controls_for(g_settings.machine).quality_check) ui::show_quality(quality, light, quality_running, g_settings);
        if (g_editor.busy() && g_editor.step() != hmi::EditStep::Sent) ui::ask_text(g_editor.question(g_settings.language), g_settings, g_editor.remaining_ms(board::now_ms()));  // the question of a change of a setting
        else if (gate.pending()) ui::ask_tick(gate.remaining_ms(board::now_ms()), g_settings);  // the countdown to the abort
        else ui::ask(nullptr, g_settings);
        board::lvgl_unlock();
        if (CONFIG_HMI_STACK_REPORT_S > 0 && static_cast<std::int32_t>(board::now_ms() - next_stack_report) >= 0) {
            stack_report();
            next_stack_report = board::now_ms() + CONFIG_HMI_STACK_REPORT_S * 1000u;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
