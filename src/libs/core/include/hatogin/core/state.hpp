#pragma once

namespace hatogin::core
{
    using Tick = std::uint64_t;

    struct EngineState
    {
        Tick tick = 0;
        double position = 0.0;
        double velocity = 0.0;
        double acceleration = 0.0;
    };
}
