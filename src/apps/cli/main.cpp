#include <chrono>
#include <iostream>
#include <thread>

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
using Duration = std::chrono::duration<double>;
using TickDuration = std::chrono::duration<double, std::ratio<1, 60>>;

struct EngineClock
{
    Duration elapsed_time;
    Duration simulation_time;
    Duration accumulated_time;
    Duration max_frame_time;
    Duration min_frame_time;
    Duration delta_time;
    Duration timestep_duration;
};

struct EngineState
{
    int tick;
    bool running;
    double position;
    double velocity;
    double acceleration;
};

static void simulate(EngineState& state, EngineClock& clock)
{
    state.tick++;

    const double dt = clock.timestep_duration.count();

    state.velocity += state.acceleration * dt;
    state.position += state.velocity * dt;

    std::cout
        << "Tick " << state.tick
        << " | Position: " << state.position
        << " | Velocity: " << state.velocity
        << " | Elapsed: " << clock.elapsed_time.count()
        << '\n';
}

void update(EngineState& state, EngineClock& clock)
{
    simulate(state, clock);
}

void start()
{
    EngineClock clock = {
        .elapsed_time = 0ms,
        .simulation_time = 0ms,
        .accumulated_time = 0ms,
        .max_frame_time = 250ms,
        .min_frame_time = 10ms,
        .delta_time = 0ms,
        .timestep_duration = TickDuration{1}
    };

    EngineState state = {
        .tick = 0,
        .running = true,
        .position = 0,
        .velocity = 1.0,
        .acceleration = 2.0,
    };

    auto previous = Clock::now();

    while (state.running)
    {
        auto timestamp = Clock::now();
        const auto time_frame = std::min<Duration>(timestamp - previous, clock.max_frame_time);
        previous = timestamp;

        clock.delta_time = time_frame;
        clock.elapsed_time += clock.delta_time;
        clock.accumulated_time += time_frame;

        while (clock.accumulated_time >= clock.timestep_duration)
        {
            if (state.tick >= 600) // todo: make an actual exit feature
            {
                state.running = false;
                break;
            }

            update(state, clock);
            clock.accumulated_time -= clock.timestep_duration;
        }

        std::this_thread::sleep_for(1ms);
    }
}

int main()
{
    start();
    return 0;
}
