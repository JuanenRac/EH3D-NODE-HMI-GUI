// =============================================================================
// EH3D-NODE-HMI-GUI - main/ui.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - main/ui.cpp: the screens of the touch display, in the look of the desktop program (Forge theme: dark, amber,
// cards with a thin amber outline) and the same order: machine, job, viewer, machines and stations, settings. Lying down the machine screen
// has three columns above the bar of the position; standing up the columns stack. The stop button is always on the bar and always works.
// This has not been run on a module yet. GPL-3.0-or-later.
#include "ui.hpp"
#include "ui_net.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "esp_system.h"
#include "lvgl.h"

#include "../core/machine_position.hpp"
#include "../core/server_errors.hpp"
#include "../core/session.hpp"
#include "../core/ui_text.hpp"

// the fonts of the screen (tools/make_fonts.py): the characters of the eight languages, with the symbols of LVGL as fallback
extern "C" {
LV_FONT_DECLARE(eh3d_font_16)
LV_FONT_DECLARE(eh3d_font_24)
}

namespace ui {

#ifndef EH3D_SCREEN_TITLE
#define EH3D_SCREEN_TITLE "EH3D"  // what the bar of the pages says; a screen of one machine sets its own in main/CMakeLists.txt
#endif

namespace {

const lv_color_t kBg = LV_COLOR_MAKE(0x14, 0x11, 0x0d);
const lv_color_t kCard = LV_COLOR_MAKE(0x18, 0x14, 0x10);
const lv_color_t kAmber = LV_COLOR_MAKE(0xff, 0xb3, 0x00);
const lv_color_t kText = LV_COLOR_MAKE(0xf0, 0xe6, 0xd0);
const lv_color_t kDim = LV_COLOR_MAKE(0xa8, 0x98, 0x78);
const lv_color_t kSlate = LV_COLOR_MAKE(0x37, 0x47, 0x4f);
const lv_color_t kBad = LV_COLOR_MAKE(0xff, 0x52, 0x52);
const lv_color_t kOld = LV_COLOR_MAKE(0xe8, 0xa4, 0x20);

void (*g_post)(const Request&) = nullptr;
hmi::Layout g_layout;
constexpr int kPages = 6;  // machine, job, viewer, machines and stations, settings, quality check
int g_pages_n = 5;         // the quality check is the sixth page and only a machine with the camera of the drill head has it
lv_obj_t* g_pages[kPages] = {nullptr};
lv_obj_t* g_tabs[kPages] = {nullptr};
lv_obj_t* g_armed = nullptr;
lv_obj_t* g_banner = nullptr;
lv_obj_t* g_cfg_issue = nullptr;
lv_obj_t* g_stop_lost = nullptr;
lv_obj_t* g_dialog_count = nullptr;
std::string g_cfg_issue_text;  // kept so a rebuild of the screens shows it again
std::string g_stop_lost_text;  // the same for the red line of a stop that did not reach the controller of the machine
hmi::Restart g_restart = hmi::Restart::Ordinary;
lv_obj_t* g_about = nullptr;  // the version, how the screen started and its free memory, in Settings
std::string g_about_head;
hmi::Lang g_about_lang = hmi::Lang::En;
std::string g_version;
lv_obj_t* g_ack = nullptr;
lv_obj_t* g_note = nullptr;
lv_obj_t* g_bar = nullptr;
lv_obj_t* g_pos = nullptr;
lv_obj_t* g_dialog = nullptr;
lv_obj_t* g_dialog_text = nullptr;
lv_obj_t* g_fleet_list = nullptr;
lv_obj_t* g_sim_mark = nullptr;  // the one mark of a machine that is only a model, in the top bar
bool g_simulated = false;        // kept so a rebuild of the screens shows it again
lv_obj_t* g_card_list = nullptr;
lv_obj_t* g_srv_note = nullptr;
lv_obj_t* g_srv_list = nullptr;
// the editor of a setting of the server: a numeric pad or On and Off, opened by a touch on a row the screen may change
lv_obj_t* g_edit = nullptr;
lv_obj_t* g_edit_title = nullptr;
lv_obj_t* g_edit_hint = nullptr;
lv_obj_t* g_edit_value = nullptr;
lv_obj_t* g_edit_pad = nullptr;
lv_obj_t* g_edit_switch = nullptr;
lv_obj_t* g_edit_on = nullptr;
lv_obj_t* g_edit_off = nullptr;
lv_obj_t* g_edit_ok = nullptr;
char g_edit_key[48] = {0};
bool g_edit_is_switch = false;
bool g_edit_flag = false;
bool g_edit_current_on = false;
hmi::Lang g_edit_lang = hmi::Lang::En;
hmi::NumberPad* g_edit_numpad = nullptr;
// the pad of the code of the second step
lv_obj_t* g_code = nullptr;
lv_obj_t* g_code_title = nullptr;
lv_obj_t* g_code_value = nullptr;
lv_obj_t* g_code_ok = nullptr;
hmi::CodePad g_code_pad;
char g_row_keys[16][48];  // the keys of the rows of the page that open the editor (the seven the screen may change at most)
int g_row_count = 0;
lv_obj_t* g_job_summary = nullptr;
lv_obj_t* g_hud = nullptr;
lv_obj_t* g_tools_box = nullptr;
lv_obj_t* g_flow_label = nullptr;
lv_obj_t* g_resume_button = nullptr;
lv_obj_t* g_continue_button = nullptr;
lv_obj_t* g_toolchange_button = nullptr;
lv_obj_t* g_over_label = nullptr;
lv_obj_t* g_format_button = nullptr;
std::size_t g_format = 0;
hmi::Lang g_format_lang = hmi::Lang::En;
bool g_over_refuse = false;
lv_obj_t* g_move_buttons[24] = {nullptr};
int g_move_count = 0;
// the card of the work in hand, the panel that moves the machine by hand, the bar of the tool changer and the window between the stages
lv_obj_t* g_card_blocks[4] = {nullptr};
lv_obj_t* g_jog_box = nullptr;
lv_obj_t* g_jog_steps[8] = {nullptr};
lv_obj_t* g_jog_speeds[3] = {nullptr};
lv_obj_t* g_jog_places[4] = {nullptr};
lv_obj_t* g_jog_mode = nullptr;
lv_obj_t* g_jog_save = nullptr;
lv_obj_t* g_jog_label = nullptr;
bool g_jog_save_mode = false;
std::size_t g_jog_step_count = 0;
lv_obj_t* g_rack_box = nullptr;      // the squares of the bar, on the job page
lv_obj_t* g_rack_open = nullptr;     // the button that opens the window of the positions
lv_obj_t* g_rack_note = nullptr;     // the red line: the server did not chain the tool changes
lv_obj_t* g_rack_win = nullptr;      // the window of the positions in the bar
lv_obj_t* g_rack_problems = nullptr;
std::string g_rack_signature;        // which tools the window was built for
struct RackTag {
    bool route;
    int tool;
};
RackTag g_rack_tags[32];
lv_obj_t* g_rack_drops[32] = {nullptr};
std::size_t g_rack_drop_count = 0;
lv_obj_t* g_stage_win = nullptr;
lv_obj_t* g_stage_text = nullptr;
// the quality check
lv_obj_t* g_q_badge = nullptr;
lv_obj_t* g_q_badge_text = nullptr;
lv_obj_t* g_q_detail = nullptr;
lv_obj_t* g_q_light_label = nullptr;
lv_obj_t* g_q_hole_label = nullptr;
lv_obj_t* g_q_run = nullptr;
int g_q_light = 2;  // the index in hmi::kLightLevels of the light for the picture
int g_q_hole = 2;   // the index in hmi::kHoleWidths of the hole in the centre
hmi::Lang g_q_lang = hmi::Lang::En;

void send(const Request& r) {
    if (g_post != nullptr) g_post(r);
}

void hide_editor() {
    if (g_edit != nullptr) lv_obj_add_flag(g_edit, LV_OBJ_FLAG_HIDDEN);
}

void send_action(const hmi::Action& a) {
    Request r;
    r.what = What::Action;
    r.action = a;
    send(r);
}

void style_card(lv_obj_t* o) {
    lv_obj_set_style_bg_color(o, kCard, 0);
    lv_obj_set_style_border_color(o, kAmber, 0);
    lv_obj_set_style_border_width(o, 2, 0);
    lv_obj_set_style_radius(o, 10, 0);
    lv_obj_set_style_pad_all(o, 12, 0);
    lv_obj_set_style_text_color(o, kText, 0);
}

lv_obj_t* card(lv_obj_t* parent, const char* title) {
    lv_obj_t* c = lv_obj_create(parent);
    style_card(c);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_t* t = lv_label_create(c);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_color(t, kAmber, 0);
    return c;
}

lv_obj_t* button(lv_obj_t* parent, const char* label, lv_event_cb_t cb, void* user, lv_color_t colour, int w, int h) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, colour, 0);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, label);
    lv_obj_center(l);
    return b;
}

// A button with a symbol in place of a word: the symbols are the ones of LVGL (the same meaning in every language), drawn in the larger font.
lv_obj_t* icon_button(lv_obj_t* parent, const char* symbol, lv_event_cb_t cb, void* user, lv_color_t colour, int w, int h) {
    lv_obj_t* b = button(parent, symbol, cb, user, colour, w, h);
    lv_obj_set_style_text_font(lv_obj_get_child(b, 0), &eh3d_font_24, 0);
    return b;
}

// the colours of the buttons of a job, as in the desktop program: green to start, blue to pause, red to stop
const lv_color_t kGo = LV_COLOR_MAKE(0x28, 0xe6, 0x5a);
const lv_color_t kHold = LV_COLOR_MAKE(0x28, 0x96, 0xff);
const lv_color_t kHalt = LV_COLOR_MAKE(0xff, 0x28, 0x28);

void hide_code() {
    g_code_pad.clear();
    if (g_code != nullptr) lv_obj_add_flag(g_code, LV_OBJ_FLAG_HIDDEN);
}

void on_stop(lv_event_t*) {
    hide_editor();  // a change of a setting is never kept waiting by a stop
    send_action({hmi::Kind::Stop, "stop", 0, hmi::Op::Stop});
    if (g_code != nullptr && !lv_obj_has_flag(g_code, LV_OBJ_FLAG_HIDDEN)) {  // nor does the pad of the code stay over the screen
        hide_code();
        Request r;
        r.what = What::LoginCodeCancel;
        send(r);
    }
}
void on_ack(lv_event_t*) { Request r; r.what = What::AckRelease; send(r); }
void on_confirm(lv_event_t*) { Request r; r.what = What::Confirm; send(r); }
void on_cancel(lv_event_t*) { Request r; r.what = What::Cancel; send(r); }
void on_action(lv_event_t* e) { send_action(*static_cast<const hmi::Action*>(lv_event_get_user_data(e))); }

void show_about() {
    if (g_about != nullptr) lv_label_set_text(g_about, (g_about_head + "\n" + hmi::free_memory_text(esp_get_free_heap_size(), g_about_lang)).c_str());
}

