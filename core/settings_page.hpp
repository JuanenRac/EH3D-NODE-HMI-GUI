// =============================================================================
// EH3D-NODE-HMI-GUI - core/settings_page.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - core/settings_page.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
// The page of the settings of the server for a touch screen next to a machine: what it shows, which settings it may change and how a change is made.
//
// The screen READS every setting of the contract (a value in force when the server gives the live contract, the name and the texts always). It CHANGES a setting only when all of these hold:
// the contract is the live one, the key is written through `PUT /auth/policy` (the keys of the security page) or `PUT /api/v1/settings/values` (seven keys of server.cfg; the screen sends only these seven, see the end of this file), the login of the screen is an
// administrator, `settings_write` is on in hmi.cfg (off by default), the key is in `settings_write_keys` of hmi.cfg (empty by default) and no job runs. A change is asked for with the words
// of the setting, a risky one asks twice, a value the server calls looser than recommended is asked about a third time, and a spoken order never starts one. The screen never shows, asks
// for or writes a secret. A contract it does not understand, a key it does not know or a route it does not trust is shown read only. The time is a number (milliseconds of a clock that
// only goes forward and may wrap), so every run of the tests is the same.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "hmi_config.hpp"
#include "keyboard.hpp"
#include "rack.hpp"
#include "server_errors.hpp"
#include "settings_contract.hpp"
#include "settings_text.hpp"
#include "settings_values.hpp"

