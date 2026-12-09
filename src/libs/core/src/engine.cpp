#include <hatogin/core/engine.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <utility>
#include <variant>

namespace hatogin::core {

namespace {

template <class... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};

} // namespace

Engine::Engine(std::uint64_t rng_seed) : rng_(rng_seed) {}

void Engine::register_module(std::unique_ptr<ISimModule> sim_module) {
    if (sim_module == nullptr) {
        return;
    }
    const std::scoped_lock lock(state_mutex_);
    modules_.push_back(std::move(sim_module));
}

void Engine::run() {
    running_.store(true);
    auto previous = std::chrono::steady_clock::now();

    while (running_.load()) {
        const auto now = std::chrono::steady_clock::now();
        const auto time_frame = std::min<duration>(now - previous, clock_.max_frame_time);
        previous = now;

        clock_.delta_time = time_frame;
        clock_.elapsed_time += time_frame;
        clock_.accumulated_time += time_frame * clock_.time_scale;

        while (clock_.accumulated_time >= clock_.timestep_duration) {
            step_once();
            clock_.accumulated_time -= clock_.timestep_duration;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
}

void Engine::stop() {
    running_.store(false);
}

void Engine::step_once() {
    apply_commands();
    update();
}

void Engine::load_state(const EngineState& state) {
    const std::scoped_lock lock(state_mutex_);
    state_ = state;
    if (state_.tick > 0 && state_.sim_time_ms == 0) {
        state_.sim_time_ms = compute_sim_time_ms(state_.tick);
    }
    clock_.simulated_time = duration{static_cast<double>(state_.sim_time_ms) / 1000.0};
}

void Engine::enqueue(const Command& command) {
    const std::scoped_lock lock(queue_mutex_);
    pending_commands_.push_back(command);
}

EngineState Engine::get_state() const {
    const std::scoped_lock lock(state_mutex_);
    return state_;
}

EngineSnapshot Engine::get_snapshot() const {
    const std::scoped_lock lock(state_mutex_);
    return {.state = state_, .revision = state_revision_};
}

std::uint64_t Engine::state_revision() const {
    const std::scoped_lock lock(state_mutex_);
    return state_revision_;
}

std::uint64_t Engine::rng_seed() const {
    const std::scoped_lock lock(state_mutex_);
    return rng_.seed();
}

std::size_t Engine::module_count() const {
    const std::scoped_lock lock(state_mutex_);
    return modules_.size();
}

std::uint64_t Engine::compute_sim_time_ms(tick_t tick) const {
    const double seconds = static_cast<double>(tick) * clock_.timestep_duration.count();
    return static_cast<std::uint64_t>(std::llround(seconds * 1000.0));
}

TickContext Engine::make_tick_context() {
    return {
        .tick = state_.tick,
        .sim_time_ms = state_.sim_time_ms,
        .dt_seconds = clock_.timestep_duration.count(),
        .rng = &rng_,
    };
}

void Engine::apply_commands() {
    std::vector<Command> commands;
    {
        const std::scoped_lock lock(queue_mutex_);
        commands.swap(pending_commands_);
    }

    if (commands.empty()) {
        return;
    }

    const std::scoped_lock lock(state_mutex_);
    for (const auto& cmd : commands) {
        std::visit(Overloaded{
                       [this](const SetPausedCommand& pause) { state_.paused = pause.paused; },
                       [this](const ResetCommand& /*reset*/) {
                           state_ = EngineState{};
                           clock_.simulated_time = duration::zero();
                           rng_.reset();
                           for (auto& sim_module : modules_) {
                               sim_module->on_reset();
                           }
                       },
                       [this](const ModuleCommand& module_cmd) {
                           auto ctx = make_tick_context();
                           for (auto& sim_module : modules_) {
                               if (module_cmd.target.empty() ||
                                   sim_module->name() == module_cmd.target) {
                                   sim_module->on_command(module_cmd, ctx);
                               }
                           }
                       },
                   },
                   cmd);
        ++state_revision_;
    }
}

void Engine::update() {
    const std::scoped_lock lock(state_mutex_);
    if (state_.paused) {
        return;
    }

    ++state_.tick;
    clock_.simulated_time += clock_.timestep_duration;
    state_.sim_time_ms = compute_sim_time_ms(state_.tick);

    auto ctx = make_tick_context();
    for (auto& sim_module : modules_) {
        sim_module->on_tick(ctx);
    }

    ++state_revision_;
}

} // namespace hatogin::core
