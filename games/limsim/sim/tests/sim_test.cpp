#include <limsim/sim/sim_runtime.hpp>

#include <doctest/doctest.h>

TEST_CASE("limsim registers no rule modules yet") {
    hatogin::core::Engine engine;
    hatogin::world::World world;
    limsim::sim::register_modules(engine, world);
    CHECK(engine.module_count() == 0);
}
