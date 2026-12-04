#pragma once
#include "duration.hpp"

namespace hatogin::core
{
    using namespace std::chrono_literals;
    using tick_duration = std::chrono::duration<double, std::ratio<1, 60>>;

    struct EngineClock
    {
        duration elapsed_time = duration::zero();
        duration simulated_time = duration::zero();
        duration accumulated_time = duration::zero();
        duration max_frame_time = duration{0.25};
        duration delta_time = duration::zero();
        duration timestep_duration = tick_duration{1};

        double time_scale = 1.0;
    };
}
