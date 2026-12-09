# Module: `core::commands_and_state`

## Owned Files and Types

- `src/libs/core/include/hatogin/core/command.hpp` — `SetAccelerationCommand`, `SetPausedCommand`, `ResetCommand`, `Command` (`std::variant`)
- `src/libs/core/include/hatogin/core/state.hpp` — `tick_t` (`std::uint64_t`), `EngineState`, `EngineSnapshot`

## Dependencies

- `<cstdint>`, `<variant>` only.

## Technical Behavior

### Typed Commands (`std::variant`)
- `SetAccelerationCommand { double value }`: sets `state_.acceleration`.
- `SetPausedCommand { bool paused }`: sets `state_.paused`.
- `ResetCommand {}`: resets `state_` to `EngineState{}` and `clock_.simulated_time` to zero.
- Dispatched in `Engine::apply_commands()` via `std::visit` with compile-time exhaustiveness ([command-event-sim.md](../../patterns/command-event-sim.md)).

### State (`EngineState` / `EngineSnapshot`)
- `EngineState` holds `tick`, `sim_time_ms`, `position`, `velocity`, `acceleration`, `paused`.
- `EngineSnapshot` pairs `EngineState` with monotonic `revision` (`std::uint64_t`) for change detection across `libs/save` and `apps/server`.

## What It Affects

| Change | Affects |
|---|---|
| Adding/modifying a field in `EngineState` | [docs/data/server-state.md](../../data/server-state.md), `libs/net::format_state_line()`, `libs/save` (`PgStateStore`, `docker/postgres/init.sql`), `src/api`, and Unity snapshot parser (`HatoginClient.cs`) |
| Adding a new command struct to `Command` | Compiler enforces handling in `Engine::apply_commands()`; update `libs/net::parse_client_line()` and unit tests |

## Invariants

- Every state field synced to clients must be classified in [docs/data/server-state.md](../../data/server-state.md).
- Commands are processed strictly in FIFO arrival order per tick.
