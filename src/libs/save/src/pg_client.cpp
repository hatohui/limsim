#include <hatogin/save/pg_client.hpp>

#include <array>
#include <cstddef>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <netdb.h>
#  include <sys/socket.h>
#  include <unistd.h>
#endif

namespace hatogin::save {

namespace {

#ifdef _WIN32
using native_socket = SOCKET;
inline constexpr native_socket invalid_fd = INVALID_SOCKET;
#else
using native_socket = int;
inline constexpr native_socket invalid_fd = -1;
#endif

void close_fd(native_socket fd) {
    if (fd == invalid_fd) {
        return;
    }
#ifdef _WIN32
    closesocket(fd);
#else
    ::close(fd);
#endif
}

void append_be32(std::vector<char>& out, std::uint32_t value) {
    out.push_back(static_cast<char>((value >> 24U) & 0xFFU));
    out.push_back(static_cast<char>((value >> 16U) & 0xFFU));
    out.push_back(static_cast<char>((value >> 8U) & 0xFFU));
    out.push_back(static_cast<char>(value & 0xFFU));
}

std::uint32_t read_be32(const char* data) {
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(data[0])) << 24U) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(data[1])) << 16U) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(data[2])) << 8U) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(data[3]));
}

std::uint16_t read_be16(const char* data) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(static_cast<unsigned char>(data[0])) << 8U) |
        static_cast<std::uint16_t>(static_cast<unsigned char>(data[1])));
}

void append_cstring(std::vector<char>& out, const std::string& text) {
    out.insert(out.end(), text.begin(), text.end());
    out.push_back('\0');
}

std::vector<std::string> parse_data_row(const std::vector<char>& payload) {
    std::vector<std::string> row;
    if (payload.size() < 2) {
        return row;
    }

    const std::uint16_t cols = read_be16(payload.data());
    std::size_t offset = 2;
    row.reserve(cols);

    for (std::uint16_t i = 0; i < cols && offset + 4 <= payload.size(); ++i) {
        const auto len = static_cast<std::int32_t>(read_be32(payload.data() + offset));
        offset += 4;
        if (len < 0) {
            row.emplace_back();
            continue;
        }
        const auto ulen = static_cast<std::size_t>(len);
        if (offset + ulen > payload.size()) {
            break;
        }
        row.emplace_back(payload.data() + offset, ulen);
        offset += ulen;
    }

    return row;
}

} // namespace

PgClient::~PgClient() {
    close();
}

bool PgClient::is_connected() const {
    return connected_;
}

bool PgClient::connect(const PgConfig& config) {
    close();

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = nullptr;
    const std::string port_str = std::to_string(config.port);
    if (getaddrinfo(config.host.c_str(), port_str.c_str(), &hints, &result) != 0) {
        return false;
    }

    native_socket fd = invalid_fd;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd == invalid_fd) {
            continue;
        }
#ifdef _WIN32
        const int connected = ::connect(fd, rp->ai_addr, static_cast<int>(rp->ai_addrlen));
#else
        const int connected = ::connect(fd, rp->ai_addr, rp->ai_addrlen);
#endif
        if (connected == 0) {
            break;
        }
        close_fd(fd);
        fd = invalid_fd;
    }
    freeaddrinfo(result);

    if (fd == invalid_fd) {
        return false;
    }

    handle_ = static_cast<std::uintptr_t>(fd);
    connected_ = true;

    if (!send_startup(config)) {
        close();
        return false;
    }

    char type = 0;
    std::vector<char> payload;
    while (read_frame(type, payload)) {
        if (type == 'R' && payload.size() >= 4) {
            const std::uint32_t auth_type = read_be32(payload.data());
            if (auth_type == 3U && !send_password(config.password)) {
                close();
                return false;
            }
            if (auth_type != 0U && auth_type != 3U) {
                close();
                return false;
            }
        } else if (type == 'E') {
            close();
            return false;
        } else if (type == 'Z') {
            return true;
        }
    }

    close();
    return false;
}

PgQueryResult PgClient::query(const std::string& sql) {
    PgQueryResult result;
    if (!connected_) {
        return result;
    }

    std::vector<char> msg;
    msg.push_back('Q');
    append_be32(msg, static_cast<std::uint32_t>(4 + sql.size() + 1));
    append_cstring(msg, sql);

    if (!send_all(msg.data(), msg.size())) {
        close();
        return result;
    }

    result.ok = true;
    char type = 0;
    std::vector<char> payload;
    while (read_frame(type, payload)) {
        if (type == 'D') {
            result.rows.push_back(parse_data_row(payload));
        } else if (type == 'E') {
            result.ok = false;
        } else if (type == 'Z') {
            return result;
        }
    }

    close();
    result.ok = false;
    return result;
}

void PgClient::close() {
    if (connected_) {
        const std::array<char, 5> terminate = {'X', 0, 0, 0, 4};
        (void)send_all(terminate.data(), terminate.size());
        close_fd(static_cast<native_socket>(handle_));
        handle_ = 0;
        connected_ = false;
    }
}

bool PgClient::send_all(const char* data, std::size_t size) const {
    const auto fd = static_cast<native_socket>(handle_);
    std::size_t sent_total = 0;
    while (sent_total < size) {
#ifdef _WIN32
        const auto chunk = static_cast<int>(size - sent_total);
#else
        const std::size_t chunk = size - sent_total;
#endif
        const auto sent = ::send(fd, data + sent_total, chunk, 0);
        if (sent <= 0) {
            return false;
        }
        sent_total += static_cast<std::size_t>(sent);
    }
    return true;
}

bool PgClient::recv_exact(char* buffer, std::size_t size) const {
    const auto fd = static_cast<native_socket>(handle_);
    std::size_t received_total = 0;
    while (received_total < size) {
#ifdef _WIN32
        const auto chunk = static_cast<int>(size - received_total);
#else
        const std::size_t chunk = size - received_total;
#endif
        const auto got = ::recv(fd, buffer + received_total, chunk, 0);
        if (got <= 0) {
            return false;
        }
        received_total += static_cast<std::size_t>(got);
    }
    return true;
}

bool PgClient::send_startup(const PgConfig& config) const {
    std::vector<char> body;
    append_be32(body, 196608U);
    append_cstring(body, "user");
    append_cstring(body, config.user);
    append_cstring(body, "database");
    append_cstring(body, config.database);
    body.push_back('\0');

    std::vector<char> msg;
    append_be32(msg, static_cast<std::uint32_t>(4 + body.size()));
    msg.insert(msg.end(), body.begin(), body.end());
    return send_all(msg.data(), msg.size());
}

bool PgClient::send_password(const std::string& password) const {
    std::vector<char> msg;
    msg.push_back('p');
    append_be32(msg, static_cast<std::uint32_t>(4 + password.size() + 1));
    append_cstring(msg, password);
    return send_all(msg.data(), msg.size());
}

bool PgClient::read_frame(char& type, std::vector<char>& payload) const {
    std::array<char, 5> header{};
    if (!recv_exact(header.data(), header.size())) {
        return false;
    }

    type = header[0];
    const std::uint32_t length = read_be32(header.data() + 1);
    if (length < 4U) {
        return false;
    }

    payload.resize(length - 4U);
    if (payload.empty()) {
        return true;
    }
    return recv_exact(payload.data(), payload.size());
}

} // namespace hatogin::save
