#include "hatogin/core/engine.hpp"

#include <thread>

hatogin::core::Engine::Engine() = default;

void hatogin::core::Engine::run()
{
    auto previous = std::chrono::steady_clock::now();

    while (running_.load())
    {
        const auto now = std::chrono::steady_clock::now();
        const auto time_frame = std::min<duration>(now - previous, clock_.max_frame_time);
        previous = now;

        clock_.delta_time = time_frame;
        clock_.elapsed_time += time_frame;
        clock_.accumulated_time += time_frame * clock_.time_scale;

        while (clock_.accumulated_time >= clock_.timestep_duration)
        {
            update();
            clock_.simulated_time += clock_.timestep_duration;
            clock_.accumulated_time -= clock_.timestep_duration;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
}

void hatogin::core::Engine::stop()
{
    running_.store(false);
}

void hatogin::core::Engine::update()
{
    state_.tick++;
    state_.velocity += state_.acceleration * clock_.timestep_duration.count();
    state_.position += state_.velocity * clock_.timestep_duration.count();
}

const hatogin::core::EngineState& hatogin::core::Engine::get_state() const
{
    return state_;
}
