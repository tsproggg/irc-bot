//
// Created by User on 03.11.2026.
//


#pragma once
#include <atomic>
#include <functional>
#include <memory>

#include "Executor.h"
#include "../Drivers/Irc.h"

class ReceiveExecutor : public Executor {
    std::shared_ptr<NetworkConnection> connection;
    std::function<void(Irc::ParsedIrcMessage&&)> transfer_received_message;

    std::string incomplete_message;
    std::atomic_bool stopped = false;

public:
    ReceiveExecutor(std::shared_ptr<NetworkConnection> connection, std::function<void(Irc::ParsedIrcMessage&&)> transfer_received_message);

    void execute() override;
    void stop() override;
};
