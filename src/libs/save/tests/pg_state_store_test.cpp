#include <hatogin/save/pg_client.hpp>
#include <hatogin/save/pg_state_store.hpp>

#include <doctest/doctest.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <netinet/in.h>
#  include <sys/socket.h>
#  include <unistd.h>
#endif

namespace {

#ifdef _WIN32
using sock_t = SOCKET;
inline constexpr sock_t bad_sock = INVALID_SOCKET;
#else
using sock_t = int;
inline constexpr sock_t bad_sock = -1;
#endif

struct TestSocketEnv {
    TestSocketEnv() {
#ifdef _WIN32
        WSADATA data{};
        (void)WSAStartup(MAKEWORD(2, 2), &data);
#endif
    }
    ~TestSocketEnv() {
#ifdef _WIN32
        WSACleanup();
#endif
    }
};

void close_sock(sock_t fd) {
    if (fd == bad_sock) {
        return;
    }
#ifdef _WIN32
    closesocket(fd);
#else
    ::close(fd);
#endif
}

bool send_buf(sock_t fd, const std::vector<char>& buf) {
    std::size_t off = 0;
    while (off < buf.size()) {
#ifdef _WIN32
        const int n = ::send(fd, buf.data() + off, static_cast<int>(buf.size() - off), 0);
#else
        const auto n = ::send(fd, buf.data() + off, buf.size() - off, 0);
#endif
        if (n <= 0) {
            return false;
        }
        off += static_cast<std::size_t>(n);
    }
    return true;
}

bool recv_buf(sock_t fd, char* dst, std::size_t size) {
    std::size_t off = 0;
    while (off < size) {
#ifdef _WIN32
        const int n = ::recv(fd, dst + off, static_cast<int>(size - off), 0);
#else
        const auto n = ::recv(fd, dst + off, size - off, 0);
#endif
        if (n <= 0) {
            return false;
        }
        off += static_cast<std::size_t>(n);
    }
    return true;
}

void push_be32(std::vector<char>& out, std::uint32_t v) {
    out.push_back(static_cast<char>((v >> 24U) & 0xFFU));
    out.push_back(static_cast<char>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<char>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<char>(v & 0xFFU));
}

void push_be16(std::vector<char>& out, std::uint16_t v) {
    out.push_back(static_cast<char>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<char>(v & 0xFFU));
}

std::uint32_t get_be32(const char* p) {
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(p[0])) << 24U) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(p[1])) << 16U) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(p[2])) << 8U) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(p[3]));
}

std::vector<char> make_frame(char type, const std::vector<char>& payload) {
    std::vector<char> frame;
    frame.push_back(type);
    push_be32(frame, static_cast<std::uint32_t>(4 + payload.size()));
    frame.insert(frame.end(), payload.begin(), payload.end());
    return frame;
}

std::vector<char> make_auth_frame(std::uint32_t auth_code) {
    std::vector<char> p;
    push_be32(p, auth_code);
    return make_frame('R', p);
}

std::vector<char> make_ready_frame() {
    return make_frame('Z', {'I'});
}

std::vector<char> make_data_row(const std::vector<std::optional<std::string>>& cols) {
    std::vector<char> p;
    push_be16(p, static_cast<std::uint16_t>(cols.size()));
    for (const auto& col : cols) {
        if (!col.has_value()) {
            push_be32(p, 0xFFFFFFFFU);
            continue;
        }
        push_be32(p, static_cast<std::uint32_t>(col->size()));
        p.insert(p.end(), col->begin(), col->end());
    }
    return make_frame('D', p);
}

bool read_startup(sock_t fd) {
    std::array<char, 4> len_buf{};
    if (!recv_buf(fd, len_buf.data(), 4)) {
        return false;
    }
    const std::uint32_t total = get_be32(len_buf.data());
    if (total < 4) {
        return false;
    }
    std::vector<char> body(total - 4);
    return recv_buf(fd, body.data(), body.size());
}

bool read_client_msg(sock_t fd, char& type, std::string& body) {
    std::array<char, 5> hdr{};
    if (!recv_buf(fd, hdr.data(), 5)) {
        return false;
    }
    type = hdr[0];
    const std::uint32_t len = get_be32(hdr.data() + 1);
    if (len < 4) {
        return false;
    }
    body.resize(len - 4);
    if (body.empty()) {
        return true;
    }
    return recv_buf(fd, body.data(), body.size());
}

class MockPgServer {
  public:
    using Handler = std::function<void(sock_t)>;

    explicit MockPgServer(Handler handler) : handler_(std::move(handler)) {
        listen_fd_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0;
        (void)::bind(listen_fd_,
                     reinterpret_cast<const sockaddr*>(&addr), // NOLINT
                     sizeof(addr));
        (void)::listen(listen_fd_, 4);
        sockaddr_in bound{};
#ifdef _WIN32
        int blen = sizeof(bound);
#else
        socklen_t blen = sizeof(bound);
#endif
        (void)::getsockname(listen_fd_,
                            reinterpret_cast<sockaddr*>(&bound), // NOLINT
                            &blen);
        port_ = ntohs(bound.sin_port);
        worker_ = std::thread([this]() {
            const sock_t client = ::accept(listen_fd_, nullptr, nullptr);
            if (client != bad_sock) {
                handler_(client);
                close_sock(client);
            }
        });
    }

