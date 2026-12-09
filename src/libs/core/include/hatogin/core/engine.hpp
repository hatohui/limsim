#pragma once

#include <hatogin/core/clock.hpp>
#include <hatogin/core/command.hpp>
#include <hatogin/core/state.hpp>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace hatogin::core {

class Engine {
  public:
    Engine();

    void run();
    void stop();
    void step_once();

    void load_state(const EngineState& state);
    void enqueue(const Command& command);

    [[nodiscard]] EngineState get_state() const;
    [[nodiscard]] EngineSnapshot get_snapshot() const;
    [[nodiscard]] std::uint64_t state_revision() const;

  private:
    std::atomic<bool> running_ = false;
    EngineClock clock_;
    EngineState state_;
    std::uint64_t state_revision_ = 0;
    mutable std::mutex state_mutex_;
    std::mutex queue_mutex_;
    std::vector<Command> pending_commands_;

    [[nodiscard]] std::uint64_t compute_sim_time_ms(tick_t tick) const;
    void apply_commands();
    void update();
};

} // namespace hatogin::core
