#include <hatogin/net/protocol.hpp>
#include <hatogin/server/server_app.hpp>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace hatogin::server {

ServerApp::ServerApp(core::Engine& engine, save::PersistenceWorker& persistence, std::uint16_t port)
    : engine_(engine), persistence_(persistence), port_(port) {}

ServerApp::~ServerApp() {
    stop();
    join_all_sessions();
}

bool ServerApp::run() {
    if (!listener_.listen(port_)) {
        return false;
    }

    running_.store(true);
    std::cout << "Listening for clients on TCP port " << port_ << '\n';

    while (running_.load()) {
        prune_finished_sessions();

        auto client = listener_.accept_with_timeout_ms(200);
        if (!client.has_value()) {
            continue;
        }

        auto session = std::make_unique<ClientSession>();
        auto* raw_session = session.get();
        session->thread = std::thread([this, raw_session, sock = std::move(*client)]() mutable {
            handle_client(std::move(sock));
            raw_session->finished.store(true);
        });
        sessions_.push_back(std::move(session));
    }

    listener_.close();
    join_all_sessions();
    return true;
}

void ServerApp::stop() {
    running_.store(false);
    listener_.close();
}

void ServerApp::prune_finished_sessions() {
    std::erase_if(sessions_, [](std::unique_ptr<ClientSession>& session) {
        if (!session->finished.load()) {
            return false;
        }
        if (session->thread.joinable()) {
            session->thread.join();
        }
        return true;
    });
}

void ServerApp::join_all_sessions() {
    for (auto& session : sessions_) {
        if (session->thread.joinable()) {
            session->thread.join();
        }
    }
    sessions_.clear();
}

void ServerApp::handle_client(net::TcpSocket client) {
    std::cout << "Client connected\n";
    (void)client.set_recv_timeout_ms(100);

    std::mutex send_mutex;
    auto send_safe = [&client, &send_mutex](std::string_view text) {
        const std::scoped_lock lock(send_mutex);
        return client.send_all(text);
    };

    const auto initial = engine_.get_snapshot();
    if (!send_safe(net::format_state_line(initial.state))) {
        std::cout << "Client disconnected\n";
        return;
    }

    std::atomic<bool> connected = true;
    std::thread broadcaster([this, &connected, &send_safe, initial_rev = initial.revision]() {
        std::uint64_t last_revision = initial_rev;
        while (running_.load() && connected.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            const auto snapshot = engine_.get_snapshot();
            if (snapshot.revision != last_revision) {
                last_revision = snapshot.revision;
                if (!send_safe(net::format_state_line(snapshot.state))) {
                    connected.store(false);
                    break;
                }
            }
        }
    });

    std::string line;
    while (running_.load() && connected.load()) {
        const auto status = client.read_line(line);
        if (status == net::read_status::timeout) {
            continue;
        }
        if (status == net::read_status::closed) {
            break;
        }
        const std::scoped_lock lock(send_mutex);
        dispatch_line(line, client);
    }

    connected.store(false);
    if (broadcaster.joinable()) {
        broadcaster.join();
    }
    std::cout << "Client disconnected\n";
}

void ServerApp::dispatch_line(std::string_view line, net::TcpSocket& client) {
    const auto msg = net::parse_client_line(line);
    switch (msg.kind) {
    case net::message_kind::ping:
        (void)client.send_all(net::format_pong_line());
        break;
    case net::message_kind::get_state:
        (void)client.send_all(net::format_state_line(engine_.get_state()));
        break;
    case net::message_kind::save_now:
        persistence_.request_flush();
        (void)client.send_all(net::format_ok_line("saved"));
        break;
    case net::message_kind::command:
        engine_.enqueue(msg.command);
        (void)client.send_all(net::format_state_line(engine_.get_state()));
        break;
    case net::message_kind::invalid:
        (void)client.send_all(net::format_error_line("unknown_command"));
        break;
    }
}

} // namespace hatogin::server
