//
// Created by User on 02.11.2026.
//

#pragma once

#include <map>
#include <string>

enum class IrcCommands : uint8_t {
    UNDEFINED_COMMAND = 0,
    JOIN,
    PART,
    PRIVMSG,
    MSG,
    PING,
    PONG,
    ME,
    NICK,
    USER,
    QUIT,
    TOPIC,
    MODE,
    WHOIS,
    LIST,
    NAMES,
    NOTICE,
    KICK,
    BAN,
    INVITE,
    AWAY,
    MOTD
};

inline const std::map<IrcCommands, std::string> IrcCommandsMap = {
    {IrcCommands::UNDEFINED_COMMAND, "UNDEFINED_COMMAND"},
    {IrcCommands::JOIN, "JOIN"},
    {IrcCommands::PART, "PART"},
    {IrcCommands::PRIVMSG, "PRIVMSG"},
    {IrcCommands::MSG, "MSG"},
    {IrcCommands::PING, "PING"},
    {IrcCommands::PONG, "PONG"},
    {IrcCommands::ME, "ME"},
    {IrcCommands::NICK, "NICK"},
    {IrcCommands::USER, "USER"},
    {IrcCommands::QUIT, "QUIT"},
    {IrcCommands::TOPIC, "TOPIC"},
    {IrcCommands::MODE, "MODE"},
    {IrcCommands::WHOIS, "WHOIS"},
    {IrcCommands::LIST, "LIST"},
    {IrcCommands::NAMES, "NAMES"},
    {IrcCommands::NOTICE, "NOTICE"},
    {IrcCommands::KICK, "KICK"},
    {IrcCommands::BAN, "BAN"},
    {IrcCommands::INVITE, "INVITE"},
    {IrcCommands::AWAY, "AWAY"},
    {IrcCommands::MOTD, "MOTD"}
};