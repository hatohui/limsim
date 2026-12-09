#pragma once

#include <hatogin/sim/content_catalog.hpp>
#include <hatogin/sim/event_bus.hpp>

namespace hatogin::sim {

// Shared domain container owned by the simulation host and accessed by registered ISimModules.
struct WorldState {
    ContentCatalog catalog;
    EventBus events;
};

} // namespace hatogin::sim
