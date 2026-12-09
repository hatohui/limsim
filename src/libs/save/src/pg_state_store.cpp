#include <hatogin/save/pg_state_store.hpp>

#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

namespace hatogin::save {

PgStateStore::PgStateStore(PgConfig config) : config_(std::move(config)) {}

bool PgStateStore::connect() {
    const std::scoped_lock lock(mutex_);
    return ensure_connected() && ensure_schema();
}

std::optional<core::EngineState> PgStateStore::load() {
    const std::scoped_lock lock(mutex_);
    if (!ensure_connected()) {
        return std::nullopt;
    }

    const auto res =
        client_.query("SELECT tick, sim_time_ms, position, velocity, acceleration, paused "
                      "FROM engine_state WHERE id = 1;");
    if (!res.ok || res.rows.empty() || res.rows[0].size() < 6) {
        return std::nullopt;
    }

    const auto& row = res.rows[0];
    try {
        core::EngineState state;
        state.tick = std::stoull(row[0]);
        state.sim_time_ms = std::stoull(row[1]);
        state.position = std::stod(row[2]);
        state.velocity = std::stod(row[3]);
        state.acceleration = std::stod(row[4]);
        state.paused = (row[5] == "t" || row[5] == "true" || row[5] == "1");
        return state;
    } catch (...) {
        return std::nullopt;
    }
}

bool PgStateStore::save(const core::EngineState& state) {
    const std::scoped_lock lock(mutex_);
    if (!ensure_connected()) {
        return false;
    }

    const char* paused_sql = state.paused ? "TRUE" : "FALSE";
    std::ostringstream sql;
    sql << std::setprecision(15);
    sql << "INSERT INTO engine_state "
           "(id, tick, sim_time_ms, position, velocity, acceleration, paused, updated_at) ";
    sql << "VALUES (1, " << state.tick << ", " << state.sim_time_ms << ", " << state.position
        << ", " << state.velocity << ", " << state.acceleration << ", " << paused_sql
        << ", NOW()) ";
    sql << "ON CONFLICT (id) DO UPDATE SET ";
    sql << "tick = EXCLUDED.tick, sim_time_ms = EXCLUDED.sim_time_ms, ";
    sql << "position = EXCLUDED.position, velocity = EXCLUDED.velocity, ";
    sql << "acceleration = EXCLUDED.acceleration, paused = EXCLUDED.paused, updated_at = NOW();";

    return client_.query(sql.str()).ok;
}

bool PgStateStore::ensure_connected() {
    if (client_.is_connected()) {
        return true;
    }
    return client_.connect(config_);
}

bool PgStateStore::ensure_schema() {
    const auto create_res = client_.query("CREATE TABLE IF NOT EXISTS engine_state ("
                                          "id INTEGER PRIMARY KEY, "
                                          "tick BIGINT NOT NULL, "
                                          "sim_time_ms BIGINT NOT NULL DEFAULT 0, "
                                          "position DOUBLE PRECISION NOT NULL, "
                                          "velocity DOUBLE PRECISION NOT NULL, "
                                          "acceleration DOUBLE PRECISION NOT NULL, "
                                          "paused BOOLEAN NOT NULL, "
                                          "updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW());");
    if (!create_res.ok) {
        return false;
    }

    return client_
        .query("ALTER TABLE engine_state "
               "ADD COLUMN IF NOT EXISTS sim_time_ms BIGINT NOT NULL DEFAULT 0;")
        .ok;
}

} // namespace hatogin::save
