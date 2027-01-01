// =============================================================================
// EH3D-NODE-HMI-GUI - core/loop_round.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// What one round of the application loop (every 50 ms) tells the gate, and in which order. The firmware and the host tests call the same function, so the order that
// decides whether a question survives a round, and whether a press of the stop reaches the server, is tested on a computer.
#pragma once

#include <cstdint>

#include "gate.hpp"

namespace hmi {

struct GateRound {
    bool wired = false;         // the stop input is read at all
    bool pressed = false;       // the stop button is pushed
    bool machine_busy = false;  // a job of another program runs on the machine of the screen
    bool armed = false;         // the job of the screen runs: the machine may be moved
    std::uint32_t now_ms = 0;
};

/// One round: the stop input first, then what runs on the machine, then the time. True once for each press of the stop: the application then asks the server to stop the machine.
inline bool gate_round(Gate& gate, const GateRound& in) {
    gate.hardware_stop(in.wired, in.pressed);
    gate.machine_busy(in.machine_busy);
    const bool stop_now = gate.take_stop_edge();
    gate.link(in.armed);
    gate.tick(in.now_ms);
    return stop_now;
}

}  // namespace hmi
