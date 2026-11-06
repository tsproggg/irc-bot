//
// Created by User on 05.11.2026.
//

#include "../../Public/Drivers/Logger.h"

#include <deque>
#include <stdexcept>
#include <utility>

constexpr auto LOG_FILE_WRITE_PERMISSIONS = std::ios::out | std::ios::app;

Logger::Logger(const std::filesystem::path& log_file_path) {
    open_log_file(log_file_path);
}

Logger::~Logger() {
    try {
        flush_logs();
    } catch (...) {
    }
    log_file_write.close();
    log_file_read.close();
}

std::vector<std::string> Logger::read_log_lines(const unsigned int last_n) {
    if (!log_file_read.is_open()) {
        throw std::runtime_error("Log file read stream is not open");
    }

    flush_logs();
    log_file_read.clear();
    log_file_read.seekg(0, std::ios::beg);
    if (!log_file_read) {
        throw std::runtime_error("Failed to seek log file read stream");
    }

    std::deque<std::string> tail;
    std::string line;
    while (std::getline(log_file_read, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (last_n == 0) continue;

        tail.push_back(std::move(line));
        if (tail.size() > last_n) tail.pop_front();
    }
    if (log_file_read.bad()) {
        throw std::runtime_error("Failed while reading log file");
    }

    return {tail.begin(), tail.end()};
}

void Logger::log(const std::string& message) {
    received_messages_q.push(message);
}

void Logger::flush_logs() {
    while (!received_messages_q.empty()) {
        const std::string& message = received_messages_q.front();
        log_file_write.write(message.data(), static_cast<std::streamsize>(message.size()));
        if (message.empty() || message.back() != '\n') log_file_write.put('\n');
        received_messages_q.pop();
    }
    log_file_write.flush();
    if (!log_file_write) throw std::runtime_error("Failed to write log file");
}

void Logger::open_log_file(const std::filesystem::path& log_file_path) {
    std::ofstream log_file_of_stream(log_file_path, LOG_FILE_WRITE_PERMISSIONS);

    if (!log_file_of_stream.is_open()) {
        if (log_file_path.has_parent_path()) {
            std::filesystem::create_directories(log_file_path.parent_path());
        }

        std::ofstream file(log_file_path, LOG_FILE_WRITE_PERMISSIONS);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open/create file: " + log_file_path.string());
        }

        log_file_write = std::move(file);
    } else {
        log_file_write = std::move(log_file_of_stream);
    }

    std::ifstream log_file_if_stream(log_file_path, std::ios::in);
    if (log_file_if_stream.is_open()) {
        log_file_read = std::move(log_file_if_stream);
    } else {
        throw std::runtime_error("Failed to open file: " + log_file_path.string());
    }
}
