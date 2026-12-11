# Engine configuration

hatogin hard-codes no gameplay, timing or network number. Each has an engine default in `EngineConfig` (`libs/core`). A game overrides any of them in `games/<game>/config/game.json`, which its `GameDefinition` hands to the engine ([ADR 0005](../../decisions/0005-engine-game-split-and-configurable-numbers.md)).

## Rules

- The engine validates the file at startup against allowed ranges. Errors name the file and field. The final values are logged.
- The server sends client-side values (interpolation delay, prediction thresholds, player shape) in `welcome`, so Unity keeps no copy.
- Values that change outcomes (tick rate, movement, collision) are fixed for a session and stored in the save header. Display-only values can change live from the Dev HUD.
- Per-item and per-room numbers (footprints, slot counts, container sizes, `on_disconnect`) live in content files, not `game.json`.
- Not configurable: the 1 mm unit, axis directions (X east, Z north, Y up) and the protocol shape.

## Defaults

| Setting | Engine default | Used by |
|---|---|---|
| `tick_hz` / `snapshot_hz` | 60 / 20 | Sim step, broadcaster |
| `max_players` | 4 | Sessions |
| `reconnect_window_s` | 10 (0 = off) | Sessions |
| `player.radius_mm` / `height_mm` | 300 / 1,800 | Collision, pick shape, camera |
| `player.walk_speed_mm_s` | 3,000 | Movement |
| `player.reach_mm` / `facing_cone_deg` | 1,200 / 60 | Interaction |
| `client.interp_delay_ms` | 100 | Unity entity views |
| `prediction.snap_mm` / `blend_ms` | 100 / 100 | Unity prediction |
| `pause_policy` | `host_only` | Pause |
| `claim_default` | `exclusive` | Claims |
| `ready_check.countdown_s` | 5 | Ready checks |
| `snapshot.delta_threshold_kb` | 16 | Delta snapshots |
