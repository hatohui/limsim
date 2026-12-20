#include <hatogin/sim/sim_runtime.hpp>

namespace hatogin::sim {

void register_game_modules(core::Engine& /*engine*/, world::World& /*world*/) {
    // Domain modules register here in phase order:
    // samples -> lab/chemistry -> missions -> business -> story.
}

} // namespace hatogin::sim
