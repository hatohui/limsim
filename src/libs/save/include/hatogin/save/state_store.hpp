#pragma once

#include <hatogin/core/state.hpp>

#include <optional>

namespace hatogin::save {

class StateStore {
  public:
    StateStore() = default;
    virtual ~StateStore() = default;

    StateStore(const StateStore&) = delete;
    StateStore& operator=(const StateStore&) = delete;
    StateStore(StateStore&&) = delete;
    StateStore& operator=(StateStore&&) = delete;

    [[nodiscard]] virtual std::optional<core::EngineState> load() = 0;
    virtual bool save(const core::EngineState& state) = 0;
};

} // namespace hatogin::save
