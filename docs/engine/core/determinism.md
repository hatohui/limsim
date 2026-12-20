# Module: `core::determinism`

## Scope

Cross-cutting determinism rules enforced across `libs/core` and `games/limsim/sim`.

## Technical Rules

- **Portable Seeded RNG**: All randomness flows through a self-contained PRNG in `libs/core` (e.g., PCG / xoshiro). Standard library distributions (`std::uniform_int_distribution`, etc.) are prohibited in simulation rules because implementations differ across libstdc++, libc++, and MSVC STL.
- **Strongly Typed IDs**: Entities use typed wrappers over integer/generational IDs (`PlayerId`, `ObjectId`, `NpcId`, `QuestId`) stored in contiguous or ordered containers. Never iterate hash maps (`std::unordered_map`) when order affects simulation outcomes or events.
- **No Wall-Clock Leakage**: Simulation rules read `tick` and `simulated_time` only—never `std::chrono::system_clock` or `steady_clock`.
- **Uniform Error Model**: Return `std::expected<T, Error>` (C++23) for fallible validation and loading; do not throw exceptions across simulation or C API boundaries.

## What It Affects

| Rule | Affects |
|---|---|
| Seeded RNG state | Must be included in `libs/save` snapshots so save → load continues the exact same random stream |
| Ordered storage & fixed `dt` | Guarantees identical `World` hashes across Windows (MSVC/MinGW) and Linux (GCC/Clang) CI runs and enables command-log replay testing |
