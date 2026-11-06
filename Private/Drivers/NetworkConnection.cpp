//
// Created by User on 27.10.2026.
//

#include "../../Public/Drivers/NetworkConnection.h"

#include <cstring>
#include <iostream>
#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdexcept>
#include <unistd.h>

#include <string>
#include <sys/types.h>
#include <netdb.h>

#include "../../Public/Utils/SpanUtils.h"

NetworkConnection::NetworkConnection(const ipv4_t ip, const port_t port)
    : ip_address(ip), port(port) {
    init();
}

NetworkConnection::NetworkConnection(const std::string& hostname, const port_t port) {
    const auto result = resolve_hostname(hostname, port);
    if (!result.has_value()) {
        throw std::invalid_argument("Failed to resolve hostname: " + hostname);
    }

    address = *result;
    init();
}

NetworkConnection::~NetworkConnection() {
    disconnect();
}

ipv4_t NetworkConnection::get_ip() const {
    return ip_address;
}

port_t NetworkConnection::get_port() const {
    return port;
}

bool NetworkConnection::is_connected() const {
    return connected;
}

NetworkConnection::EShutdownType NetworkConnection::is_shutdown() const {
    return shutdown_type;
}

size_t NetworkConnection::get_maximum_receive_buffer_size() const {
    return maximum_receive_buffer_size;
}

void NetworkConnection::start_connection() {
    if (!address.sin_family || !address.sin_port || !address.sin_addr.s_addr) {
        address = (sockaddr_in){
            .sin_family = AF_INET,
            .sin_port = htons(port),
            .sin_addr = {htonl(ip_address)},
        };
    }

    if (connect(socket_fd, (sockaddr*) &address, sizeof(address)) == -1) {
        perror("connect");
        throw std::runtime_error("Failed to connect");
    }

    connected = true;
    shutdown_type = EShutdownType::NONE;
}

void NetworkConnection::shutdown_connection(EShutdownType type) noexcept {
    if (type == EShutdownType::NONE)
        return;

    auto current = shutdown_type.load();
    EShutdownType next;
    do {
        if (current == type || current == EShutdownType::READ_SEND)
            return;

        if ((current == EShutdownType::READ && type == EShutdownType::SEND)
            || (current == EShutdownType::SEND && type == EShutdownType::READ))
            next = EShutdownType::READ_SEND;
        else
            next = type;
    } while (!shutdown_type.compare_exchange_weak(current, next));

    if (socket_fd >= 0) {
        shutdown(socket_fd, static_cast<int>(type));
    }
}

void NetworkConnection::disconnect() noexcept {
    connected = false;
    shutdown_connection(EShutdownType::READ_SEND);
    if (socket_fd >= 0) {
        close(socket_fd);
        socket_fd = -1;
    }
}

std::expected<void, std::pair<size_t, std::error_code> > NetworkConnection::send_data(
    const std::span<const std::byte>& data, const bool non_blocking) const {
    assert_can_send();

    if (data.empty()) {
        throw std::invalid_argument("Data span is empty");
    }

    if (non_blocking && !non_blocking_send_available()) {
        return std::unexpected<std::pair<size_t, std::error_code> >{
            {
                0, {EAGAIN, std::system_category()}
            }
        };
    }

    const ssize_t sent = send(
        socket_fd,
        &(*data.begin()),
        data.size_bytes(),
        non_blocking ? MSG_DONTWAIT : 0
    );

    if (sent == -1) {
        if (!non_blocking) {
            perror("send");

            return std::unexpected<std::pair<size_t, std::error_code> >{
                {
                    0, {errno, std::system_category()}
                }
            };
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            perror("send: Failed to send data in non-blocking mode");

            return std::unexpected<std::pair<size_t, std::error_code> >{
                {
                    0, {errno, std::system_category()}
                }
            };
        }

        perror("send");

        return std::unexpected<std::pair<size_t, std::error_code> >{
            {
                0, {errno, std::system_category()}
            }
        };
    }

    if (sent != data.size_bytes()) {
        return std::unexpected<std::pair<size_t, std::error_code> >{
            {
                sent, {}
            }
        };
    }

    return {};
}