namespace hmi {

// ---- which settings the screen may change -----------------------------------------------------------------------------------------------------

/// Why a setting is shown but cannot be changed on this screen (`None`: it can).
enum class ReadOnlyWhy { None, File, Secret, Copy, Route, Generic, Role, Disabled, NotListed, Running, ServerOff, NotAllowed };

/// The three switches of hmi.cfg that open the writing of the settings of the server, as the screen holds them.
struct WritePolicy {
    bool enabled = false;               // settings_write
    std::set<std::string> keys;         // settings_write_keys
    bool block_running = true;          // settings_block_running
};

/// A list of keys (`slice_enabled, design_run`): up to 32 names of lower-case letters, digits and underscores, once each; nothing is an empty list. False for anything else.
inline bool parse_key_list(const std::string& text, std::vector<std::string>& out) { return detail::to_key_list(text, out); }

inline WritePolicy write_policy(const Settings& s) {
    WritePolicy p;
    p.enabled = s.settings_write;
    p.block_running = s.settings_block_running;
    std::vector<std::string> keys;
    if (parse_key_list(s.settings_write_keys, keys)) p.keys.insert(keys.begin(), keys.end());
    return p;
}

/// The first reason a setting cannot be changed on this screen, in the order an operator would want to be told: a key set in the file is said to be so whatever else holds.
inline ReadOnlyWhy why_read_only(const Setting& s, bool live, const std::string& role, const WritePolicy& p, bool job_running, bool server_off = false) {
    if (s.via == "file") return ReadOnlyWhy::File;
    if (s.via == "none") return ReadOnlyWhy::Generic;
    if (s.secret) return ReadOnlyWhy::Secret;
    if (!live) return ReadOnlyWhy::Copy;
    if (!has_trusted_route(s)) return ReadOnlyWhy::Route;
    if (control_kind(s) == ControlKind::Generic) return ReadOnlyWhy::Generic;
    if (!s.role.empty() && !role_at_least(role, s.role)) return ReadOnlyWhy::Role;
    // the server says it takes no change of server.cfg from a client
    if (server_off && s.via == "api") return ReadOnlyWhy::ServerOff;
    if (!p.enabled) return ReadOnlyWhy::Disabled;
    if (p.keys.count(s.key) == 0) return ReadOnlyWhy::NotListed;
    if (p.block_running && job_running) return ReadOnlyWhy::Running;
    return ReadOnlyWhy::None;
}

inline ST read_only_text(ReadOnlyWhy w) {
    switch (w) {
        case ReadOnlyWhy::File: return ST::RoFile;
        case ReadOnlyWhy::Secret: return ST::RoSecret;
        case ReadOnlyWhy::Copy: return ST::RoCopy;
        case ReadOnlyWhy::Route: return ST::RoRoute;
        case ReadOnlyWhy::Role: return ST::RoRole;
        case ReadOnlyWhy::Disabled: return ST::RoDisabled;
        case ReadOnlyWhy::NotListed: return ST::RoNotListed;
        case ReadOnlyWhy::Running: return ST::RoRunning;
        case ReadOnlyWhy::ServerOff: return ST::RoServerOff;
        case ReadOnlyWhy::NotAllowed: return ST::RoNotAllowed;
        default: return ST::RoUnknown;
    }
}

// ---- what the page shows ------------------------------------------------------------------------------------------------------------------------

struct RowView {
    std::string key, label, value, note;
    ControlKind control = ControlKind::Generic;
    ReadOnlyWhy why = ReadOnlyWhy::Generic;
    bool editable = false;
    bool restart = false;     // a change is read when the server starts
    bool high_risk = false;   // a change asks twice
    bool not_default = false; // the value in force is not the default of the contract
    bool overridden = false;  // the light view says it was changed through the security page and differs from server.cfg
};

struct GroupView {
    std::string id, label;
    std::vector<RowView> rows;
};

struct PageView {
    bool live = false;
    std::string source;                  // one line: where the values come from
    std::string why;                     // one line: why the copy is shown (empty for a live contract)
    std::vector<GroupView> groups;
    std::vector<std::string> warnings;   // the lines the page adds under the title: new keys of the server, a place of the bar that the server does not have
    std::size_t row_count = 0;
    std::size_t editable_count = 0;
};

/// The unit of a setting in a few characters that need no translation (`12 h`, `8 MB`); a unit the screen does not know is shown as the contract writes it, and the units of a count
/// (`lines`, `places`) are left out because the label already says what is counted.
inline std::string unit_short(const std::string& unit) {
    if (unit == "seconds") return "s";
    if (unit == "hours") return "h";
    if (unit == "days") return "d";
    if (unit == "megabytes") return "MB";
    if (unit == "kilobytes") return "KB";
    if (unit == "gigabytes") return "GB";
    if (unit == "millimetres") return "mm";
    if (unit == "micrometres") return "\xC2\xB5m";
    if (unit == "lines" || unit == "places") return "";
    return unit;
}

/// The value in force as the operator reads it: On or Off for a switch, the number with its unit, the list, the text; `-` when the server did not give one; Hidden for a secret.
inline std::string display_value(const Setting& s, const Loaded& loaded, Lang l) {
    if (s.secret || loaded.secret_keys.count(s.key) != 0) return settings_text(ST::Hidden, l);       // never the value, whatever the server sent
    if (loaded.hidden.count(s.key) != 0) return settings_text(ST::NotAvailable, l);                  // the server does not give it (a path of the computer)
    const auto it = loaded.values.find(s.key);
    if (!loaded.has_values() || it == loaded.values.end() || it->second.kind == SValue::Kind::None) return "-";
    const SValue& v = it->second;
    std::string shown;
    switch (v.kind) {
        case SValue::Kind::Bool: shown = settings_text(v.b ? ST::On : ST::Off, l); break;
        case SValue::Kind::Int: {
            const std::string unit = unit_short(s.unit);
            shown = std::to_string(v.n) + (unit.empty() ? "" : " " + unit);
            break;
        }
        default: {
            shown = value_text(v);
            if (shown.empty()) return "-";
        }
    }
    return loaded.truncated.count(s.key) != 0 ? shown + "..." : shown;  // the server cut a long text or list
}

/// The lines the page adds about what the server says and what hmi.cfg says do not fit.
inline std::vector<std::string> cross_check_lines(const Loaded& loaded, const Settings& cfg, Lang l) {
    std::vector<std::string> out;
    if (!loaded.has_values()) return out;
    if (loaded.hash == HashState::Differs) out.push_back(settings_text(ST::HashDiffers, l));
    const Drift drift = contract_drift(loaded);
    if (!drift.newer_in_server.empty()) out.push_back(fill(settings_text(ST::NewKeys, l), {{"n", std::to_string(drift.newer_in_server.size())}}));
    const auto slots = loaded.values.find("rack_max_slots");
    std::vector<int> places;
    if (slots != loaded.values.end() && slots->second.kind == SValue::Kind::Int && parse_places(cfg.rack_places, places)) {
        int highest = 0;
        for (int p : places) highest = p > highest ? p : highest;
        if (highest > slots->second.n) out.push_back(fill(settings_text(ST::RackWarn, l), {{"server", std::to_string(slots->second.n)}, {"screen", std::to_string(highest)}}));
    }
    return out;
}

/// The line to show when a file of `bytes` is larger than what the server takes in one request (`max_body_mb`); empty when it fits or the server did not say.
inline std::string body_warning(std::uint64_t bytes, const Loaded& loaded, Lang l) {
    const auto it = loaded.values.find("max_body_mb");
    if (!loaded.has_values() || it == loaded.values.end() || it->second.kind != SValue::Kind::Int || it->second.n <= 0) return "";
    const std::uint64_t limit = static_cast<std::uint64_t>(it->second.n) * 1024u * 1024u;
    return bytes > limit ? fill(settings_text(ST::BodyWarn, l), {{"mb", std::to_string(it->second.n)}}) : "";
}

/// Why the copy is shown instead of the live contract, as a sentence in the language of the operator.
inline std::string why_copy_text(const std::string& why, Lang l) {
    if (why.empty()) return "";
    if (why == "unreachable") return settings_text(ST::WhyUnreachable, l);
    if (why == "toolong") return settings_text(ST::WhyTooLong, l);
    if (why == "shape" || why == "newer") return settings_text(ST::WhyShape, l);
    if (why == "forbidden" || why == "forbidden_scope" || why == "unauthorized") return settings_text(ST::WhyForbidden, l);
    const std::string known = server_error_text(why, l);
    return known.empty() ? why : known;
}

/// Whether the server says it takes no change of server.cfg from a client (`settings_write` is off in the values it gave).
inline bool server_write_off(const Loaded& loaded) {
    const auto switched = loaded.values.find("settings_write");
    return switched != loaded.values.end() && switched->second.kind == SValue::Kind::Bool && !switched->second.b;
}

/// `ceiling`: when given, the only keys the screen may ever change, whatever hmi.cfg lists (a key that is not in it is shown read only); null: no ceiling (the host tests of the rules).
inline PageView build_page(const Loaded& loaded, const Settings& cfg, Lang l, const std::string& role, bool job_running, const std::set<std::string>* ceiling = nullptr) {
    PageView v;
    v.live = loaded.live;
    v.source = settings_text(loaded.live ? ST::SourceLive : loaded.light ? ST::SourceLight : ST::SourceCopy, l);
    if (loaded.has_values() && !loaded.server_version.empty()) v.source += " (" + loaded.server_version + ")";
    v.why = why_copy_text(loaded.why, l);
    const WritePolicy policy = write_policy(cfg);
    Contract view = loaded.contract;
    if (loaded.has_values()) {
        for (const Setting& extra : unlisted_settings(loaded.contract, loaded.values)) view.settings.push_back(extra);
        // keys of the light view that the contract does not list and whose value the server keeps back: drawn read only, with no value
        for (const std::set<std::string>* kept : {&loaded.secret_keys, &loaded.hidden})
            for (const std::string& key : *kept)
                if (loaded.contract.find(key) == nullptr) view.settings.push_back(generic_setting(key, SValue()));
    }
    for (const SettingsGroup& g : group_settings(view)) {
        GroupView gv;
        gv.id = g.id;
        gv.label = contract_text(g.label, l, g.id);
        for (const Setting& s : g.settings) {
            RowView r;
            r.key = s.key;
            r.label = contract_text(s.label, l, s.key);
            r.value = display_value(s, loaded, l);
            r.control = control_kind(s);
            const bool server_off = server_write_off(loaded);
            r.why = why_read_only(s, loaded.live, role, policy, job_running, server_off);
            if (r.why == ReadOnlyWhy::None && ceiling != nullptr && ceiling->count(s.key) == 0) r.why = ReadOnlyWhy::NotAllowed;
            r.editable = r.why == ReadOnlyWhy::None;
            r.restart = s.apply == Apply::Restart;
            r.high_risk = is_high_risk(s);
            const auto val = loaded.values.find(s.key);
            r.not_default = loaded.has_values() && !s.secret && loaded.truncated.count(s.key) == 0 && s.has_default && val != loaded.values.end() && val->second.kind != SValue::Kind::None && val->second != s.def;
            r.overridden = loaded.has_values() && loaded.overridden.count(s.key) != 0;
            if (!r.editable) r.note = settings_text(read_only_text(r.why), l);
            else if (r.restart) r.note = settings_text(ST::RestartTag, l);
            const auto waiting = loaded.pending.find(s.key);
            if (waiting != loaded.pending.end() && !s.secret) r.note = fill(settings_text(ST::PendingRestart, l), {{"value", value_text(waiting->second)}});
            gv.rows.push_back(std::move(r));
            ++v.row_count;
            if (gv.rows.back().editable) ++v.editable_count;
        }
        v.groups.push_back(std::move(gv));
    }
    v.warnings = cross_check_lines(loaded, cfg, l);
    return v;
}

/// The words for a problem with what was typed, in the language of the operator.
inline std::string problem_text(InputProblem p, const Setting& s, Lang l) {
    switch (p) {
        case InputProblem::Number: return fill(settings_text(ST::BadNumber, l), {{"min", std::to_string(s.min)}, {"max", std::to_string(s.max)}});
        case InputProblem::Whole: return settings_text(ST::BadWhole, l);
        case InputProblem::Text: return fill(settings_text(ST::BadText, l), {{"max", std::to_string(s.max_length)}});
        case InputProblem::Choice: return settings_text(ST::BadChoice, l);
        default: return "";
    }
}

/// The line the page shows after a change was sent.
inline std::string save_text(const SaveResult& r, const Setting& s, Lang l, const Settings& cfg) {
    const std::string label = contract_text(s.label, l, s.key);
    switch (r.kind) {
        case SaveKind::Saved: return fill(settings_text(r.restart_required ? ST::SavedRestart : ST::Saved, l), {{"label", label}});
        case SaveKind::NeedsWeakConfirm: return settings_text(ST::AskWeak, l);
        case SaveKind::Refused: {
            // an answer of 401 or 403 that carries no code of the server (a proxy, an older server) still says what it means
            const std::string code = r.code == "http_403" ? "forbidden" : r.code == "http_401" ? "unauthorized" : r.code;
            const std::string known = server_error_text(code, l);
            return fill(settings_text(ST::Refused, l), {{"why", known.empty() ? (r.detail.empty() ? r.code : r.code + ": " + r.detail) : known}});
        }
        case SaveKind::Unknown: return fill(settings_text(ST::Unsure, l), {{"why", r.error == CallError::None ? r.code : call_error_text(r.error, cfg, l)}});
        default: return fill(settings_text(ST::NotSent, l), {{"why", call_error_text(r.error, cfg, l)}});
    }
}

// ---- a change, step by step ---------------------------------------------------------------------------------------------------------------------

/// Where a change stands: nothing under way, the first question, the second question of a risky setting, the question about a value the server calls looser than recommended, or sent.
enum class EditStep { Idle, Ask, AskRisk, AskWeak, Sent };

/// Why a change could not be started.
enum class BeginResult { Started, ReadOnly, ByVoice, Busy };

/// One change at a time. The screen asks the operator (the question is `question()`), counts `confirm_timeout_ms` for each answer and gives up by itself when it runs out; nothing is
/// sent without the touch that answers the last question. The caller sends the request that `confirm` gives and tells the result with `on_result`.
class SettingsEditor {
public:
    EditStep step() const { return step_; }
    bool busy() const { return step_ != EditStep::Idle; }
    const std::string& key() const { return key_; }
    const SValue& value() const { return value_; }

