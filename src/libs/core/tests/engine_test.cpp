#include <hatogin/core/engine.hpp>

#include <doctest/doctest.h>

#include <chrono>
#include <thread>

TEST_CASE("engine applies typed commands and advances tick and sim time") {
    hatogin::core::Engine engine;
    const auto initial_rev = engine.state_revision();

    engine.enqueue(hatogin::core::SetAccelerationCommand{.value = 6.0});
    engine.step_once();

    auto state = engine.get_state();
    CHECK(state.tick == 1);
    CHECK(state.sim_time_ms == 17);
    CHECK(state.acceleration == doctest::Approx(6.0));
    CHECK(state.velocity > 0.0);
    CHECK(state.position > 0.0);
    CHECK(engine.state_revision() > initial_rev);

    for (int i = 0; i < 59; ++i) {
        engine.step_once();
    }
    state = engine.get_state();
    CHECK(state.tick == 60);
    CHECK(state.sim_time_ms == 1000);

    engine.enqueue(hatogin::core::SetPausedCommand{.paused = true});
    engine.step_once();
    state = engine.get_state();
    CHECK(state.tick == 60);
    CHECK(state.sim_time_ms == 1000);
    CHECK(state.paused);

    // Additional steps while paused must not advance tick or simulation time.
    engine.step_once();
    state = engine.get_state();
    CHECK(state.tick == 60);
    CHECK(state.sim_time_ms == 1000);

    engine.enqueue(hatogin::core::ResetCommand{});
    engine.step_once();
    state = engine.get_state();
    CHECK(state.tick == 1);
    CHECK(state.sim_time_ms == 17);
    CHECK(state.acceleration == doctest::Approx(0.0));
    CHECK(!state.paused);
}

TEST_CASE("engine restores loaded state and derives sim time when omitted") {
    hatogin::core::Engine engine;
    const hatogin::core::EngineState saved{
        .tick = 120,
        .sim_time_ms = 0,
        .position = 12.5,
        .velocity = 3.0,
        .acceleration = 1.0,
        .paused = false,
    };

    engine.load_state(saved);
    const auto snapshot = engine.get_snapshot();
    CHECK(snapshot.state.tick == 120);
    CHECK(snapshot.state.sim_time_ms == 2000);
    CHECK(snapshot.state.position == doctest::Approx(12.5));

    const hatogin::core::EngineState explicit_time{
        .tick = 120,
        .sim_time_ms = 2500,
        .position = 1.0,
        .velocity = 0.0,
        .acceleration = 0.0,
        .paused = true,
    };
    engine.load_state(explicit_time);
    CHECK(engine.get_state().sim_time_ms == 2500);
}

TEST_CASE("engine run loop advances ticks on fixed step until stopped") {
    hatogin::core::Engine engine;
    std::thread runner(&hatogin::core::Engine::run, &engine);

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds{500};
    while (engine.get_state().tick < 3 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }

    engine.stop();
    runner.join();

    const auto state = engine.get_state();
    CHECK(state.tick >= 3);
    CHECK(state.sim_time_ms >= 50);
}
