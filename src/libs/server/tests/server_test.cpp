#include <hatogin/core/engine.hpp>
#include <hatogin/server/game_definition.hpp>
#include <hatogin/server/log_text.hpp>
#include <hatogin/server/run_server.hpp>
#include <hatogin/server/server_config.hpp>
#include <hatogin/world/world.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace {

// Records how many events were pending when it ticked.
class EventCountModule final : public hatogin::core::ISimModule {
  public:
    EventCountModule(const hatogin::world::EventBus& events, std::size_t& seen)
        : events_(&events), seen_(&seen) {}

    [[nodiscard]] std::string_view name() const override {
        return "event_count";
    }
    void on_command(const hatogin::core::ModuleCommand& /*command*/,
                    hatogin::core::TickContext& /*ctx*/) override {}
    void on_tick(hatogin::core::TickContext& /*ctx*/) override {
        *seen_ = events_->events().size();
    }
    void on_reset() override {}

  private:
    const hatogin::world::EventBus* events_;
    std::size_t* seen_;
};

} // namespace

TEST_CASE("event flush registers after game modules") {
    std::size_t seen_events = 0;
    const hatogin::server::GameDefinition game{
        .name = "test",
        .default_content_dir = "content",
        .register_modules =
            [&seen_events](hatogin::core::Engine& engine, hatogin::world::World& world) {
                engine.register_module(
                    std::make_unique<EventCountModule>(world.events, seen_events));
            },
    };
    hatogin::core::Engine engine;
    hatogin::world::World world;
    hatogin::server::register_all_modules(game, engine, world);
    CHECK(engine.module_count() == 2);

    world.events.emit({.source = "t", .type = "x", .payload = ""});
    engine.step_once();
    CHECK(seen_events == 1);
    CHECK(world.events.events().empty());
}

TEST_CASE("content dir env override beats game default") {
    CHECK(hatogin::server::resolve_content_dir(std::nullopt, "games/limsim/content") ==
          "games/limsim/content");
    CHECK(hatogin::server::resolve_content_dir(std::string{"/data/x"}, "games/limsim/content") ==
          "/data/x");
}

TEST_CASE("missing content dir produces a warning naming it") {
    const auto missing = std::filesystem::temp_directory_path() / "hatogin_no_such_content_dir";
    std::filesystem::remove_all(missing);
    const auto warning = hatogin::server::content_dir_warning(missing);
    REQUIRE(warning.has_value());
    CHECK(warning->find("hatogin_no_such_content_dir") != std::string::npos);
    CHECK(
        !hatogin::server::content_dir_warning(std::filesystem::temp_directory_path()).has_value());
}

TEST_CASE("log text replaces control characters") {
    CHECK(hatogin::server::sanitize_for_log("games/limsim/content") == "games/limsim/content");
    CHECK(hatogin::server::sanitize_for_log("a\nb\rc\td") == "a?b?c?d");
    CHECK(hatogin::server::sanitize_for_log(std::string_view{"x\0y", 3}) == "x?y");
    CHECK(hatogin::server::sanitize_for_log("\x7f") == "?");
}
