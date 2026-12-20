#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/server/game_definition.hpp>
#include <hatogin/world/world.hpp>

namespace hatogin::server {

// Registers the game's modules, then the engine's event flush last.
void register_all_modules(const GameDefinition& game, core::Engine& engine, world::World& world);

// Loads config and content, then runs the simulation and TCP server until stopped. Returns the
// process exit code.
[[nodiscard]] int run_server(const GameDefinition& game);

} // namespace hatogin::server