std::tuple<size_t, NetworkConnection::EReceiveStatus, std::error_code>
NetworkConnection::receive(std::span<std::byte>& buffer, const bool non_blocking) {
    assert_can_read();

    if (buffer.size_bytes() == 0) {
        throw std::invalid_argument("Buffer span has 0 size");
    }

    const ssize_t received = recv(socket_fd, &(*buffer.begin()), buffer.size_bytes(), non_blocking ? MSG_DONTWAIT : 0);
    if (received == -1) {
        if (!non_blocking) {
            perror("recv");
            return {0, EReceiveStatus::ERROR, {errno, std::system_category()}};
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return {0, EReceiveStatus::NO_DATA_AVAILABLE, {}};
        }

        if (errno == EINTR) {
            return {0, EReceiveStatus::CONTINUE_RECEIVE, {}};
        }

        perror("recv");
        return {0, EReceiveStatus::ERROR, {errno, std::system_category()}};
    }

    if (received == 0) {
        shutdown_connection(EShutdownType::READ);
        return {0, EReceiveStatus::DISCONNECTED, {}};
    }

    return {static_cast<size_t>(received), EReceiveStatus::SUCCESS, {}};
}

std::tuple<std::vector<std::byte>, NetworkConnection::EReceiveStatus, std::error_code>
NetworkConnection::receive_available_buffer(const size_t default_buffer_size, const size_t minimal_buffer_size) {
    assert_can_read();

    if (!default_buffer_size || !minimal_buffer_size || default_buffer_size > maximum_receive_buffer_size) {
        throw std::invalid_argument("Invalid buffer sizes provided");
    }

    std::vector<std::byte> buffer;
    buffer.resize(default_buffer_size);

    size_t data_size = 0;

    while (true) {
        if (data_size == maximum_receive_buffer_size) {
            buffer.resize(data_size);
            return {buffer, EReceiveStatus::CONTINUE_RECEIVE, {}};
        }

        if (buffer.size() - data_size < minimal_buffer_size) {
            buffer.resize(buffer.size() + default_buffer_size > maximum_receive_buffer_size
                              ? maximum_receive_buffer_size
                              : buffer.size() + default_buffer_size);
        }

        auto span = Utils::vector_to_span(buffer);
        span = span.subspan(
            data_size,
            span.size_bytes() - data_size
        );

        const auto result = receive(span, true);
        switch (get<EReceiveStatus>(result)) {
            case EReceiveStatus::SUCCESS:
            case EReceiveStatus::CONTINUE_RECEIVE: {
                data_size += get<size_t>(result);
                break;
            }

            case EReceiveStatus::NO_DATA_AVAILABLE: {
                if (data_size) {
                    buffer.resize(data_size);
                    return {buffer, EReceiveStatus::SUCCESS, {}};
                }

                buffer.resize(0);
                buffer.shrink_to_fit();
                return {buffer, EReceiveStatus::NO_DATA_AVAILABLE, {}};
            }

            case EReceiveStatus::DISCONNECTED:
            case EReceiveStatus::ERROR: {
                buffer.resize(data_size);

                return {
                    buffer,
                    get<EReceiveStatus>(result),
                    get<EReceiveStatus>(result) == EReceiveStatus::ERROR
                        ? get<std::error_code>(result)
                        : std::error_code{}
                };
            }
        }
    }
}

bool NetworkConnection::data_available_to_read() const {
    try {
        assert_can_read();
    } catch (const std::runtime_error& e) {
        return false;
    }

    return poll_events(POLLIN, 0);
}

bool NetworkConnection::non_blocking_send_available() const {
    try {
        assert_can_send();
    } catch (const std::runtime_error& e) {
        return false;
    }

    return poll_events(POLLOUT, 0);
}

void NetworkConnection::wait_read_data() const {
    try {
        assert_can_read();
    } catch (const std::runtime_error& e) {
        perror("Failed to wait for read data: read unavailable");
        throw std::runtime_error(e.what());
    }

    poll_events(POLLIN, -1);
}

void NetworkConnection::wait_non_blocking_send() const {
    try {
        assert_can_send();
    } catch (const std::runtime_error& e) {
        perror("Failed to wait for non-blocking send: send unavailable");
        throw std::runtime_error(e.what());
    }

    poll_events(POLLOUT, -1);
}

bool NetworkConnection::is_valid_ipv4(const std::string& ip) {
    try {
        ip_to_ipv4(ip);
        return true;
    } catch (std::invalid_argument&) {
        return false;
    }
}

