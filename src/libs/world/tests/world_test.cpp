#include <hatogin/core/engine.hpp>
#include <hatogin/world/event_flush_module.hpp>
#include <hatogin/world/world.hpp>

#include <doctest/doctest.h>

TEST_CASE("event flush module clears per-tick events on tick and reset") {
    hatogin::core::Engine engine;
    hatogin::world::World world;
    engine.register_module(hatogin::world::make_event_flush_module(world.events));
    CHECK(engine.module_count() == 1);

    world.events.emit({.source = "player", .type = "moved", .payload = "1,0,0"});
    CHECK(world.events.events().size() == 1);
    engine.step_once();
    CHECK(world.events.events().empty());

    world.events.emit({.source = "player", .type = "moved", .payload = "2,0,0"});
    engine.enqueue(hatogin::core::ResetCommand{});
    engine.step_once();
    CHECK(world.events.events().empty());
}
