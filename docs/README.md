# Docs Index

`docs/` is the source of truth for the game. Trello (`https://trello.com/b/tBav0umF/limsim`) is for planning.

## Folders

| Folder | Holds | Info you can find |
|---|---|---|
| [architecture/](architecture/README.md) | System and engine architecture | C++ target layout, library dependency rules, persistence worker model, Unity engine boundary |
| [data/](data/README.md) | Runtime state and data contracts | Authoritative server state fields (streaming snapshots vs. query-once data), content data schemas |
| [decisions/](decisions/README.md) | Architecture Decision Records (ADRs) | Accepted technical choices, rationale, and consequences |
| [engine/](engine/README.md) | Module-level C++ engine specifications | Per-module behavior, threading, invariants, and cross-module impact for `core`, `sim`, `net`, `save`, `api`, and `server` |
| [game/](game/README.md) | Game specification | Gameplay rules, unlockable mechanics, passive upgrade trees, progression timelines, missions, story, and dialogue scripts |
| [guides/](guides/README.md) | Contributor and engineering guides | C++23 style, naming, formatting/linting, extensibility rules, and build workflows |
| [patterns/](patterns/README.md) | Coding patterns | Standard C++ and client-server implementation patterns (command/event loop, data-driven registries, authoritative state sync) |
| [workflows/](workflows/README.md) | Reusable agent workflows | Step-by-step procedures for recurring tasks (adding state fields, indexing docs, building and verifying changes) |
