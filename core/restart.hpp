// =============================================================================
// EH3D-NODE-HMI-GUI - core/restart.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// Why the screen started, when it was not an ordinary start: a fault, a task that stopped answering or a drop of the supply looks like a normal power-up unless the screen
// says it, and a machine may have been at work. The firmware turns the reason of the chip into one of these (main/app_main.cpp).
#pragma once

#include <cstddef>
#include <string>

#include "lang.hpp"

namespace hmi {

enum class Restart { Ordinary, Fault, Hung, Power };

/// What the screen says about its start; empty after an ordinary one (the power switched on, a restart that was asked).
inline std::string restart_text(Restart r, Lang l) {
    static const Row fault = {"The screen restarted after a fault", "La pantalla se reinició tras un fallo", "Lo schermo si è riavviato dopo un guasto", "Der Bildschirm wurde nach einem Fehler neu gestartet",
                              "L'écran a redémarré après un défaut", "O ecrã reiniciou após uma falha", "屏幕在故障后重新启动", "故障の後に画面が再起動しました"};
    static const Row hung = {"The screen restarted because it stopped answering", "La pantalla se reinició porque dejó de responder", "Lo schermo si è riavviato perché non rispondeva più",
                             "Der Bildschirm wurde neu gestartet, weil er nicht mehr reagierte", "L'écran a redémarré car il ne répondait plus", "O ecrã reiniciou porque deixou de responder",
                             "屏幕因无响应而重新启动", "画面が応答しなくなったため再起動しました"};
    static const Row power = {"The screen restarted after a drop of its power supply", "La pantalla se reinició tras una caída de su alimentación", "Lo schermo si è riavviato dopo un calo di alimentazione",
                              "Der Bildschirm wurde nach einem Spannungseinbruch neu gestartet", "L'écran a redémarré après une chute de son alimentation", "O ecrã reiniciou após uma quebra da alimentação",
                              "屏幕在供电跌落后重新启动", "電源電圧の低下の後に画面が再起動しました"};
    switch (r) {
        case Restart::Fault: return pick(fault, l);
        case Restart::Hung: return pick(hung, l);
        case Restart::Power: return pick(power, l);
        case Restart::Ordinary: break;
    }
    return "";
}

/// The memory the screen has free, for Settings, in KiB: a screen that keeps losing it restarts one day.
inline std::string free_memory_text(std::size_t bytes, Lang l) {
    static const Row label = {"Free memory", "Memoria libre", "Memoria libera", "Freier Speicher", "Mémoire libre", "Memória livre", "可用内存", "空きメモリ"};
    return std::string(pick(label, l)) + ": " + std::to_string(bytes / 1024) + " KiB";
}

}  // namespace hmi
