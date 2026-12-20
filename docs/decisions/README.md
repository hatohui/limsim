# Decisions Index (ADRs)

## Contents

| File | Info you can find |
|---|---|
| [0001-engine-agnostic-core.md](0001-engine-agnostic-core.md) | Decision to keep game rules in engine-agnostic C++ libraries behind an `extern "C"` boundary |
| [0002-unity-purely-visuals.md](0002-unity-purely-visuals.md) | Decision that Unity is strictly a presentation, audio, and input client with no simulation logic |
| [0003-mvp-tcp-server-transport.md](0003-mvp-tcp-server-transport.md) | Decision to use `apps/server` TCP (`libs/net` NDJSON) as the sole Unity transport during MVP |
| [0004-modular-sim-and-unity-features.md](0004-modular-sim-and-unity-features.md) | Decision to separate engine/integration kernels from pluggable C++ `ISimModule` domain modules and isolated Unity `Game.Features.*` assemblies |
| [0005-engine-game-split-and-configurable-numbers.md](0005-engine-game-split-and-configurable-numbers.md) | Decision that hatogin is a reusable game-agnostic engine with games built on top, integer millimetre positions, box colliders, per-game configurable numbers, and the `com.hatogin.client` Unity package |
| [0006-multiplayer-server-authoritative.md](0006-multiplayer-server-authoritative.md) | Decision for server-authoritative multiplayer only (no lockstep): host, pause, ready-up, disconnect item rules, reconnect grace, and client-side prediction |
| [0007-memory-residency-and-optional-persistence.md](0007-memory-residency-and-optional-persistence.md) | Decision to make PostgreSQL persistence opt-in (`PGHOST`) and split state into hot/static/warm/cold/ephemeral memory residency tiers |