    /// Starts a change of `s` to `value`. Refused when the setting is read only on this screen, when the order came by voice (a spoken order never changes a setting) and when
    /// another change is under way.
    BeginResult begin(const Setting& s, const SValue& value, ReadOnlyWhy why, bool by_voice, std::uint32_t now_ms, std::uint32_t timeout_ms) {
        if (busy()) return BeginResult::Busy;
        if (by_voice) return BeginResult::ByVoice;
        if (why != ReadOnlyWhy::None) return BeginResult::ReadOnly;
        setting_ = s;
        key_ = s.key;
        value_ = value;
        step_ = EditStep::Ask;
        timeout_ms_ = timeout_ms;
        deadline_ms_ = now_ms + timeout_ms;
        return BeginResult::Started;
    }

    /// The question the page shows now, in the language of the operator.
    std::string question(Lang l) const {
        const std::string label = contract_text(setting_.label, l, setting_.key);
        switch (step_) {
            case EditStep::Ask: return fill(settings_text(ST::AskChange, l), {{"label", label}, {"value", shown_value(l)}});
            case EditStep::AskRisk: {
                const std::string warning = contract_text(setting_.warning, l);
                return (warning.empty() ? "" : warning + " ") + settings_text(ST::AskAgain, l);
            }
            case EditStep::AskWeak: return settings_text(ST::AskWeak, l);
            default: return "";
        }
    }

