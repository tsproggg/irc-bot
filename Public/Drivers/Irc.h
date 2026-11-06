//
// Created by User on 01.11.2026.
//


#pragma once

#include <string>
#include <variant>

#include "../../Public/Drivers/NetworkConnection.h"

enum class IrcStatusCodes : uint16_t;
enum class IrcCommands : uint8_t;

class Irc {
public:
    struct ParsedIrcMessage {
        std::string prefix;
        std::variant<IrcCommands, IrcStatusCodes> command_status;
        std::vector<std::string> params;
        std::string trailing;
    };

    [[nodiscard]] static  bool is_full_message(const std::string_view& message);
    [[nodiscard]] static bool is_full_message(const std::string& message);

    static void print_message(const std::string& message);
    static void print_message(const std::vector<std::byte>& message);

    [[nodiscard]] static std::string nick(const std::string& nick);
    [[nodiscard]] static std::string user(const std::string& username, const std::string& realname);
    [[nodiscard]] static std::string join(const std::string& channel);
    [[nodiscard]] static std::string privmsg(const std::string& recipient, const std::string& message);
    [[nodiscard]] static std::string quit();

    [[nodiscard]] static std::vector<std::string_view>
    split_irc_messages(const std::string& plaintext);

    [[nodiscard]] static ParsedIrcMessage parse_irc_message(std::string line);

    [[nodiscard]] static std::string parsed_message_to_string(const ParsedIrcMessage& message);

private:
    [[nodiscard]] static std::variant<IrcCommands, IrcStatusCodes>
    parse_irc_command_or_status(const std::string& message);

    [[nodiscard]] static IrcCommands parse_irc_command(const std::string& command);
    [[nodiscard]] static IrcStatusCodes parse_irc_status(const std::string& status);
};