ipv4_t NetworkConnection::ip_to_ipv4(const std::string& ip) {
    if (ip.size() < 7 || ip.size() > 15) {
        throw std::invalid_argument("Invalid IP address: size must be between 7 and 15 characters");
    }

    ipv4_t ipv4 = 0;
    uint8_t octet_i = 0;
    unsigned int current_octet = 0;
    uint8_t digits_in_octet = 0;

    for (const char c: ip) {
        if (c == '.') {
            if (digits_in_octet == 0 || current_octet > 255 || octet_i >= 3) {
                throw std::invalid_argument("Invalid IP address: invalid format");
            }

            ipv4 = (ipv4 << 8) | current_octet;
            current_octet = 0;
            digits_in_octet = 0;
            octet_i++;
            continue;
        }

        if (c < '0' || c > '9') {
            throw std::invalid_argument("Invalid IP address: invalid format");
        }

        current_octet = current_octet * 10 + (c - '0');
        digits_in_octet++;

        if (current_octet > 255 || digits_in_octet > 3) {
            throw std::invalid_argument("Invalid IP address: invalid format");
        }
    }

    if (octet_i != 3 || digits_in_octet == 0 || current_octet > 255) {
        throw std::invalid_argument("Invalid IP address: invalid format");
    }

    ipv4 = (ipv4 << 8) | current_octet;

    return ipv4;
}

std::optional<sockaddr_in> NetworkConnection::resolve_hostname(const std::string& hostname, const port_t port) {
    addrinfo hints{};
    addrinfo* res = nullptr;

    // Configure hints for IPv4 TCP socket
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP

    const std::string port_str = std::to_string(port);

    // Perform DNS lookup
    int status = getaddrinfo(hostname.c_str(), port_str.c_str(), &hints, &res);
    if (status != 0) {
        std::cerr << "DNS lookup failed for " << hostname << ": " << gai_strerror(status) << std::endl;
        return std::nullopt;
    }

    // Copy the first resolved address into our output structure
    sockaddr_in out_addr{};
    std::memcpy(&out_addr, res->ai_addr, sizeof(sockaddr_in));

    // Clean up memory allocated by getaddrinfo
    freeaddrinfo(res);
    return out_addr;
}

std::string_view NetworkConnection::stringify_receive_status(const EReceiveStatus status) noexcept {
    switch (status) {
        case EReceiveStatus::SUCCESS:
            return "SUCCESS";
        case EReceiveStatus::CONTINUE_RECEIVE:
            return "CONTINUE_RECEIVE";
        case EReceiveStatus::NO_DATA_AVAILABLE:
            return "NO_DATA_AVAILABLE";
        case EReceiveStatus::DISCONNECTED:
            return "DISCONNECTED";
        case EReceiveStatus::ERROR:
            return "ERROR";
    }

    return "undefined status";
}

void NetworkConnection::init() {
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (socket_fd == -1) {
        perror("socket");
        throw std::runtime_error("Failed to create socket");
    }

    try {
        maximum_receive_buffer_size = socket_receive_buffer_max_size();
    } catch (const std::runtime_error& e) {
        std::cerr << e.what() << "\n";
        maximum_receive_buffer_size = MAXIMUM_RECEIVE_BUFFER_SIZE;
    }
}

void NetworkConnection::on_sigpipe() noexcept {
    disconnect();
}

void NetworkConnection::assert_can_read() const {
    if (!connected) {
        throw std::runtime_error("Not connected");
    }

    if (shutdown_type == EShutdownType::READ || shutdown_type == EShutdownType::READ_SEND) {
        throw std::runtime_error("Receiving on this connection is shutdown");
    }
}

void NetworkConnection::assert_can_send() const {
    if (!connected) {
        throw std::runtime_error("Not connected");
    }

    if (shutdown_type == EShutdownType::SEND || shutdown_type == EShutdownType::READ_SEND) {
        throw std::runtime_error("Sending on this connection is shutdown");
    }
}

bool NetworkConnection::poll_events(const short poll_events, const int timeout) const {
    pollfd pfd{
        .fd = socket_fd,
        .events = poll_events,
        .revents = 0
    };

    const int status = poll(&pfd, 1, timeout);

    if (status == -1) {
        perror("poll");
        throw std::runtime_error("poll failed");
    }

    return status == 1 && (pfd.revents & poll_events);
}

size_t NetworkConnection::socket_receive_buffer_max_size() const {
    int buffer_size = 0;
    socklen_t buffer_size_size = sizeof(int);

    if (getsockopt(socket_fd, SOL_SOCKET, SO_RCVBUF, &buffer_size, &buffer_size_size) == -1) {
        perror("getsockopt");
        throw std::runtime_error("Failed to get socket receive buffer size");
    }

    return static_cast<size_t>(buffer_size);
}
