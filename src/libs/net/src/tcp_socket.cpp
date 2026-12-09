#include <hatogin/net/tcp_socket.hpp>

#include <array>
#include <cerrno>
#include <string>

#ifndef _WIN32
#  include <sys/time.h>
#endif

namespace hatogin::net {

namespace {

void close_raw_socket(socket_handle handle) {
    if (handle == invalid_socket) {
        return;
    }
#ifdef _WIN32
    closesocket(handle);
#else
    ::close(handle);
#endif
}

bool is_timeout_error() {
#ifdef _WIN32
    return WSAGetLastError() == WSAETIMEDOUT;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

} // namespace

TcpSocket::TcpSocket(socket_handle handle) : handle_(handle) {}

TcpSocket::~TcpSocket() {
    close();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : handle_(other.handle_), read_buffer_(std::move(other.read_buffer_)) {
    other.handle_ = invalid_socket;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        handle_ = other.handle_;
        read_buffer_ = std::move(other.read_buffer_);
        other.handle_ = invalid_socket;
    }
    return *this;
}

std::optional<TcpSocket> TcpSocket::connect(const std::string& host, std::uint16_t port) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = nullptr;
    const std::string port_str = std::to_string(port);
    if (getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result) != 0) {
        return std::nullopt;
    }

    socket_handle sock = invalid_socket;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == invalid_socket) {
            continue;
        }
#ifdef _WIN32
        const int connected = ::connect(sock, rp->ai_addr, static_cast<int>(rp->ai_addrlen));
#else
        const int connected = ::connect(sock, rp->ai_addr, rp->ai_addrlen);
#endif
        if (connected == 0) {
            break;
        }
        close_raw_socket(sock);
        sock = invalid_socket;
    }

    freeaddrinfo(result);
    if (sock == invalid_socket) {
        return std::nullopt;
    }
    return TcpSocket{sock};
}

bool TcpSocket::set_recv_timeout_ms(int timeout_ms) const {
    if (!is_open()) {
        return false;
    }
#ifdef _WIN32
    const auto tv = static_cast<DWORD>(timeout_ms);
    return setsockopt(handle_, SOL_SOCKET, SO_RCVTIMEO,
                      reinterpret_cast<const char*>(
                          &tv), // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)
                      sizeof(tv)) == 0;
#else
    timeval tv{};
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    return setsockopt(handle_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == 0;
#endif
}

bool TcpSocket::send_all(const char* data, std::size_t size) const {
    if (!is_open()) {
        return false;
    }
    std::size_t sent_total = 0;
    while (sent_total < size) {
#ifdef _WIN32
        const auto chunk = static_cast<int>(size - sent_total);
#else
        const std::size_t chunk = size - sent_total;
#endif
        const auto sent = ::send(handle_, data + sent_total, chunk, 0);
        if (sent <= 0) {
            return false;
        }
        sent_total += static_cast<std::size_t>(sent);
    }
    return true;
}

bool TcpSocket::send_all(std::string_view text) const {
    return send_all(text.data(), text.size());
}

bool TcpSocket::recv_exact(char* buffer, std::size_t size) const {
    if (!is_open()) {
        return false;
    }
    std::size_t received_total = 0;
    while (received_total < size) {
#ifdef _WIN32
        const auto chunk = static_cast<int>(size - received_total);
#else
        const std::size_t chunk = size - received_total;
#endif
        const auto got = ::recv(handle_, buffer + received_total, chunk, 0);
        if (got <= 0) {
            return false;
        }
        received_total += static_cast<std::size_t>(got);
    }
    return true;
}

read_status TcpSocket::read_line(std::string& out) {
    if (!is_open()) {
        return read_status::closed;
    }

    while (true) {
        const auto newline_pos = read_buffer_.find('\n');
        if (newline_pos != std::string::npos) {
            out = read_buffer_.substr(0, newline_pos);
            read_buffer_.erase(0, newline_pos + 1);
            if (!out.empty() && out.back() == '\r') {
                out.pop_back();
            }
            return read_status::ok;
        }

        std::array<char, 512> chunk{};
#ifdef _WIN32
        const auto got = ::recv(handle_, chunk.data(), static_cast<int>(chunk.size()), 0);
#else
        const auto got = ::recv(handle_, chunk.data(), chunk.size(), 0);
#endif
        if (got == 0) {
            return read_status::closed;
        }
        if (got < 0) {
            return is_timeout_error() ? read_status::timeout : read_status::closed;
        }
        read_buffer_.append(chunk.data(), static_cast<std::size_t>(got));
    }
}

void TcpSocket::close() {
    if (handle_ != invalid_socket) {
        close_raw_socket(handle_);
        handle_ = invalid_socket;
    }
    read_buffer_.clear();
}

} // namespace hatogin::net
