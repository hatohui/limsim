# Core Module Index (`libs/core`)

`src/libs/core/` — engine-agnostic simulation runtime. Depends on nothing inside `src/`.

## Contents

| File | Info you can find |
|---|---|
| [clock.md](clock.md) | `EngineClock`, `duration`, `tick_duration` (`1/60` s), accumulator math, clamping, and time-scale impact |
| [engine.md](engine.md) | `Engine` tick loop, `run()`/`stop()`/`step_once()`, mutex locking order, and thread ownership |
| [commands-and-state.md](commands-and-state.md) | `Command` queue, `apply_commands()`, `EngineState` ownership, and typed-command / event-bus contract |
| [engine-config.md](engine-config.md) | `EngineConfig` defaults, per-game `config/game.json` overrides, allowed-range validation, and which values are fixed per session |
| [determinism.md](determinism.md) | Portable seeded RNG, strong IDs, replay equivalence, and `std::expected` error handling |
