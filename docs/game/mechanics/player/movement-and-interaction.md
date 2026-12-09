# Movement and Interaction

- **Movement**: Client sends movement commands; `libs/sim` integrates `velocity` and updates authoritative `position` and `facing` per tick (`docs/data/server-state.md`).
- **Walkable Bounds**: `libs/sim` enforces room extents and blocked grid cells (`world_bounds`), rejecting or clamping out-of-bounds movement.
- **Clickable Objects**: Interactable world entities expose stable IDs; Unity raycasts clicks locally and sends an interact command with `object_id` for server validation.
