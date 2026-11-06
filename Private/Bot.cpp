//
// Created by User on 03.11.2026.
//

#include "../Public/Bot.h"

#include <iostream>

Bot::Bot(const IrcConnectionInitInfo& connection_info, const std::filesystem::path& log_file_path)
    : connection_info(connection_info) {
    try {
        connection = std::make_unique<NetworkConnection>(connection_info.hostname, connection_info.port);

        connection->start_connection();

        main_executor = std::make_unique<MainExecutor>(
            connection_info.nick,
            connection_info.channel,
            connection,
            std::make_unique<Logger>(log_file_path),
            [&] {
                registration_received();
            },
            [&](const bool join_res) {
                join_result(join_res);
            }
        );
    } catch (std::exception& e) {
        std::cerr << e.what() << "\n";
        throw;
    }

    receive_executor = std::make_unique<ReceiveExecutor>(
        connection,
        [&](Irc::ParsedIrcMessage&& msg) {
            main_executor->add_parsed_message(std::move(msg));
        }
    );

}

void Bot::registration_received() {
    registered = true;
}

void Bot::join_result(const bool join_res) {
    if (!join_res) {
        stopped = true;
    }

    joined = join_res;
}

Bot::~Bot() {
    stop();
}

void Bot::start() {
    if (stopped || started.exchange(true)) {
        return;
    }

    try {
        main_thread = std::thread([this] {
            try {
                main_executor->execute();
            } catch (const std::exception& e) {
                if (!stopped) {
                    std::cerr << "Main executor stopped: " << e.what() << '\n';
                    stopped = true;
                }
            }
        });

        receive_thread = std::thread([this] {
            try {
                receive_executor->execute();
            } catch (const std::exception& e) {
                if (!stopped) {
                    std::cerr << "Receive executor stopped: " << e.what() << '\n';
                    stopped = true;
                }
            }
        });
    } catch (...) {
        stop();
        throw;
    }
}

void Bot::stop() {
    const bool first_stop = !stopped.exchange(true);
    main_executor->stop();

    if (main_thread.joinable()) {
        main_thread.join();
    }

    // Let the main executor send QUIT before shutting down the socket. If it
    // was never started, send QUIT here instead.
    try {
        main_executor->send_quit_if_needed();
    } catch (const std::exception& e) {
        std::cerr << "Failed to send IRC QUIT: " << e.what() << '\n';
    }

    receive_executor->stop();

    // Wake the receiver blocked in poll(); close the descriptor after it exits.
    connection->shutdown_connection(NetworkConnection::EShutdownType::READ_SEND);

    if (receive_thread.joinable()) {
        receive_thread.join();
    }

    connection->disconnect();

    if (first_stop) {
        std::cout << "Bot is stopped, connection closed\n";
    }
}

bool Bot::is_stopped() const {
    return stopped;
}

void Bot::on_sigint_sigpipe() {
    stop();
    std::cout << "SIGINT/SIGTERM/SIGQUIT/SIGPIPE arrived, quiting" << std::endl;
}

void Bot::register_bot(const std::function<bool()>& stop_requested) {
    main_executor->queue_send(Irc::nick(connection_info.nick));
    main_executor->queue_send(Irc::user(connection_info.user, connection_info.realname));

    while (!registered && !stopped && !stop_requested()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if (stop_requested() || !registered || stopped) {
        stop();
        return;
    }

    main_executor->queue_send(Irc::join(connection_info.channel));

    while (!joined && !stopped && !stop_requested()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if (stop_requested() || !joined || stopped) {
        stop();
    }
}