    /// The milliseconds left to answer the question; 0 when none is waiting.
    std::uint32_t remaining_ms(std::uint32_t now_ms) const {
        if (step_ != EditStep::Ask && step_ != EditStep::AskRisk && step_ != EditStep::AskWeak) return 0;
        const std::int32_t left = static_cast<std::int32_t>(deadline_ms_ - now_ms);
        return left > 0 ? static_cast<std::uint32_t>(left) : 0;
    }

    /// Gives up a question nobody answered in time. True when it did.
    bool tick(std::uint32_t now_ms) {
        if (step_ != EditStep::Idle && step_ != EditStep::Sent && static_cast<std::int32_t>(now_ms - deadline_ms_) >= 0) { reset(); return true; }
        return false;
    }

    /// The operator touched Confirm. A risky setting asks a second time first; the answer of the last question gives the request to send (and true). A touch that comes when the
    /// time of the question is over gives it up and sends nothing, also when `tick` has not run yet.
    bool confirm(std::uint32_t now_ms, Request& out) {
        if (tick(now_ms)) return false;
        if (step_ == EditStep::Ask && is_high_risk(setting_)) {
            step_ = EditStep::AskRisk;
            deadline_ms_ = now_ms + timeout_ms_;
            return false;
        }
        if (step_ == EditStep::Ask || step_ == EditStep::AskRisk || step_ == EditStep::AskWeak) {
            out = write_request(setting_, value_, step_ == EditStep::AskWeak);
            step_ = EditStep::Sent;
            return true;
        }
        return false;
    }

