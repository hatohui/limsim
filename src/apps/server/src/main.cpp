#include <hatogin/core/engine.hpp>
#include <hatogin/net/socket_init.hpp>
#include <hatogin/save/persistence_worker.hpp>
#include <hatogin/save/pg_state_store.hpp>
#include <hatogin/server/server_app.hpp>

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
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

std::string env_or(const char* name, const char* fallback) {
    const char* value = std::getenv(name); // NOLINT(concurrency-mt-unsafe)
    return (value != nullptr && *value != '\0') ? std::string(value) : std::string(fallback);
}

std::uint16_t env_port(const char* name, std::uint16_t fallback) {
    const char* value = std::getenv(name); // NOLINT(concurrency-mt-unsafe)
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    try {
        return static_cast<std::uint16_t>(std::stoul(value));
    } catch (...) {
        return fallback;
    }
}

} // namespace

int main() {
    const hatogin::net::SocketGuard sockets;
    if (!sockets.ok()) {
        std::cerr << "Failed to initialize sockets\n";
        return 1;
    }

    const hatogin::save::PgConfig pg_config{
        .host = env_or("PGHOST", "127.0.0.1"),
        .port = env_port("PGPORT", 5432),
        .user = env_or("PGUSER", "limsim"),
        .password = env_or("PGPASSWORD", "limsim"),
        .database = env_or("PGDATABASE", "limsim"),
    };
    const std::uint16_t server_port = env_port("HATOGIN_PORT", 7777);

    hatogin::core::Engine engine;
    hatogin::save::PgStateStore store(pg_config);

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
    hatogin::server::ServerApp app(engine, persistence, server_port);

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
