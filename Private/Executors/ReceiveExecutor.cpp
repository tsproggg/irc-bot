//
// Created by User on 03.11.2026.
//

#include <utility>

#include "../../Public/Executors/ReceiveExecutor.h"

#include <iostream>

ReceiveExecutor::ReceiveExecutor(std::shared_ptr<NetworkConnection> connection,
                                 std::function<void(Irc::ParsedIrcMessage&&)> transfer_received_message)
    : connection(std::move(connection)),
      transfer_received_message(std::move(transfer_received_message)) {
}

void ReceiveExecutor::execute() {
    while (connection->is_connected() && !stopped) {
        connection->wait_read_data();

        auto [bytes_received, status, err] = connection->receive_available_buffer();

        switch (status) {
            case EReceiveStatus::SUCCESS:
            case EReceiveStatus::CONTINUE_RECEIVE: {
                std::string str{bytes_received.begin(), bytes_received.end()};
                auto messages = Irc::split_irc_messages(str);

                if (!incomplete_message.empty() && !messages.empty()) {
                    messages[0] = incomplete_message.append(messages[0]);
                    incomplete_message.clear();
                }

                for (const auto& message: messages) {
                    if (Irc::is_full_message(message)) {
                        try {
                            transfer_received_message(Irc::parse_irc_message(std::string(message)));
                        } catch (const std::exception& e) {
                            std::cerr << "\nError while parsing IRC message: \n" << e.what() << std::endl;
                            std::cout << "[FAILED TO PARSE]: " << message << std::endl;
                        }

                    }
                }

                if (!Irc::is_full_message(messages.back())) {
                    incomplete_message = messages.back();
                }

                break;
            }
            case EReceiveStatus::DISCONNECTED: {
                stop();
                throw std::runtime_error("Peer transmitter disconnected");
            }
            case EReceiveStatus::ERROR: {
                switch (err.value()) {
                    case EINTR:
                    case EAGAIN:
                        break;
                    case ECONNRESET:
                        stop();
                        throw std::runtime_error("Peer transmitter disconnected");
                    default:
                        throw std::runtime_error("Server receiver error: " + err.message());
                }
                break;
            }
            case EReceiveStatus::NO_DATA_AVAILABLE: {
                break;
            }
        }
    }
}

void ReceiveExecutor::stop() {
    stopped = true;
}
