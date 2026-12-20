# Module: `core::clock`

## Owned Files and Types

- `src/libs/core/include/hatogin/core/duration.hpp` — `duration` (`std::chrono::duration<double>`)
- `src/libs/core/include/hatogin/core/clock.hpp` — `tick_duration` (`1/60` s), `EngineClock`

## Dependencies

- Standard library (`<chrono>`, `<ratio>`) only.

## Technical Behavior

`EngineClock` tracks fixed-timestep accumulation driven by `Engine::run()`:
- `delta_time`: wall-clock frame delta clamped to `max_frame_time` (`0.25` s) to prevent catch-up spirals after stalls or debugger pauses.
- `elapsed_time`: total clamped wall time elapsed since loop start.
- `accumulated_time`: incremented by `delta_time * time_scale`; drained in discrete `timestep_duration` (`1/60` s) chunks, calling `Engine::step_once()` once per chunk.
- `simulated_time`: advances strictly inside `Engine::update()` only when `!state_.paused`, synchronized with `EngineState::sim_time_ms`.

## What It Affects

| Field / Change | Affects |
|---|---|
| `timestep_duration` | Fixed `dt` passed to `Engine::update()`, deterministic `sim_time_ms` derivation (`tick * timestep_duration`), and all timers/expiry in `games/limsim/sim` |
| `time_scale` | Speeds up or slows down fixed-step execution rate relative to wall time without changing per-tick `dt` |
| `max_frame_time` | Caps maximum steps executed per wakeup after a stall |

## Invariants

- Simulation math always uses fixed `timestep_duration`, never raw `delta_time`.
- `simulated_time` and `EngineState::sim_time_ms` never advance while `state_.paused` is `true`.
- Changing `time_scale` never alters per-tick integration results for the same tick count.
