# Pattern: Command / Event Simulation

## Intent

Keep simulation state mutation deterministic, testable, and decoupled from callers (`cli`, `server`, `api`, tests).

## Structure

1. **Input**: Every external action is represented as a typed `Command` struct/variant.
2. **Validate then apply**: Validate preconditions before mutating state; reject invalid commands with a structured failure/rejection event rather than throwing across boundaries or partially mutating state.
3. **Single mutation path**: Only the simulation step (`Engine` / `sim`) mutates world state on a fixed tick.
4. **Output**: State transitions emit typed `Event` values consumed by callers (`libs/net`, `api`, tests).
5. **Determinism**: Use fixed-step ticks and `libs/core` seeded RNG exclusively; avoid non-deterministic platform calls or `std::random` distributions in rules.
