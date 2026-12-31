// =============================================================================
// EH3D-NODE-HMI-GUI - core/jog_send.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-HMI-GUI - core/jog_send.hpp: the moves of the panel that moves the machine by hand, as requests to EH3D-SERVER (`POST /work/machines/{id}/jog`, one axis, a signed distance
// and a feed). Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
//
// The panel (core/jog_panel.hpp) works out the moves; this file turns them into the requests the server takes. The server moves one axis per request, inside `jog_max_mm` of its own, so a
// move that is longer than the screen's own `jog_max_mm` goes in stretches, and a move of several axes goes as several requests: the head goes UP first, then across, and DOWN last, so
// that the head never goes down before it has crossed. Whatever cannot be sent safely (a number that is not one, a feed above the top one, a machine name that could change the path) is
// refused as a whole and nothing is sent. A jog is never sent again after a failure: whether it moved is not known. No sockets here: the firmware sends the requests (main/app_main.cpp).
#pragma once

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "jog_panel.hpp"
#include "machine_position.hpp"
#include "server_link.hpp"

namespace hmi {

/// The fastest feed a jog is sent at, in mm per minute (the server refuses more than the limit of the machine, which is at most this).
constexpr double kJogSendMaxFeed = 30000.0;
/// The most requests one order of the panel may become (a long move goes in stretches); a move that would take more is refused instead of sent in part.
constexpr std::size_t kJogSendMaxRequests = 40;
/// A distance below this rounds to nothing in the request and is left out.
constexpr double kJogSendMinMm = 0.0001;

namespace detail {

/// A machine name that can go into the path of a request as it is: letters, digits, `-`, `_` and `.`, no `..`, up to 64 characters.
inline bool jog_machine_ok(const std::string& id) {
    if (id.empty() || id.size() > 64 || id.find("..") != std::string::npos) return false;
    for (char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        if (!ok) return false;
    }
    return true;
}

/// A number as JSON text with four decimals and no zeros at the end (`2`, `-0.5`, `12.25`).
inline std::string jog_number(double v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.4f", v);
    std::string s = b;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    return s;
}

/// One request: `axis` is x, y or z and `distance_mm` is signed in the frame of the server (Z up is positive there).
inline Request jog_request(const std::string& machine, char axis, double distance_mm, double feed) {
    const std::string body = std::string("{\"axis\":\"") + axis + "\",\"distance_mm\":" + jog_number(distance_mm) + ",\"feed\":" + jog_number(feed) + "}";
    return Request{"POST", "/api/v1/work/machines/" + machine + "/jog", body};
}

/// Adds the requests of one axis, `distance_mm` in the frame of the server, in stretches of at most `max_mm`. False when it would take more than `budget` requests.
inline bool jog_axis(const std::string& machine, char axis, double distance_mm, double feed, double max_mm, std::size_t budget, std::vector<Request>& out) {
    const double length = std::fabs(distance_mm);
    if (length < kJogSendMinMm) return true;
    const double sign = distance_mm < 0 ? -1.0 : 1.0;
    const double stretches = std::ceil(length / max_mm - 1e-9);
    if (!(stretches >= 1.0) || stretches > static_cast<double>(budget)) return false;
    const std::size_t n = static_cast<std::size_t>(stretches);
    double left = length;
    for (std::size_t i = 0; i < n; ++i) {
        const double part = left > max_mm ? max_mm : left;
        left -= part;
        if (part < kJogSendMinMm) break;
        out.push_back(jog_request(machine, axis, sign * part, feed));
    }
    return true;
}

}  // namespace detail

/// The requests of the moves the panel worked out (each move is relative to where the head is; Z is positive downwards there). `max_mm` is the longest single jog (the `jog_max_mm` of the
/// settings). False, with nothing in `out`, when anything about them cannot be sent safely: no machine, a name that is not safe, a number that is not one, a feed that is not above 0 and
/// up to `kJogSendMaxFeed`, a limit that is not above 0 and up to 500, or more than `kJogSendMaxRequests` requests. True with nothing in `out` when every move is too small to send.
inline bool jog_requests(const std::string& machine, const std::vector<JogOrder>& orders, double max_mm, std::vector<Request>& out) {
    out.clear();
    if (!detail::jog_machine_ok(machine) || !(max_mm > 0.0 && max_mm <= 500.0) || orders.empty() || orders.size() > 8) return false;
    for (const JogOrder& o : orders) {
        if (!std::isfinite(o.dx) || !std::isfinite(o.dy) || !std::isfinite(o.dz) || !std::isfinite(o.feed)) { out.clear(); return false; }
        if (!(o.feed > 0.0 && o.feed <= kJogSendMaxFeed)) { out.clear(); return false; }
        if (std::fabs(o.dx) > 1.0e6 || std::fabs(o.dy) > 1.0e6 || std::fabs(o.dz) > 1.0e6) { out.clear(); return false; }
        // up first (the panel's Z is positive downwards, the server's is positive upwards), then across, then down
        const std::size_t budget = kJogSendMaxRequests - out.size();
        bool ok = true;
        if (o.dz < 0) ok = ok && detail::jog_axis(machine, 'z', -o.dz, o.feed, max_mm, budget, out);
        ok = ok && detail::jog_axis(machine, 'x', o.dx, o.feed, max_mm, kJogSendMaxRequests - out.size(), out);
        ok = ok && detail::jog_axis(machine, 'y', o.dy, o.feed, max_mm, kJogSendMaxRequests - out.size(), out);
        if (o.dz > 0) ok = ok && detail::jog_axis(machine, 'z', -o.dz, o.feed, max_mm, kJogSendMaxRequests - out.size(), out);
        if (!ok || out.size() > kJogSendMaxRequests) {
            out.clear();
            return false;
        }
    }
    return true;
}

/// What came of the requests of an order, told by the task of the link to the task of the panel.
enum class JogSent { Idle, Waiting, Done, Refused, Partial };

/// How the order ended: `answered` requests got a 200 out of `total`. Nothing went (`Refused`: the position of the panel is kept as it was), everything went (`Done`: the panel takes the new
/// position) or only a part (`Partial`: where the head is is not known, the panel forgets the position).
inline JogSent jog_outcome(std::size_t answered, std::size_t total) {
    if (answered >= total) return JogSent::Done;
    return answered == 0 ? JogSent::Refused : JogSent::Partial;
}

/// What one request told: it went (`Ok`), it certainly did not move the machine (`NotMoved`: nothing was sent, or the server refused it with a 4xx) or nobody knows (`Unknown`: it was
/// sent and no answer came, or the answer was cut or is not one a jog gets, or the server failed with a 5xx; the machine may have moved).
enum class JogReply { Ok, NotMoved, Unknown };

/// The meaning of what the link gave back for one request: `reached` is what the call returned, `error` why not, `status` the status of the answer.
inline JogReply jog_reply(bool reached, CallError error, int status) {
    if (!reached) {
        // no server named and no client to send with: nothing left the screen; anything else (no answer, a cut write, a cut answer) may have come after the request was written
        return (error == CallError::NoServer || error == CallError::Client) ? JogReply::NotMoved : JogReply::Unknown;
    }
    if (status == 200) return JogReply::Ok;
    if (status >= 400 && status <= 499) return JogReply::NotMoved;
    return JogReply::Unknown;
}

/// The stop of the screen, the voice or the input, told to the task that sends a jog: it looks at the flag before each request and sends no more. The application task clears it when
/// a new order is left for the link (a stop that comes before it is the person's refusal of what it was going to send, and the gate holds the next order back until it is acknowledged).
class JogHalt {
public:
    void ask() noexcept { asked_.store(true, std::memory_order_release); }
    bool asked() const noexcept { return asked_.load(std::memory_order_acquire); }
    void clear() noexcept { asked_.store(false, std::memory_order_release); }

private:
    std::atomic<bool> asked_{false};
};

/// What the sending of the requests of an order came to.
struct JogRun {
    std::size_t answered = 0;  // requests that got a 200
    bool unknown = false;      // one of them may or may not have moved the machine
    bool halted = false;       // a stop was asked and the rest was not sent
};

/// Sends the requests one by one, in order: `send(request)` gives the `JogReply` of one and `halted()` says whether a stop was asked. A request is never sent after a stop, after a failure or
/// after one that is not known; none is ever sent twice.
template <class Send, class Halted>
inline JogRun jog_run(const std::vector<Request>& requests, Send&& send, Halted&& halted) {
    JogRun run;
    for (const Request& req : requests) {
        if (halted()) {
            run.halted = true;
            break;
        }
        const JogReply reply = send(req);
        if (reply == JogReply::Ok) {
            ++run.answered;
            continue;
        }
        run.unknown = reply == JogReply::Unknown;
        break;
    }
    return run;
}

/// How the order ended. Everything went: `Done`. Something is not known (a reply that was lost) or a part went and the rest did not: `Partial`, the place of the head is not known
/// (also when no request was answered, because the one that was lost may have moved it). Nothing went and nothing is in doubt: `Refused`, the place is as it was.
inline JogSent jog_finish(const JogRun& run, std::size_t total) {
    if (run.unknown) return JogSent::Partial;
    if (run.answered >= total && !run.halted) return JogSent::Done;
    return run.answered == 0 ? JogSent::Refused : JogSent::Partial;
}

/// The place of the head in the frame of the panel (Z positive downwards from the zero of the machine) out of the machine position the server reports (Z is positive upwards there, as in
/// the jogs it takes). The limits of the table and of the board are measured from the zero of the machine, so the work position, which has a zero of its own, is never used here.
inline JogPos jog_pos_from_machine(const PositionView& w) { return JogPos{w.mx, w.my, w.mz == 0.0 ? 0.0 : -w.mz}; }

/// Brings the place of the panel from the readings of the server. The panel does not know where the head is at the start nor after a move that may or may not have gone: it takes a
/// reading only when the same place comes twice in a row (a head that is still moving does not give the same place twice), and a reading that is not where the panel believes the head
/// is makes the panel forget it first, so nothing moves from a place the server does not confirm.
class JogSync {
public:
    static constexpr double kAgreeMm = 0.2;   // the panel and the server say the same place within this
    static constexpr double kSteadyMm = 0.05;  // two readings in a row are one place within this

