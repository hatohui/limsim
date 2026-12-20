#include <hatogin/world/event_flush_module.hpp>

namespace hatogin::world {

namespace {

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

std::unique_ptr<core::ISimModule> make_event_flush_module(EventBus& events) {
    return std::make_unique<EventFlushModule>(events);
}

} // namespace hatogin::world
