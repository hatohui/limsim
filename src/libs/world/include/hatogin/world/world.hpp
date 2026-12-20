#pragma once

#include <hatogin/content/content_catalog.hpp>
#include <hatogin/world/event_bus.hpp>

namespace hatogin::world {

// Shared container owned by the simulation host and accessed by registered ISimModules.
struct World {
    content::ContentCatalog catalog;
    EventBus events;
};

} // namespace hatogin::world
