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
        if (fail_saves_.load()) {
            failed_attempts_.fetch_add(1);
            return false;
        }
        const std::scoped_lock lock(mutex_);
        stored_ = state;
        save_count_.fetch_add(1);
        return true;
    }

    void set_fail_saves(bool fail) {
        fail_saves_.store(fail);
    }

    int save_count() const {
        return save_count_.load();
    }

    int failed_attempts() const {
        return failed_attempts_.load();
    }

  private:
    std::mutex mutex_;
    std::optional<hatogin::core::EngineState> stored_;
    std::atomic<bool> fail_saves_ = false;
    std::atomic<int> save_count_ = 0;
    std::atomic<int> failed_attempts_ = 0;
};

} // namespace

TEST_CASE("persistence worker detects engine revisions automatically and saves on stop") {
    hatogin::core::Engine engine;
    MemoryStateStore store;

    hatogin::save::PersistenceWorker worker(engine, store, std::chrono::milliseconds{20});
    worker.start();
    // Second start is a no-op.
    worker.start();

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
    // Second stop is a no-op.
    worker.stop();

    const auto final_loaded = store.load();
    REQUIRE(final_loaded.has_value());
    CHECK(final_loaded->tick == 2);
}

TEST_CASE("persistence worker handles request_flush, mark_dirty, and retries after save failure") {
    hatogin::core::Engine engine;
    MemoryStateStore store;
    store.set_fail_saves(true);

    hatogin::save::PersistenceWorker worker(engine, store, std::chrono::milliseconds{20});
    worker.start();

    worker.mark_dirty();
    worker.request_flush();
    std::this_thread::sleep_for(std::chrono::milliseconds{60});
    CHECK(store.failed_attempts() >= 1);
    CHECK(store.save_count() == 0);

    // Recover store and verify retry succeeds.
    store.set_fail_saves(false);
    std::this_thread::sleep_for(std::chrono::milliseconds{60});
    CHECK(store.save_count() >= 1);

    // Explicit flush while clean still persists immediately.
    const int before_flush = store.save_count();
    worker.request_flush();
    std::this_thread::sleep_for(std::chrono::milliseconds{40});
    CHECK(store.save_count() > before_flush);

    worker.stop();
}
