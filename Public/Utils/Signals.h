//
// Created by User on 04.11.2026.
//

#pragma once

#include <csignal>

namespace Utils {
    inline bool register_signal_handler(int signal, void (*handler)(int)) {
        struct sigaction sa{};

        sa.sa_handler = handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = 0;

        if (sigaction(signal, &sa, nullptr) < 0) return false;
        return true;
    }
}
