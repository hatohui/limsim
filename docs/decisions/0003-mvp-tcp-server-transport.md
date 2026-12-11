# 0003: Single TCP server transport for MVP

Status: accepted (2026-12-09)

## Context

The repository exposes both a headless TCP server (`apps/server` + `libs/net`) and a native `extern "C"` boundary (`src/api/include/hatogin/hatogin.h`). Maintaining parallel Unity integrations for both transports during MVP would double client plumbing and protocol surface area.

## Decision

For MVP, Unity communicates exclusively with `apps/server` over TCP using the NDJSON line protocol in `libs/net`. `src/api/include/hatogin/hatogin.h` remains reserved for future in-process native embedding once the simulation surface stabilizes.

## Consequences

- Single client-server integration path to build, debug, and verify during MVP.
- Headless server (`apps/server`) acts as the authoritative simulation host from day one, supporting multiple concurrent clients (e.g., Unity + CLI debug inspector).
- `apps/server` and future `src/api` stay thin adapters over the same `libs/core` and `libs/sim` command/snapshot types.
- Multiplayer is more clients on the same server; lockstep is not used ([0006](0006-multiplayer-server-authoritative.md)).
