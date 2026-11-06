//
// Created by User on 05.11.2026.
//

#pragma once

#include <filesystem>
#include <fstream>
#include <queue>
#include <string>
#include <vector>

class Logger {
    std::queue<std::string> received_messages_q;

    std::ifstream log_file_read;
    std::ofstream log_file_write;

public:
    explicit Logger(const std::filesystem::path& log_file_path);
    ~Logger();

    std::vector<std::string> read_log_lines(unsigned int last_n);
    void log(const std::string& message);

    void flush_logs();

private:
    void open_log_file(const std::filesystem::path& log_file_path);
};
