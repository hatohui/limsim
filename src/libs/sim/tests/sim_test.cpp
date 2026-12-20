#include <hatogin/sim/sim_runtime.hpp>

#include <doctest/doctest.h>

TEST_CASE("sim runtime registers no LIMSIM modules yet") {
    hatogin::core::Engine engine;
    hatogin::world::World world;
    hatogin::sim::register_game_modules(engine, world);
    CHECK(engine.module_count() == 0);
}
