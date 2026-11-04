//
// Created by User on 05.11.2026.
//

#include "../../Public/Drivers/Logger.h"


Logger::Logger(const std::filesystem::path& log_file_path) {
    std::ofstream log_file_stream(log_file_path, std::ios::out | std::ios::app);

    if (!log_file_stream.is_open()) {
        log_file = std::move(create_log_file(log_file_path));

        if (!log_file.is_open()) {
            throw std::runtime_error("Failed to open/create log file");
        }
    }

    log_file = std::move(log_file_stream);
}

void Logger::log(const std::string& message) {
    received_messages_q.push(message);
}

void Logger::flush_logs() {
    while (!received_messages_q.empty()) {
        log_file << received_messages_q.front() << std::endl;
        received_messages_q.pop();
    }
}

std::ofstream Logger::create_log_file(const std::filesystem::path& log_file_path) {
    if (log_file_path.has_parent_path()) {
        std::filesystem::create_directories(log_file_path.parent_path());
    }

    std::ofstream file(log_file_path, std::ios::out | std::ios::app);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open/create file: " + log_file_path.string());
    }

    return file; // Uses NRVO / move semantics
}