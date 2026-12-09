#include <hatogin/core/engine.hpp>
#include <hatogin/save/persistence_worker.hpp>

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

namespace {

class MemoryStateStore final : public hatogin::save::StateStore {
  public:
    std::optional<hatogin::core::EngineState> load() override {
        const std::scoped_lock lock(mutex_);
        return stored_;
    }

    bool save(const hatogin::core::EngineState& state) override {
        const std::scoped_lock lock(mutex_);
        stored_ = state;
        save_count_.fetch_add(1);
        return true;
    }

    int save_count() const {
        return save_count_.load();
    }

  private:
    std::mutex mutex_;
    std::optional<hatogin::core::EngineState> stored_;
    std::atomic<int> save_count_ = 0;
};

} // namespace

TEST_CASE("persistence worker detects engine revisions automatically and saves on stop") {
    hatogin::core::Engine engine;
    MemoryStateStore store;

    hatogin::save::PersistenceWorker worker(engine, store, std::chrono::milliseconds{20});
    worker.start();

    // Advance engine without calling mark_dirty() externally.
    engine.enqueue(hatogin::core::SetAccelerationCommand{.value = 4.0});
    engine.step_once();

    std::this_thread::sleep_for(std::chrono::milliseconds{60});
    CHECK(store.save_count() >= 1);

    const auto loaded = store.load();
    REQUIRE(loaded.has_value());
    CHECK(loaded->tick == 1);
    CHECK(loaded->sim_time_ms == 17);
    CHECK(loaded->acceleration == doctest::Approx(4.0));

    engine.step_once();
    worker.stop();

    const auto final_loaded = store.load();
    REQUIRE(final_loaded.has_value());
    CHECK(final_loaded->tick == 2);
}
