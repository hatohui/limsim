# Pickup and Drop

- **Pickup**: Player sends a pickup command targeting a `pickupable` world object ID; server validates interaction range and carry capacity, then sets `held_object_id` and `objects[].holder_id` (`docs/data/server-state.md`).
- **Carry**: While held, the object belongs to the player in server state; Unity attaches its visual representation to the player.
- **Drop**: Player sends a drop command with target position; server validates `world_bounds` and walkable/free placement before clearing `holder_id` and updating `objects[].position`.
