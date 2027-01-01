// =============================================================================
// EH3D-NODE-HMI-GUI - tests/host_idf/freertos/FreeRTOS.h
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// A stand-in of FreeRTOS for the host tests: a tick is a millisecond.
#pragma once

#include <cstdint>

typedef std::uint32_t TickType_t;
#define pdMS_TO_TICKS(ms) (static_cast<TickType_t>(ms))
