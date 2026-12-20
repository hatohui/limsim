# Server State Contract

Authoritative simulation state owned by the C++ server (`libs/core`, `libs/world`, game modules), split by sync cadence.

All positions and sizes are whole millimetres (`int32`) and angles are integer yaw; no floats appear in state that changes game outcomes.

## Streaming / Snapshot Data

Updated continuously and synced to clients on tick or state change.

### Clock (`libs/core`)
- `tick` (`uint64`) : fixed-step simulation tick counter
- `sim_time_ms` (`uint64`) : elapsed simulation time derived from `tick * step_ms`
- `paused` (`bool`) : whether the simulation clock is paused

### Host Diagnostics (`apps/server`)
- `server_rss_kb` (`uint64`) : server process resident memory (RSS) in KiB for dev mode leak inspection (not persisted)

### Player (`libs/world`)
- `position` (`x, y, z`, `int32` millimetres) : player's location in the world; Y up, X east, Z north
- `facing` (`uint16` yaw, 65,536 = one turn) : player's facing direction; 0 faces +Z, increases clockwise seen from above
- `velocity` (`x, y, z`, `int32` mm per tick) : current movement vector
- `held_object_id` (optional `uint64`) : object currently carried by the player

### Dynamic World Objects (`libs/world`)
- `objects[].object_id` (`uint64`) : runtime entity identifier
- `objects[].position` (`x, y, z`, `int32` mm) : object's location when placed in the world
- `objects[].holder_id` (optional `uint64`) : entity currently holding the object
- `objects[].expires_at_tick` (optional `uint64`) : tick when the sample/supply expires

### NPCs and Timed Quests (`games/limsim/sim`)
- `npcs[].npc_id` (`uint64`) : runtime NPC identifier
- `npcs[].position` (`x, y, z`, `int32` mm) : NPC's location
- `npcs[].active_quest.quest_id` (`uint64`) : active quest instance identifier
- `npcs[].active_quest.template_id` (`string` / ID) : quest definition key
- `npcs[].active_quest.expires_at_tick` (`uint64`) : tick when the quest bubble expires
- `npcs[].active_quest.state` (`enum`) : `offered | accepted | completed | expired`

### Economy and Active Slots (`games/limsim/sim`)
- `money` (`int64`) : current lab balance
- `inventory_slots[]` (`object_id` / `item_id`, `count`) : current hotbar/inventory slot contents

---

## Query-Once / On-Demand Data

Fetched on connect, session start, or explicit request; not streamed every tick.

### Identity and Profile
- `player_id` (`uint64`) : stable player identifier
- `player_name` (`string`) : player's display name

### Static World and Content Definitions
- `world_bounds` : room extents and static walkable/blocked grid
- `content_catalog` : loaded definitions from `games/limsim/content/` (object templates, quest templates, substances, reactions, machines, clients)

### Progression and Records
- `unlocked_certs[]` : certifications the lab has unlocked
- `logbook[]` : discovered substance and reaction records
- `rng_seed` (`uint64`) : session seed (internal/dev inspection only)

---

## Memory Residency Policy

See [ADR 0007](../decisions/0007-memory-residency-and-optional-persistence.md) for rationale.

| Tier | RAM Residency | Persisted | Data |
|---|---|---|---|
| **Hot** | Always in RAM | Snapshot / `SAVE` | `tick`, `paused`, `rng_seed`, player state, active world objects, active NPCs/quests, active machines/samples, `money`, `inventory_slots[]` |
| **Static** | Immutable after load | Shipped data | Parsed `content_catalog` structs, `world_bounds` |
| **Warm** | Compact IDs/flags only | Yes | `unlocked_certs[]`, discovered substance/reaction IDs |
| **Cold** | Loaded on demand | Append / query | Completed/expired quest history, test reports, economy ledger, full logbook text, inactive save slots |
| **Ephemeral** | Tick/session only | Never | `EventBus`, `server_rss_kb`, derived caches |
