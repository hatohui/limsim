#include <hatogin/sim/sim_runtime.hpp>

#include <memory>

namespace hatogin::sim {

namespace {

// Clears per-tick domain events at the end of every simulation step or reset.
class EventFlushModule final : public core::ISimModule {
  public:
    explicit EventFlushModule(EventBus& events) : events_(&events) {}

    [[nodiscard]] std::string_view name() const override {
        return "event_flush";
    }

    void on_command(const core::ModuleCommand& /*command*/, core::TickContext& /*ctx*/) override {}

    void on_tick(core::TickContext& /*ctx*/) override {
        events_->clear();
    }

    void on_reset() override {
        events_->clear();
    }

  private:
    EventBus* events_;
};

} // namespace

void register_game_modules(core::Engine& engine, WorldState& world) {
    // Domain modules register here in phase order:
    // player -> samples -> lab/chemistry -> missions -> business -> story -> event_flush.
    engine.register_module(std::make_unique<EventFlushModule>(world.events));
}

} // namespace hatogin::sim
