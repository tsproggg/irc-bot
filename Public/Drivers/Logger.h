//
// Created by User on 05.11.2026.
//

#pragma once

#include <filesystem>
#include <fstream>
#include <queue>
#include <string>

class Logger {
    std::queue<std::string> received_messages_q;

    std::ofstream log_file;

public:
    explicit Logger(const std::filesystem::path& log_file_path);

    void log(const std::string& message);

    void flush_logs();

private:
    static std::ofstream create_log_file(const std::filesystem::path& log_file_path);
};
