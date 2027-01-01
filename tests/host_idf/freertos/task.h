// =============================================================================
// EH3D-NODE-HMI-GUI - tests/host_idf/freertos/task.h
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// A stand-in of vTaskDelay for the host tests: nothing waits, the waits are written down.
#pragma once

#include <vector>

#include "FreeRTOS.h"

namespace idf {
inline std::vector<TickType_t> waits;
}

inline void vTaskDelay(TickType_t ticks) { idf::waits.push_back(ticks); }
