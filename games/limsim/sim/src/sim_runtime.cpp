#include <limsim/sim/sim_runtime.hpp>

namespace limsim::sim {

void register_modules(hatogin::core::Engine& /*engine*/, hatogin::world::World& /*world*/) {
    // Rule modules register here in phase order:
    // samples -> lab/chemistry -> missions -> business -> story.
}

} // namespace limsim::sim
