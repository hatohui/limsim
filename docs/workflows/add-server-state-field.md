# Workflow: Add or Change a Server State Field

1. **Classify sync cadence**: Determine whether the field belongs under **Streaming / Snapshot Data** or **Query-Once / On-Demand Data** in [server-state.md](../data/server-state.md).
2. **Update state struct**: Add or update the field in `libs/core` (clock/engine) or `games/limsim/sim` (world/game).
3. **Update wire protocol**: Update serialization/parsing in `libs/net` (never in `libs/server`).
4. **Update persistence (if durable)**: Update versioned serialization/migrations in `libs/save`.
5. **Update tests**: Add or update doctest unit tests in the modified libraries (`libs/core/tests/`, `games/limsim/sim/tests/`, `libs/net/tests/`, `libs/save/tests/`).
6. **Update contract doc**: Update [server-state.md](../data/server-state.md) in the same change using `- <field> : <meaning>`.
