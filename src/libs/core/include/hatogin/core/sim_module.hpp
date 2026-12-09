#pragma once

#include <hatogin/core/command.hpp>
#include <hatogin/core/rng.hpp>
#include <hatogin/core/state.hpp>

#include <cstdint>
#include <string_view>

namespace hatogin::core {

struct TickContext {
    tick_t tick = 0;
    std::uint64_t sim_time_ms = 0;
    double dt_seconds = 0.0;
    SeededRng* rng = nullptr;
};

// Extension point for domain simulation modules registered into core::Engine.
class ISimModule {
  public:
    ISimModule() = default;
    ISimModule(const ISimModule&) = delete;
    ISimModule& operator=(const ISimModule&) = delete;
    ISimModule(ISimModule&&) = delete;
    ISimModule& operator=(ISimModule&&) = delete;
    virtual ~ISimModule() = default;

    [[nodiscard]] virtual std::string_view name() const = 0;
    virtual void on_command(const ModuleCommand& command, TickContext& ctx) = 0;
    virtual void on_tick(TickContext& ctx) = 0;
    virtual void on_reset() = 0;
};

} // namespace hatogin::core
