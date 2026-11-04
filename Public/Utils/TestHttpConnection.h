#pragma once

#include <iostream>
#include <unistd.h>

#include "../Drivers/NetworkConnection.h"
#include "SpanUtils.h"

inline void test_http_connection() {
    NetworkConnection connection{"httpforever.com", 80};
    std::cout << "created" << std::endl;

    connection.start_connection();
    std::cout << "connected" << std::endl;

    std::cout << "sending request..." << std::endl;
    auto request = connection.send_data(Utils::string_to_span(
        "GET / HTTP/1.1\r\n"
        "Host: httpforever.com\r\n"
        "Connection: keep-alive\r\n"
        "User-Agent: custom-client/1.0\r\n"
        "\r\n"
    ));

    if (!request.has_value()) {
        std::cerr << "failed to send data: " << request.error().second << std::endl;
        connection.disconnect();
        std::exit(1);
    }

    std::cout << "waiting for response..." << std::endl;

    sleep(1);

    const auto response = connection.receive_available_buffer();
    if (get<EReceiveStatus>(response) == EReceiveStatus::SUCCESS
        || get<EReceiveStatus>(response) == EReceiveStatus::CONTINUE_RECEIVE) {
        std::cout << "received data: " << get<std::vector<std::byte> >(response).size() << " bytes" << std::endl;

        for (const auto& byte: get<std::vector<std::byte> >(response)) {
            std::cout << static_cast<char>(byte);
        }

        std::cout << std::endl;
        } else {
            std::cerr << "failed to receive data (" << NetworkConnection::stringify_receive_status(
                        get<EReceiveStatus>(response)) << "): "
                    << get<std::error_code>(response) << std::endl;

            for (const auto& byte: get<std::vector<std::byte> >(response)) {
                std::cout << static_cast<char>(byte);
            }

            std::cout << std::endl;
        }

    connection.disconnect();
    std::cout << "disconnected" << std::endl;
}