    ~MockPgServer() {
        close_sock(listen_fd_);
        if (worker_.joinable()) {
            worker_.join();
        }
    }

    [[nodiscard]] std::uint16_t port() const {
        return port_;
    }

  private:
    Handler handler_;
    sock_t listen_fd_ = bad_sock;
    std::uint16_t port_ = 0;
    std::thread worker_;
};

} // namespace

TEST_CASE("pg state store connects, saves, and loads via wire protocol") {
    const TestSocketEnv env;

    MockPgServer server([](sock_t fd) {
        if (!read_startup(fd)) {
            return;
        }
        // Exercise cleartext password auth (code 3) then AuthOk (0) + ReadyForQuery ('Z').
        (void)send_buf(fd, make_auth_frame(3U));
        char type = 0;
        std::string body;
        if (!read_client_msg(fd, type, body) || type != 'p') {
            return;
        }
        (void)send_buf(fd, make_auth_frame(0U));
        (void)send_buf(fd, make_ready_frame());

        int query_idx = 0;
        while (read_client_msg(fd, type, body)) {
            if (type == 'X') {
                break;
            }
            if (type == 'Q') {
                ++query_idx;
                if (body.find("SELECT ") != std::string::npos) {
                    (void)send_buf(fd, make_data_row({"42", "700", "1.25", "2.5", "-0.5", "t"}));
                }
                (void)send_buf(fd, make_frame('C', {'O', 'K', '\0'}));
                (void)send_buf(fd, make_ready_frame());
            }
        }
    });

    hatogin::save::PgConfig cfg;
    cfg.host = "127.0.0.1";
    cfg.port = server.port();
    cfg.password = std::string(4, 'x');

    hatogin::save::PgStateStore store(cfg);
    REQUIRE(store.connect());

    const hatogin::core::EngineState expected{
        .tick = 42,
        .sim_time_ms = 700,
        .position = 1.25,
        .velocity = 2.5,
        .acceleration = -0.5,
        .paused = true,
    };
    CHECK(store.save(expected));

    const auto loaded = store.load();
    REQUIRE(loaded.has_value());
    CHECK(loaded->tick == 42);
    CHECK(loaded->sim_time_ms == 700);
    CHECK(loaded->position == doctest::Approx(1.25));
    CHECK(loaded->velocity == doctest::Approx(2.5));
    CHECK(loaded->acceleration == doctest::Approx(-0.5));
    CHECK(loaded->paused);
}

