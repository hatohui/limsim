---
name: Feature Ticket
about: Propose or track a vertical-slice feature or architectural task
title: "[Feature | <scope>] <short description>"
labels: feature
assignees: ''
type: Feature
---

## Goal

<!-- What this delivers for the player, engine, or developer workflow -->

## Scope & Ownership

- **C++ modules** (`core`, `sim`, `net`, `save`, `api`, `server`):
- **Unity client** (visuals, audio, input/UI only):
- **Game data** (`games/limsim/content/`):

## Server State Impact

<!-- List any new/changed fields for docs/data/server-state.md, or "None" -->
- **Streaming / Snapshot**:
- **Query-Once / On-Demand**:

## Acceptance Criteria

- [ ] ...
- [ ] Unit tests added/updated (`doctest`)
- [ ] Affected `docs/` specs and `README.md` indexes updated

## Constraints

- Follow `docs/guides/cpp-conventions.md`, `docs/patterns/`, and `docs/decisions/0002-unity-purely-visuals.md`.

## References

<!-- Trello card (https://trello.com/b/tBav0umF/limsim), docs/ links, ADRs -->
