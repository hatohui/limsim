#include <hatogin/save/persistence_worker.hpp>

namespace hatogin::save {

PersistenceWorker::PersistenceWorker(core::Engine& engine, StateStore& store,
                                     std::chrono::milliseconds flush_interval)
    : engine_(engine), store_(store), flush_interval_(flush_interval),
      last_saved_revision_(engine.state_revision()) {}

PersistenceWorker::~PersistenceWorker() {
    stop();
}

void PersistenceWorker::start() {
    if (running_.exchange(true)) {
        return;
    }
    worker_ = std::thread(&PersistenceWorker::loop, this);
}

void PersistenceWorker::stop() {
    if (!running_.exchange(false)) {
        return;
    }
    cv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
    flush_if_needed();
}

void PersistenceWorker::mark_dirty() {
    const std::scoped_lock lock(mutex_);
    dirty_ = true;
}

void PersistenceWorker::request_flush() {
    {
        const std::scoped_lock lock(mutex_);
        dirty_ = true;
        flush_requested_ = true;
    }
    cv_.notify_one();
}

void PersistenceWorker::loop() {
    std::unique_lock lock(mutex_);
    while (running_.load()) {
        cv_.wait_for(lock, flush_interval_,
                     [this]() { return !running_.load() || flush_requested_; });

        if (!running_.load()) {
            break;
        }

        const auto snapshot = engine_.get_snapshot();
        const bool engine_changed = snapshot.revision != last_saved_revision_;
        const bool should_flush = engine_changed || dirty_ || flush_requested_;
        dirty_ = false;
        flush_requested_ = false;

        if (!should_flush) {
            continue;
        }

        lock.unlock();
        const bool saved = store_.save(snapshot.state);
        lock.lock();
        if (saved) {
            last_saved_revision_ = snapshot.revision;
        } else {
            dirty_ = true;
        }
    }
}

void PersistenceWorker::flush_if_needed() {
    const auto snapshot = engine_.get_snapshot();
    bool should_flush = false;
    {
        const std::scoped_lock lock(mutex_);
        const bool engine_changed = snapshot.revision != last_saved_revision_;
        should_flush = engine_changed || dirty_ || flush_requested_;
        dirty_ = false;
        flush_requested_ = false;
    }
    if (!should_flush) {
        return;
    }
    if (store_.save(snapshot.state)) {
        const std::scoped_lock lock(mutex_);
        last_saved_revision_ = snapshot.revision;
    } else {
        const std::scoped_lock lock(mutex_);
        dirty_ = true;
    }
}

} // namespace hatogin::save
