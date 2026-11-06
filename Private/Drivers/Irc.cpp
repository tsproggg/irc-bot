//
// Created by User on 01.11.2026.
//

#include "../../Public/Drivers/Irc.h"

#include <iostream>
#include <ranges>
#include <regex>

#include "../Types/IrcCommands.h"
#include "../Types/IrcStatusCodes.h"
#include "../../Public/Utils/Strings.h"

bool Irc::is_full_message(const std::string_view& message) {
    return message.ends_with("\r\n");
}

bool Irc::is_full_message(const std::string& message) {
    return message.ends_with("\r\n");
}

void Irc::print_message(const std::string& message) {
    for (auto& b: message) {
        if (b == '\r')
            continue;

        std::cout << b;
    }
}

void Irc::print_message(const std::vector<std::byte>& message) {
    for (auto& b: message) {
        const char c = static_cast<char>(b);
        if (c == '\r')
            continue;

        std::cout << c;
    }
}

std::string Irc::parsed_message_to_string(const ParsedIrcMessage& message) {
    std::string params;
    for (const auto& param: message.params) {
        params += param + " ";
    }

    return
        message.prefix + " " +
        (std::holds_alternative<IrcStatusCodes>(message.command_status)
             ? std::to_string(static_cast<unsigned int>(get<IrcStatusCodes>(message.command_status)))
             : IrcCommandsMap.at(get<IrcCommands>(message.command_status))
        ) + " "
        + params + ":" + message.trailing;
}

std::string Irc::nick(const std::string& nick) {
    return "NICK " + nick;
}

std::string Irc::user(const std::string& username, const std::string& realname) {
    return "USER " + username + " 0 * :" + realname;
}

std::string Irc::join(const std::string& channel) {
    return "JOIN " + channel;
}

std::string Irc::privmsg(const std::string& recipient, const std::string& message) {
    return "PRIVMSG " + recipient + " :" + message;
}

std::string Irc::quit() {
    return "QUIT";
}

std::vector<std::string_view> Irc::split_irc_messages(const std::string& plaintext) {
    if (plaintext.empty()) {
        return {};
    }

    std::vector<std::string_view> messages;

    auto it_begin = plaintext.begin(),
            it_end = it_begin;

    while (it_end != plaintext.end()) {
        if (*it_end == '\r' &&
            it_end + 1 != plaintext.end() &&
            *(it_end + 1) == '\n') {
            messages.emplace_back(it_begin, it_end + 2);

            it_end += 2;
            it_begin = it_end;
        } else {
            ++it_end;
        }
    }

    if (it_begin != plaintext.end()) {
        messages.emplace_back(it_begin, plaintext.end());
    }

    return messages;
}

Irc::ParsedIrcMessage Irc::parse_irc_message(std::string line) {
    ParsedIrcMessage msg;

    // Strip trailing \r\n
    if (line.ends_with("\r\n")) line.erase(line.end() - 2, line.end());
    else if (line.ends_with('\n')) line.erase(line.end() - 1, line.end());

    if (line.empty()) return msg;

    // 1. Extract Prefix
    if (line.front() == ':') {
        const size_t space = line.find(' ');
        if (space == std::string_view::npos) return msg; // Malformed
        msg.prefix = line.substr(0, space);
        line.erase(line.begin(), line.begin() + space + 1);
    }

    // Skip leading spaces if any
    const size_t start = line.find_first_not_of(' ');
    if (start == std::string_view::npos) return msg;
    line.erase(line.begin(), line.begin() + start);

    // 2. Extract Command
    const size_t cmd_space = line.find(' ');
    if (cmd_space == std::string_view::npos) {
        msg.command_status = parse_irc_command_or_status(std::string{line});
        return msg;
    }
    msg.command_status = parse_irc_command_or_status(std::string{line.substr(0, cmd_space)});
    line.erase(line.begin(), line.begin() + cmd_space + 1);

    // 3. Extract Parameters
    while (!line.empty()) {
        // Skip spaces
        const size_t non_space = line.find_first_not_of(' ');
        if (non_space == std::string_view::npos) break;
        line.erase(line.begin(), line.begin() + non_space);

        // Check if trailing parameter starts
        if (line.front() == ':') {
            line.erase(line.begin(), line.begin() + 1);
            msg.trailing = line;
            Utils::trim_end(msg.trailing);
            break;
        }

        const size_t space = line.find(' ');
        if (space == std::string_view::npos) {
            msg.params.push_back(line);
            break;
        }

        msg.params.push_back(line.substr(0, space));
        line.erase(line.begin(), line.begin() + space + 1);
    }

    return msg;
}

std::variant<IrcCommands, IrcStatusCodes> Irc::parse_irc_command_or_status(const std::string& message) {
    const IrcStatusCodes status = parse_irc_status(message);
    if (status != IrcStatusCodes::UNDEFINED_STATUS_CODE) return status;

    const IrcCommands command = parse_irc_command(message);
    if (command != IrcCommands::UNDEFINED_COMMAND) return command;

    throw std::runtime_error("IRC parser: unknown command or status");
}

IrcCommands Irc::parse_irc_command(const std::string& command) {
    if (command.length() < 2) return IrcCommands::UNDEFINED_COMMAND;

    std::regex pattern(R"(\b[A-Z]{2,}\b)");
    if (!std::regex_match(command, pattern)) return IrcCommands::UNDEFINED_COMMAND;

    for (const auto& [enum_value, str_value]: IrcCommandsMap | std::views::all) {
        if (command == str_value) {
            return enum_value;
        }
    }

    return IrcCommands::UNDEFINED_COMMAND;
}

IrcStatusCodes Irc::parse_irc_status(const std::string& status) {
    if (status.length() != 3) return IrcStatusCodes::UNDEFINED_STATUS_CODE;

    std::regex pattern(R"(\d{3})");
    if (!std::regex_match(status, pattern)) return IrcStatusCodes::UNDEFINED_STATUS_CODE;

    uint16_t code = std::stoi(status);
    for (const auto& status_code: IrcStatusCodesMap | std::views::values) {
        if (code == status_code) {
            return static_cast<IrcStatusCodes>(code);
        }
    }

    return IrcStatusCodes::UNDEFINED_STATUS_CODE;
}
