// =============================================================================
// EH3D-NODE-HMI-GUI - core/machine_position.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// Where a CNC machine of the server is (`GET /work/machines/{id}/position`), read only: the screen shows it in the bar of the position and has no way to move anything through it.
// What the server did not say, or said in a way that cannot be trusted, is a dash: never an old or an invented number. The request, the reading of the answer and the pace of the
// questions are here, so all of it is tested on a computer.
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

#include "server_link.hpp"

namespace hmi {

inline Request work_position_request(const std::string& machine) { return {"GET", "/api/v1/work/machines/" + path_id(machine) + "/position", ""}; }

/// The work position in mm. `known` is false while there is nothing to show.
struct PositionView {
    bool known = false;
    double x = 0, y = 0, z = 0;
    bool machine_known = false;          // the server said where the head is in the frame of the machine too
    double mx = 0, my = 0, mz = 0;       // that place: what the panel that moves by hand works with (the work one has its own zero)
};

/// The largest distance from zero that is believed, in mm: a number past it is not a position of a machine.
constexpr double kPositionLimitMm = 1000000.0;

/// The three axes of the object `key`; false unless all of them are numbers inside the limit.
inline bool position_axes(const Json& j, const char* key, double (&axis)[3]) {
    const Json* place = j.get(key);
    if (!place || place->type != Json::Type::Object) return false;
    static const char* const names[3] = {"x", "y", "z"};
    for (int i = 0; i < 3; ++i) {
        const Json* v = place->get(names[i]);
        // the comparisons are false for a number that is not one, and an infinite one is past the limit
        if (!v || v->type != Json::Type::Number || !(v->n >= -kPositionLimitMm && v->n <= kPositionLimitMm)) return false;
        axis[i] = v->n;
    }
    return true;
}

/// The `work_mm` of the answer; false (and `out` unknown) unless the three axes are numbers inside the limit. The machine position is never shown in its place: it is another frame, kept apart
/// in `mx`, `my`, `mz` when the server gives it.
inline bool parse_work_position(const std::string& body, PositionView& out) {
    out = PositionView{};
    Json j;
    if (!parse_json(body, j) || j.type != Json::Type::Object) return false;
    double axis[3] = {0, 0, 0};
    if (!position_axes(j, "work_mm", axis)) return false;
    out.known = true;
    out.x = axis[0];
    out.y = axis[1];
    out.z = axis[2];
    if (position_axes(j, "machine_mm", axis)) {
        out.machine_known = true;
        out.mx = axis[0];
        out.my = axis[1];
        out.mz = axis[2];
    }
    return true;
}

/// The line of the bar of the position.
inline std::string position_line(const PositionView& p) {
    if (!p.known) return "X --   Y --   Z --   mm";
    char line[96];
    std::snprintf(line, sizeof line, "X %.2f   Y %.2f   Z %.2f   mm", p.x, p.y, p.z);
    return line;
}

/// When to ask and what is held. It is asked with every reading of the fleet; a server that refuses the question (no such CNC machine, no right to see it, an older server) is asked
/// again only now and then.
class PositionWatch {
public:
    static constexpr int kRefusedWait = 9;  // readings of the fleet left out after a refusal

    /// Only a CNC machine that has a name in the settings has a position to ask for.
    static bool wanted(bool cnc, const std::string& machine) { return cnc && !machine.empty(); }

    /// True when the question goes out with this reading of the fleet.
    bool due() {
        if (wait_ <= 0) return true;
        --wait_;
        return false;
    }
    void on_answer(bool reached, const Response& r) {
        ++readings_;
        view_ = PositionView{};
        if (!reached) return;
        if (r.status == 200) parse_work_position(r.body, view_);
        else if (r.status == 403 || r.status == 404 || r.status == 501) wait_ = kRefusedWait;
    }
    /// The link is lost: what was read is not current any more.
    void forget() { view_ = PositionView{}; }
    const PositionView& view() const { return view_; }
    /// How many answers have been taken (also those with no position): a number that grows with each one, so a reader can tell a new reading from the one it already has.
    std::uint32_t readings() const { return readings_; }

private:
    PositionView view_;
    int wait_ = 0;
    std::uint32_t readings_ = 0;
};

}  // namespace hmi
