#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/world/world.hpp>

namespace hatogin::sim {

// Registers LIMSIM domain ISimModules in deterministic tick phase order.
void register_game_modules(core::Engine& engine, world::World& world);

} // namespace hatogin::sim
