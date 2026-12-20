#include <hatogin/core/engine.hpp>
#include <hatogin/world/event_flush_module.hpp>
#include <hatogin/world/world.hpp>

#include <doctest/doctest.h>

#include <utility>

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

TEST_CASE("event flush module is named and ignores commands") {
    hatogin::core::Engine engine;
    hatogin::world::World world;
    auto flush = hatogin::world::make_event_flush_module(world.events);
    CHECK(flush->name() == "event_flush");
    engine.register_module(std::move(flush));

    world.events.emit({.source = "player", .type = "moved", .payload = ""});
    engine.enqueue(hatogin::core::ModuleCommand{
        .target = "event_flush",
        .action = "noop",
        .payload = "",
    });
    engine.step_once();
    CHECK(world.events.events().empty());
}