    /// The operator touched Cancel (or the stop, or left the page).
    void cancel() { reset(); }

    /// The answer of the write. A `NeedsWeakConfirm` asks once more (the same change is then sent with `confirm_weak`); every other result ends the change.
    void on_result(const SaveResult& r, std::uint32_t now_ms) {
        if (step_ != EditStep::Sent) return;
        if (r.kind == SaveKind::NeedsWeakConfirm && !weak_asked_) {
            weak_asked_ = true;
            step_ = EditStep::AskWeak;
            deadline_ms_ = now_ms + timeout_ms_;
            return;
        }
        reset();
    }

    const Setting& setting() const { return setting_; }

private:
    std::string shown_value(Lang l) const {
        if (value_.kind == SValue::Kind::Bool) return settings_text(value_.b ? ST::On : ST::Off, l);
        const std::string t = value_text(value_);
        return t.empty() ? "-" : t;
    }
    void reset() {
        step_ = EditStep::Idle;
        key_.clear();
        value_ = SValue();
        weak_asked_ = false;
    }

    EditStep step_ = EditStep::Idle;
    Setting setting_;
    std::string key_;
    SValue value_;
    std::uint32_t timeout_ms_ = 8000;
    std::uint32_t deadline_ms_ = 0;
    bool weak_asked_ = false;
};

// ---- when the contract is read -------------------------------------------------------------------------------------------------------------------

/// When the link reads the contract: a first time soon after the server answers, then every `settings_poll_s`; after a failure it tries again after the poll time but never later than
/// five minutes, so a contract that appears (the login became an administrator, the server was updated) is picked up without a restart. Times are milliseconds of a clock that only goes forward.
class ContractPoller {
public:
    bool due(bool enabled, std::uint32_t now_ms) const { return enabled && (!started_ || static_cast<std::int32_t>(now_ms - next_ms_) >= 0); }
    void done(bool ok, std::uint32_t poll_s, std::uint32_t now_ms) {
        started_ = true;
        const std::uint32_t wait_s = ok ? poll_s : (poll_s < 300 ? poll_s : 300);
        next_ms_ = now_ms + wait_s * 1000u;
    }
    /// Read again at the next round (the login changed, or the operator asked).
    void again() { started_ = false; }

private:
    bool started_ = false;
    std::uint32_t next_ms_ = 0;
};

// ---- changing a setting from the touch screen -----------------------------------------------------------------------------------------------
// What the touch screen does to change a setting of the server: which settings it may ever send, the checks that run before anything is asked and again before anything is sent, the
// numeric pad that types the new value and the lines the editor shows. The screen sends ONLY the seven settings that the server writes in server.cfg through
// `PUT /api/v1/settings/values` (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s` and `tasks_enabled`), never a key of the security page, never a
// secret and never a key of a contract it does not know, whatever hmi.cfg lists. A value outside the range of the contract is refused here, before the server is asked. The question, the time
// to answer it and the request that goes out are the ones of `SettingsEditor` (settings_page.hpp). The time is a number (milliseconds of a clock that only goes forward and may wrap), so every
// run of the tests is the same. The sockets and the drawing are the firmware's (main/); everything here is tested on a computer.

/// The only keys the screen may change, as the server lists them with `write.via = "api"` in docs/settings-contract.json of EH3D-SERVER. A key that is not here is never sent.
inline const std::set<std::string>& screen_writable_keys() {
    static const std::set<std::string> keys = {"keep_jobs", "keep_tasks", "work_keep", "notifications_keep", "events_ping_s", "printer_poll_s", "tasks_enabled"};
    return keys;
}

/// Why a value cannot be asked about or sent (`Ok`: it can).
enum class WriteGuard { Ok, KeyNotAllowed, NotTrustedRoute, WrongType, OutOfRange };

/// The checks on a setting and the value chosen for it, before anything is asked: the key is one of the seven, the contract writes it through `PUT /api/v1/settings/values`, the value has the
/// type of the setting and, for a number, lies inside the range of the contract (a number with no range in the contract is never sent).
inline WriteGuard guard_value(const Setting& s, const SValue& v) {
    if (screen_writable_keys().count(s.key) == 0) return WriteGuard::KeyNotAllowed;
    if (s.secret || s.via != "api" || !has_trusted_route(s)) return WriteGuard::NotTrustedRoute;
    if (s.type == SType::Boolean) return v.kind == SValue::Kind::Bool ? WriteGuard::Ok : WriteGuard::WrongType;
    if (s.type == SType::Integer) {
        if (v.kind != SValue::Kind::Int) return WriteGuard::WrongType;
        if (!s.has_min || !s.has_max) return WriteGuard::OutOfRange;
        return v.n < s.min || v.n > s.max ? WriteGuard::OutOfRange : WriteGuard::Ok;
    }
    return WriteGuard::WrongType;
}

/// The last check, on the request itself, before it goes to the server: a PUT to the route of server.cfg whose body is exactly `{"key": <one of the seven>, "value": <a number or a boolean>}`.
/// Anything else (another route, another method, another key, a text, a list, more fields such as `confirm_weak`) is not sent.
inline bool guard_request(const Request& r) {
    if (r.method != "PUT" || r.path != kSettingsPath || r.body.empty() || r.body.size() > 256) return false;
    Json j;
    if (!parse_json(r.body, j) || j.type != Json::Type::Object || j.o.size() != 2) return false;
    const Json* key = j.get("key");
    const Json* value = j.get("value");
    if (key == nullptr || key->type != Json::Type::String || value == nullptr) return false;
    if (screen_writable_keys().count(key->s) == 0) return false;
    return value->type == Json::Type::Bool || value->type == Json::Type::Number;
}

/// Why the screen does not change a setting now, in the order the page says it (`None`: it may): the rules of the page (the contract is the live one, the login is an administrator, the
/// switches of hmi.cfg, no job running, the server takes changes from a client) and then the ceiling of the seven keys.
inline ReadOnlyWhy edit_blocked_by(const Setting& s, const Loaded& loaded, const Settings& cfg, const std::string& role, bool job_running) {
    const ReadOnlyWhy why = why_read_only(s, loaded.live, role, write_policy(cfg), job_running, server_write_off(loaded));
    if (why == ReadOnlyWhy::None && screen_writable_keys().count(s.key) == 0) return ReadOnlyWhy::NotAllowed;
    return why;
}

/// What came of the touch on a row that asks to change it.
enum class EditStart { Started, UnknownKey, ReadOnly, BadValue, Busy, ByVoice };

struct EditStartResult {
    EditStart result = EditStart::UnknownKey;
    ReadOnlyWhy why = ReadOnlyWhy::None;    // ReadOnly: the reason, as the page says it
    WriteGuard guard = WriteGuard::Ok;      // BadValue: what is wrong with the value
};

/// Starts the change of `key` to `value`: the setting is looked for in the contract, the same rules as the page (the contract is the live one, the login is an administrator, the switches of
/// hmi.cfg, no job running, the server takes changes) and the ceiling of the seven keys must all allow it, and then the value is checked against the contract. Only then the editor asks the question.
inline EditStartResult start_edit(SettingsEditor& editor, const Loaded& loaded, const Settings& cfg, const std::string& role, bool job_running, const std::string& key, const SValue& value,
                                  std::uint32_t now_ms, bool by_voice = false) {
    EditStartResult out;
    const Setting* s = loaded.contract.find(key);
    if (s == nullptr) return out;
    out.why = edit_blocked_by(*s, loaded, cfg, role, job_running);
    if (out.why != ReadOnlyWhy::None) {
        out.result = EditStart::ReadOnly;
        return out;
    }
    out.guard = guard_value(*s, value);
    if (out.guard != WriteGuard::Ok) {
        out.result = EditStart::BadValue;
        return out;
    }
    switch (editor.begin(*s, value, out.why, by_voice, now_ms, cfg.confirm_timeout_ms)) {
        case BeginResult::Started: out.result = EditStart::Started; break;
        case BeginResult::Busy: out.result = EditStart::Busy; break;
        case BeginResult::ByVoice: out.result = EditStart::ByVoice; break;
        default: out.result = EditStart::ReadOnly; break;
    }
    return out;
}

/// The operator touched Confirm: true with the request to send, only when the editor gave one and it passes the last check; a request that does not pass is dropped and the change ends.
inline bool take_write(SettingsEditor& editor, std::uint32_t now_ms, Request& out) {
    Request r;
    if (!editor.confirm(now_ms, r)) return false;
    if (!guard_request(r)) {
        editor.cancel();
        return false;
    }
    out = r;
    return true;
}

/// What a write came to: the answer read as `interpret_save` does, with the screen's own rules on top. The request is checked once more (a request that is not one of the seven is not
/// sent: `reached` is then false and nothing went out); a question about a weak value from the server is a refusal, because the screen never sends `confirm_weak`.
inline SaveResult finish_write(const Setting& s, const Request& sent, bool reached, CallError error, const Response& r) {
    if (!guard_request(sent)) {
        SaveResult out;
        out.kind = SaveKind::Refused;
        out.code = "setting_not_writable";
        return out;
    }
    SaveResult out = interpret_save(s, reached, error, r);
    if (out.kind == SaveKind::NeedsWeakConfirm) out.kind = SaveKind::Refused;
    return out;
}

/// The numeric pad for a number setting: whole numbers inside the range of the contract.
inline FieldSpec number_field(const Setting& s) {
    return FieldSpec{"", FieldKind::Number, static_cast<double>(s.min), static_cast<double>(s.max), 0};
}

/// The value the pad holds, when it is a whole number inside the range of the setting.
inline bool pad_value(const NumberPad& pad, SValue& out) {
    double v = 0;
    if (!pad.valid(&v)) return false;
    out = SValue::of_int(static_cast<long long>(v));
    return true;
}

/// What the editor of the screen shows for a setting that can be changed: its words, the value in force and, for a number, the range.
struct EditorSpec {
    std::string key, label, current, hint;
    bool is_switch = false;
    bool current_on = false;   // a switch: the value in force
    long long min = 0, max = 0;
};

inline EditorSpec editor_spec(const Setting& s, const Loaded& loaded, Lang l) {
    EditorSpec e;
    e.key = s.key;
    e.label = contract_text(s.label, l, s.key);
    e.current = display_value(s, loaded, l);
    e.is_switch = s.type == SType::Boolean;
    const auto it = loaded.values.find(s.key);
    if (it != loaded.values.end() && it->second.kind == SValue::Kind::Bool) e.current_on = it->second.b;
    e.min = s.min;
    e.max = s.max;
    if (!e.is_switch) e.hint = fill(settings_text(ST::BadNumber, l), {{"min", std::to_string(s.min)}, {"max", std::to_string(s.max)}});
    return e;
}

}  // namespace hmi