void show_page(int idx) {
    if (idx == 4) show_about();  // Settings
    for (int i = 0; i < g_pages_n; ++i) {
        if (i == idx) lv_obj_remove_flag(g_pages[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_pages[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_border_color(g_tabs[i], i == idx ? kAmber : kDim, 0);
    }
}

void on_tab(lv_event_t* e) { show_page(static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)))); }

void on_orientation(lv_event_t* e) {
    Request r;
    r.what = What::SetOrientation;
    r.orientation = static_cast<hmi::Orientation>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    send(r);
}

void on_language(lv_event_t* e) {
    Request r;
    r.what = What::SetLanguage;
    r.language = static_cast<hmi::Lang>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    send(r);
}

void on_file(lv_event_t* e) {
    Request r;
    r.what = What::OpenCard;
    std::snprintf(r.file, sizeof r.file, "%s", static_cast<const char*>(lv_event_get_user_data(e)));
    send(r);
}

void on_light(lv_event_t* e) {
    Request r;
    r.what = What::LightSet;
    r.light = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    send(r);
}

// the light for the picture and the hole in the centre are chosen here; the check itself asks the server
void on_pick_light(lv_event_t* e) {
    g_q_light = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    char line[64];
    std::snprintf(line, sizeof line, "%s: %d %%", hmi::quality_text(hmi::Q::Light, g_q_lang), hmi::kLightLevels[g_q_light]);
    lv_label_set_text(g_q_light_label, line);
}

void on_hole(lv_event_t*) {
    g_q_hole = (g_q_hole + 1) % 5;
    char line[96];
    if (hmi::kHoleWidths[g_q_hole] > 0.0) std::snprintf(line, sizeof line, "%s: %.1f", hmi::quality_text(hmi::Q::HoleWidth, g_q_lang), hmi::kHoleWidths[g_q_hole]);
    else std::snprintf(line, sizeof line, "%s: %s", hmi::quality_text(hmi::Q::HoleWidth, g_q_lang), hmi::quality_text(hmi::Q::HoleNone, g_q_lang));
    lv_label_set_text(g_q_hole_label, line);
}

void on_inspect(lv_event_t*) {
    Request r;
    r.what = What::InspectRun;
    r.light = g_q_light;
    r.hole = g_q_hole;
    send(r);
}

void on_preset(lv_event_t* e) {
    Request r;
    r.what = What::InspectPreset;
    r.preset = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    send(r);
}

void on_calibrate(lv_event_t*) {
    Request r;
    r.what = What::InspectCalibrate;
    send(r);
}

void on_tool(lv_event_t* e) {
    Request r;
    r.what = What::ToggleTool;
    r.tool = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    send(r);
}

void on_resume(lv_event_t*) { Request r; r.what = What::Resume; send(r); }

void on_spindle_over(lv_event_t*) {
    g_over_refuse = !g_over_refuse;
    lv_label_set_text(lv_obj_get_child(g_over_label, 0), hmi::text(g_over_refuse ? hmi::T::OverRefuse : hmi::T::OverClip, g_q_lang));
    Request r;
    r.what = What::SetSpindleOver;
    r.refuse = g_over_refuse;
    send(r);
}

void on_drill_format(lv_event_t*) {
    g_format = (g_format + 1) % hmi::kDrillFormatCount;
    lv_label_set_text(lv_obj_get_child(g_format_button, 0), hmi::drill_format_label(g_format, g_format_lang).c_str());
    Request r;
    r.what = What::SetDrillFormat;
    r.format = static_cast<int>(g_format);
    send(r);
}

// ---- the editor of a setting of the server -------------------------------------------------------------------------------------------------------
// A touch on a row the screen may change opens it (the application checks again that the row may be changed); OK sends the chosen value to the application, which asks the question of the
// dialog and sends nothing before that is confirmed. The keys of the pad are the digits, C (clear) and the arrow (one back); the range is the one of the contract.
const char* const kPadMap[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n", "C", "0", LV_SYMBOL_LEFT, ""};

void code_refresh() {
    if (g_code_value == nullptr || g_code_ok == nullptr) return;
    lv_label_set_text(g_code_value, g_code_pad.text().empty() ? "-" : g_code_pad.text().c_str());
    if (g_code_pad.ready()) lv_obj_remove_state(g_code_ok, LV_STATE_DISABLED); else lv_obj_add_state(g_code_ok, LV_STATE_DISABLED);
}

void on_code_key(lv_event_t* e) {
    lv_obj_t* matrix = lv_event_get_target_obj(e);
    const std::uint32_t id = lv_buttonmatrix_get_selected_button(matrix);
    if (id == LV_BUTTONMATRIX_BUTTON_NONE) return;
    const char* t = lv_buttonmatrix_get_button_text(matrix, id);
    if (t == nullptr) return;
    if (t[0] >= '0' && t[0] <= '9' && t[1] == '\0') g_code_pad.press(t[0] - '0');
    else if (std::strcmp(t, "C") == 0) g_code_pad.clear();
    else g_code_pad.back();
    code_refresh();
}

void on_code_ok(lv_event_t*) {
    if (!g_code_pad.ready()) return;
    Request r;
    r.what = What::LoginCode;
    std::snprintf(r.setting, sizeof r.setting, "%s", g_code_pad.text().c_str());
    hide_code();
    send(r);
}

void on_code_cancel(lv_event_t*) {
    hide_code();
    Request r;
    r.what = What::LoginCodeCancel;
    send(r);
}

void edit_refresh() {
    if (g_edit == nullptr || g_edit_value == nullptr || g_edit_ok == nullptr) return;
    if (g_edit_is_switch) {
        lv_label_set_text(g_edit_value, hmi::settings_text(g_edit_flag ? hmi::ST::On : hmi::ST::Off, g_edit_lang).c_str());
        lv_obj_set_style_text_color(g_edit_value, kText, 0);
        lv_obj_set_style_border_width(g_edit_on, g_edit_flag ? 4 : 0, 0);
        lv_obj_set_style_border_color(g_edit_on, kAmber, 0);
        lv_obj_set_style_border_width(g_edit_off, g_edit_flag ? 0 : 4, 0);
        lv_obj_set_style_border_color(g_edit_off, kAmber, 0);
        if (g_edit_flag != g_edit_current_on) lv_obj_remove_state(g_edit_ok, LV_STATE_DISABLED); else lv_obj_add_state(g_edit_ok, LV_STATE_DISABLED);  // the value in force is not a change
        return;
    }
    hmi::SValue v;
    const bool valid = g_edit_numpad != nullptr && hmi::pad_value(*g_edit_numpad, v);
    const std::string text = (g_edit_numpad == nullptr || g_edit_numpad->text().empty()) ? std::string("-") : g_edit_numpad->text();
    lv_label_set_text(g_edit_value, text.c_str());
    lv_obj_set_style_text_color(g_edit_value, valid ? kText : kBad, 0);  // outside the range of the contract: red, and OK does nothing
    if (valid) lv_obj_remove_state(g_edit_ok, LV_STATE_DISABLED); else lv_obj_add_state(g_edit_ok, LV_STATE_DISABLED);
}

void on_setting_row(lv_event_t* e) {
    Request r;
    r.what = What::SettingOpen;
    std::snprintf(r.setting, sizeof r.setting, "%s", static_cast<const char*>(lv_event_get_user_data(e)));
    send(r);
}

void on_edit_pad(lv_event_t* e) {
    lv_obj_t* matrix = lv_event_get_target_obj(e);
    if (g_edit_numpad == nullptr) return;
    const std::uint32_t id = lv_buttonmatrix_get_selected_button(matrix);
    if (id == LV_BUTTONMATRIX_BUTTON_NONE) return;
    const char* t = lv_buttonmatrix_get_button_text(matrix, id);
    if (t == nullptr) return;
    if (t[0] >= '0' && t[0] <= '9' && t[1] == '\0') g_edit_numpad->press(static_cast<hmi::PadKey>(t[0] - '0'));
    else if (std::strcmp(t, "C") == 0) g_edit_numpad->press(hmi::PadKey::Clear);
    else g_edit_numpad->press(hmi::PadKey::Back);
    edit_refresh();
}

void on_edit_on(lv_event_t*) { g_edit_flag = true; edit_refresh(); }
void on_edit_off(lv_event_t*) { g_edit_flag = false; edit_refresh(); }

void on_edit_ok(lv_event_t*) {
    Request r;
    r.what = What::SettingAsk;
    std::snprintf(r.setting, sizeof r.setting, "%s", g_edit_key);
    if (g_edit_is_switch) {
        if (g_edit_flag == g_edit_current_on) return;
        r.flag = g_edit_flag;
    } else {
        hmi::SValue v;
        if (g_edit_numpad == nullptr || !hmi::pad_value(*g_edit_numpad, v)) return;
        r.number = v.n;
    }
    hide_editor();
    send(r);
}

void on_edit_cancel(lv_event_t*) { hide_editor(); }

void on_send_job(lv_event_t*) { Request r; r.what = What::SendJob; send(r); }
void on_refresh_card(lv_event_t*) { Request r; r.what = What::RefreshCard; send(r); }

// the panel that moves the machine by hand: the arrows, the steps, the mode, the speeds and the four places; the application keeps the state, the screen only reports the touches
void jog_request(What what, int index, bool save = false) {
    Request r;
    r.what = what;
    r.index = index;
    r.save = save;
    send(r);
}
int index_of(lv_event_t* e) { return static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e))); }
void on_jog_press(lv_event_t* e) { jog_request(What::JogPress, index_of(e)); }
void on_jog_release(lv_event_t*) { jog_request(What::JogRelease, 0); }
void on_jog_step(lv_event_t* e) { jog_request(What::JogStep, index_of(e)); }
void on_jog_mode(lv_event_t*) { jog_request(What::JogMode, 0); }
void on_jog_speed(lv_event_t* e) { jog_request(What::JogSpeed, index_of(e)); }
void on_jog_home(lv_event_t*) { jog_request(What::JogHome, 0); }
void on_jog_save(lv_event_t*) {
    g_jog_save_mode = !g_jog_save_mode;
    lv_obj_set_style_border_width(g_jog_save, g_jog_save_mode ? 3 : 0, 0);
    lv_obj_set_style_border_color(g_jog_save, kAmber, 0);
}
void on_jog_place(lv_event_t* e) {
    jog_request(What::JogPlace, index_of(e), g_jog_save_mode);
    if (g_jog_save_mode) {
        g_jog_save_mode = false;
        lv_obj_set_style_border_width(g_jog_save, 0, 0);
    }
}

// the window between the stages: follow the routing (back to the machine page) or stop
void on_stage_follow(lv_event_t*) {
    lv_obj_add_flag(g_stage_win, LV_OBJ_FLAG_HIDDEN);
    show_page(0);
}
void on_stage_abort(lv_event_t*) {
    lv_obj_add_flag(g_stage_win, LV_OBJ_FLAG_HIDDEN);
    send_action({hmi::Kind::Stop, "stop", 0, hmi::Op::Stop});
}

