#include <hatogin/net/tcp_listener.hpp>

#ifndef _WIN32
#  include <poll.h>
#endif

namespace hatogin::net {

TcpListener::~TcpListener() {
    close();
}

bool TcpListener::listen(std::uint16_t port) {
    close();

    handle_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (handle_ == invalid_socket) {
        return false;
    }

    const int reuse = 1;
#ifdef _WIN32
    const auto* opt = reinterpret_cast<const char*>(&reuse); // NOLINT
    (void)setsockopt(handle_, SOL_SOCKET, SO_REUSEADDR, opt, sizeof(reuse));
#else
    (void)setsockopt(handle_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    const auto* bind_addr = reinterpret_cast<const sockaddr*>(&addr); // NOLINT
    if (::bind(handle_, bind_addr, sizeof(addr)) != 0) {
        close();
        return false;
    }

    if (::listen(handle_, SOMAXCONN) != 0) {
        close();
        return false;
    }

    sockaddr_in bound{};
#ifdef _WIN32
    int bound_len = sizeof(bound);
#else
    socklen_t bound_len = sizeof(bound);
#endif
    auto* bound_addr = reinterpret_cast<sockaddr*>(&bound); // NOLINT
    if (::getsockname(handle_, bound_addr, &bound_len) == 0) {
        port_ = ntohs(bound.sin_port);
    } else {
        port_ = port;
    }

    return true;
}

std::uint16_t TcpListener::bound_port() const {
    return port_;
}

std::optional<TcpSocket> TcpListener::accept_with_timeout_ms(int timeout_ms) const {
    if (handle_ == invalid_socket) {
        return std::nullopt;
    }

#ifdef _WIN32
    WSAPOLLFD pfd{};
    pfd.fd = handle_;
    pfd.events = POLLRDNORM;
    const int ready = WSAPoll(&pfd, 1, timeout_ms);
#else
    pollfd pfd{};
    pfd.fd = handle_;
    pfd.events = POLLIN;
    const int ready = ::poll(&pfd, 1, timeout_ms);
#endif
    if (ready <= 0) {
        return std::nullopt;
    }

    const socket_handle client = ::accept(handle_, nullptr, nullptr);
    if (client == invalid_socket) {
        return std::nullopt;
    }
    return TcpSocket{client};
}

void TcpListener::close() {
    if (handle_ != invalid_socket) {
#ifdef _WIN32
        closesocket(handle_);
#else
        ::close(handle_);
#endif
        handle_ = invalid_socket;
    }
    port_ = 0;
}

} // namespace hatogin::net
