# 0004: Modular simulation modules and Unity feature assemblies

Status: accepted (2026-12-10)

## Context

The initial prototype placed 1D physics (`position`, `velocity`, `acceleration`) directly inside `libs/core`, left `libs/sim` empty, and placed Unity runtime scripts in flat layer buckets (`World`, `UI`). As MVP features expand (movement, interaction, escape menu, quests, inventory, lab loop), monolithic core and client layers would accumulate cross-feature coupling.

## Decision

Adopt a symmetric three-tier modular architecture across C++ and Unity:

1. **Engine / Integration Kernel (zero gameplay knowledge)**
   - C++ `libs/core` owns only the fixed-step clock (`tick`, `sim_time_ms`, `paused`), `SeededRng`, command queue (`SetPausedCommand`, `ResetCommand`, `ModuleCommand`), and the `ISimModule` extension interface.
   - Unity `Assets/Hatogin/` (`Hatogin.Protocol` ← `Hatogin.Transport` ← `Hatogin.Runtime`, plus `Hatogin.Editor`) owns only wire contracts, pure C# TCP transport (`noEngineReferences: true`), and lifecycle bridging.

2. **Pluggable Domain / Feature Modules**
   - C++ `libs/sim` owns `ContentCatalog`, `EventBus`, `WorldState`, `register_game_modules()`, and per-domain `ISimModule` implementations (`player`, `samples`, `chemistry`, `lab`, `missions`, `business`, `story`) registered in deterministic tick phase order. Modules communicate via `WorldState` and `EventBus`, never circular includes.
   - Unity `Assets/Game/` separates shared contracts (`Game.Core`, `Game.Input`) from isolated vertical feature assemblies under `Assets/Game/Features/<Feature>/` (starting with `Game.Features.DevMode`), composed by `Game.App`. Feature assemblies never reference each other or `Hatogin.Transport`.

3. **Data-Driven Content**
   - Game definitions live in `games/limsim/content/<category>/<id>.json` and are loaded at startup into `sim::ContentCatalog`.

## Consequences

- Adding a new mechanic requires adding one `ISimModule` in `libs/sim` and one isolated feature `.asmdef` under `Assets/Game/Features/`, without editing `libs/core` or sibling features.
- `libs/core` remains engine- and game-agnostic, and `Hatogin.Transport` remains testable without Unity engine dependencies.
- Older PostgreSQL databases containing legacy 1D demo columns (`position`, `velocity`, `acceleration`) should be reset (`task server:reset`) or migrated when running the updated `engine_state` schema.
