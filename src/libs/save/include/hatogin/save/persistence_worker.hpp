#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/save/state_store.hpp>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

namespace hatogin::save {

class PersistenceWorker {
  public:
    PersistenceWorker(core::Engine& engine, StateStore& store,
                      std::chrono::milliseconds flush_interval = std::chrono::milliseconds{1000});
    ~PersistenceWorker();

    PersistenceWorker(const PersistenceWorker&) = delete;
    PersistenceWorker& operator=(const PersistenceWorker&) = delete;
    PersistenceWorker(PersistenceWorker&&) = delete;
    PersistenceWorker& operator=(PersistenceWorker&&) = delete;

    void start();
    void stop();

    void mark_dirty();
    void request_flush();

  private:
    core::Engine& engine_;
    StateStore& store_;
    std::chrono::milliseconds flush_interval_;

    std::atomic<bool> running_ = false;
    bool dirty_ = false;
    bool flush_requested_ = false;
    std::uint64_t last_saved_revision_ = 0;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread worker_;

    void loop();
    void flush_if_needed();
};

} // namespace hatogin::save
