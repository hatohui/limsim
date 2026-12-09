#include <hatogin/core/engine.hpp>
#include <hatogin/net/protocol.hpp>
#include <hatogin/save/persistence_worker.hpp>

#include <doctest/doctest.h>

#include <chrono>
#include <mutex>
#include <optional>
#include <thread>

namespace {

class InMemoryStore final : public hatogin::save::StateStore {
  public:
    std::optional<hatogin::core::EngineState> load() override {
        const std::scoped_lock lock(mutex_);
        return state_;
    }

    bool save(const hatogin::core::EngineState& state) override {
        const std::scoped_lock lock(mutex_);
        state_ = state;
        return true;
    }

  private:
    std::mutex mutex_;
    std::optional<hatogin::core::EngineState> state_;
};

} // namespace

TEST_CASE("net command drives core engine and persists through save worker") {
    hatogin::core::Engine engine;
    InMemoryStore store;
    hatogin::save::PersistenceWorker worker(engine, store, std::chrono::milliseconds{20});
    worker.start();

    const auto msg = hatogin::net::parse_client_line(
        R"({"type":"cmd","target":"player","action":"move","payload":"1,0"})");
    REQUIRE(msg.kind == hatogin::net::message_kind::command);

    engine.enqueue(msg.command);
    for (int i = 0; i < 60; ++i) {
        engine.step_once();
    }

    worker.request_flush();
    worker.stop();

    const auto persisted = store.load();
    REQUIRE(persisted.has_value());
    CHECK(persisted->tick == 60);
    CHECK(persisted->sim_time_ms == 1000);
    CHECK(!persisted->paused);

    const auto wire = hatogin::net::format_state_line(*persisted);
    CHECK(wire.find("\"tick\":60") != std::string::npos);
    CHECK(wire.find("\"sim_time_ms\":1000") != std::string::npos);
}
