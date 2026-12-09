#include <hatogin/core/engine.hpp>
#include <hatogin/net/socket_init.hpp>
#include <hatogin/save/persistence_worker.hpp>
#include <hatogin/save/pg_state_store.hpp>
#include <hatogin/server/server_app.hpp>
#include <hatogin/server/server_config.hpp>

#include <atomic>
#include <csignal>
#include <iostream>
#include <thread>

namespace {

std::atomic<hatogin::server::ServerApp*>& active_server() {
    static std::atomic<hatogin::server::ServerApp*> instance{nullptr};
    return instance;
}

std::atomic<hatogin::core::Engine*>& active_engine() {
    static std::atomic<hatogin::core::Engine*> instance{nullptr};
    return instance;
}

void handle_signal(int /*signal*/) {
    if (auto* server = active_server().load(); server != nullptr) {
        server->stop();
    }
    if (auto* engine = active_engine().load(); engine != nullptr) {
        engine->stop();
    }
}

} // namespace

int main() {
    const hatogin::net::SocketGuard sockets;
    if (!sockets.ok()) {
        std::cerr << "Failed to initialize sockets\n";
        return 1;
    }

    const auto config = hatogin::server::load_server_config();

    hatogin::core::Engine engine;
    hatogin::save::PgStateStore store(config.pg);

    if (store.connect()) {
        if (const auto saved = store.load(); saved.has_value()) {
            engine.load_state(*saved);
            std::cout << "Loaded state from PostgreSQL at tick " << saved->tick << '\n';
        } else {
            std::cout << "Connected to PostgreSQL (starting fresh state)\n";
        }
    } else {
        std::cerr << "Warning: PostgreSQL unavailable at startup, running in-memory until DB "
                     "reconnects\n";
    }

    hatogin::save::PersistenceWorker persistence(engine, store);
    hatogin::server::ServerApp app(engine, persistence, config.port);

    active_engine().store(&engine);
    active_server().store(&app);
    (void)std::signal(SIGINT, handle_signal);
    (void)std::signal(SIGTERM, handle_signal);

    persistence.start();
    std::thread sim_thread(&hatogin::core::Engine::run, &engine);

    const bool ok = app.run();

    engine.stop();
    if (sim_thread.joinable()) {
        sim_thread.join();
    }
    persistence.stop();

    active_server().store(nullptr);
    active_engine().store(nullptr);
    return ok ? 0 : 1;
}