// the bar of the tool changer: the window of the positions and the choice of the place of a tool
void on_rack_open(lv_event_t*) {
    if (g_rack_win != nullptr) lv_obj_remove_flag(g_rack_win, LV_OBJ_FLAG_HIDDEN);
}
void on_rack_close(lv_event_t*) {
    if (g_rack_win != nullptr) lv_obj_add_flag(g_rack_win, LV_OBJ_FLAG_HIDDEN);
}
void on_rack_pick(lv_event_t* e) {
    const std::size_t i = static_cast<std::size_t>(index_of(e));
    if (i >= g_rack_drop_count) return;
    Request r;
    r.what = What::RackSet;
    r.route_tool = g_rack_tags[i].route;
    r.tool = g_rack_tags[i].tool;
    // the options are "-" and then the places the machine defines: the text of the choice is the place
    char chosen[8] = {0};
    lv_dropdown_get_selected_str(g_rack_drops[i], chosen, sizeof chosen);
    r.slot = std::atoi(chosen);  // "-" is 0: the place is taken away
    send(r);
}
const hmi::Action kStart{hmi::Kind::Start, "start job", 0, hmi::Op::StartJob};
const hmi::Action kPause{hmi::Kind::Pause, "pause", 0, hmi::Op::Pause};
const hmi::Action kContinue{hmi::Kind::Motion, "resume job", 0, hmi::Op::ResumeJob};
const hmi::Action kToolChanged{hmi::Kind::Motion, "tool changed", 0, hmi::Op::ToolChanged};
const hmi::Action kJog[6] = {{hmi::Kind::Motion, "jog X -"}, {hmi::Kind::Motion, "jog X +"}, {hmi::Kind::Motion, "jog Y -"},
                             {hmi::Kind::Motion, "jog Y +"}, {hmi::Kind::Motion, "jog Z -"}, {hmi::Kind::Motion, "jog Z +"}};
const hmi::Action kHome{hmi::Kind::Motion, "home"};
hmi::Action g_spindle_action{hmi::Kind::Spindle, "spindle on", 0, hmi::Op::SpindleOn};  // the turns come from the setting `spindle_rpm`; the gate cuts them to what the spindle gives

// a button of something the screen cannot send yet: it is seen, it says nothing when touched and the gate is never asked
void unavailable(lv_obj_t* b) {
    lv_obj_add_state(b, LV_STATE_DISABLED);
    lv_obj_set_style_opa(b, LV_OPA_40, 0);
}

void remember_move(lv_obj_t* b) {
    if (g_move_count < 24) g_move_buttons[g_move_count++] = b;
}

// an arrow of the panel: it asks when it is pressed and tells when it is let go (the held arrow of the continuous mode stops there)
lv_obj_t* jog_arrow(lv_obj_t* parent, const char* label, int index) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_size(b, 84, 64);
    lv_obj_set_style_bg_color(b, kSlate, 0);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_add_event_cb(b, on_jog_press, LV_EVENT_PRESSED, reinterpret_cast<void*>(static_cast<intptr_t>(index)));
    lv_obj_add_event_cb(b, on_jog_release, LV_EVENT_RELEASED, nullptr);
    lv_obj_add_event_cb(b, on_jog_release, LV_EVENT_PRESS_LOST, nullptr);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, label);
    lv_obj_set_style_text_font(l, &eh3d_font_24, 0);
    lv_obj_center(l);
    remember_move(b);
    return b;
}

lv_obj_t* spacer(lv_obj_t* parent) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, 84, 64);
    return o;
}

lv_obj_t* chip(lv_obj_t* parent, const char* label, lv_event_cb_t cb, int index, int w) {
    lv_obj_t* b = button(parent, label, cb, reinterpret_cast<void*>(static_cast<intptr_t>(index)), kSlate, w, 48);
    lv_obj_set_style_border_color(b, kAmber, 0);
    lv_obj_set_style_border_width(b, 0, 0);
    return b;
}

void mark(lv_obj_t* o, bool on) {
    if (o == nullptr) return;
    lv_obj_set_style_border_width(o, on ? 3 : 0, 0);
}

// a window that floats over the screen
lv_obj_t* window(int w, int h) {
    lv_obj_t* win = lv_obj_create(lv_screen_active());
    style_card(win);
    lv_obj_add_flag(win, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_size(win, w, h);
    lv_obj_center(win);
    lv_obj_add_flag(win, LV_OBJ_FLAG_HIDDEN);
    return win;
}

}  // namespace

