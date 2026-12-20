#include <hatogin/net/protocol.hpp>
#include <hatogin/server/process_memory.hpp>
#include <hatogin/server/server_app.hpp>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

namespace hatogin::server {

namespace {

constexpr std::uint64_t k_broadcast_log_stride = 20;

[[nodiscard]] std::string format_state_summary(const core::EngineSnapshot& snapshot,
                                               std::uint64_t rss_kb) {
    std::ostringstream oss;
    oss << "tick=" << snapshot.state.tick << " sim_time_ms=" << snapshot.state.sim_time_ms
        << " paused=" << (snapshot.state.paused ? "true" : "false") << " rev=" << snapshot.revision
        << " rss_kb=" << rss_kb;
    return oss.str();
}

} // namespace

ServerApp::ServerApp(core::Engine& engine, save::PersistenceWorker* persistence, std::uint16_t port,
                     bool verbose_logs)
    : engine_(engine), persistence_(persistence), port_(port), verbose_logs_(verbose_logs) {}

ServerApp::~ServerApp() {
    stop();
    join_all_sessions();
}

void ServerApp::log_line(std::string_view message) {
    const std::scoped_lock lock(log_mutex_);
    std::cout << "[server] " << message << '\n' << std::flush;
}

bool ServerApp::run() {
    if (!listener_.listen(port_)) {
        log_line("Failed to bind TCP port " + std::to_string(port_));
        return false;
    }

    running_.store(true);
    log_line("Listening on TCP port " + std::to_string(port_) +
             (verbose_logs_ ? " (verbose)" : ""));

    while (running_.load()) {
        prune_finished_sessions();

        auto client = listener_.accept_with_timeout_ms(200);
        if (!client.has_value()) {
            continue;
        }

        const std::uint64_t session_id = next_session_id_.fetch_add(1);
        auto session = std::make_unique<ClientSession>();
        auto* raw_session = session.get();
        session->thread =
            std::thread([this, raw_session, session_id, sock = std::move(*client)]() mutable {
                handle_client(std::move(sock), session_id);
                raw_session->finished.store(true);
            });
        sessions_.push_back(std::move(session));
    }

    listener_.close();
    join_all_sessions();
    log_line("Accept loop stopped.");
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

void ServerApp::handle_client(net::TcpSocket client, std::uint64_t session_id) {
    const std::string prefix = "[#" + std::to_string(session_id) + "] ";
    const std::size_t active_now = active_clients_.fetch_add(1) + 1;
    log_line(prefix + "Connected (active=" + std::to_string(active_now) + ")");
    (void)client.set_recv_timeout_ms(100);

    std::mutex send_mutex;
    auto send_safe = [&client, &send_mutex](std::string_view text) {
        const std::scoped_lock lock(send_mutex);
        return client.send_all(text);
    };

    const auto initial = engine_.get_snapshot();
    const std::uint64_t initial_rss_kb = read_process_rss_kb();
    if (!send_safe(net::format_state_line(initial.state, initial_rss_kb))) {
        const std::size_t remaining = active_clients_.fetch_sub(1) - 1;
        log_line(prefix + "Disconnected reason=initial_send_failed (active=" +
                 std::to_string(remaining) + ")");
        return;
    }
    log_line(prefix + "Sent initial state " + format_state_summary(initial, initial_rss_kb));

    std::atomic<bool> connected = true;
    std::atomic<bool> send_failed = false;
    std::thread broadcaster(
        [this, &connected, &send_failed, &send_safe, prefix, initial_rev = initial.revision]() {
            std::uint64_t last_revision = initial_rev;
            std::uint64_t broadcast_count = 0;
            while (running_.load() && connected.load()) {
                std::this_thread::sleep_for(std::chrono::milliseconds{50});
                const auto snapshot = engine_.get_snapshot();
                if (snapshot.revision != last_revision) {
                    last_revision = snapshot.revision;
                    const std::uint64_t rss_kb = read_process_rss_kb();
                    if (!send_safe(net::format_state_line(snapshot.state, rss_kb))) {
                        send_failed.store(true);
                        connected.store(false);
                        break;
                    }
                    ++broadcast_count;
                    if (verbose_logs_ || (broadcast_count % k_broadcast_log_stride) == 0) {
                        log_line(prefix + "Broadcast #" + std::to_string(broadcast_count) + " " +
                                 format_state_summary(snapshot, rss_kb));
                    }
                }
            }
        });

    std::string line;
    std::string disconnect_reason = "server_stopping";
    while (running_.load() && connected.load()) {
        const auto status = client.read_line(line);
        if (status == net::read_status::timeout) {
            continue;
        }
        if (status == net::read_status::closed) {
            disconnect_reason = "closed";
            break;
        }
        const std::scoped_lock lock(send_mutex);
        dispatch_line(line, client, session_id);
    }

    if (send_failed.load()) {
        disconnect_reason = "send_failed";
    }

    connected.store(false);
    if (broadcaster.joinable()) {
        broadcaster.join();
    }
    const std::size_t remaining = active_clients_.fetch_sub(1) - 1;
    log_line(prefix + "Disconnected reason=" + disconnect_reason +
             " (active=" + std::to_string(remaining) + ")");
}

void ServerApp::dispatch_line(std::string_view line, net::TcpSocket& client,
                              std::uint64_t session_id) {
    const std::string prefix = "[#" + std::to_string(session_id) + "] ";
    const auto msg = net::parse_client_line(line);
    switch (msg.kind) {
    case net::message_kind::ping:
        log_line(prefix + "Recv: " + std::string(line) + " -> pong");
        (void)client.send_all(net::format_pong_line());
        break;
    case net::message_kind::get_state:
        log_line(prefix + "Recv: " + std::string(line) + " -> state");
        (void)client.send_all(net::format_state_line(engine_.get_state(), read_process_rss_kb()));
        break;
    case net::message_kind::save_now:
        log_line(prefix + "Recv: " + std::string(line) + " -> save_now");
        if (persistence_ != nullptr) {
            persistence_->request_flush();
            (void)client.send_all(net::format_ok_line("saved"));
        } else {
            (void)client.send_all(net::format_ok_line("in_memory"));
        }
        break;
    case net::message_kind::command:
        log_line(prefix + "Recv: " + std::string(line) + " -> command");
        engine_.enqueue(msg.command);
        (void)client.send_all(net::format_state_line(engine_.get_state(), read_process_rss_kb()));
        break;
    case net::message_kind::invalid:
        log_line(prefix + "Recv invalid: " + std::string(line));
        (void)client.send_all(net::format_error_line("unknown_command"));
        break;
    }
}

} // namespace hatogin::server
