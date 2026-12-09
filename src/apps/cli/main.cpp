#include <hatogin/core/engine.hpp>

#include <iostream>

int main() {
    hatogin::core::Engine engine;
    engine.enqueue(hatogin::core::SetAccelerationCommand{.value = 2.0});

    for (int i = 0; i < 60; ++i) {
        engine.step_once();
    }

    const auto state = engine.get_state();
    std::cout << "Tick " << state.tick << " | SimTimeMs: " << state.sim_time_ms
              << " | Position: " << state.position << " | Velocity: " << state.velocity << '\n';
    return 0;
}
