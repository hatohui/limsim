#include <hatogin/sim/sim_runtime.hpp>
#include <hatogin/sim/world_state.hpp>

#include <doctest/doctest.h>

TEST_CASE("sim runtime registers modules and flushes per-tick domain events") {
    hatogin::core::Engine engine;
    hatogin::sim::WorldState world;
    hatogin::sim::register_game_modules(engine, world);
    CHECK(engine.module_count() >= 1);

    engine.enqueue(hatogin::core::ModuleCommand{
        .target = "event_flush",
        .action = "noop",
        .payload = "",
    });
    world.events.emit({.source = "player", .type = "moved", .payload = "1,0,0"});
    CHECK(world.events.events().size() == 1);

    engine.step_once();
    CHECK(world.events.events().empty());

    world.events.emit({.source = "player", .type = "moved", .payload = "2,0,0"});
    engine.enqueue(hatogin::core::ResetCommand{});
    engine.step_once();
    CHECK(world.events.events().empty());
}
