#include <csignal>
#include <filesystem>
#include <iostream>
#include <ostream>

#include "Public/Bot.h"
#include "Public/Utils/Filesystem.h"
#include "Public/Utils/Signals.h"

int main() {
    static volatile sig_atomic_t signal_stop_flag = 0;
    auto handler = [](int) {
        signal_stop_flag = 1;
    };

    bool signal_handlers_registered = true;
    signal_handlers_registered &= Utils::register_signal_handler(SIGINT, handler);
    signal_handlers_registered &= Utils::register_signal_handler(SIGTERM, handler);
    signal_handlers_registered &= Utils::register_signal_handler(SIGQUIT, handler);
    signal_handlers_registered &= Utils::register_signal_handler(SIGPIPE, handler);

    if (!signal_handlers_registered) {
        std::cerr << "Failed to register signal handlers\n";
        std::exit(1);
    }

    const std::filesystem::path log_file_path = Utils::make_connection_log_path();
    Bot bot({
        .hostname = "irc.libera.chat",
        .nick = "tsproggg_irc_bot",
        .user = "tsproggg_irc_bot",
        .realname = "tsproggg_irc_bot",
        .channel = "#test",
        .port = 6667
    }, log_file_path);

    bot.start();
    bot.register_bot([] { return signal_stop_flag != 0; });

    while (!signal_stop_flag && !bot.is_stopped()) {
        // sleep since no execution is done in this thread
       std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if (signal_stop_flag) {
        bot.on_sigint_sigpipe();
    } else {
        bot.stop();
    }

    return 0;
}
