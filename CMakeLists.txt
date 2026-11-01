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
)
