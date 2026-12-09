# Module: `sim` Domain Modules

## Owned Directories

`src/libs/sim/src/` organizes game logic into focused domain modules (`lab/`, `samples/`, `chemistry/`, `business/`, `missions/`, expanding with `player/` and `story/` to mirror `docs/game/mechanics/`).

## Dependencies

- `libs/core` (`EngineClock`, `tick_t`, seeded RNG, command/event primitives)
- Immutable `ContentCatalog` loaded from `content/data/` ([data-driven-content.md](../../patterns/data-driven-content.md))

## Module Responsibilities and Impact

| Module | Owns | Reads / Listens To | Mutates / Emits (What It Affects) |
|---|---|---|---|
| `player` | Player `position`, `facing`, `velocity`, `held_object_id`, `inventory_slots[]`, `world_bounds` collision | Movement, click/interact, pickup/drop, hotbar commands | Updates player transform and object ownership; emits `PlayerMoved`, `ObjectClicked`, `ObjectPickedUp`, `ObjectDropped` (affects `story` checkpoints and `lab` interactions) |
| `samples` | Active sample instances, storage slots, `expires_at_tick` timers | Order acceptance, pickup/drop, fixed tick advancement | Advances storage timers; emits `SampleReceived`, `SampleExpired` (affects `missions` failure/penalties and `lab` availability) |
| `chemistry` | Reaction rules, observable outputs (heat, gas/bubbling, color, evaporation, density), substance catalog queries | Manual mixing commands, machine analysis requests | Computes deterministic reaction outcomes; emits `ReactionObserved` (affects `lab` logbook discoveries and order clues) |
| `lab` | Workbenches, machines (busy/idle), quarantine/safety state, `logbook[]` discoveries | Machine assign commands, `ReactionObserved` events, tick timers | Updates machine progress and `logbook[]`; emits `MachineCompleted`, `DiscoveryRecorded`, `HazardTriggered` (affects `missions` progress and `business` costs) |
| `missions` | Active orders, NPC timed quest bubbles (`active_quest`, `expires_at_tick`), weighted quest randomization | Seeded RNG, `unlocked_certs[]`, accept/submit commands, tick timers | Spawns/expires NPC bubbles, scores submitted results; emits `QuestOffered`, `QuestExpired`, `OrderCompleted` (affects `business` payouts and `story` checkpoints) |
| `business` | `money`, `unlocked_certs[]`, consumable stock, passive skill tree unlocks | `OrderCompleted`, purchase/unlock commands | Updates balance, certs, and passive modifiers (affects `missions` quest eligibility, `lab` throughput/efficiency, and `player` handling speed) |
| `story` | Checkpoint flags, current progression stage | Domain events from all other `sim` modules | Advances progression stages and emits dialogue script line IDs (`docs/game/progression/`) without coupling back into producers |

## Tick Phase Execution Order

1. `player` (commands, movement, bounds collision, click/pickup/drop)
2. `samples` (expiry timers)
3. `lab` & `chemistry` (machine timers, manual mixing reactions, logbook updates)
4. `missions` (quest bubble spawn/expiry, next-day pickup resolution)
5. `business` (payouts, recurring maintenance, passive modifier recalculation)
6. `story` (evaluate checkpoints against events emitted in phases 1–5)

## Invariants

- Modules communicate through `World` state and per-tick events, never circular includes.
- No module hardcodes content items (substances, quests, machines, passives); all definitions come from `content/data/`.
