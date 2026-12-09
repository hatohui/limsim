#include <hatogin/net/socket_init.hpp>

namespace hatogin::net {

SocketGuard::SocketGuard() {
#if defined(_WIN32)
    WSADATA data{};
    ok_ = (WSAStartup(MAKEWORD(2, 2), &data) == 0);
#else
    ok_ = true;
#endif
}

SocketGuard::~SocketGuard() {
#if defined(_WIN32)
    if (ok_) {
        WSACleanup();
    }
#endif
}

} // namespace hatogin::net
