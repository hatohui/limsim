#include <hatogin/net/socket_init.hpp>
#include <hatogin/save/persistence_worker.hpp>
#include <hatogin/save/pg_state_store.hpp>
#include <hatogin/server/run_server.hpp>
#include <hatogin/server/server_app.hpp>
#include <hatogin/server/server_config.hpp>
#include <hatogin/world/event_flush_module.hpp>

#include <atomic>
#include <csignal>
#include <iostream>
#include <memory>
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

} // namespace

namespace hatogin::server {

void register_all_modules(const GameDefinition& game, core::Engine& engine, world::World& world) {
    if (game.register_modules) {
        game.register_modules(engine, world);
    }
    engine.register_module(world::make_event_flush_module(world.events));
}

int run_server(const GameDefinition& game) {
    const hatogin::net::SocketGuard sockets;
    if (!sockets.ok()) {
        std::cerr << "Failed to initialize sockets\n";
        return 1;
    }

    const auto config = hatogin::server::load_server_config(game.default_content_dir);
    std::cout << "[server] Starting game=" << game.name << " port=" << config.port
              << " persistence=" << (config.pg.has_value() ? "postgres" : "none")
              << " verbose=" << (config.verbose_logs ? "true" : "false") << '\n'
              << std::flush;

    std::cout << "[server] Content dir=" << config.content_dir << '\n' << std::flush;
    if (const auto warning = content_dir_warning(config.content_dir); warning.has_value()) {
        std::cerr << "[server] " << *warning << '\n' << std::flush;
    }

    hatogin::core::Engine engine;
    hatogin::world::World world;
    std::string content_error;
    if (!world.catalog.load_directory(config.content_dir, content_error)) {
        std::cerr << "[server] Failed to load content catalog: " << content_error << '\n'
                  << std::flush;
        return 1;
    }
    register_all_modules(game, engine, world);
    std::cout << "[server] Loaded content entries=" << world.catalog.total_count()
              << " modules=" << engine.module_count() << '\n'
              << std::flush;

    std::unique_ptr<hatogin::save::PgStateStore> store;
    std::unique_ptr<hatogin::save::PersistenceWorker> persistence;

    if (config.pg.has_value()) {
        store = std::make_unique<hatogin::save::PgStateStore>(*config.pg);
        if (store->connect()) {
            if (const auto saved = store->load(); saved.has_value()) {
                engine.load_state(*saved);
                std::cout << "[server] Loaded state from PostgreSQL tick=" << saved->tick
                          << " sim_time_ms=" << saved->sim_time_ms << '\n'
                          << std::flush;
            } else {
                std::cout << "[server] Connected to PostgreSQL.\n" << std::flush;
            }
            persistence = std::make_unique<hatogin::save::PersistenceWorker>(engine, *store);
        } else {
            std::cerr << "[server] PostgreSQL unavailable; running in-memory.\n" << std::flush;
            store.reset();
        }
    }

    hatogin::server::ServerApp app(engine, persistence.get(), config.port, config.verbose_logs);

    active_engine().store(&engine);
    active_server().store(&app);
    (void)std::signal(SIGINT, handle_signal);
    (void)std::signal(SIGTERM, handle_signal);

    if (persistence != nullptr) {
        persistence->start();
    }
    std::thread sim_thread(&hatogin::core::Engine::run, &engine);
    std::cout << "[server] Simulation loop started.\n" << std::flush;

    const bool ok = app.run();

    engine.stop();
    if (sim_thread.joinable()) {
        sim_thread.join();
    }
    if (persistence != nullptr) {
        persistence->stop();
    }
    const auto final_state = engine.get_state();
    std::cout << "[server] Shutdown complete tick=" << final_state.tick
              << " sim_time_ms=" << final_state.sim_time_ms << '\n'
              << std::flush;

    active_server().store(nullptr);
    active_engine().store(nullptr);
    return ok ? 0 : 1;
}

} // namespace hatogin::server
