#include <hatogin/core/engine.hpp>

#include <iostream>

int main() {
    hatogin::core::Engine engine;

    for (int i = 0; i < 60; ++i) {
        engine.step_once();
    }

    const auto state = engine.get_state();
    std::cout << "Tick " << state.tick << " | SimTimeMs: " << state.sim_time_ms
              << " | Paused: " << (state.paused ? "true" : "false") << '\n';
    return 0;
}
