#include <hatogin/server/run_server.hpp>
#include <hatogin/world/event_flush_module.hpp>

namespace hatogin::server {

void register_all_modules(const GameDefinition& game, core::Engine& engine, world::World& world) {
    if (game.register_modules) {
        game.register_modules(engine, world);
    }
    engine.register_module(world::make_event_flush_module(world.events));
}

} // namespace hatogin::server
