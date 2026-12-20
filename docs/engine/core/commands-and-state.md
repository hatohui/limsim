# Module: `core::commands_and_state`

## Owned Files and Types

- `src/libs/core/include/hatogin/core/command.hpp` — `SetPausedCommand`, `ResetCommand`, `ModuleCommand`, `Command` (`std::variant`)
- `src/libs/core/include/hatogin/core/state.hpp` — `tick_t` (`std::uint64_t`), `EngineState`, `EngineSnapshot`
- `src/libs/core/include/hatogin/core/sim_module.hpp` — `TickContext`, `ISimModule`
- `src/libs/core/include/hatogin/core/rng.hpp` — `SeededRng`

## Dependencies

- `<cstdint>`, `<string>`, `<string_view>`, `<variant>` only.

## Technical Behavior

### Typed Commands (`std::variant`)
- `SetPausedCommand { bool paused }`: sets `state_.paused`.
- `ResetCommand {}`: resets `state_` to `EngineState{}`, `clock_.simulated_time` to zero, resets `rng_`, and calls `on_reset()` on every registered `ISimModule`.
- `ModuleCommand { std::string target, action, payload }`: dispatches `on_command()` to matching registered `ISimModule` instances (or all modules when `target` is empty).
- Dispatched in `Engine::apply_commands()` via `std::visit` with compile-time exhaustiveness ([command-event-sim.md](../../patterns/command-event-sim.md)).

### State (`EngineState` / `EngineSnapshot`)
- `EngineState` holds kernel clock state only: `tick`, `sim_time_ms`, `paused`. Domain gameplay state lives inside `games/limsim/sim` modules.
- `EngineSnapshot` pairs `EngineState` with monotonic `revision` (`std::uint64_t`) for change detection across `libs/save` and `libs/server`.

## What It Affects

| Change | Affects |
|---|---|
| Adding/modifying a field in `EngineState` | [docs/data/server-state.md](../../data/server-state.md), `libs/net::format_state_line()`, `libs/save` (`PgStateStore`, `docker/postgres/init.sql`), `src/api`, and Unity parser (`unity/Assets/Hatogin/Protocol/HatoginProtocolParser.cs`) |
| Adding a new kernel command struct to `Command` | Compiler enforces handling in `Engine::apply_commands()`; update `libs/net::parse_client_line()` and unit tests |

## Invariants

- Every state field synced to clients must be classified in [docs/data/server-state.md](../../data/server-state.md).
- Commands are processed strictly in FIFO arrival order per tick.
- `libs/core` stays strictly game-agnostic: no gameplay entities, physics, or content schemas.
