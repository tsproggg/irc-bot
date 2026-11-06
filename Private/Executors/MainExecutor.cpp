//
// Created by User on 03.11.2026.
//

#include "../../Public/Executors/MainExecutor.h"

#include <algorithm>
#include <charconv>
#include <iostream>
#include <limits>
#include <sstream>
#include <thread>

#include "../../Public/Drivers/Logger.h"
#include "../../Public/Utils/SpanUtils.h"
#include "../../Public/Utils/Strings.h"
#include "../Types/IrcCommands.h"
#include "../Types/IrcStatusCodes.h"
#include "../Types/BotCommands.h"

namespace {
    bool contains_nickname_mention(const std::string& text, const std::string& nickname) {
        if (nickname.empty()) return false;

        const std::string lowercase_text = Utils::lowercase(text);
        const std::string lowercase_nickname = Utils::lowercase(nickname);
        size_t position = lowercase_text.find(lowercase_nickname);
        while (position != std::string::npos) {
            const size_t end = position + nickname.size();
            const bool left_boundary = position == 0 ||
                                       !Utils::is_nickname_char(static_cast<unsigned char>(text[position - 1]));
            const bool right_boundary = end == text.size() ||
                                        !Utils::is_nickname_char(static_cast<unsigned char>(text[end]));
            if (left_boundary && right_boundary) return true;

            position = lowercase_text.find(lowercase_nickname, position + 1);
        }
        return false;
    }

    std::string sender_nickname(const std::string& prefix) {
        const size_t start = prefix.starts_with(':') ? 1 : 0;
        const size_t end = prefix.find_first_of("!@", start);
        return prefix.substr(start, end == std::string::npos ? end : end - start);
    }
}

MainExecutor::MainExecutor(
    std::string botname,
    std::string channel,
    std::shared_ptr<NetworkConnection> connection,
    std::unique_ptr<Logger> logger,
    std::function<void()> registration_callback,
    std::function<void(bool)> join_callback)
    : connection(std::move(connection)),
      logger(std::move(logger)),
      registration_callback(std::move(registration_callback)),
      join_callback(std::move(join_callback)),
      botname(std::move(botname)),
      channel(std::move(channel)) {
    channel_history = read_channel_history();
}

void MainExecutor::execute() {
    while (connection->is_connected() && !stopped) {
        if (stop_requested) {
            send_quit_if_needed();
            stopped = true;
            break;
        }

        while (!parsed_messages.empty()) {
            process_message(parsed_messages.pop().value());
        }

        if (!urgent_send_q.empty() && connection->non_blocking_send_available()) {
            while (!urgent_send_q.empty()) {
                send_irc_command(std::move(urgent_send_q.pop().value()));
            }
        }

        if (!history_replay_active && !send_q.empty() && connection->non_blocking_send_available()) {
            while (!send_q.empty()) {
                send_irc_command(std::move(send_q.pop().value()));
            }
        }

        const auto now = std::chrono::steady_clock::now();
        if (!history_send_q.empty()) {
            history_replay_active = true;
            const HistorySendMessage& next_message = history_send_q.front();
            const bool history_rate_limit_elapsed = !next_message.is_history_line || now >= next_history_send_at;
            if (history_rate_limit_elapsed && connection->non_blocking_send_available()) {
                HistorySendMessage message = std::move(history_send_q.front());
                history_send_q.pop_front();
                send_irc_command(std::move(message.text));

                if (message.is_history_line) {
                    next_history_send_at = std::chrono::steady_clock::now() + std::chrono::seconds(2);
                }

                if (history_send_q.empty()) {
                    history_replay_active = false;
                }
                continue;
            }
        } else {
            history_replay_active = false;
        }

        auto sleep_time = std::chrono::milliseconds(50);
        if (!history_send_q.empty() && history_send_q.front().is_history_line && next_history_send_at > now) {
            sleep_time = std::min(sleep_time,
                                  std::chrono::duration_cast<std::chrono::milliseconds>(
                                      next_history_send_at - now));
            if (sleep_time <= std::chrono::milliseconds::zero()) {
                sleep_time = std::chrono::milliseconds(1);
            }
        }
        std::this_thread::sleep_for(sleep_time);
    }
}

void MainExecutor::stop() {
    stop_requested = true;
}

void MainExecutor::send_quit_if_needed() {
    if (quit_sent || !connection->is_connected()) {
        return;
    }

    send_irc_command(Irc::quit());
    quit_sent = true;
}

void MainExecutor::add_parsed_message(Irc::ParsedIrcMessage&& message) noexcept {
    parsed_messages.push(message);
}


void MainExecutor::queue_send(std::string&& message) noexcept {
    send_q.push(message);
}

void MainExecutor::queue_send(const std::string& message) noexcept {
    send_q.push(message);
}

void MainExecutor::process_message(Irc::ParsedIrcMessage&& message) {
    const std::string msg_str = Irc::parsed_message_to_string(message) + "\n";

    logger->log(msg_str);
    Irc::print_message(msg_str);

    if (std::holds_alternative<IrcCommands>(message.command_status)) {
        if (std::get<IrcCommands>(message.command_status) == IrcCommands::PRIVMSG &&
            !message.params.empty() && Utils::lowercase(message.params.front()) == Utils::lowercase(channel)) {
            const std::string sender = sender_nickname(message.prefix);
            if (!sender.empty()) channel_history.push_back("<" + sender + "> " + message.trailing);
        }
        process_command(std::get<IrcCommands>(message.command_status), message);
    } else {
        process_status(std::get<IrcStatusCodes>(message.command_status), message);
    }
}

