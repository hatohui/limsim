#include <hatogin/net/socket_init.hpp>

namespace hatogin::net {

#ifdef _WIN32
SocketGuard::SocketGuard() {
    WSADATA data{};
    ok_ = (WSAStartup(MAKEWORD(2, 2), &data) == 0);
}
#else
SocketGuard::SocketGuard() : ok_(true) {}
#endif

SocketGuard::~SocketGuard() {
#ifdef _WIN32
    if (ok_) {
        WSACleanup();
    }
#endif
}

} // namespace hatogin::net
