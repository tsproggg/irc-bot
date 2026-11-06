cmake_minimum_required(VERSION 4.2)
project(irc-bot)

set(CMAKE_CXX_STANDARD 23)

add_executable(untitled main.cpp
        Private/Drivers/NetworkConnection.cpp
        Public/Drivers/NetworkConnection.h
        Public/Types/Aliases.h
        Public/Utils/SpanUtils.h
        Private/Utils/SpanUtils.cpp
        Private/Config.h
        Public/Utils/TestHttpConnection.h
        Public/Drivers/Irc.h
        Private/Drivers/Irc.cpp
        Private/Types/IrcCommands.h
        Private/Types/IrcStatusCodes.h
        Private/Bot.cpp
        Public/Bot.h
        Private/Executors/MainExecutor.cpp
        Public/Executors/MainExecutor.h
        Private/Executors/ReceiveExecutor.cpp
        Public/Executors/ReceiveExecutor.h
        Public/Types/QueueThreadSafe.h
        Public/Executors/Executor.h
        Public/Utils/Signals.h
        Private/Drivers/Logger.cpp
        Public/Drivers/Logger.h
        Public/Utils/Strings.h
        Private/Types/BotCommands.h
        Public/Utils/Filesystem.h
)
