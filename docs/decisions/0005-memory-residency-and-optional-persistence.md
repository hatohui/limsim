# 0005: Memory residency policy and opt-in PostgreSQL persistence

Status: accepted (2026-12-10)

## Context

Previously, `apps/server` unconditionally instantiated `save::PgStateStore` against `127.0.0.1:5432` and started `save::PersistenceWorker` even when running standalone locally without PostgreSQL. On Windows, retrying TCP connections to a closed localhost port blocks for ~2 seconds every flush interval and on shutdown. At the same time, long-running simulation sessions need clear rules on what belongs in RAM versus persistent storage so active memory stays bounded.

## Decision

1. **Opt-in PostgreSQL Persistence**
   - `apps/server` only connects to PostgreSQL and starts `save::PersistenceWorker` when `PGHOST` is explicitly configured in the environment (dedicated/hosted server deployments) and the initial `connect()` succeeds.
   - Standalone local runs and Steam self-hosted sessions do not require a PostgreSQL daemon. Without `PGHOST`, `apps/server` runs purely in-memory with zero background database polling; future local saves will use a file or SQLite `StateStore` implementation.

2. **RAM vs. Storage Residency Policy**
   - **Hot (RAM, persisted via snapshots)**: active simulation state required by 60 Hz deterministic ticks (`tick`, `paused`, `rng_seed`, player state, active world objects, active NPCs/quests, active lab machines/samples, `money`, `inventory_slots[]`).
   - **Static (RAM, immutable after load)**: parsed `content_catalog` definitions and `world_bounds`; drop raw JSON strings once parsed into compact structs.
   - **Warm (compact IDs/flags in RAM, full records in storage)**: `unlocked_certs[]` and discovered substance/reaction IDs for O(1) rule checks.
   - **Cold (storage only, loaded on demand)**: unbounded historical data such as completed/expired quest history, lab test reports, transaction ledgers, full logbook text, and inactive save slots.
   - **Ephemeral (RAM only, never persisted)**: per-tick `EventBus` (flushed every tick), `server_rss_kb`, and derived caches.

## Consequences

- Standalone local runs start and shut down immediately with zero wasted TCP connection retries.
- Active simulation RAM stays bounded regardless of session length because historical records are never accumulated in `WorldState`.
- Dedicated servers opt into PostgreSQL persistence simply by setting `PGHOST` (plus optional `PGPORT`, `PGUSER`, `PGPASSWORD`, `PGDATABASE`).