void MainExecutor::process_command(const IrcCommands command, const Irc::ParsedIrcMessage& message) {
    switch (command) {
        case IrcCommands::JOIN: {
            if (sender_nickname(message.prefix) == botname) {
                join_callback(true);
            }
            break;
        }
        case IrcCommands::PING: {
            if (!message.trailing.empty()) {
                urgent_send_q.push("PONG :" + message.trailing);
            } else if (!message.params.empty()) {
                urgent_send_q.push("PONG :" + message.params.front());
            }
            break;
        }
        case IrcCommands::PRIVMSG: {
            if (message.params.empty()) break;

            const std::string user = sender_nickname(message.prefix);
            if (user.empty() || Utils::lowercase(user) == Utils::lowercase(botname)) break;

            const std::string& target = message.params.front();
            if (Utils::lowercase(target) == Utils::lowercase(botname)) {
                answer_privmsg(user, message.trailing);
            } else if (!target.empty() && target.front() == '#' &&
                       contains_nickname_mention(message.trailing, botname)) {
                answer_mention(user);
            }
            break;
        }
        default:
            break;
    }
}

void MainExecutor::process_status(const IrcStatusCodes status, const Irc::ParsedIrcMessage& message) const {
    switch (status) {
        case IrcStatusCodes::RPL_WELCOME:
            registration_callback();
            break;
        default:
            break;
    }
}

void MainExecutor::send_irc_command(std::string&& plaintext) const {
    if (!connection) {
        throw std::runtime_error("IRC client is not connected");
    }

    size_t sent = 0;
    if (!plaintext.ends_with("\r\n")) plaintext += "\r\n";
    const auto data = Utils::string_to_span(plaintext);

    while (connection->is_connected() && sent != plaintext.size()) {
        connection->wait_non_blocking_send();
        auto send_res = connection->send_data(
            data.subspan(sent, plaintext.size() - sent)
        );

        if (!send_res.has_value()) {
            if (send_res.error().first == 0) {
                std::cerr << "IRC: failed to send data\n";
                std::cerr << "Error: " << send_res.error().second << "\n";
                throw std::runtime_error("IRC: failed to send data" + send_res.error().second.message());
            }

            sent += send_res.error().first;
        } else {
            sent += plaintext.size();
        }
    }

    plaintext = "[SENT]: " + plaintext;
    logger->log(plaintext + "\n");
    Irc::print_message(plaintext);
}

void MainExecutor::answer_mention(const std::string& user) {
    queue_send(Irc::privmsg(user, "Hi. I'm here, " + user + "! Type 'help' for help."));
}

void MainExecutor::answer_privmsg(const std::string& user, const std::string& msg_trailing) {
    if (msg_trailing == BOT_HELP) {
        queue_send(Irc::privmsg(user, "Commands:"));
        queue_send(Irc::privmsg(user, "  help - show this help,"));
        queue_send(Irc::privmsg(user, "  last N - show the last N messages from " + channel + " (N must be a number)"));
        return;
    }

    std::string command;
    std::string argument;
    std::string extra_argument;
    std::istringstream input(msg_trailing);
    input >> command;

    if (Utils::lowercase(command) != BOT_LAST_N) {
        queue_send(Irc::privmsg(user, "type 'help' for help."));
        return;
    }

    if (!(input >> argument) || (input >> extra_argument)) {
        queue_send(Irc::privmsg(user, "N must be a positive number. Try: last 5"));
        return;
    }

    unsigned long long requested = 0;
    const auto [end, error] = std::from_chars(argument.data(), argument.data() + argument.size(), requested);
    if (error != std::errc{} || end != argument.data() + argument.size() || requested == 0) {
        queue_send(Irc::privmsg(user, "N must be a positive number. Try: last 5"));
        return;
    }

    const std::vector<std::string>& history = channel_history;
    if (history.empty()) {
        queue_send(Irc::privmsg(user, "No messages have been recorded yet."));
        return;
    }

    const size_t count = requested < history.size() ? static_cast<size_t>(requested) : history.size();
    const bool schedule_was_empty = history_send_q.empty();
    if (requested > history.size()) {
        history_send_q.push_back({
            Irc::privmsg(user, "I have only " + std::to_string(history.size()) +
                               " messages in memory; here they are."),
            false
        });
    }

    for (size_t i = history.size() - count; i < history.size(); ++i) {
        history_send_q.push_back({Irc::privmsg(user, history[i]), true});
    }
    if (schedule_was_empty && !history_replay_active) {
        next_history_send_at = std::chrono::steady_clock::now();
    }
}

std::vector<std::string> MainExecutor::read_channel_history() {
    const std::vector<std::string> log_lines = logger->read_log_lines(std::numeric_limits<unsigned int>::max());
    std::vector<std::string> history;

    for (const std::string& line : log_lines) {
        if (line.empty() || line.front() != ':') continue;

        try {
            const Irc::ParsedIrcMessage message = Irc::parse_irc_message(line);
            if (!std::holds_alternative<IrcCommands>(message.command_status) ||
                std::get<IrcCommands>(message.command_status) != IrcCommands::PRIVMSG ||
                message.params.empty() || Utils::lowercase(message.params.front()) != Utils::lowercase(channel)) {
                continue;
            }

            const std::string sender = sender_nickname(message.prefix);
            if (!sender.empty()) history.push_back("<" + sender + "> " + message.trailing);
        } catch (const std::exception&) {
            // Ignore non-IRC or malformed lines in the general-purpose log.
        }
    }

    return history;
}
