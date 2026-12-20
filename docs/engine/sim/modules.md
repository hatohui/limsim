# Module: LIMSIM Domain Modules

`games/limsim/sim` holds LIMSIM game rules ([ADR 0005](../../decisions/0005-engine-game-split-and-configurable-numbers.md)). Generic spatial systems are not game rules: movement, collision, interaction, carrying and slot containers belong to hatogin `libs/world` ([world/README.md](../world/README.md)). The `player` row below lists only what LIMSIM adds on top.

## Owned Directories

`games/limsim/sim/src/` organizes game logic into focused domain modules (`lab/`, `samples/`, `chemistry/`, `business/`, `missions/`, expanding with `story/` to mirror `docs/game/mechanics/`). There is no LIMSIM movement or collision module; that is the engine `MovementModule`.

## Dependencies

- `libs/core` (`EngineClock`, `tick_t`, seeded RNG, command primitives)
- `libs/world` (`World`, `EventBus`; the server registers the event flush after these modules)
- Immutable `ContentCatalog` loaded from `games/limsim/content/` ([data-driven-content.md](../../patterns/data-driven-content.md))

## Module Responsibilities and Impact

| Module | Owns | Reads / Listens To | Mutates / Emits (What It Affects) |
|---|---|---|---|
| `world` (hatogin, `libs/world`, not a LIMSIM module) | Entity transforms (integer mm, integer yaw), `held_object_id`, `inventory_slots[]`, room and collider data. `MovementModule` owns movement and collision | Move intents, interact, pickup/drop, hotbar commands | Updates entity transforms and object ownership; emits `PlayerMoved`, `ObjectClicked`, `ObjectPickedUp`, `ObjectDropped` (affects `story` checkpoints and `lab` interactions) |
| `samples` | Active sample instances, storage slots, `expires_at_tick` timers | Order acceptance, pickup/drop, fixed tick advancement | Advances storage timers; emits `SampleReceived`, `SampleExpired` (affects `missions` failure/penalties and `lab` availability) |
| `chemistry` | Reaction rules, observable outputs (heat, gas/bubbling, color, evaporation, density), substance catalog queries | Manual mixing commands, machine analysis requests | Computes deterministic reaction outcomes; emits `ReactionObserved` (affects `lab` logbook discoveries and order clues) |
| `lab` | Workbenches, machines (busy/idle), quarantine/safety state, `logbook[]` discoveries | Machine assign commands, `ReactionObserved` events, tick timers | Updates machine progress and `logbook[]`; emits `MachineCompleted`, `DiscoveryRecorded`, `HazardTriggered` (affects `missions` progress and `business` costs) |
| `missions` | Active orders, NPC timed quest bubbles (`active_quest`, `expires_at_tick`), weighted quest randomization | Seeded RNG, `unlocked_certs[]`, accept/submit commands, tick timers | Spawns/expires NPC bubbles, scores submitted results; emits `QuestOffered`, `QuestExpired`, `OrderCompleted` (affects `business` payouts and `story` checkpoints) |
| `business` | `money`, `unlocked_certs[]`, consumable stock, passive skill tree unlocks | `OrderCompleted`, purchase/unlock commands | Updates balance, certs, and passive modifiers (affects `missions` quest eligibility, `lab` throughput/efficiency, and `player` handling speed) |
| `story` | Checkpoint flags, current progression stage | Domain events from all other `sim` modules | Advances progression stages and emits dialogue script line IDs (`docs/game/progression/`) without coupling back into producers |

## Tick Phase Execution Order

1. engine `world` modules (commands, `MovementModule` movement and collision, click/pickup/drop)
2. `samples` (expiry timers)
3. `lab` & `chemistry` (machine timers, manual mixing reactions, logbook updates)
4. `missions` (quest bubble spawn/expiry, next-day pickup resolution)
5. `business` (payouts, recurring maintenance, passive modifier recalculation)
6. `story` (evaluate checkpoints against events emitted in phases 1–5)

## Invariants

- Modules communicate through `World` state and per-tick events, never circular includes.
- Positions and other outcome-affecting values are integers; no floats in game rules ([ADR 0005](../../decisions/0005-engine-game-split-and-configurable-numbers.md)).
- No module hardcodes content items (substances, quests, machines, passives); all definitions come from `games/limsim/content/`.
