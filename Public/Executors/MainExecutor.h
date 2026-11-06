//
// Created by User on 03.11.2026.
//


#pragma once

#include <atomic>
#include <chrono>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "Executor.h"
#include "../Drivers/Irc.h"
#include "../Drivers/Logger.h"
#include "../Types/QueueThreadSafe.h"

class MainExecutor : public Executor {
    struct HistorySendMessage {
        std::string text;
        bool is_history_line;
    };

    std::shared_ptr<NetworkConnection> connection;
    std::unique_ptr<Logger> logger;

    std::function<void()> registration_callback;
    std::function<void(bool)> join_callback;

    QueueThreadSafe<Irc::ParsedIrcMessage> parsed_messages;
    QueueThreadSafe<std::string> send_q;
    QueueThreadSafe<std::string> urgent_send_q;
    std::deque<HistorySendMessage> history_send_q;

    std::string botname;
    std::string channel;

    std::vector<std::string> channel_history;
    std::chrono::steady_clock::time_point next_history_send_at{};
    bool history_replay_active = false;
    std::atomic_bool stopped = false;
    std::atomic_bool stop_requested = false;
    std::atomic_bool quit_sent = false;

public:
    MainExecutor(std::string botname,
        std::string channel,
        std::shared_ptr<NetworkConnection> connection,
        std::unique_ptr<Logger> logger,
        std::function<void()> registration_callback,
        std::function<void(bool)> join_callback);

    void execute() override;
    void stop() override;
    void send_quit_if_needed();

    void add_parsed_message(Irc::ParsedIrcMessage&& message) noexcept;

    void queue_send(std::string&& message) noexcept;
    void queue_send(const std::string& message) noexcept;

private:
    void process_message(Irc::ParsedIrcMessage&& message);
    void process_command(IrcCommands command, const Irc::ParsedIrcMessage& message);
    void process_status(IrcStatusCodes status, const Irc::ParsedIrcMessage& message) const;

    void send_irc_command(std::string&& plaintext) const;

    void answer_mention(const std::string& user);
    void answer_privmsg(const std::string& user, const std::string& msg_trailing);
    [[nodiscard]] std::vector<std::string> read_channel_history();
};
