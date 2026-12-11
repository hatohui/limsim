# Pattern: Data-Driven Content Registry

## Intent

Add new substances, reactions, quests, objects, machines, and upgrades via `games/limsim/content/` without modifying core simulation loop code.

## Structure

1. **String keys in data, typed IDs in sim**: Load definitions from `games/limsim/content/` at startup and map string template IDs to strongly typed runtime IDs.
2. **Fail-fast validation**: Validate schema fields and cross-references on load with file and field error messages.
3. **Composition over branching**: Model behaviors (quest conditions, reaction outputs, passive modifiers) as composable data descriptors evaluated by registered handlers, not hard-coded `if/else` chains per content item.
4. **Immutable catalog**: Expose loaded definitions as read-only query-once data (`docs/data/server-state.md`).
