//
// Created by User on 03.11.2026.
//


#pragma once

#include <atomic>
#include <functional>
#include <thread>

#include "Drivers/Irc.h"
#include "Executors/MainExecutor.h"
#include "Executors/ReceiveExecutor.h"

class Bot {
public:
    struct IrcConnectionInitInfo {
        std::string hostname;

        std::string nick;
        std::string user;
        std::string realname;
        std::string channel;

        port_t port = 6667;
    };

private:
    std::shared_ptr<NetworkConnection> connection;

    std::unique_ptr<MainExecutor> main_executor;
    std::unique_ptr<ReceiveExecutor> receive_executor;

    std::thread main_thread;
    std::thread receive_thread;

    IrcConnectionInitInfo connection_info;

    std::atomic_bool stopped = false;
    std::atomic_bool started = false;

    std::atomic_bool registered = false;
    std::atomic_bool joined = false;

public:
    explicit Bot(const IrcConnectionInitInfo& connection_info, const std::filesystem::path& log_file_path);

    void registration_received();
    void join_result(bool join_res);

    ~Bot();

    void start();
    void stop();
    [[nodiscard]] bool is_stopped() const;

    void on_sigint_sigpipe();

    void register_bot(const std::function<bool()>& stop_requested);
};
