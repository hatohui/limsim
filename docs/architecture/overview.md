# Architecture overview

The game core, hatogin, is a reusable, game-agnostic engine: a set of C++ libraries under `src/libs/`, wrapped by a C API in `src/api/`. Games live under `games/` and supply only rules, content and config ([ADR 0005](../decisions/0005-engine-game-split-and-configurable-numbers.md)). LIMSIM is `games/limsim`; the quick-start `games/template` is planned (ENGINE 18).

| Target | Role | Depends on |
|---|---|---|
| `libs/core` | Game-agnostic simulation kernel (`Engine`, fixed-step clock, `SeededRng`, `ISimModule`, commands) | none |
| `libs/content` | `ContentCatalog`: loads a game's `<content_dir>/<category>/<id>.json` files and maps them to typed `ContentId`s | core |
| `libs/world` | `World` (catalog and `EventBus`) and the event-flush module; entities, rooms, movement and interaction arrive with ENGINE 17 | core, content |
| `libs/save` | Persistence (`StateStore`, `PersistenceWorker`, PostgreSQL store) and versioned serialization | core |
| `libs/net` | Cross-platform TCP sockets/listener and client wire protocol | core |
| `libs/server` (`hatogin_server`) | Runs any game behind the TCP server: `GameDefinition` hook, `run_server()`, `ServerApp` | core, content, world, net, save |
| `api` | `extern "C"` surface for native engine integration | core, content, world, save |
| `games/limsim/sim` (`limsim_sim`) | LIMSIM rule modules, registered by `limsim::sim::register_modules()` | core, world |
| `games/limsim/server` (`limsim_server`) | LIMSIM's executable: a `main()` that calls `run_server()` with LIMSIM's `GameDefinition` | hatogin_server, limsim_sim |
| `apps/cli` | Local development harness | core |

## Engine configuration

Every engine number has a default in `EngineConfig` and is overridden per game in `games/<game>/config/game.json` ([engine-config.md](../engine/core/engine-config.md)).

## In-memory vs. persistence

The live simulation runs strictly in memory inside `libs/core`. `libs/save::PersistenceWorker` runs on a background thread, flushing dirty snapshots to `StateStore` (e.g. `PgStateStore` backed by Docker PostgreSQL) periodically, on explicit `SAVE`, and on shutdown, and loading the latest snapshot on startup.

## Engine boundary (Unity)

All simulation state and rules live in C++ (the hatogin libraries and `games/<game>/sim`). Unity is purely a visual, audio, and input client: it sends player commands to the C++ core (via the game's server executable during MVP) and renders the returned state, without duplicating simulation logic in C#.

The Unity client mirrors the C++ one-way dependency model using `.asmdef` assemblies (see [unity-conventions.md](../guides/unity-conventions.md)). Engine client code is moving into the local package `unity/Packages/com.hatogin.client`:

- `Assets/Hatogin/`, becoming the package (`Hatogin.Protocol` ← `Hatogin.Transport` ← `Hatogin.Runtime`, plus `Hatogin.Editor`): server integration layer (snapshots, wire codec, pure C# TCP transport, Unity lifecycle bridge).
- `Assets/Game/` (`Game.Core`, `Game.Input`, isolated `Game.Features.*` modules such as `Game.Features.DevMode`, and `Game.App`): game presentation layer. Feature assemblies never reference each other or `Hatogin.Transport`.
