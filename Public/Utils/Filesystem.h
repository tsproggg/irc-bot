//
// Created by User on 06.11.2026.
//

#pragma once

#include <chrono>
#include <filesystem>
#include <sstream>

namespace Utils {
    inline std::filesystem::path make_connection_log_path() {
        const auto now = std::chrono::system_clock::now();
        const auto now_milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch());
        const std::time_t now_time = std::chrono::system_clock::to_time_t(now);
        std::tm utc_time{};
        gmtime_r(&now_time, &utc_time);

        std::ostringstream timestamp;
        timestamp << std::put_time(&utc_time, "%Y-%m-%d_%H-%M-%S")
                  << '-' << std::setw(3) << std::setfill('0') << now_milliseconds.count() % 1000;

        return std::filesystem::current_path() / "logs" / ("log_" + timestamp.str() + ".txt");
    }
}