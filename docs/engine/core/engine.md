# Module: `core::engine`

## Owned Files and Types

- `src/libs/core/include/hatogin/core/engine.hpp`
- `src/libs/core/src/engine.cpp`
- Type: `hatogin::core::Engine`

## Dependencies

- `core::EngineClock`, `core::Command`, `core::EngineState`, `core::EngineSnapshot`

## Technical Behavior

### Lifecycle
- `run()`: Sets `running_ = true`, loops with `std::chrono::steady_clock`, feeds `EngineClock`, calls `step_once()` for every accumulated `timestep_duration`, and sleeps `1 ms` per outer iteration.
- `stop()`: Sets `running_ = false` (atomic) so `run()` exits cleanly.
- `step_once()`: Deterministic single-tick entry point (callable directly from unit tests and `apps/cli` without starting `run()`). Executes `apply_commands()` then `update()`.

### Threading and Lock Discipline
- Two mutexes: `queue_mutex_` (guards `pending_commands_`) and `state_mutex_` (guards `state_` and `state_revision_`).
- `enqueue(cmd)` locks only `queue_mutex_`.
- `get_state()`, `get_snapshot()`, `state_revision()`, and `load_state(state)` lock only `state_mutex_`.
- `apply_commands()` swaps `pending_commands_` into a local `std::vector<Command>` under `queue_mutex_`, releases `queue_mutex_`, then acquires `state_mutex_` to apply commands via `std::visit`, incrementing `state_revision_` on each applied command.
- `update()` locks `state_mutex_`; if `state_.paused` is `true`, returns immediately without incrementing `tick`, `sim_time_ms`, or `state_revision_`.

## What It Affects

| Operation | Affects |
|---|---|
| `step_once()` / `update()` | Increments `state_.tick`, updates `state_.sim_time_ms`, and bumps `state_revision_`; automatically detected by `save::PersistenceWorker` and `apps/server` client broadcasters |
| `load_state(state)` | Overwrites live `state_` and synchronizes `clock_.simulated_time` (deriving `sim_time_ms` from `tick` if omitted in legacy rows) |
| `get_snapshot()` | Returns atomic `{state, revision}` so `save::PersistenceWorker` and `ServerApp` never miss mutations or race revision checks |

## Invariants

- Never hold `queue_mutex_` and `state_mutex_` simultaneously.
- Only `Engine` mutates `state_`; external modules always read snapshots via `get_state()` / `get_snapshot()`.
- `step_once()` produces identical state transitions whether driven by `run()` or directly in tests.