TEST_CASE("pg client handles errors, unsupported auth, null columns, and disconnected queries") {
    const TestSocketEnv env;

    // Query before connect returns not-ok.
    hatogin::save::PgClient disconnected;
    CHECK(!disconnected.is_connected());
    CHECK(!disconnected.query("SELECT 1;").ok);

    // Unsupported auth type (e.g. MD5 = 5) fails connect.
    {
        MockPgServer bad_auth([](sock_t fd) {
            if (read_startup(fd)) {
                (void)send_buf(fd, make_auth_frame(5U));
            }
        });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = bad_auth.port();
        hatogin::save::PgClient client;
        CHECK(!client.connect(cfg));
    }

    // Error frame ('E') during startup fails connect.
    {
        MockPgServer err_auth([](sock_t fd) {
            if (read_startup(fd)) {
                (void)send_buf(fd, make_frame('E', {'S', 'E', 'R', 'R', '\0'}));
            }
        });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = err_auth.port();
        hatogin::save::PgClient client;
        CHECK(!client.connect(cfg));
    }

    // Trust auth (0), SQL error response ('E'), and malformed row handling in PgStateStore.
    {
        MockPgServer err_query([](sock_t fd) {
            if (!read_startup(fd)) {
                return;
            }
            (void)send_buf(fd, make_auth_frame(0U));
            (void)send_buf(fd, make_ready_frame());

            char type = 0;
            std::string body;
            int step = 0;
            while (read_client_msg(fd, type, body)) {
                if (type == 'X') {
                    break;
                }
                ++step;
                if (step == 1) {
                    // Return invalid numeric row with a NULL column to exercise parse_data_row &
                    // catch.
                    (void)send_buf(
                        fd, make_data_row({"not_a_number", std::nullopt, "0", "0", "0", "f"}));
                    (void)send_buf(fd, make_ready_frame());
                } else {
                    // Return SQL error frame.
                    (void)send_buf(fd, make_frame('E', {'S', 'E', 'R', 'R', '\0'}));
                    (void)send_buf(fd, make_ready_frame());
                }
            }
        });

        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = err_query.port();
        hatogin::save::PgStateStore store(cfg);
        CHECK(!store.load().has_value());
        CHECK(!store.save(hatogin::core::EngineState{}));
    }

    // Connection failures (closed port and unresolvable host).
    {
        sock_t tmp = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0;
        (void)::bind(tmp, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
        sockaddr_in bound{};
#ifdef _WIN32
        int blen = sizeof(bound);
#else
        socklen_t blen = sizeof(bound);
#endif
        (void)::getsockname(tmp, reinterpret_cast<sockaddr*>(&bound), &blen);
        const std::uint16_t closed_port = ntohs(bound.sin_port);
        close_sock(tmp);

        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = closed_port;
        hatogin::save::PgStateStore store(cfg);
        CHECK(!store.connect());
        CHECK(!store.load().has_value());
        CHECK(!store.save(hatogin::core::EngineState{}));

        hatogin::save::PgConfig bad_host;
        bad_host.host = "256.256.256.256";
        bad_host.port = closed_port;
        hatogin::save::PgClient bad_client;
        CHECK(!bad_client.connect(bad_host));
    }

    // EOF mid-handshake, EOF mid-query, invalid frame length, empty/truncated DataRow, schema
    // errors.
    {
        MockPgServer eof_startup([](sock_t fd) { (void)read_startup(fd); });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = eof_startup.port();
        hatogin::save::PgClient client;
        CHECK(!client.connect(cfg));
    }

    {
        MockPgServer bad_frame([](sock_t fd) {
            if (!read_startup(fd)) {
                return;
            }
            (void)send_buf(fd, make_auth_frame(0U));
            (void)send_buf(fd, make_ready_frame());

            char type = 0;
            std::string body;
            if (read_client_msg(fd, type, body) && type == 'Q') {
                // Send a truncated DataRow (<2 bytes), a DataRow with truncated column, then
                // invalid frame len (<4).
                (void)send_buf(fd, make_frame('D', {'x'}));
                std::vector<char> bad_row;
                push_be16(bad_row, 1U);
                push_be32(bad_row, 100U);
                bad_row.push_back('a');
                (void)send_buf(fd, make_frame('D', bad_row));
                std::vector<char> short_frame = {'C', 0, 0, 0, 2};
                (void)send_buf(fd, short_frame);
            }
        });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = bad_frame.port();
        hatogin::save::PgClient client;
        REQUIRE(client.connect(cfg));
        CHECK(!client.query("SELECT 1;").ok);
    }

    {
        MockPgServer schema_err([](sock_t fd) {
            if (!read_startup(fd)) {
                return;
            }
            (void)send_buf(fd, make_auth_frame(0U));
            (void)send_buf(fd, make_ready_frame());

            char type = 0;
            std::string body;
            if (read_client_msg(fd, type, body) && type == 'Q') {
                (void)send_buf(fd, make_frame('E', {'E', '\0'}));
                (void)send_buf(fd, make_ready_frame());
            }
        });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = schema_err.port();
        hatogin::save::PgStateStore store(cfg);
        CHECK(!store.connect());
    }

    {
        MockPgServer empty_and_false([](sock_t fd) {
            if (!read_startup(fd)) {
                return;
            }
            (void)send_buf(fd, make_auth_frame(0U));
            (void)send_buf(fd, make_ready_frame());

            char type = 0;
            std::string body;
            int step = 0;
            while (read_client_msg(fd, type, body)) {
                if (type == 'X') {
                    break;
                }
                ++step;
                if (step == 1) {
                    // Empty SELECT result with empty-payload frame (length == 4).
                    (void)send_buf(fd, make_frame('I', {}));
                    (void)send_buf(fd, make_ready_frame());
                } else if (step == 2) {
                    // Row with too few columns.
                    (void)send_buf(fd, make_data_row({"10", "167"}));
                    (void)send_buf(fd, make_ready_frame());
                } else if (step == 3) {
                    // Valid row with paused = "true".
                    (void)send_buf(fd, make_data_row({"10", "167", "0", "0", "0", "true"}));
                    (void)send_buf(fd, make_ready_frame());
                } else if (step == 4) {
                    // Valid row with paused = "1".
                    (void)send_buf(fd, make_data_row({"11", "183", "0", "0", "0", "1"}));
                    (void)send_buf(fd, make_ready_frame());
                } else if (step == 5) {
                    // Valid row with paused = "f".
                    (void)send_buf(fd, make_data_row({"12", "200", "0", "0", "0", "f"}));
                    (void)send_buf(fd, make_ready_frame());
                } else {
                    (void)send_buf(fd, make_ready_frame());
                }
            }
        });
        hatogin::save::PgConfig cfg;
        cfg.host = "127.0.0.1";
        cfg.port = empty_and_false.port();
        hatogin::save::PgStateStore store(cfg);
        CHECK(!store.load().has_value());
        CHECK(!store.load().has_value());
        const auto paused_true = store.load();
        REQUIRE(paused_true.has_value());
        CHECK(paused_true->paused);
        const auto paused_one = store.load();
        REQUIRE(paused_one.has_value());
        CHECK(paused_one->paused);
        const auto paused_false = store.load();
        REQUIRE(paused_false.has_value());
        CHECK(!paused_false->paused);
        CHECK(store.save(hatogin::core::EngineState{.paused = false}));
    }
}
