#pragma once

#include <hatogin/net/socket_init.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace hatogin::net {

enum class read_status : std::uint8_t {
    ok,
    timeout,
    closed,
};

class TcpSocket {
  public:
    TcpSocket() = default;
    explicit TcpSocket(socket_handle handle);
    ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    static std::optional<TcpSocket> connect(const std::string& host, std::uint16_t port);

    [[nodiscard]] bool is_open() const {
        return handle_ != invalid_socket;
    }

    [[nodiscard]] bool set_recv_timeout_ms(int timeout_ms) const;
    bool send_all(const char* data, std::size_t size) const;
    [[nodiscard]] bool send_all(std::string_view text) const;
    bool recv_exact(char* buffer, std::size_t size) const;
    read_status read_line(std::string& out);

    void close();

  private:
    socket_handle handle_ = invalid_socket;
    std::string read_buffer_;
};

} // namespace hatogin::net
