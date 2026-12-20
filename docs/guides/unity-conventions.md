# Unity Conventions and Architecture Guide

## Engine and Input

- Unity `6000.6` (URP, new Input System only: `activeInputHandler = 1`). Never use legacy `UnityEngine.Input`.
- Runtime UI uses UI Toolkit (`.uxml` + `.uss` + controller `MonoBehaviour`).
- Per [0002: Unity is purely visuals](../decisions/0002-unity-purely-visuals.md), Unity owns zero simulation state, clocks, or gameplay rules.

## Modular Architecture (Assembly Definitions)

`unity/` mirrors the C++ repo's modular boundaries ([0004](../decisions/0004-modular-sim-and-unity-features.md)), separating the **server integration layer** (`Assets/Hatogin/`, moving to the local package `unity/Packages/com.hatogin.client`; [ADR 0005](../decisions/0005-engine-game-split-and-configurable-numbers.md)) from **game presentation & feature modules** (`Assets/Game/`). The package is reusable by any game and never references game code. Every boundary is enforced by `.asmdef` files (one-way dependencies only):

### Integration Layer (`Assets/Hatogin/`)

| Assembly | Path | Role | Depends on |
|---|---|---|---|
| `Hatogin.Protocol` | `Assets/Hatogin/Protocol/` | Authoritative snapshot structs, connection status, `IServerSession`, NDJSON wire parser/formatter | (none) |
| `Hatogin.Transport` | `Assets/Hatogin/Transport/` | Pure C# TCP client, auto-reconnect loop, thread-safe snapshot mailbox (`noEngineReferences: true`) | `Hatogin.Protocol` |
| `Hatogin.Runtime` | `Assets/Hatogin/Runtime/` | Thin `MonoBehaviour` lifecycle bridge (`HatoginServerClient`) implementing `IServerSession` | `Hatogin.Protocol`, `Hatogin.Transport` |
| `Hatogin.Editor` | `Assets/Hatogin/Editor/` | Editor-only tooling (`BuildScript`, `SetupGameScene`) | `Hatogin.Protocol`, `Hatogin.Runtime`, `Game.Core`, `Game.Features.*`, `Game.App` |

### Game Presentation Layer (`Assets/Game/`)

| Assembly | Path | Role | Depends on |
|---|---|---|---|
| `Game.Core` | `Assets/Game/Core/` | Pure C# shared presentation contracts (`IInputLogSink`, `noEngineReferences: true`) and shared UI theme/PanelSettings under `Core/UI/` | (none) |
| `Game.Input` | `Assets/Game/Input/` | Input System observers, action wrappers, and local keybind persistence | `Unity.InputSystem` |
| `Game.Features.<Name>` | `Assets/Game/Features/<Name>/` | Self-contained vertical feature modules (e.g. `DevMode`, future `Player`, `Interaction`, `EscapeMenu`, `Quests`, `Inventory`, `Lab`) | `Hatogin.Protocol`, `Hatogin.Runtime`, `Game.Core`, `Game.Input` (+ `Unity.InputSystem` if needed) |
| `Game.App` | `Assets/Game/App/` | Thin scene composition root (`GameBootstrap`) wiring `Hatogin.Runtime` and enabled `Game.Features.*` | `Hatogin.Protocol`, `Hatogin.Runtime`, `Game.Core`, `Game.Input`, `Game.Features.*` |

## Boundary Rules

- `Assets/Hatogin/` never references `Assets/Game/` runtime assemblies.
- `Assets/Game/` never references `Hatogin.Transport`; game scripts consume `IServerSession` and snapshot types from `Hatogin.Protocol`.
- Feature assemblies under `Assets/Game/Features/*` **never reference each other**. Shared cross-feature contracts belong in `Game.Core`.
- Keep `Hatogin.Transport` and `Game.Core` free of `UnityEngine` references (`noEngineReferences: true`) so core contracts and transport stay decoupled and testable.
- Never place runtime scripts in the root `Assets/` folder (which compiles into the unguarded `Assembly-CSharp` default assembly).

## Scene Hierarchy Convention (`Assets/Scenes/Main.unity`)

Every root section sits at `(0, 0, 0)` with identity rotation/scale and owns one concern:

```text
Main
├── --- Systems ---
│   ├── GameBootstrap          (Game.App composition root)
│   └── HatoginServerClient    (Hatogin.Runtime server bridge)
├── --- Cameras ---
│   └── Main Camera
├── --- Lighting ---
│   ├── Directional Light
│   └── Global Volume
├── --- World ---
│   ├── Environment            (lab room, static geometry)
│   ├── Actors                 (player avatar, NPCs)
│   └── Interactables          (workbenches, machines, pickups)
└── --- UI ---
    ├── HUD                    (gameplay HUD, hotbar, quest bubbles)
    ├── Menus                  (Escape menu, settings)
    └── Debug                  (DevModeHUD and diagnostic overlays)
```

## Code Style

- Small, single-responsibility files; one primary type per file matching the filename.
- Namespaces match the assembly and folder hierarchy (e.g. `Hatogin.Protocol`, `Hatogin.Transport`, `Hatogin.Runtime`, `Game.Core`, `Game.Input`, `Game.Features.DevMode`).
- Naming:
  - Types, methods, properties, constants: `PascalCase`
  - Serialized Inspector fields: `camelCase`
  - Private non-serialized fields: `camelCase_` (trailing underscore)
- Avoid static mutable fields on `MonoBehaviour` scripts (keeps Reload Domain disabled safe and avoids `UAL0010`/`UAL0013` warnings).
- UI Toolkit USS uses custom properties (`:root { --token: ...; }`) and valid USS properties only (no CSS shorthands like `border:` or `box-shadow:`).
