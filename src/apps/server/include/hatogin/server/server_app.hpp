#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/net/tcp_listener.hpp>
#include <hatogin/net/tcp_socket.hpp>
#include <hatogin/save/persistence_worker.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>

namespace hatogin::server {

class ServerApp {
  public:
    ServerApp(core::Engine& engine, save::PersistenceWorker* persistence, std::uint16_t port,
              bool verbose_logs = false);
    ~ServerApp();

    ServerApp(const ServerApp&) = delete;
    ServerApp& operator=(const ServerApp&) = delete;
    ServerApp(ServerApp&&) = delete;
    ServerApp& operator=(ServerApp&&) = delete;

    bool run();
    void stop();

  private:
    struct ClientSession {
        std::atomic<bool> finished = false;
        std::thread thread;
    };

    core::Engine& engine_;
    save::PersistenceWorker* persistence_ = nullptr;
    std::uint16_t port_;
    bool verbose_logs_ = false;
    std::atomic<bool> running_ = false;
    std::atomic<std::uint64_t> next_session_id_{1};
    std::atomic<std::size_t> active_clients_{0};
    std::mutex log_mutex_;
    net::TcpListener listener_;
    std::vector<std::unique_ptr<ClientSession>> sessions_;

    void log_line(std::string_view message);
    void prune_finished_sessions();
    void join_all_sessions();
    void handle_client(net::TcpSocket client, std::uint64_t session_id);
    void dispatch_line(std::string_view line, net::TcpSocket& client, std::uint64_t session_id);
};

} // namespace hatogin::server
