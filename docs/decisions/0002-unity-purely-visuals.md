# 0002: Unity is purely visuals

Status: accepted (2026-12-09)

## Context

With the C++ core (`0001`) in place, we need a clear boundary for what lives in the Unity client versus the C++ simulation libraries.

## Decision

All simulation state, rules, and game logic are written in C++ (`libs/core` and `libs/sim`). Unity acts strictly as a presentation and input layer:

- Unity renders the world (including greyboxed primitives or final 3D assets), plays audio, and handles camera/UI/input.
- Unity does not own simulation state or duplicate gameplay rules in C#.
- Unity forwards user actions as commands to the C++ core (via the `extern "C"` `api` or `apps/server`) and updates its visuals from the state/snapshots returned.

## Consequences

- Visuals can start as simple primitives (cubes, capsules, planes) and be swapped for final 3D models without touching simulation code.
- Simulation behavior stays deterministic and testable in C++ without launching Unity.
- Any new gameplay mechanic or state field must be added to C++ first and exposed across the C API or network protocol before Unity can display it.
