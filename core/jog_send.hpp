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

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "jog_panel.hpp"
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

}  // namespace hmi
