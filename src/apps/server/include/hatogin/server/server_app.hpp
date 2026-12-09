#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/net/tcp_listener.hpp>
#include <hatogin/net/tcp_socket.hpp>
#include <hatogin/save/persistence_worker.hpp>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string_view>
#include <thread>
#include <vector>

namespace hatogin::server {

class ServerApp {
  public:
    ServerApp(core::Engine& engine, save::PersistenceWorker& persistence, std::uint16_t port);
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
    save::PersistenceWorker& persistence_;
    std::uint16_t port_;
    std::atomic<bool> running_ = false;
    net::TcpListener listener_;
    std::vector<std::unique_ptr<ClientSession>> sessions_;

    void prune_finished_sessions();
    void join_all_sessions();
    void handle_client(net::TcpSocket client);
    void dispatch_line(std::string_view line, net::TcpSocket& client);
};

} // namespace hatogin::server
