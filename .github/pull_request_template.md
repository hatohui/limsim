## What

<!-- Concise summary of the changes -->

## Why

<!-- Motivation, bug fixed, or vertical slice delivered -->

## Trello / Issue

<!-- Link to Trello card on https://trello.com/b/tBav0umF/limsim or GitHub issue -->

## Design Choices

<!-- State any design choice not explicitly given in the ticket/docs; remove if none -->

## Checklist

- [ ] `task build` (or `cmake --workflow --preset <preset>`) builds and passes all tests
- [ ] Formatted with `clang-format` and clean under `clang-tidy` (C++ changes)
- [ ] Library dependency rules (`AGENTS.md`) and Unity-purely-visuals boundary (`docs/decisions/0002-unity-purely-visuals.md`) hold
- [ ] Server state changes documented in `docs/data/server-state.md` (Streaming / Snapshot vs. Query-Once)
- [ ] Affected `docs/` files and `README.md` indexes updated
