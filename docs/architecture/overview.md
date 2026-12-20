# Architecture overview

The game core, hatogin, is a reusable, game-agnostic engine: a set of C++ libraries under `src/libs/`, wrapped by a C API in `src/api/` and composed by executables in `src/apps/`. Games (`games/limsim`, `games/template`) are built on top and supply only rules, content and config ([ADR 0005](../decisions/0005-engine-game-split-and-configurable-numbers.md)).

Planned targets, not yet in the code: `libs/content` (JSON loading and validation, moved out of `sim`), `libs/world` (entities, rooms, colliders, `MovementModule`, interaction, carry, containers, sessions), a `hatogin_server` library with a `GameDefinition` hook, and `games/*` ( `libs/sim` becomes `games/limsim/sim`).

| Target | Role | Depends on |
|---|---|---|
| `libs/core` | Game-agnostic simulation kernel (`Engine`, fixed-step clock, `SeededRng`, `ISimModule`, commands) | none |
| `libs/sim` | Domain simulation runtime (`ContentCatalog`, `EventBus`, `WorldState`) and pluggable game modules | core |
| `libs/save` | Persistence (`StateStore`, `PersistenceWorker`, PostgreSQL store) and versioned serialization | core, sim |
| `libs/net` | Cross-platform TCP sockets/listener and client wire protocol | core, sim |
| `api` | `extern "C"` surface for native engine integration | core, sim, save |
| `apps/server` | Thin composition root wiring `core`, `sim`, `net`, and `save` for external clients (e.g. Unity) | core, sim, save, net |
| `apps/cli` | Local development harness | core |

## Engine configuration

Every engine number has a default in `EngineConfig` and is overridden per game in `games/<game>/config/game.json` ([engine-config.md](../engine/core/engine-config.md)).

## In-memory vs. persistence

The live simulation runs strictly in memory inside `libs/core`. `libs/save::PersistenceWorker` runs on a background thread, flushing dirty snapshots to `StateStore` (e.g. `PgStateStore` backed by Docker PostgreSQL) periodically, on explicit `SAVE`, and on shutdown, and loading the latest snapshot on startup.

## Engine boundary (Unity)

All simulation state and rules live in C++ (`libs/core` and `libs/sim`). Unity is purely a visual, audio, and input client: it sends player commands to the C++ core (via `apps/server` during MVP) and renders the returned state, without duplicating simulation logic in C#.

The Unity client mirrors the C++ one-way dependency model using `.asmdef` assemblies (see [unity-conventions.md](../guides/unity-conventions.md)). Engine client code is moving into the local package `unity/Packages/com.hatogin.client`:

- `Assets/Hatogin/`, becoming the package (`Hatogin.Protocol` ← `Hatogin.Transport` ← `Hatogin.Runtime`, plus `Hatogin.Editor`): server integration layer (snapshots, wire codec, pure C# TCP transport, Unity lifecycle bridge).
- `Assets/Game/` (`Game.Core`, `Game.Input`, isolated `Game.Features.*` modules such as `Game.Features.DevMode`, and `Game.App`): game presentation layer. Feature assemblies never reference each other or `Hatogin.Transport`.
