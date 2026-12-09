# Module: `save::state_store`

## Owned Files and Types

- `src/libs/save/include/hatogin/save/state_store.hpp` — abstract `StateStore` interface
- `src/libs/save/include/hatogin/save/pg_state_store.hpp` / `src/pg_state_store.cpp` — `PgStateStore`
- `src/libs/save/include/hatogin/save/pg_client.hpp` / `src/pg_client.cpp` — `PgClient` (PostgreSQL wire client)
- `docker/postgres/init.sql` — initial PostgreSQL table schema

## Dependencies

- `core::EngineState` (and `libs/sim` serializable state), OS sockets inside `pg_client.cpp`

## Technical Behavior

- `StateStore` defines the storage contract (`load()`, `save(state)`) so `PersistenceWorker` is unit-tested with in-memory fakes (`libs/save/tests/persistence_test.cpp`) without requiring PostgreSQL.
- `PgStateStore` persists row `id = 1` in `engine_state` (`tick`, `sim_time_ms`, `position`, `velocity`, `acceleration`, `paused`, `updated_at`).
- `ensure_schema()` creates `engine_state` if absent and runs `ALTER TABLE ... ADD COLUMN IF NOT EXISTS sim_time_ms BIGINT NOT NULL DEFAULT 0` for forward compatibility with older databases.

## What It Affects

| Change | Affects |
|---|---|
| Adding durable fields to `EngineState` / `World` | `PgStateStore` SQL queries/migrations, `docker/postgres/init.sql`, and `libs/save/tests/` round-trip tests |
| Startup `load()` | Feeds initial `EngineState` into `core::Engine::load_state()` in `apps/server` before `Engine::run()` starts |

## Invariants

- Persist dynamic runtime state only; never persist static definitions loaded from `content/data/`.
- `StateStore` implementations must be safe to call from `PersistenceWorker`'s thread.
