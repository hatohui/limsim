#pragma once

#include <cstdint>

namespace hatogin::core {

using tick_t = std::uint64_t;

struct EngineState {
    tick_t tick = 0;
    std::uint64_t sim_time_ms = 0;
    double position = 0.0;
    double velocity = 0.0;
    double acceleration = 0.0;
    bool paused = false;
};

struct EngineSnapshot {
    EngineState state{};
    std::uint64_t revision = 0;
};

} // namespace hatogin::core