void build(const hmi::Settings& s, const hmi::Layout& layout, void (*post)(const Request&)) {
    using hmi::T;
    g_post = post;
    g_layout = layout;
    g_move_count = 0;
    g_spindle_action.rpm = static_cast<int>(s.spindle_rpm);
    g_over_refuse = s.spindle_over == hmi::SpindleOver::Refuse;
    lv_obj_t* scr = lv_screen_active();
    lv_obj_clean(scr);
    lv_obj_set_style_bg_color(scr, kBg, 0);
    lv_obj_set_style_text_color(scr, kText, 0);
    lv_obj_set_style_text_font(scr, &eh3d_font_16, 0);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(scr, 8, 0);

    // the top bar: the title, the five windows as chips, and the state of the link
    lv_obj_t* top = lv_obj_create(scr);
    lv_obj_remove_style_all(top);
    lv_obj_set_size(top, LV_PCT(100), layout.top_height);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t* title = lv_label_create(top);
    lv_label_set_text(title, g_version.empty() ? EH3D_SCREEN_TITLE : (std::string(EH3D_SCREEN_TITLE " ") + g_version).c_str());
    lv_obj_set_style_text_color(title, kAmber, 0);
    const T names[5] = {T::Machine, T::Job, T::Viewer, T::Fleet, T::Settings};
    g_q_lang = s.language;
    // the panel that moves the machine by hand, the card of the work and the bar of the tool changer belong to a CNC machine; the others get the plain pad
    const bool cnc = s.machine == hmi::MachineKind::Cnc;
    const bool with_quality = hmi::controls_for(s.machine).quality_check;
    g_pages_n = with_quality ? kPages : kPages - 1;
    g_hud = nullptr;
    for (lv_obj_t*& block : g_card_blocks) block = nullptr;
    g_jog_box = nullptr;
    g_jog_label = nullptr;
    g_rack_box = nullptr;
    g_q_badge = nullptr;
    for (int i = 0; i < g_pages_n; ++i) {
        g_tabs[i] = lv_button_create(top);
        lv_obj_set_style_bg_opa(g_tabs[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(g_tabs[i], 2, 0);
        lv_obj_set_style_border_color(g_tabs[i], i == 0 ? kAmber : kDim, 0);
        lv_obj_set_style_radius(g_tabs[i], 9, 0);
        lv_obj_add_event_cb(g_tabs[i], on_tab, LV_EVENT_CLICKED, reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        lv_obj_t* l = lv_label_create(g_tabs[i]);
        lv_label_set_text(l, i < 5 ? hmi::text(names[i], s.language) : hmi::quality_text(hmi::Q::Title, s.language));
    }
    g_armed = lv_label_create(top);
    // without TLS the token and the password travel in the clear: one fixed, quiet mark beside the state of the link (an icon and the name of the protocol, the same in every language)
    if (hmi::link_in_clear(s)) {
        lv_obj_t* clear = lv_label_create(top);
        lv_label_set_text(clear, LV_SYMBOL_EYE_OPEN " HTTP");
        lv_obj_set_style_text_color(clear, kAmber, 0);
    }
    g_sim_mark = lv_label_create(top);
    lv_label_set_text(g_sim_mark, "S");
    lv_obj_set_style_bg_color(g_sim_mark, kAmber, 0);
    lv_obj_set_style_bg_opa(g_sim_mark, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(g_sim_mark, kBg, 0);
    lv_obj_set_style_radius(g_sim_mark, 6, 0);
    lv_obj_set_style_pad_hor(g_sim_mark, 6, 0);
    if (!g_simulated) lv_obj_add_flag(g_sim_mark, LV_OBJ_FLAG_HIDDEN);
    g_banner = lv_label_create(top);
    lv_obj_set_style_text_color(g_banner, kBad, 0);

    // what is wrong with hmi.cfg (the line and why), kept under the top bar until the file is fixed and the screen restarted
    g_cfg_issue = lv_label_create(scr);
    lv_obj_set_width(g_cfg_issue, LV_PCT(100));
    lv_label_set_long_mode(g_cfg_issue, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_cfg_issue, kBad, 0);
    lv_label_set_text(g_cfg_issue, g_cfg_issue_text.c_str());
    if (g_cfg_issue_text.empty()) lv_obj_add_flag(g_cfg_issue, LV_OBJ_FLAG_HIDDEN);

    // an emergency stop that the server answered but that did not reach the controller of the machine: a red line that stays (large, in the whole width) until a stop gets there
    g_stop_lost = lv_label_create(scr);
    lv_obj_set_width(g_stop_lost, LV_PCT(100));
    lv_label_set_long_mode(g_stop_lost, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_stop_lost, kBad, 0);
    lv_obj_set_style_text_font(g_stop_lost, &eh3d_font_24, 0);
    lv_label_set_text(g_stop_lost, g_stop_lost_text.c_str());
    if (g_stop_lost_text.empty()) lv_obj_add_flag(g_stop_lost, LV_OBJ_FLAG_HIDDEN);

    // the pages share the middle of the screen; lying down the machine page is three columns, standing up one column
    lv_obj_t* body = lv_obj_create(scr);
    lv_obj_remove_style_all(body);
    lv_obj_set_width(body, LV_PCT(100));
    lv_obj_set_flex_grow(body, 1);
    for (int i = 0; i < g_pages_n; ++i) {
        g_pages[i] = lv_obj_create(body);
        lv_obj_remove_style_all(g_pages[i]);
        lv_obj_set_size(g_pages[i], LV_PCT(100), LV_PCT(100));
        lv_obj_set_flex_flow(g_pages[i], layout.portrait ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW);
        if (i != 0) lv_obj_add_flag(g_pages[i], LV_OBJ_FLAG_HIDDEN);
    }
    const int col_w = layout.portrait ? LV_PCT(100) : hmi::column_width(layout, 12);

    // machine: the job card, the plan view and the jog pad
    lv_obj_t* job = card(g_pages[0], hmi::text(T::Job, s.language));
    lv_obj_set_size(job, col_w, layout.portrait ? 180 : LV_PCT(100));
    // the model of the machine, the tool at work with its holes (cuts) done, the next tool, the tools finished and the time left
    if (cnc && s.tool_bar) {
        g_hud = lv_label_create(job);
        lv_obj_set_width(g_hud, LV_PCT(100));
        lv_label_set_long_mode(g_hud, LV_LABEL_LONG_WRAP);
        lv_label_set_text(g_hud, "");
        {
            // the four blocks: the tool and its step, the times, the position and the depth, the counters
            lv_obj_t* blocks = lv_obj_create(job);
            lv_obj_remove_style_all(blocks);
            lv_obj_set_size(blocks, LV_PCT(100), LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(blocks, LV_FLEX_FLOW_ROW_WRAP);
            lv_obj_set_style_pad_gap(blocks, 8, 0);
            for (int i = 0; i < 4; ++i) {
                lv_obj_t* box = lv_obj_create(blocks);
                lv_obj_remove_style_all(box);
                lv_obj_set_size(box, LV_PCT(48), LV_SIZE_CONTENT);
                g_card_blocks[i] = lv_label_create(box);
                lv_obj_set_width(g_card_blocks[i], LV_PCT(100));
                lv_label_set_long_mode(g_card_blocks[i], LV_LABEL_LONG_WRAP);
                lv_label_set_text(g_card_blocks[i], "");
            }
        }
    } else if (s.machine == hmi::MachineKind::PickAndPlace) {
        // the head of a pick and place machine, its dispenser and actuators: read only, no button
        g_hud = lv_label_create(job);
        lv_obj_set_width(g_hud, LV_PCT(100));
        lv_label_set_long_mode(g_hud, LV_LABEL_LONG_WRAP);
        lv_label_set_text(g_hud, "");
    }
    lv_obj_t* plan = card(g_pages[0], "2D");
    lv_obj_set_size(plan, col_w, layout.portrait ? 360 : LV_PCT(100));
    lv_obj_t* jog = card(g_pages[0], hmi::text(T::Jog, s.language));
    lv_obj_set_size(jog, col_w, layout.portrait ? 380 : LV_PCT(100));
    lv_obj_set_flex_flow(jog, LV_FLEX_FLOW_ROW_WRAP);
    // the panel that moves the machine by hand: the cross of X and Y, the column of Z, the steps, the mode, the speeds and the four places
    if (cnc) {
        g_jog_box = jog;
        g_jog_step_count = 0;
        g_jog_save_mode = false;
        {
            lv_obj_t* row = lv_obj_create(jog);
            lv_obj_remove_style_all(row);
            lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
            lv_obj_set_style_pad_gap(row, 12, 0);
            lv_obj_t* cross = lv_obj_create(row);
            lv_obj_remove_style_all(cross);
            lv_obj_set_size(cross, 3 * 84 + 8, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(cross, LV_FLEX_FLOW_ROW_WRAP);
            lv_obj_set_style_pad_gap(cross, 4, 0);
            spacer(cross);
            jog_arrow(cross, "Y " LV_SYMBOL_UP, 3);
            spacer(cross);
            jog_arrow(cross, "X " LV_SYMBOL_LEFT, 0);
            remember_move(icon_button(cross, LV_SYMBOL_HOME, on_jog_home, nullptr, kSlate, 84, 64));
            jog_arrow(cross, "X " LV_SYMBOL_RIGHT, 1);
            spacer(cross);
            jog_arrow(cross, "Y " LV_SYMBOL_DOWN, 2);
            spacer(cross);
            lv_obj_t* zcol = lv_obj_create(row);
            lv_obj_remove_style_all(zcol);
            lv_obj_set_size(zcol, 84, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(zcol, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_style_pad_gap(zcol, 4, 0);
            jog_arrow(zcol, "Z " LV_SYMBOL_UP, 5);
            lv_obj_t* spin = icon_button(zcol, LV_SYMBOL_REFRESH, on_action, &g_spindle_action, kSlate, 84, 64);
            if (hmi::controls_for(s.machine).spindle_order) remember_move(spin); else unavailable(spin);
            jog_arrow(zcol, "Z " LV_SYMBOL_DOWN, 4);
            // the steps (the list is in hmi.cfg), the mode and the three speeds
            lv_obj_t* steps = lv_obj_create(jog);
            lv_obj_remove_style_all(steps);
            lv_obj_set_size(steps, LV_PCT(100), LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(steps, LV_FLEX_FLOW_ROW_WRAP);
            lv_obj_set_style_pad_gap(steps, 6, 0);
            for (std::size_t i = 0; i < s.jog_steps.size() && i < 8; ++i) {
                char label[24];
                std::snprintf(label, sizeof label, "%g", s.jog_steps[i]);
                g_jog_steps[i] = chip(steps, label, on_jog_step, static_cast<int>(i), 72);
                ++g_jog_step_count;
            }
            g_jog_mode = chip(steps, hmi::text(T::Continuous, s.language), on_jog_mode, 0, 170);
            for (int i = 0; i < 3; ++i) g_jog_speeds[i] = chip(steps, "", on_jog_speed, i, 96);
            for (int i = 0; i < 4; ++i) {
                char label[8];
                std::snprintf(label, sizeof label, "P%d", i + 1);
                g_jog_places[i] = chip(steps, label, on_jog_place, i, 72);
            }
            g_jog_save = icon_button(steps, LV_SYMBOL_SAVE, on_jog_save, nullptr, kSlate, 72, 48);
            lv_obj_set_style_border_color(g_jog_save, kAmber, 0);
            lv_obj_set_style_border_width(g_jog_save, 0, 0);
            g_jog_label = lv_label_create(jog);
            lv_obj_set_width(g_jog_label, LV_PCT(100));
            lv_label_set_long_mode(g_jog_label, LV_LABEL_LONG_WRAP);
            lv_label_set_text(g_jog_label, "");
        }
    } else {
        // the jog pad: the letter of the axis and an arrow, which mean the same in every language
        static const char* const arrows[6] = {"X " LV_SYMBOL_LEFT, "X " LV_SYMBOL_RIGHT, "Y " LV_SYMBOL_DOWN, "Y " LV_SYMBOL_UP, "Z " LV_SYMBOL_DOWN, "Z " LV_SYMBOL_UP};
        for (int i = 0; i < 6; ++i) remember_move(icon_button(jog, arrows[i], on_action, const_cast<hmi::Action*>(&kJog[i]), kSlate, 120, 80));
        remember_move(icon_button(jog, LV_SYMBOL_HOME, on_action, const_cast<hmi::Action*>(&kHome), kSlate, 120, 80));
        // only a machine with a spindle gets the button that starts it: the screen never fires a laser or starts a pick and place head
        if (hmi::controls_for(s.machine).spindle) {
            lv_obj_t* spin = icon_button(jog, LV_SYMBOL_REFRESH, on_action, &g_spindle_action, kSlate, 120, 80);
            if (hmi::controls_for(s.machine).spindle_order) remember_move(spin); else unavailable(spin);
        }
    }

    // job: the files of the microSD card, and the button that sends the chosen one to the server as a job
    lv_obj_t* files = card(g_pages[1], "microSD");
    lv_obj_set_size(files, layout.portrait ? LV_PCT(100) : LV_PCT(66), LV_PCT(100));
    g_card_list = lv_list_create(files);
    lv_obj_set_size(g_card_list, LV_PCT(100), LV_PCT(80));
    lv_obj_t* side = card(g_pages[1], hmi::text(T::Job, s.language));
    lv_obj_set_size(side, layout.portrait ? LV_PCT(100) : LV_PCT(32), LV_PCT(100));
    icon_button(side, LV_SYMBOL_SD_CARD " " LV_SYMBOL_REFRESH, on_refresh_card, nullptr, kSlate, 180, 64);
    remember_move(icon_button(side, LV_SYMBOL_UPLOAD, on_send_job, nullptr, kGo, 180, 64));
    // what the chosen file holds: the summary, and a chip for each tool that switches it off or on
    g_job_summary = lv_label_create(side);
    lv_obj_set_width(g_job_summary, LV_PCT(100));
    lv_label_set_long_mode(g_job_summary, LV_LABEL_LONG_WRAP);
    lv_label_set_text(g_job_summary, "");
    g_tools_box = lv_obj_create(side);
    lv_obj_remove_style_all(g_tools_box);
    lv_obj_set_size(g_tools_box, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(g_tools_box, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_gap(g_tools_box, 6, 0);
    // the bar of the tool changer: a square for every tool of the job with its place, and the window to say where each tool is (shown only on a machine with the changer)
    if (cnc) {
        g_rack_box = lv_obj_create(side);
        lv_obj_remove_style_all(g_rack_box);
        lv_obj_set_size(g_rack_box, LV_PCT(100), LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(g_rack_box, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_style_pad_gap(g_rack_box, 6, 0);
        g_rack_open = button(side, hmi::text(T::RackTitle, s.language), on_rack_open, nullptr, kSlate, 300, 56);
        lv_obj_add_flag(g_rack_open, LV_OBJ_FLAG_HIDDEN);
        g_rack_note = lv_label_create(side);
        lv_obj_set_width(g_rack_note, LV_PCT(100));
        lv_label_set_long_mode(g_rack_note, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_color(g_rack_note, kBad, 0);
        lv_label_set_text(g_rack_note, "");
    }
    // where the job is: what a stopped job did, the button that goes on from there, and the program that comes next
    g_flow_label = lv_label_create(side);
    lv_obj_set_width(g_flow_label, LV_PCT(100));
    lv_label_set_long_mode(g_flow_label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(g_flow_label, "");
    {
        char label[64];
        std::snprintf(label, sizeof label, "%s  %s", LV_SYMBOL_PLAY, hmi::text(T::Resume, s.language));
        g_resume_button = button(side, label, on_resume, nullptr, kGo, 220, 64);
        lv_obj_add_flag(g_resume_button, LV_OBJ_FLAG_HIDDEN);
        // a held job goes on, and a job at a tool change is answered, from the buttons that show only then
        g_continue_button = button(side, label, on_action, const_cast<hmi::Action*>(&kContinue), kGo, 220, 64);
        lv_obj_add_flag(g_continue_button, LV_OBJ_FLAG_HIDDEN);
        std::snprintf(label, sizeof label, "%s  %s", LV_SYMBOL_OK, hmi::text(T::ToolChanged, s.language));
        g_toolchange_button = button(side, label, on_action, const_cast<hmi::Action*>(&kToolChanged), kGo, 300, 64);
        lv_obj_add_flag(g_toolchange_button, LV_OBJ_FLAG_HIDDEN);
    }

    // viewer: the plan of the chosen job
    lv_obj_t* view = card(g_pages[2], hmi::text(T::Viewer, s.language));
    lv_obj_set_size(view, LV_PCT(100), LV_PCT(100));

    // machines and stations: one row per machine of the server
    lv_obj_t* fleet = card(g_pages[3], hmi::text(T::Fleet, s.language));
    lv_obj_set_size(fleet, LV_PCT(100), LV_PCT(100));
    g_fleet_list = lv_list_create(fleet);
    lv_obj_set_size(g_fleet_list, LV_PCT(100), LV_PCT(90));

    // settings: the orientation of the screen
    lv_obj_t* set = card(g_pages[4], hmi::text(T::Settings, s.language));
    lv_obj_set_size(set, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(set, LV_FLEX_FLOW_ROW_WRAP);
    const T o_names[3] = {T::OrientAuto, T::OrientLandscape, T::OrientPortrait};
    for (int i = 0; i < 3; ++i) {
        button(set, hmi::text(o_names[i], s.language), on_orientation, reinterpret_cast<void*>(static_cast<intptr_t>(i)), kSlate, 220, 80);
    }
    // the version of the firmware, so the operator can say which one runs
    g_about = nullptr;
    if (!g_version.empty()) {
        lv_obj_t* fw = lv_label_create(set);
        lv_obj_set_width(fw, LV_PCT(100));
        const std::string started = hmi::restart_text(g_restart, s.language);  // empty after an ordinary start
        g_about = fw;
        g_about_head = hmi::firmware_label(g_version, s.language) + (started.empty() ? "" : "\n") + started;
        g_about_lang = s.language;
        show_about();
        lv_obj_set_style_text_color(fw, kDim, 0);
    }

    // the network: what the Wi-Fi is doing and, in an image with a radio, the window to give its name and password
    ui_net::add(set, s.language);

    // the spindle: an order for more turns than the spindle gives is cut to its top speed (clip) or refused (refuse); kept until the next start, hmi.cfg holds the lasting choice
    if (hmi::controls_for(s.machine).spindle) {
        lv_obj_t* box = card(set, hmi::text(T::Spindle, s.language));
        lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
        g_over_label = button(box, hmi::text(g_over_refuse ? T::OverRefuse : T::OverClip, s.language), on_spindle_over, nullptr, kSlate, 220, 64);
    }

    // the number format of a drilling file that declares none: each press takes the next one, the first is no choice; kept until the next start, hmi.cfg (drill_format) holds the lasting choice
    if (hmi::controls_for(s.machine).spindle) {
        g_format = hmi::drill_format_index(s.drill_format);
        g_format_lang = s.language;
        lv_obj_t* box = card(set, hmi::drill_format_title(s.language));
        lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
        g_format_button = button(box, hmi::drill_format_label(g_format, s.language).c_str(), on_drill_format, nullptr, kSlate, 260, 64);
    }

    // the settings of the server, drawn from its contract: read only
    g_srv_note = nullptr;
    g_srv_list = nullptr;
    if (s.settings_contract) {
        lv_obj_t* srv = card(set, hmi::settings_text(hmi::ST::Title, s.language).c_str());
        lv_obj_set_size(srv, LV_PCT(100), 420);
        g_srv_note = lv_label_create(srv);
        lv_obj_set_width(g_srv_note, LV_PCT(100));
        lv_label_set_long_mode(g_srv_note, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_color(g_srv_note, kDim, 0);
        g_srv_list = lv_list_create(srv);
        lv_obj_set_size(g_srv_list, LV_PCT(100), 300);
    }

    // the language: the eight languages, each named in itself, in a list that scrolls; the one in use is outlined
    lv_obj_t* langs = card(set, hmi::text(T::Language, s.language));
    lv_obj_set_size(langs, LV_PCT(100), 300);
    lv_obj_set_flex_flow(langs, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_scroll_dir(langs, LV_DIR_VER);
    for (std::size_t i = 0; i < hmi::kLangCount; ++i) {
        lv_obj_t* b = button(langs, hmi::lang_name(static_cast<hmi::Lang>(i)), on_language, reinterpret_cast<void*>(static_cast<intptr_t>(i)), kSlate, 220, 64);
        if (static_cast<hmi::Lang>(i) == s.language) {
            lv_obj_set_style_border_color(b, kAmber, 0);
            lv_obj_set_style_border_width(b, 3, 0);
        }
    }

    // quality check: the verdict, big enough to read from across the room, what was found, and the controls of the ring of LEDs and of the check
    if (with_quality) {
        using hmi::Q;
        const hmi::Lang lang = s.language;
        lv_obj_t* verdict = card(g_pages[5], hmi::quality_text(Q::Title, lang));
        lv_obj_set_size(verdict, layout.portrait ? LV_PCT(100) : LV_PCT(55), LV_PCT(100));
        g_q_badge = lv_obj_create(verdict);
        lv_obj_set_size(g_q_badge, LV_PCT(100), 150);
        lv_obj_set_style_radius(g_q_badge, 16, 0);
        lv_obj_set_style_bg_color(g_q_badge, kSlate, 0);
        lv_obj_set_style_border_width(g_q_badge, 0, 0);
        g_q_badge_text = lv_label_create(g_q_badge);
        lv_obj_set_style_text_font(g_q_badge_text, &eh3d_font_24, 0);
        lv_obj_set_style_text_color(g_q_badge_text, lv_color_white(), 0);
        lv_label_set_text(g_q_badge_text, hmi::quality_text(Q::NotChecked, lang));
        lv_obj_center(g_q_badge_text);
        g_q_detail = lv_label_create(verdict);
        lv_label_set_long_mode(g_q_detail, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(g_q_detail, LV_PCT(100));
        lv_label_set_text(g_q_detail, "");

        lv_obj_t* controls = card(g_pages[5], hmi::quality_text(Q::Light, lang));
        lv_obj_set_size(controls, layout.portrait ? LV_PCT(100) : LV_PCT(43), LV_PCT(100));
        lv_obj_set_flex_flow(controls, LV_FLEX_FLOW_ROW_WRAP);
        // the ring: off and three levels (the node keeps its own ceiling)
        for (int i = 0; i < 4; ++i) {
            char label[24];
            if (hmi::kLightLevels[i] == 0) std::snprintf(label, sizeof label, "%s", hmi::quality_text(Q::LightOff, lang));
            else std::snprintf(label, sizeof label, "%d %%", hmi::kLightLevels[i]);
            button(controls, label, on_light, reinterpret_cast<void*>(static_cast<intptr_t>(i)), kSlate, 120, 70);
        }
        // the light the check uses for its picture
        g_q_light_label = lv_label_create(controls);
        lv_obj_set_width(g_q_light_label, LV_PCT(100));
        char line[96];
        std::snprintf(line, sizeof line, "%s: %d %%", hmi::quality_text(Q::Light, lang), hmi::kLightLevels[g_q_light]);
        lv_label_set_text(g_q_light_label, line);
        for (int i = 1; i < 4; ++i) {
            char label[24];
            std::snprintf(label, sizeof label, "%d %%", hmi::kLightLevels[i]);
            button(controls, label, on_pick_light, reinterpret_cast<void*>(static_cast<intptr_t>(i)), kSlate, 120, 56);
        }
        // the hole of the job in the centre of the picture, from the tools of the machine
        g_q_hole_label = button(controls, "", on_hole, nullptr, kSlate, LV_PCT(100), 70);
        lv_obj_t* hole_text = lv_obj_get_child(g_q_hole_label, 0);
        std::snprintf(line, sizeof line, "%s: %.1f", hmi::quality_text(Q::HoleWidth, lang), hmi::kHoleWidths[g_q_hole]);
        lv_label_set_text(hole_text, line);
        g_q_hole_label = hole_text;
        // the profile of the shop: the presets (the tolerances are edited in the desktop program or in Studio)
        static const Q presets[3] = {Q::Standard, Q::FinePitch, Q::Prototype};
        for (int i = 0; i < 3; ++i) button(controls, hmi::quality_text(presets[i], lang), on_preset, reinterpret_cast<void*>(static_cast<intptr_t>(i)), kSlate, 150, 60);
        button(controls, hmi::quality_text(Q::Calibrate, lang), on_calibrate, nullptr, kSlate, LV_PCT(100), 60);
        g_q_run = button(controls, hmi::quality_text(Q::CheckNow, lang), on_inspect, nullptr, kGo, LV_PCT(100), 90);
        lv_obj_set_style_text_font(lv_obj_get_child(g_q_run, 0), &eh3d_font_24, 0);
    }

    g_note = lv_label_create(scr);
    lv_obj_set_style_text_color(g_note, kAmber, 0);
    lv_label_set_text(g_note, "");

    // the bar of the position: position, progress, the round stop button, pause, start and stop
    g_bar = lv_obj_create(scr);
    style_card(g_bar);
    lv_obj_set_size(g_bar, LV_PCT(100), layout.bar_height);
    lv_obj_set_flex_flow(g_bar, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(g_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_pos = lv_label_create(g_bar);
    lv_label_set_text(g_pos, hmi::position_line(hmi::PositionView{}).c_str());  // dashes until the server says where a CNC machine is
    lv_obj_t* stop = icon_button(g_bar, LV_SYMBOL_WARNING, on_stop, nullptr, LV_COLOR_MAKE(0xc6, 0x28, 0x28), 130, 130);
    lv_obj_set_style_radius(stop, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(stop, 6, 0);
    lv_obj_set_style_border_color(stop, kAmber, 0);
    icon_button(g_bar, LV_SYMBOL_PAUSE, on_action, const_cast<hmi::Action*>(&kPause), kHold, 150, 80);  // a pause is never dimmed: it only holds the job
    remember_move(icon_button(g_bar, LV_SYMBOL_PLAY, on_action, const_cast<hmi::Action*>(&kStart), kGo, 150, 80));
    icon_button(g_bar, LV_SYMBOL_STOP, on_stop, nullptr, kHalt, 150, 80);
    g_ack = button(g_bar, hmi::text(T::AckRelease, s.language), on_ack, nullptr, LV_COLOR_MAKE(0xf9, 0xa8, 0x25), 260, 80);
    lv_obj_add_flag(g_ack, LV_OBJ_FLAG_HIDDEN);

    // the editor of a setting of the server: at the top, so that the bar with the stop stays free; it opens only from a row the screen may change
    g_edit = lv_obj_create(scr);
    style_card(g_edit);
    lv_obj_add_flag(g_edit, LV_OBJ_FLAG_FLOATING);
    lv_obj_remove_flag(g_edit, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(g_edit, 480, LV_SIZE_CONTENT);
    lv_obj_align(g_edit, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_flex_flow(g_edit, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_edit, 8, 0);
    g_edit_title = lv_label_create(g_edit);
    lv_obj_set_width(g_edit_title, LV_PCT(100));
    lv_label_set_long_mode(g_edit_title, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_edit_title, kAmber, 0);
    g_edit_hint = lv_label_create(g_edit);
    lv_obj_set_width(g_edit_hint, LV_PCT(100));
    lv_label_set_long_mode(g_edit_hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_edit_hint, kDim, 0);
    g_edit_value = lv_label_create(g_edit);
    lv_obj_set_style_text_font(g_edit_value, &eh3d_font_24, 0);
    g_edit_pad = lv_buttonmatrix_create(g_edit);
    lv_buttonmatrix_set_map(g_edit_pad, kPadMap);
    lv_obj_set_size(g_edit_pad, LV_PCT(100), 230);
    lv_obj_set_style_bg_opa(g_edit_pad, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g_edit_pad, 0, 0);
    lv_obj_set_style_bg_color(g_edit_pad, kSlate, LV_PART_ITEMS);
    lv_obj_set_style_text_color(g_edit_pad, kText, LV_PART_ITEMS);
    lv_obj_set_style_text_font(g_edit_pad, &eh3d_font_24, LV_PART_ITEMS);
    lv_obj_add_event_cb(g_edit_pad, on_edit_pad, LV_EVENT_VALUE_CHANGED, nullptr);
    g_edit_switch = lv_obj_create(g_edit);
    lv_obj_remove_style_all(g_edit_switch);
    lv_obj_set_size(g_edit_switch, LV_PCT(100), 90);
    lv_obj_set_flex_flow(g_edit_switch, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_edit_switch, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_edit_on = button(g_edit_switch, hmi::settings_text(hmi::ST::On, s.language).c_str(), on_edit_on, nullptr, kSlate, 200, 80);
    g_edit_off = button(g_edit_switch, hmi::settings_text(hmi::ST::Off, s.language).c_str(), on_edit_off, nullptr, kSlate, 200, 80);
    lv_obj_t* edit_row = lv_obj_create(g_edit);
    lv_obj_remove_style_all(edit_row);
    lv_obj_set_size(edit_row, LV_PCT(100), 80);
    lv_obj_set_flex_flow(edit_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(edit_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_edit_ok = icon_button(edit_row, LV_SYMBOL_OK, on_edit_ok, nullptr, kGo, 200, 70);
    icon_button(edit_row, LV_SYMBOL_CLOSE, on_edit_cancel, nullptr, LV_COLOR_MAKE(0x54, 0x6e, 0x7a), 200, 70);
    lv_obj_add_flag(g_edit, LV_OBJ_FLAG_HIDDEN);

    // the pad of the code of the second step: at the top like the editor, and before the question of the gate, which stays above it
    g_code_pad.clear();
    g_code = lv_obj_create(scr);
    style_card(g_code);
    lv_obj_add_flag(g_code, LV_OBJ_FLAG_FLOATING);
    lv_obj_remove_flag(g_code, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(g_code, 480, LV_SIZE_CONTENT);
    lv_obj_align(g_code, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_flex_flow(g_code, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_code, 8, 0);
    g_code_title = lv_label_create(g_code);
    lv_obj_set_width(g_code_title, LV_PCT(100));
    lv_label_set_long_mode(g_code_title, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(g_code_title, kAmber, 0);
    g_code_value = lv_label_create(g_code);
    lv_obj_set_style_text_font(g_code_value, &eh3d_font_24, 0);
    lv_obj_t* code_keys = lv_buttonmatrix_create(g_code);
    lv_buttonmatrix_set_map(code_keys, kPadMap);
    lv_obj_set_size(code_keys, LV_PCT(100), 230);
    lv_obj_set_style_bg_opa(code_keys, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(code_keys, 0, 0);
    lv_obj_set_style_bg_color(code_keys, kSlate, LV_PART_ITEMS);
    lv_obj_set_style_text_color(code_keys, kText, LV_PART_ITEMS);
    lv_obj_set_style_text_font(code_keys, &eh3d_font_24, LV_PART_ITEMS);
    lv_obj_add_event_cb(code_keys, on_code_key, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_t* code_row = lv_obj_create(g_code);
    lv_obj_remove_style_all(code_row);
    lv_obj_set_size(code_row, LV_PCT(100), 80);
    lv_obj_set_flex_flow(code_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(code_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_code_ok = icon_button(code_row, LV_SYMBOL_OK, on_code_ok, nullptr, kGo, 200, 70);
    icon_button(code_row, LV_SYMBOL_CLOSE, on_code_cancel, nullptr, LV_COLOR_MAKE(0x54, 0x6e, 0x7a), 200, 70);
    lv_obj_add_flag(g_code, LV_OBJ_FLAG_HIDDEN);

    // the question of the gate: a move is done only after this
    g_dialog = lv_obj_create(scr);
    style_card(g_dialog);
    lv_obj_add_flag(g_dialog, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_size(g_dialog, 560, 420);
    lv_obj_center(g_dialog);
    g_dialog_text = lv_label_create(g_dialog);
    lv_obj_align(g_dialog_text, LV_ALIGN_TOP_MID, 0, 16);
    lv_label_set_long_mode(g_dialog_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(g_dialog_text, 520);
    g_dialog_count = lv_label_create(g_dialog);
    lv_obj_align(g_dialog_count, LV_ALIGN_BOTTOM_MID, 0, -110);
    lv_obj_set_style_text_color(g_dialog_count, kOld, 0);
    lv_obj_t* yes = icon_button(g_dialog, LV_SYMBOL_OK, on_confirm, nullptr, kGo, 220, 90);
    lv_obj_align(yes, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_t* no = icon_button(g_dialog, LV_SYMBOL_CLOSE, on_cancel, nullptr, LV_COLOR_MAKE(0x54, 0x6e, 0x7a), 220, 90);
    lv_obj_align(no, LV_ALIGN_BOTTOM_RIGHT, -8, -8);
    lv_obj_add_flag(g_dialog, LV_OBJ_FLAG_HIDDEN);

    // the window between the stages: the drilling is done, the routing comes next; follow it or stop
    g_stage_win = window(600, 360);
    g_stage_text = lv_label_create(g_stage_win);
    lv_obj_align(g_stage_text, LV_ALIGN_TOP_MID, 0, 16);
    lv_label_set_long_mode(g_stage_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(g_stage_text, 560);
    lv_obj_t* follow = button(g_stage_win, hmi::text(T::FollowRouting, s.language), on_stage_follow, nullptr, kGo, 270, 90);
    lv_obj_align(follow, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_t* abort_button = button(g_stage_win, hmi::text(T::Stop, s.language), on_stage_abort, nullptr, kHalt, 270, 90);
    lv_obj_align(abort_button, LV_ALIGN_BOTTOM_RIGHT, -8, -8);

    // the window of the positions in the bar: a drop-down list of places for every tool; it is filled when it is shown
    g_rack_win = window(760, 640);
    lv_obj_set_flex_flow(g_rack_win, LV_FLEX_FLOW_COLUMN);
    g_rack_signature.clear();
    g_rack_problems = nullptr;
    g_rack_drop_count = 0;
}

void show(const State& st, const hmi::Settings& s) {
    using hmi::T;
    char line[96];
    std::snprintf(line, sizeof line, "%s   %s", hmi::text(st.armed ? T::Armed : T::NotArmed, s.language), hmi::link_label(st.link, st.stale, st.age_s, s.language).c_str());
    lv_label_set_text(g_armed, line);
    if (!st.position.empty() && st.position != lv_label_get_text(g_pos)) lv_label_set_text(g_pos, st.position.c_str());
    lv_obj_set_style_text_color(g_armed, st.link == hmi::Link::Connected ? (st.stale ? kOld : kText) : (st.link == hmi::Link::Unknown ? kDim : kBad), 0);
    lv_label_set_text(g_banner, st.stop_pressed ? hmi::text(T::StopPressed, s.language) : "");
    if (st.stop_latched && !st.stop_pressed) lv_obj_remove_flag(g_ack, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_ack, LV_OBJ_FLAG_HIDDEN);
    // while the stop is pressed or not acknowledged the buttons that move are dimmed (the gate refuses them anyway)
    const bool blocked = st.stop_latched || st.stop_pressed;
    for (int i = 0; i < g_move_count; ++i) {
        if (blocked) lv_obj_add_state(g_move_buttons[i], LV_STATE_DISABLED); else lv_obj_remove_state(g_move_buttons[i], LV_STATE_DISABLED);
    }
    if (!st.note.empty()) lv_label_set_text(g_note, st.note.c_str());
    if (st.stop_lost != g_stop_lost_text) {
        g_stop_lost_text = st.stop_lost;
        lv_label_set_text(g_stop_lost, g_stop_lost_text.c_str());
        if (g_stop_lost_text.empty()) lv_obj_add_flag(g_stop_lost, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(g_stop_lost, LV_OBJ_FLAG_HIDDEN);
    }
}

void ask(const hmi::Action* action, const hmi::Settings& s, std::uint32_t remaining_ms, const std::string& extra) {
    using hmi::T;
    if (action == nullptr) {
        if (!lv_obj_has_flag(g_dialog, LV_OBJ_FLAG_HIDDEN)) lv_obj_add_flag(g_dialog, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    // the question and the order in the language of the operator ("Stop the machine"), then the seconds left before it aborts by itself
    static char text[512];
    lv_snprintf(text, sizeof text, "%s\n%s%s%s", hmi::text(action->kind == hmi::Kind::Spindle ? T::AskSpindle : T::AskMove, s.language), hmi::order_text(*action, s.language).c_str(), extra.empty() ? "" : "\n\n",
                extra.c_str());
    lv_label_set_text(g_dialog_text, text);
    lv_label_set_text(g_dialog_count, hmi::countdown_text(remaining_ms, s.language).c_str());
    lv_obj_remove_flag(g_dialog, LV_OBJ_FLAG_HIDDEN);
}

void close_setting_editor() { hide_editor(); }

void show_code_pad(const hmi::Settings& s) {
    if (g_code == nullptr || !lv_obj_has_flag(g_code, LV_OBJ_FLAG_HIDDEN)) return;
    hide_editor();
    g_code_pad.clear();
    // the sentence of the server's own code, in the language of the operator
    lv_label_set_text(g_code_title, hmi::server_error_text("totp_required", s.language).c_str());
    code_refresh();
    lv_obj_remove_flag(g_code, LV_OBJ_FLAG_HIDDEN);
}

void hide_code_pad() { hide_code(); }

void ask_text(const std::string& question, const hmi::Settings& s, std::uint32_t remaining_ms) {
    if (g_dialog == nullptr || g_dialog_text == nullptr || g_dialog_count == nullptr) return;
    static std::string shown_text;
    static std::uint32_t shown_s = 0xFFFFFFFFu;
    const bool hidden = lv_obj_has_flag(g_dialog, LV_OBJ_FLAG_HIDDEN);
    const std::uint32_t seconds = hmi::countdown_s(remaining_ms);
    if (hidden || question != shown_text) {
        lv_label_set_text(g_dialog_text, question.c_str());
        shown_text = question;
        shown_s = 0xFFFFFFFFu;
    }
    if (hidden || seconds != shown_s) {  // the text changes once a second, not at every turn of the loop
        lv_label_set_text(g_dialog_count, hmi::countdown_text(remaining_ms, s.language).c_str());
        shown_s = seconds;
    }
    if (hidden) lv_obj_remove_flag(g_dialog, LV_OBJ_FLAG_HIDDEN);
}

void ask_tick(std::uint32_t remaining_ms, const hmi::Settings& s) {
    if (g_dialog_count == nullptr || lv_obj_has_flag(g_dialog, LV_OBJ_FLAG_HIDDEN)) return;
    static std::uint32_t shown = 0xFFFFFFFFu;
    const std::uint32_t seconds = hmi::countdown_s(remaining_ms);
    if (seconds == shown) return;  // the text changes once a second, not at every turn of the loop
    shown = seconds;
    lv_label_set_text(g_dialog_count, hmi::countdown_text(remaining_ms, s.language).c_str());
}

void set_version(const std::string& version) { g_version = version; }

void set_restart(hmi::Restart restart) { g_restart = restart; }

void show_config_issue(const std::string& text) {
    g_cfg_issue_text = text;
    if (g_cfg_issue == nullptr) return;
    lv_label_set_text(g_cfg_issue, text.c_str());
    if (text.empty()) lv_obj_add_flag(g_cfg_issue, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(g_cfg_issue, LV_OBJ_FLAG_HIDDEN);
}

void refused(hmi::Why why, const hmi::Settings& s) { lv_label_set_text(g_note, hmi::why_text(why, s.language)); }

void show_quality(const hmi::QualityView& q, const hmi::LightView& light, bool running, const hmi::Settings& s) {
    using hmi::Q;
    if (g_q_badge == nullptr || g_pages_n < kPages) return;  // this machine has no visual check
    const char* word = hmi::quality_text(Q::NotChecked, s.language);
    lv_color_t colour = kSlate;
    if (running) {
        word = hmi::quality_text(Q::Checking, s.language);
    } else if (q.verdict == hmi::QualityVerdict::Ok) {
        word = hmi::quality_text(Q::VerdictOk, s.language);
        colour = kGo;
    } else if (q.verdict == hmi::QualityVerdict::NotOk) {
        word = hmi::quality_text(Q::VerdictNotOk, s.language);
        colour = kHalt;
    } else if (q.verdict == hmi::QualityVerdict::Unknown) {
        word = hmi::quality_text(Q::VerdictUnknown, s.language);
        colour = LV_COLOR_MAKE(0xe8, 0xa4, 0x20);
    }
    lv_obj_set_style_bg_color(g_q_badge, colour, 0);
    lv_label_set_text(g_q_badge_text, word);
    lv_obj_center(g_q_badge_text);
    // what was found: the counts, the width of the channels, and a line for each finding (the first six)
    std::string detail;
    if (!running && q.verdict != hmi::QualityVerdict::None) {
        char line[96];
        if (q.holes_total > 0) {
            std::snprintf(line, sizeof line, "%d/%d %s\n", q.holes_ok, q.holes_total, hmi::quality_text(Q::HolesOk, s.language));
            detail += line;
        }
        if (q.channel_mm > 0.0) {
            std::snprintf(line, sizeof line, "%s %.2f mm\n", hmi::quality_text(Q::ChannelWidth, s.language), q.channel_mm);
            detail += line;
        }
        int shown = 0;
        for (const auto& f : q.findings) {
            if (shown++ >= 6) break;
            detail += hmi::finding_line(f, s.language) + "\n";
        }
    }
    if (light.known) {
        char line[64];
        std::snprintf(line, sizeof line, "%s: %s", hmi::quality_text(Q::Light, s.language), light.on ? (std::to_string(light.level) + " %").c_str() : hmi::quality_text(Q::LightOff, s.language));
        detail += line;
    }
    lv_label_set_text(g_q_detail, detail.c_str());
    if (running) lv_obj_add_state(g_q_run, LV_STATE_DISABLED); else lv_obj_remove_state(g_q_run, LV_STATE_DISABLED);
}

void show_fleet(const hmi::FleetView& fleet, const hmi::Settings& s, bool stale) {
    g_simulated = hmi::machine_is_simulated(fleet, s.server_machine);
    if (g_sim_mark != nullptr) {
        if (g_simulated) lv_obj_remove_flag(g_sim_mark, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(g_sim_mark, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clean(g_fleet_list);
    const std::string old = stale ? "   " + hmi::stale_mark(s.language) : "";
    for (const auto& m : fleet.machines) {
        char row[200];
        if (m.percent >= 0) std::snprintf(row, sizeof row, "%s   %s   %s %d%%%s", m.name.c_str(), m.state.c_str(), m.job_name.c_str(), m.percent, old.c_str());
        else std::snprintf(row, sizeof row, "%s   %s   (%d)%s", m.name.c_str(), m.state.c_str(), m.ready, old.c_str());
        lv_obj_t* b = lv_list_add_button(g_fleet_list, nullptr, row);
        if (stale) lv_obj_set_style_text_color(b, kOld, 0);  // an old value is never drawn like a current one
    }
    // the machines of the plugins, with what their detail says; one that is latched or in alarm is red (the words are the server's own)
    for (const auto& w : fleet.work) {
        char row[240];
        std::snprintf(row, sizeof row, "%s[%s] %s   %s   %s%s", w.attention ? LV_SYMBOL_WARNING " " : "", w.plugin.c_str(), w.name.c_str(), w.state.c_str(), w.detail.c_str(), old.c_str());
        lv_obj_t* b = lv_list_add_button(g_fleet_list, nullptr, row);
        if (w.attention) lv_obj_set_style_text_color(b, kBad, 0);
        else if (stale) lv_obj_set_style_text_color(b, kOld, 0);
    }
}

void show_server_settings(const hmi::PageView& page, const hmi::Settings&) {
    if (g_srv_list == nullptr || g_srv_note == nullptr) return;
    std::string head = page.source;
    if (!page.why.empty()) head += "\n" + page.why;
    for (const std::string& w : page.warnings) head += std::string("\n" LV_SYMBOL_WARNING " ") + w;
    lv_label_set_text(g_srv_note, head.c_str());
    lv_obj_clean(g_srv_list);
    g_row_count = 0;
    for (const auto& g : page.groups) {
        lv_list_add_text(g_srv_list, g.label.c_str());
        for (const auto& r : g.rows) {
            // a row the screen may change is marked and opens the editor; every other row is only read
            const bool opens = r.editable && g_row_count < 16;
            const std::string line = std::string(opens ? LV_SYMBOL_EDIT " " : "") + r.label + "   " + r.value;
            lv_obj_t* b = lv_list_add_button(g_srv_list, nullptr, line.c_str());
            if (r.not_default || r.overridden) lv_obj_set_style_text_color(b, kAmber, 0);  // a value that is not the default, or was changed through the security page, stands out
            if (opens) {
                std::snprintf(g_row_keys[g_row_count], sizeof g_row_keys[g_row_count], "%s", r.key.c_str());
                lv_obj_add_event_cb(b, on_setting_row, LV_EVENT_CLICKED, g_row_keys[g_row_count]);
                ++g_row_count;
            }
        }
    }
}

void open_setting_editor(const hmi::EditorSpec& spec, const hmi::Settings& s) {
    if (g_edit == nullptr || g_edit_title == nullptr) return;
    std::snprintf(g_edit_key, sizeof g_edit_key, "%s", spec.key.c_str());
    g_edit_lang = s.language;
    g_edit_is_switch = spec.is_switch;
    g_edit_flag = spec.current_on;
    g_edit_current_on = spec.current_on;
    delete g_edit_numpad;
    g_edit_numpad = nullptr;
    const std::string title = spec.label + "   " + spec.current;
    lv_label_set_text(g_edit_title, title.c_str());
    lv_label_set_text(g_edit_hint, spec.hint.c_str());
    if (spec.is_switch) {
        lv_obj_add_flag(g_edit_pad, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_edit_switch, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(lv_obj_get_child(g_edit_on, 0), hmi::settings_text(hmi::ST::On, s.language).c_str());
        lv_label_set_text(lv_obj_get_child(g_edit_off, 0), hmi::settings_text(hmi::ST::Off, s.language).c_str());
    } else {
        const hmi::FieldSpec field{"", hmi::FieldKind::Number, static_cast<double>(spec.min), static_cast<double>(spec.max), 0};
        g_edit_numpad = new hmi::NumberPad(field);
        lv_obj_remove_flag(g_edit_pad, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_edit_switch, LV_OBJ_FLAG_HIDDEN);
    }
    edit_refresh();
    lv_obj_remove_flag(g_edit, LV_OBJ_FLAG_HIDDEN);
}

void show_job(const hmi::ToolSwitch& tools, const hmi::SpindleView& spindle, const hmi::JobAdvice& advice, const hmi::Settings& s) {
    using hmi::T;
    if (g_tools_box == nullptr || g_job_summary == nullptr) return;
    lv_obj_clean(g_tools_box);
    const hmi::FileSummary& file = tools.summary();
    std::string text;
    if (!file.tools.empty()) {
        // the chips: the number, the diameter when the file says it and how many holes or cuts; a tool that is off is dim, with a cross
        for (const hmi::ToolInfo& t : file.tools) {
            char label[64];
            const bool off = tools.is_off(t.number);
            if (t.diameter_mm > 0) std::snprintf(label, sizeof label, "%s %d  %.2f mm  (%d)", off ? LV_SYMBOL_CLOSE : LV_SYMBOL_OK, t.number, t.diameter_mm, t.count);
            else std::snprintf(label, sizeof label, "%s %s %d  (%d)", off ? LV_SYMBOL_CLOSE : LV_SYMBOL_OK, hmi::text(T::Tool, s.language), t.number, t.count);
            lv_obj_t* b = button(g_tools_box, label, on_tool, reinterpret_cast<void*>(static_cast<intptr_t>(t.number)), off ? kDim : kSlate, 200, 56);
            if (off) lv_obj_set_style_text_opa(lv_obj_get_child(b, 0), LV_OPA_60, 0);
        }
        text = std::to_string(tools.remaining()) + "/" + std::to_string(file.total) + " " + hmi::text(file.route ? T::Cuts : T::Holes, s.language);
        if (tools.nothing_left()) text += std::string("  ") + LV_SYMBOL_WARNING;
    }
    if (spindle.known) {
        char line[96];
        std::snprintf(line, sizeof line, "%s%s: %s %d-%d rpm", text.empty() ? "" : "\n", hmi::text(T::Spindle, s.language), spindle.kind.c_str(), spindle.min_rpm, spindle.max_rpm);
        text += line;
    }
    // a drilling file whose size cannot be told: said, so that no warning about the table is not taken for a board that fits
    if (file.format_unknown) text += std::string(text.empty() ? "" : "\n") + LV_SYMBOL_WARNING + " " + hmi::drill_size_unknown_note(s.language);
    // the board against the table of the machine: said only when it fits neither lying nor turned; nothing is blocked (the server refuses what lies outside the table)
    if (advice.fit.kind == hmi::FitKind::TooBig) {
        char line[200];
        std::snprintf(line, sizeof line, "%s%s %s: %.0f x %.0f mm / %.0f x %.0f mm  (+%.0f / +%.0f mm)", text.empty() ? "" : "\n", LV_SYMBOL_WARNING,
                      hmi::text(T::BoardTooBig, s.language), advice.board_w, advice.board_d, advice.table_w, advice.table_d, advice.fit.over_w, advice.fit.over_d);
        text += line;
    }
    // what the job asks for beyond the spindle of the machine, as the server noted it when it made the job (the first four)
    int shown = 0;
    for (const hmi::SpindleNote& n : advice.notes) {
        if (shown++ >= 4) break;
        const char* what = "mm/min Z >";
        if (n.code == "rpm_above_max") what = "rpm >";
        else if (n.code == "rpm_below_min") what = "rpm <";
        else if (n.code == "feed_xy_above_max") what = "mm/min XY >";
        char line[200];
        std::snprintf(line, sizeof line, "%s%s %s: %s %d  %ld %s %ld", text.empty() ? "" : "\n", LV_SYMBOL_WARNING, hmi::text(T::Spindle, s.language), hmi::text(T::Tool, s.language), n.tool,
                      n.value, what, n.limit);
        text += line;
    }
    // what the server says about the plan it made: the time and what looks wrong in the work (a warning in amber would need a label of its own; the sign leads each line)
    const std::string plan = hmi::plan_text(advice.plan, s.language);
    if (!plan.empty()) text += std::string(text.empty() ? "" : "\n") + plan;
    lv_label_set_text(g_job_summary, text.c_str());
}

void show_hud(const std::string& text) {
    if (g_hud == nullptr) return;
    lv_label_set_text(g_hud, text.c_str());
}

void show_flow(const FlowState& flow, const hmi::Settings& s) {
    using hmi::T;
    if (g_flow_label == nullptr || g_resume_button == nullptr) return;
    const char* what = flow.gcode ? "" : hmi::text(flow.route ? T::Cuts : T::Holes, s.language);
    std::string text;
    char line[160];
    if (flow.stopped) {
        std::snprintf(line, sizeof line, "%s: %d/%d %s", hmi::text(flow.failed ? T::Failed : T::Stopped, s.language), flow.skipped + flow.done, flow.skipped + flow.total, what);
        text = line;
        if (!flow.message.empty()) text += "\n" + flow.message;
    } else if (flow.skipped > 0) {
        std::snprintf(line, sizeof line, "%d %s", flow.skipped, what);
        text = line;
    }
    if (!flow.resumed_from.empty() && !flow.stopped) text += std::string(text.empty() ? "" : "\n") + hmi::text(T::ResumedFrom, s.language) + ": " + flow.resumed_from;
    if (!flow.next.empty()) text += std::string(text.empty() ? "" : "\n") + hmi::text(T::Next, s.language) + ": " + flow.next;
    if (flow.held_clear) text += std::string(text.empty() ? "" : "\n") + LV_SYMBOL_WARNING + " " + hmi::text(flow.power_wait ? T::HeldPower : flow.plunge_wait ? T::HeldPlunge : T::HeldClear, s.language);
    else if (flow.resume_wait) text += std::string(text.empty() ? "" : "\n") + LV_SYMBOL_WARNING + " " + hmi::text(flow.power_wait ? T::PowerStarts : flow.plunge_wait ? T::PlungeStarts : T::ResumeStarts, s.language);
    lv_label_set_text(g_flow_label, text.c_str());
    if (flow.can_resume) lv_obj_remove_flag(g_resume_button, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_resume_button, LV_OBJ_FLAG_HIDDEN);
    if (g_continue_button != nullptr) {
        if (flow.held) lv_obj_remove_flag(g_continue_button, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_continue_button, LV_OBJ_FLAG_HIDDEN);
        if (flow.tool_wait) lv_obj_remove_flag(g_toolchange_button, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_toolchange_button, LV_OBJ_FLAG_HIDDEN);
    }
}

void show_job_card(const hmi::CardText& card) {
    for (int i = 0; i < 4; ++i)
        if (g_card_blocks[i] != nullptr) lv_label_set_text(g_card_blocks[i], card.block[i].c_str());
}

void show_jog(const JogView& v, const hmi::Settings& s) {
    if (g_jog_label == nullptr) return;
    for (std::size_t i = 0; i < g_jog_step_count; ++i) mark(g_jog_steps[i], static_cast<int>(i) == v.step);
    mark(g_jog_mode, v.continuous);
    for (int i = 0; i < 3; ++i) {
        char label[24];
        std::snprintf(label, sizeof label, "%.0f", v.feeds[i]);
        lv_label_set_text(lv_obj_get_child(g_jog_speeds[i], 0), label);
        mark(g_jog_speeds[i], i == v.speed);
    }
    for (int i = 0; i < 4; ++i) mark(g_jog_places[i], v.has_place[i]);
    // where the panel has put the head (the machine does not tell it) and why the last press did not move
    std::string text;
    char line[96];
    if (v.pos_known) {
        std::snprintf(line, sizeof line, "X %.2f  Y %.2f  Z %.2f", v.x, v.y, v.z);
        text = line;
    }
    if (!v.note.empty()) text += std::string(text.empty() ? "" : "\n") + v.note;
    lv_label_set_text(g_jog_label, text.c_str());
    (void)s;
}

void show_stage(const std::string& text, const hmi::Settings& s) {
    if (g_stage_win == nullptr) return;
    if (text.empty()) {
        lv_obj_add_flag(g_stage_win, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (!s.stage_window) return;
    lv_label_set_text(g_stage_text, text.c_str());
    lv_obj_remove_flag(g_stage_win, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_to_index(g_stage_win, -1);
}

void show_rack(const RackView& v, const hmi::Settings& s) {
    if (g_rack_box == nullptr) return;
    lv_obj_clean(g_rack_box);
    const bool visible = v.atc && !v.tools.empty();
    if (!visible) {
        lv_obj_add_flag(g_rack_open, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(g_rack_note, "");
        return;
    }
    lv_obj_remove_flag(g_rack_open, LV_OBJ_FLAG_HIDDEN);
    // the squares of the bar: the tool and its place, in the colour of its state (pending dim, in use amber, done green)
    for (const hmi::BarTool& t : v.tools) {
        char label[32];
        if (t.slot > 0) std::snprintf(label, sizeof label, "%s%d @%d", t.route ? "R" : "T", t.tool, t.slot);
        else std::snprintf(label, sizeof label, "%s%d @-", t.route ? "R" : "T", t.tool);
        lv_obj_t* sq = lv_obj_create(g_rack_box);
        style_card(sq);
        lv_obj_set_size(sq, 104, 48);
        lv_obj_set_style_pad_all(sq, 4, 0);
        lv_obj_set_style_border_color(sq, t.state == hmi::BarState::InUse ? kAmber : (t.state == hmi::BarState::Done ? kGo : kDim), 0);
        lv_obj_set_style_border_width(sq, t.state == hmi::BarState::InUse ? 4 : 2, 0);
        lv_obj_t* l = lv_label_create(sq);
        lv_label_set_text(l, label);
        lv_obj_set_style_text_color(l, t.state == hmi::BarState::Done ? kGo : (t.state == hmi::BarState::InUse ? kAmber : kText), 0);
        lv_obj_center(l);
    }
    // the red line, when the server did not chain the tool changes
    lv_label_set_text(g_rack_note, v.not_chained.c_str());
    // the window of the positions: built again when the tools change, only updated otherwise (the list that was just used is not taken down inside its own event)
    std::string signature;
    for (const hmi::BarTool& t : v.tools) signature += (t.route ? "R" : "T") + std::to_string(t.tool) + ",";
    for (int p : v.places) signature += "p" + std::to_string(p);
    if (signature != g_rack_signature) {
        g_rack_signature = signature;
        lv_obj_clean(g_rack_win);
        g_rack_drop_count = 0;
        lv_obj_t* title = lv_label_create(g_rack_win);
        lv_label_set_text(title, hmi::text(hmi::T::RackTitle, s.language));
        lv_obj_set_style_text_color(title, kAmber, 0);
        std::string options = "-";
        for (int p : v.places) options += "\n" + std::to_string(p);
        lv_obj_t* list = lv_obj_create(g_rack_win);
        lv_obj_remove_style_all(list);
        lv_obj_set_width(list, LV_PCT(100));
        lv_obj_set_flex_grow(list, 1);
        lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_scroll_dir(list, LV_DIR_VER);
        lv_obj_set_style_pad_gap(list, 6, 0);
        for (const hmi::BarTool& t : v.tools) {
            if (g_rack_drop_count >= 32) break;
            lv_obj_t* row = lv_obj_create(list);
            lv_obj_remove_style_all(row);
            lv_obj_set_size(row, LV_PCT(100), 56);
            lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
            lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_pad_gap(row, 12, 0);
            char label[96];
            if (t.diameter_mm > 0) std::snprintf(label, sizeof label, "%s %d  %.2f mm", hmi::text(hmi::T::Tool, s.language), t.tool, t.diameter_mm);
            else std::snprintf(label, sizeof label, "%s %d", hmi::text(hmi::T::Tool, s.language), t.tool);
            lv_obj_t* name = lv_label_create(row);
            lv_obj_set_width(name, 360);
            lv_label_set_text(name, (std::string(t.route ? "R " : "") + label).c_str());
            lv_obj_t* drop = lv_dropdown_create(row);
            lv_obj_set_width(drop, 140);
            lv_dropdown_set_options(drop, options.c_str());
            g_rack_tags[g_rack_drop_count] = {t.route, t.tool};
            g_rack_drops[g_rack_drop_count] = drop;
            lv_obj_add_event_cb(drop, on_rack_pick, LV_EVENT_VALUE_CHANGED, reinterpret_cast<void*>(static_cast<intptr_t>(g_rack_drop_count)));
            ++g_rack_drop_count;
        }
        g_rack_problems = lv_label_create(g_rack_win);
        lv_obj_set_width(g_rack_problems, LV_PCT(100));
        lv_label_set_long_mode(g_rack_problems, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_color(g_rack_problems, kBad, 0);
        icon_button(g_rack_win, LV_SYMBOL_OK, on_rack_close, nullptr, kGo, 220, 70);
    }
    // the place of each tool in its list (the options are "-" and then the places the machine defines), and what stops the start
    for (std::size_t i = 0; i < g_rack_drop_count && i < v.tools.size(); ++i) {
        std::uint32_t sel = 0;
        for (std::size_t k = 0; k < v.places.size(); ++k)
            if (v.places[k] == v.tools[i].slot) sel = static_cast<std::uint32_t>(k + 1);
        if (lv_dropdown_get_selected(g_rack_drops[i]) != sel) lv_dropdown_set_selected(g_rack_drops[i], sel);
    }
    if (g_rack_problems != nullptr) lv_label_set_text(g_rack_problems, v.problems.c_str());
}

void show_card(const std::vector<hmi::Entry>& files, const hmi::Settings&) {
    lv_obj_clean(g_card_list);
    static char names[64][64];
    int n = 0;
    for (const auto& e : files) {
        if (e.folder || !hmi::is_job_file(e.name) || n >= 64) continue;
        std::snprintf(names[n], sizeof names[n], "%s", e.name.c_str());
        lv_obj_t* b = lv_list_add_button(g_card_list, nullptr, (e.name + "   " + hmi::size_text(e.size)).c_str());
        lv_obj_add_event_cb(b, on_file, LV_EVENT_CLICKED, names[n]);
        ++n;
    }
}

}  // namespace ui
