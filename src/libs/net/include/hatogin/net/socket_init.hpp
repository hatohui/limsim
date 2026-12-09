#pragma once

#include <cstdint>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <netdb.h>
#  include <netinet/in.h>
#  include <sys/socket.h>
#  include <unistd.h>
#endif

namespace hatogin::net {

#ifdef _WIN32
using socket_handle = SOCKET;
inline constexpr socket_handle invalid_socket = INVALID_SOCKET;
#else
using socket_handle = int;
inline constexpr socket_handle invalid_socket = -1;
#endif

class SocketGuard {
  public:
    SocketGuard();
    ~SocketGuard();

    SocketGuard(const SocketGuard&) = delete;
    SocketGuard& operator=(const SocketGuard&) = delete;
    SocketGuard(SocketGuard&&) = delete;
    SocketGuard& operator=(SocketGuard&&) = delete;

    [[nodiscard]] bool ok() const {
        return ok_;
    }

  private:
    bool ok_ = false;
};

} // namespace hatogin::net
