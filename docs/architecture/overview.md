# Architecture overview

The game core, hatogin, is a set of C++ libraries under `src/libs/`, wrapped by a C API in `src/api/` and composed by executables in `src/apps/`.

| Target | Role | Depends on |
|---|---|---|
| `libs/core` | Simulation loop (`Engine`), fixed-timestep clock, state, commands | none |
| `libs/sim` | Game rules: lab, samples, chemistry, business, missions | core |
| `libs/save` | Persistence (`StateStore`, `PersistenceWorker`, PostgreSQL store) and versioned serialization | core, sim |
| `libs/net` | Cross-platform TCP sockets/listener and client wire protocol | core, sim |
| `api` | `extern "C"` surface for native engine integration | core, sim, save |
| `apps/server` | Thin composition root wiring `core`, `net`, and `save` for external clients (e.g. Unity) | core, sim, save, net |
| `apps/cli` | Local development harness | core |

## In-memory vs. persistence

The live simulation runs strictly in memory inside `libs/core`. `libs/save::PersistenceWorker` runs on a background thread, flushing dirty snapshots to `StateStore` (e.g. `PgStateStore` backed by Docker PostgreSQL) periodically, on explicit `SAVE`, and on shutdown, and loading the latest snapshot on startup.

## Engine boundary (Unity)

All simulation state and rules live in C++ (`libs/core` and `libs/sim`). Unity is purely a visual, audio, and input client: it sends player commands to the C++ core (via `api` or `apps/server`) and renders the returned state, without duplicating simulation logic in C#.
