# Engine Index

Module-by-module technical specifications for the C++23 `hatogin` engine, a reusable, game-agnostic engine (`src/libs/`, `src/api/`). Games built on it live in `games/` and only supply rules, content and config ([ADR 0005](../decisions/0005-engine-game-split-and-configurable-numbers.md)). Each module doc records what it owns, how it executes, and what downstream modules it affects.

## Folders

| Folder | Target | Holds | Info you can find |
|---|---|---|---|
| [core/](core/README.md) | `libs/core` | Clock, tick loop, commands, state, determinism | Fixed-timestep math, mutex/threading boundaries, command queue drain, state mutation, and RNG/ID rules |
| [content/](content/README.md) | `libs/content` | Content catalog for any game | Loading `<content_dir>/<category>/<id>.json`, lookup and load errors |
| [world/](world/README.md) | `libs/world` | Entities, rooms, colliders, movement, interaction, carry, containers, sessions | Engine-owned spatial systems, `MovementModule`, multiplayer sessions, reconnect and prediction contract |
| [sim/](sim/README.md) | `games/limsim/sim` (`limsim_sim`) | LIMSIM domain simulation modules | Module ownership (`player`, `lab`, `samples`, `chemistry`, `business`, `missions`, `story`), phase order, and cross-module event impact |
| [net/](net/README.md) | `libs/net` | Wire protocol and TCP sockets | Text line parsing/formatting, socket timeout semantics, and client-facing wire contract |
| [save/](save/README.md) | `libs/save` | Persistence worker and state stores | Background dirty-flush loop, `StateStore` / `PgStateStore` contract, and snapshot versioning |
| [api/](api/README.md) | `src/api` | Native C ABI surface | `hatogin.h` exports, opaque handles, and C boundary constraints |
| [server/](server/README.md) | `libs/server` (`hatogin_server`) | Headless server library with the `GameDefinition` hook | `run_server()`, accept loop, per-client broadcaster thread, command dispatch, and wiring between `core`, `net`, and `save` |

Configuration of every engine number: [core/engine-config.md](core/engine-config.md).

## Cross-Module Impact Map

| Change in | Affects |
|---|---|
| `core::EngineClock` (`timestep_duration`, `time_scale`) | Tick rate, `simulated_time` progression, physics/timer scaling in `games/limsim/sim`, broadcast cadence perceived by clients |
| `core::EngineState` / `sim` world fields | `docs/data/server-state.md`, `libs/net` (`format_state_line`), `libs/save` (`StateStore` schema/migrations), `src/api` C structs, Unity snapshot parser |
| `core::Command` / `sim` commands | `libs/net` (`parse_client_line`), `libs/server` (`dispatch_line`), `apps/cli` REPL, `src/api` command submission |
| `libs/net` protocol format | `libs/server` dispatch/broadcast and Unity network client |
| `libs/save` `StateStore` schema | `PgStateStore` SQL schema, `libs/save/tests/` migration fixtures, startup recovery in `libs/server` (`run_server()`) |
