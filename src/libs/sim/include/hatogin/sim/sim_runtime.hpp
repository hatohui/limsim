#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/sim/world_state.hpp>

namespace hatogin::sim {

// Registers all active domain ISimModules in deterministic tick phase order.
void register_game_modules(core::Engine& engine, WorldState& world);

} // namespace hatogin::sim
