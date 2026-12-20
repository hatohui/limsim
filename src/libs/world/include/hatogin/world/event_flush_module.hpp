#pragma once

#include <hatogin/core/sim_module.hpp>
#include <hatogin/world/event_bus.hpp>

#include <memory>

namespace hatogin::world {

// Clears per-tick events at the end of every simulation step or reset. Register it last.
[[nodiscard]] std::unique_ptr<core::ISimModule> make_event_flush_module(EventBus& events);

} // namespace hatogin::world
