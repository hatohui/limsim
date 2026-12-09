#pragma once

#include <hatogin/save/pg_client.hpp>
#include <hatogin/save/state_store.hpp>

#include <mutex>

namespace hatogin::save {

class PgStateStore final : public StateStore {
  public:
    explicit PgStateStore(PgConfig config);

    bool connect();

    [[nodiscard]] std::optional<core::EngineState> load() override;
    bool save(const core::EngineState& state) override;

  private:
    PgConfig config_;
    PgClient client_;
    std::mutex mutex_;

    bool ensure_connected();
    bool ensure_schema();
};

} // namespace hatogin::save
