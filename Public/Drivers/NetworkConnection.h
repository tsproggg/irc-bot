//
// Created by User on 27.10.2026.
//


#pragma once

#include <arpa/inet.h>
#include <atomic>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <system_error>
#include <tuple>
#include <vector>

#include "../../Private/Config.h"
#include "../Types/Aliases.h"

class NetworkConnection {
public:
    enum class EShutdownType : uint8_t {
        READ = 0,
        SEND,
        READ_SEND,
        NONE
    };

    enum class EReceiveStatus : uint8_t {
        SUCCESS, // data received
        ERROR, // error
        DISCONNECTED, // opposite client disconnected
        NO_DATA_AVAILABLE, // no data available
        CONTINUE_RECEIVE // buffer is full, continue receiving using a new call
    };

private:
    ipv4_t ip_address{};
    port_t port{};
    std::atomic_bool connected = false;
    std::atomic<EShutdownType> shutdown_type = EShutdownType::NONE;

    fd_t socket_fd = -1;
    size_t maximum_receive_buffer_size = MAXIMUM_RECEIVE_BUFFER_SIZE;
    sockaddr_in address{};

public:
    NetworkConnection(ipv4_t ip, port_t port);
    NetworkConnection(const std::string& hostname, port_t port);

    NetworkConnection(const NetworkConnection&) = delete;
    NetworkConnection& operator=(const NetworkConnection&) = delete;

    NetworkConnection(NetworkConnection&&) = delete;
    NetworkConnection& operator=(NetworkConnection&&) = delete;

    ~NetworkConnection();

    [[nodiscard]] ipv4_t get_ip() const;
    [[nodiscard]] port_t get_port() const;
    [[nodiscard]] bool is_connected() const;
    [[nodiscard]] EShutdownType is_shutdown() const;
    [[nodiscard]] size_t get_maximum_receive_buffer_size() const;

    void start_connection();
    void shutdown_connection(EShutdownType type) noexcept;
    void disconnect() noexcept;

    void on_sigpipe() noexcept;
    /**
    * @return
    * - If data send: void
    * - If data partially sent: sent length + empty std::error_code
    * - If error: 0 and std::error_code
    */
    [[nodiscard]] std::expected<void, std::pair<size_t, std::error_code> >
    send_data(const std::span<const std::byte>& data, bool non_blocking = false) const;

    [[nodiscard]] std::tuple<size_t, EReceiveStatus, std::error_code>
    receive(std::span<std::byte>& buffer, bool non_blocking = false);

    [[nodiscard]] std::tuple<std::vector<std::byte>, EReceiveStatus, std::error_code>
    receive_available_buffer(size_t default_buffer_size = DEFAULT_RECEIVE_BUFFER_SIZE,
                             size_t minimal_buffer_size = MINIMAL_RECEIVE_BUFFER_SIZE);

    void wait_read_data() const;
    void wait_non_blocking_send() const;

    [[nodiscard]] bool data_available_to_read() const;
    [[nodiscard]] bool non_blocking_send_available() const;

    [[nodiscard]] static bool is_valid_ipv4(const std::string& ip);
    [[nodiscard]] static ipv4_t ip_to_ipv4(const std::string& ip);

    [[nodiscard]] static std::optional<sockaddr_in> resolve_hostname(const std::string& hostname, port_t port);

    [[nodiscard]] static std::string_view stringify_receive_status(EReceiveStatus status) noexcept;

private:
    void init();
    void assert_can_read() const;
    void assert_can_send() const;

    [[nodiscard]] bool poll_events(short poll_events, int timeout) const;

    [[nodiscard]] size_t socket_receive_buffer_max_size() const;
};

using EReceiveStatus = NetworkConnection::EReceiveStatus;
