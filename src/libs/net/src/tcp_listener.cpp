#include <hatogin/net/tcp_listener.hpp>

#if !defined(_WIN32)
#  include <sys/select.h>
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
    setsockopt(handle_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse),
               sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (::bind(handle_, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0) {
        close();
        return false;
    }

    if (::listen(handle_, SOMAXCONN) != 0) {
        close();
        return false;
    }

    return true;
}

std::optional<TcpSocket> TcpListener::accept_with_timeout_ms(int timeout_ms) const {
    if (handle_ == invalid_socket) {
        return std::nullopt;
    }

    fd_set read_set{};
    FD_ZERO(&read_set);
    FD_SET(handle_, &read_set);

    timeval tv{};
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

#if defined(_WIN32)
    const int nfds = 0;
#else
    const int nfds = handle_ + 1;
#endif
    const int ready = ::select(nfds, &read_set, nullptr, nullptr, &tv);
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
#if defined(_WIN32)
        closesocket(handle_);
#else
        ::close(handle_);
#endif
        handle_ = invalid_socket;
    }
}

} // namespace hatogin::net