    /// A reading (`seq` is its number, which grows with each reading), taken after the last order of the panel was answered when `settled`; `idle` is true when no order is on its way and
    /// no arrow is held. True when the panel took the place.
    bool offer(JogPanel& jog, const PositionView& reading, std::uint32_t seq, bool settled, bool idle) {
        if (!reading.known || !reading.machine_known || !settled || !idle) return false;
        if (have_seq_ && seq == seq_) return false;
        have_seq_ = true;
        seq_ = seq;
        const JogPos p = jog_pos_from_machine(reading);
        if (jog.known() && same_place(jog.pos(), p, kAgreeMm)) {
            have_prev_ = false;
            return false;
        }
        if (jog.known()) jog.forget();
        if (have_prev_ && same_place(prev_, p, kSteadyMm)) {
            jog.set_pos(p);
            have_prev_ = false;
            return true;
        }
        prev_ = p;
        have_prev_ = true;
        return false;
    }
    /// The readings that were waiting for a second one are dropped (the link was lost, an order went).
    void reset() { have_prev_ = false; }

private:
    static bool same_place(const JogPos& a, const JogPos& b, double mm) {
        return std::fabs(a.x - b.x) <= mm && std::fabs(a.y - b.y) <= mm && std::fabs(a.z - b.z) <= mm;
    }
    bool have_seq_ = false;
    bool have_prev_ = false;
    std::uint32_t seq_ = 0;
    JogPos prev_;
};

}  // namespace hmi
