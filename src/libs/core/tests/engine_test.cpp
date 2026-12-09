#include <hatogin/core/engine.hpp>

#include <doctest/doctest.h>

#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

class RecordingModule final : public hatogin::core::ISimModule {
  public:
    RecordingModule(std::string module_name, std::vector<std::string>& log)
        : name_(std::move(module_name)), log_(log) {}

    [[nodiscard]] std::string_view name() const override {
        return name_;
    }

    void on_command(const hatogin::core::ModuleCommand& command,
                    hatogin::core::TickContext& /*ctx*/) override {
        log_.push_back(name_ + ":cmd:" + command.action + ":" + command.payload);
    }

    void on_tick(hatogin::core::TickContext& ctx) override {
        REQUIRE(ctx.rng != nullptr);
        log_.push_back(name_ + ":tick:" + std::to_string(ctx.tick));
    }

    void on_reset() override {
        log_.push_back(name_ + ":reset");
    }

  private:
    std::string name_;
    std::vector<std::string>& log_;
};

} // namespace

TEST_CASE("engine advances tick and sim time, pauses, resets, and routes module hooks") {
    hatogin::core::Engine engine(12345ULL);
    CHECK(engine.rng_seed() == 12345ULL);
    CHECK(engine.module_count() == 0);

    std::vector<std::string> log;
    engine.register_module(nullptr);
    engine.register_module(std::make_unique<RecordingModule>("player", log));
    engine.register_module(std::make_unique<RecordingModule>("story", log));
    CHECK(engine.module_count() == 2);

    const auto initial_rev = engine.state_revision();
    engine.enqueue(hatogin::core::ModuleCommand{
        .target = "player",
        .action = "move",
        .payload = "1,0",
    });
    engine.step_once();

    auto state = engine.get_state();
    CHECK(state.tick == 1);
    CHECK(state.sim_time_ms == 17);
    CHECK(engine.state_revision() > initial_rev);
    REQUIRE(log.size() == 3);
    CHECK(log[0] == "player:cmd:move:1,0");
    CHECK(log[1] == "player:tick:1");
    CHECK(log[2] == "story:tick:1");

    log.clear();
    engine.enqueue(hatogin::core::ModuleCommand{
        .target = "",
        .action = "broadcast",
        .payload = "all",
    });
    engine.step_once();
    REQUIRE(log.size() == 4);
    CHECK(log[0] == "player:cmd:broadcast:all");
    CHECK(log[1] == "story:cmd:broadcast:all");
    CHECK(log[2] == "player:tick:2");
    CHECK(log[3] == "story:tick:2");

    for (int i = 0; i < 58; ++i) {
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

    log.clear();
    engine.enqueue(hatogin::core::ResetCommand{});
    engine.step_once();
    state = engine.get_state();
    CHECK(state.tick == 1);
    CHECK(state.sim_time_ms == 17);
    CHECK(!state.paused);
    REQUIRE(log.size() == 4);
    CHECK(log[0] == "player:reset");
    CHECK(log[1] == "story:reset");
    CHECK(log[2] == "player:tick:1");
    CHECK(log[3] == "story:tick:1");
}

TEST_CASE("seeded rng produces deterministic sequences and resets cleanly") {
    hatogin::core::SeededRng rng_a(999ULL);
    hatogin::core::SeededRng rng_b(999ULL);

    const auto a1 = rng_a.next_u64();
    const auto b1 = rng_b.next_u64();
    CHECK(a1 == b1);
    CHECK(rng_a.next_unit_double() == doctest::Approx(rng_b.next_unit_double()));
    CHECK(rng_a.next_bound(0) == 0);
    CHECK(rng_a.next_bound(10) < 10);

    rng_a.reset();
    CHECK(rng_a.next_u64() == a1);

    rng_a.reset(42ULL);
    CHECK(rng_a.seed() == 42ULL);
}

TEST_CASE("engine restores loaded state and derives sim time when omitted") {
    hatogin::core::Engine engine;
    const hatogin::core::EngineState saved{
        .tick = 120,
        .sim_time_ms = 0,
        .paused = false,
    };

    engine.load_state(saved);
    const auto snapshot = engine.get_snapshot();
    CHECK(snapshot.state.tick == 120);
    CHECK(snapshot.state.sim_time_ms == 2000);

    const hatogin::core::EngineState explicit_time{
        .tick = 120,
        .sim_time_ms = 2500,
        .paused = true,
    };
    engine.load_state(explicit_time);
    CHECK(engine.get_state().sim_time_ms == 2500);
    CHECK(engine.get_state().paused);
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
