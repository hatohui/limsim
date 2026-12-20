# 0005: Engine/game split, integer millimetres, and per-game configurable numbers

Status: accepted (2026-12-11)

## Context

hatogin was built for LIMSIM only. Positions and collision were planned as a LIMSIM `player` module, `facing` was a float, and numbers such as tick rate or walk speed would have been hard-coded. The goal is a quick-start engine that any game can reuse.

## Decision

1. **hatogin is a reusable, game-agnostic engine.** Everything spatial (positions, rooms, collision, hitboxes, carrying, inventory slots), the protocol, the Unity bridge and the UI/input framework live in hatogin. Games live under `games/`: `games/limsim` (LIMSIM rules, content, prefabs, screens) and `games/template` (quick-start sandbox). A new game copies `games/template/`.
2. **Planned C++ layout.** New `libs/content` (JSON loading, validation, id mapping, moved out of `sim`) and `libs/world` (entities, rooms, colliders, `MovementModule`, `InteractionModule`, `CarryModule`, `ContainerModule`). `libs/sim` becomes `games/limsim/sim`. A `hatogin_server` library takes a `GameDefinition` hook. Movement and collision are engine modules, not a LIMSIM `player` module.
3. **Integer positions.** Positions and sizes are whole millimetres (`int32`); yaw is `uint16` (65,536 = one turn). No floats in game rules or anything that changes outcomes, so the same command log gives the same state hash on GCC, Clang and MSVC. Unity converts with one helper (1 Unity unit = 1 m = 1000 sim units).
4. **Collision.** Player circle against static boxes on the floor plane (kinematic, no rigid-body physics). A nav grid is derived later only for NPC paths.
5. **Every engine number is configurable per game.** Engine defaults live in `EngineConfig` (`libs/core`); a game overrides any of them in `games/<game>/config/game.json`, validated against allowed ranges ([engine-config.md](../engine/core/engine-config.md)). Only the mm unit, axes and protocol shape are fixed.
6. **Unity engine code becomes a local package** `unity/Packages/com.hatogin.client` (replacing `Assets/Hatogin/`). It never references game code. Game features stay under `Assets/Game/` and implement `IClientFeature`.
7. **Game content** lives in `games/<game>/content/` (LIMSIM: `games/limsim/content/`, planned). The old `content/data/` was removed in commit 02dcc68.

## Consequences

- Docs describe this as the target; the code has not moved yet.
- Position, facing and velocity in [server-state.md](../data/server-state.md) are integers.
- Server and tests never need Unity; the room layout is JSON content.
- Two new dependencies: a JSON library in C++ and in C#.

## Open

- CI platforms: `AGENTS.md` says CI runs on Linux only, while Trello ENGINE 1 asks for Windows CI. Not decided.
