#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/world/world.hpp>

namespace limsim::sim {

// Registers LIMSIM rule modules in deterministic tick phase order.
void register_modules(hatogin::core::Engine& engine, hatogin::world::World& world);

} // namespace limsim::sim
