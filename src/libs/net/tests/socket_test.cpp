#include <hatogin/net/socket_init.hpp>
#include <hatogin/net/tcp_listener.hpp>
#include <hatogin/net/tcp_socket.hpp>

#include <doctest/doctest.h>

#include <array>
#include <string>
#include <thread>
#include <utility>

TEST_CASE("tcp listener and socket exchange lines, raw bytes, timeouts, and close") {
    const hatogin::net::SocketGuard guard;
    REQUIRE(guard.ok());

    hatogin::net::TcpListener listener;
    CHECK(!listener.accept_with_timeout_ms(5).has_value());

    REQUIRE(listener.listen(0));
    const std::uint16_t port = listener.bound_port();
    REQUIRE(port != 0);

    // Timeout when no peer connects.
    CHECK(!listener.accept_with_timeout_ms(10).has_value());

    std::optional<hatogin::net::TcpSocket> accepted;
    std::thread accept_thread(
        [&listener, &accepted]() { accepted = listener.accept_with_timeout_ms(1000); });

    auto client = hatogin::net::TcpSocket::connect("127.0.0.1", port);
    accept_thread.join();

    REQUIRE(client.has_value());
    REQUIRE(accepted.has_value());
    CHECK(client->is_open());
    CHECK(accepted->is_open());

    // Exercise move constructor and move assignment.
    hatogin::net::TcpSocket moved_client(std::move(*client));
    CHECK(!client->is_open());
    hatogin::net::TcpSocket assigned_client;
    assigned_client = std::move(moved_client);
    CHECK(!moved_client.is_open());
    REQUIRE(assigned_client.is_open());

    CHECK(accepted->set_recv_timeout_ms(50));
    CHECK(assigned_client.set_recv_timeout_ms(50));

    // Read timeout when nothing has been sent yet.
    std::string line;
    CHECK(accepted->read_line(line) == hatogin::net::read_status::timeout);

    // Line framing with both \r\n and \n.
    REQUIRE(assigned_client.send_all("first\r\nsecond\n"));
    CHECK(accepted->read_line(line) == hatogin::net::read_status::ok);
    CHECK(line == "first");
    CHECK(accepted->read_line(line) == hatogin::net::read_status::ok);
    CHECK(line == "second");

    // Exact raw byte round-trip.
    const std::array<char, 4> payload = {'H', 'A', 'T', 'O'};
    REQUIRE(accepted->send_all(payload.data(), payload.size()));
    std::array<char, 4> received{};
    REQUIRE(assigned_client.recv_exact(received.data(), received.size()));
    CHECK(received == payload);

    // Closing peer reports closed status.
    assigned_client.close();
    CHECK(!assigned_client.is_open());
    CHECK(!assigned_client.set_recv_timeout_ms(10));
    CHECK(!assigned_client.send_all("nope"));
    CHECK(!assigned_client.recv_exact(received.data(), received.size()));
    CHECK(assigned_client.read_line(line) == hatogin::net::read_status::closed);
    CHECK(accepted->read_line(line) == hatogin::net::read_status::closed);

    accepted->close();
    listener.close();
    CHECK(listener.bound_port() == 0);
}

TEST_CASE("tcp socket connect fails cleanly on closed port and bad host") {
    const hatogin::net::SocketGuard guard;
    REQUIRE(guard.ok());

    hatogin::net::TcpListener temp;
    REQUIRE(temp.listen(0));
    const std::uint16_t first_port = temp.bound_port();
    // Re-listening closes the previous socket and binds cleanly.
    REQUIRE(temp.listen(0));
    CHECK(temp.bound_port() != 0);
    const std::uint16_t unused_port = temp.bound_port();
    temp.close();

    CHECK(!hatogin::net::TcpSocket::connect("127.0.0.1", first_port).has_value());
    CHECK(!hatogin::net::TcpSocket::connect("127.0.0.1", unused_port).has_value());
    CHECK(!hatogin::net::TcpSocket::connect("256.256.256.256", unused_port).has_value());
}
