#pragma once

#include <hatogin/core/clock.hpp>
#include <hatogin/core/command.hpp>
#include <hatogin/core/rng.hpp>
#include <hatogin/core/sim_module.hpp>
#include <hatogin/core/state.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace hatogin::core {

class Engine {
  public:
    explicit Engine(std::uint64_t rng_seed = 0x5EED1234ULL);

    void register_module(std::unique_ptr<ISimModule> sim_module);
    void run();
    void stop();
    void step_once();

    void load_state(const EngineState& state);
    void enqueue(const Command& command);

    [[nodiscard]] EngineState get_state() const;
    [[nodiscard]] EngineSnapshot get_snapshot() const;
    [[nodiscard]] std::uint64_t state_revision() const;
    [[nodiscard]] std::uint64_t rng_seed() const;
    [[nodiscard]] std::size_t module_count() const;

  private:
    std::atomic<bool> running_ = false;
    EngineClock clock_;
    EngineState state_;
    SeededRng rng_;
    std::uint64_t state_revision_ = 0;
    mutable std::mutex state_mutex_;
    std::mutex queue_mutex_;
    std::vector<Command> pending_commands_;
    std::vector<std::unique_ptr<ISimModule>> modules_;

    [[nodiscard]] std::uint64_t compute_sim_time_ms(tick_t tick) const;
    [[nodiscard]] TickContext make_tick_context();
    void apply_commands();
    void update();
};

} // namespace hatogin::core
