#pragma once

#include <hatogin/net/socket_init.hpp>
#include <hatogin/net/tcp_socket.hpp>

#include <cstdint>
#include <optional>

namespace hatogin::net {

class TcpListener {
  public:
    TcpListener() = default;
    ~TcpListener();

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    TcpListener(TcpListener&&) = delete;
    TcpListener& operator=(TcpListener&&) = delete;

    bool listen(std::uint16_t port);
    [[nodiscard]] std::uint16_t bound_port() const;
    [[nodiscard]] std::optional<TcpSocket> accept_with_timeout_ms(int timeout_ms) const;
    void close();

  private:
    socket_handle handle_ = invalid_socket;
    std::uint16_t port_ = 0;
};

} // namespace hatogin::net
