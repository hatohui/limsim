# Module: `save::persistence_worker`

## Owned Files and Types

- `src/libs/save/include/hatogin/save/persistence_worker.hpp`
- `src/libs/save/src/persistence_worker.cpp`
- Type: `hatogin::save::PersistenceWorker`

## Dependencies

- `core::Engine` (`get_snapshot()`, `state_revision()`), `save::StateStore`

## Technical Behavior

- Initializes `last_saved_revision_` from `engine_.state_revision()` on construction.
- Runs a dedicated background `std::thread` (`worker_`) waiting on `cv_` up to `flush_interval_` (default `1000 ms`).
- On each wakeup (and on `stop()`), captures `engine_.get_snapshot()` and flushes whenever `snapshot.revision != last_saved_revision_`, `dirty_` is set, or `flush_requested_` is set.
- On successful `store_.save(snapshot.state)`, advances `last_saved_revision_ = snapshot.revision`; on failure, sets `dirty_ = true` for retry.
- `request_flush()` wakes `cv_` immediately for explicit `SAVE` commands.
- `stop()` exits the loop, joins `worker_`, and performs a final `flush_if_needed()`.

## What It Affects

| Event / Call | Affects |
|---|---|
| Any `core::Engine` mutation (`state_revision_` bump) | Automatically persisted on the next `flush_interval_` even when zero clients are connected |
| `request_flush()` (called on `save` wire message) | Immediately flushes the latest snapshot to `StateStore` |
| `stop()` / destructor | Guarantees final dirty state is flushed before server shutdown |

## Invariants

- Non-copyable and non-movable (owns a running thread).
- Never mutates `core::Engine`; only reads atomic snapshots via `engine_.get_snapshot()`.
- Database I/O latency never stalls `Engine::run()`.
