# Movement and Interaction

- **Movement**: Client sends move intents; the hatogin `MovementModule` (`libs/world`, not a LIMSIM module) integrates them in whole millimetres and updates authoritative `position` and `facing` per tick (`docs/data/server-state.md`).
- **Walkable Bounds**: `MovementModule` enforces room extents and static colliders (`world_bounds`), clamping or sliding out-of-bounds movement.
- **Clickable Objects**: Interactable world entities expose stable IDs; Unity raycasts clicks locally and sends an interact command with `object_id` for server validation.
