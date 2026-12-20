# World Module Index (`libs/world`)

`src/libs/world/`: hatogin's game-agnostic spatial layer. Depends on `libs/core` and `libs/content` ([ADR 0005](../../decisions/0005-engine-game-split-and-configurable-numbers.md)).

## In the code now

- `World`: the container shared by all registered modules, holding the `ContentCatalog` and the `EventBus`.
- `EventBus` / `DomainEvent`: per-tick domain events.
- `make_event_flush_module`: clears the tick's events after every step and on reset. The server registers it after the game's modules.

## Owns (rest arrives with ENGINE 17 and the multiplayer cards)

- Entities, rooms, static box colliders, surfaces, anchors, doors, spatial queries.
- `MovementModule`: move intents (`Vec2i` clamped to length 1000) integrated in whole millimetres, per axis so walkers slide along walls, with colliders inflated by the walker radius. A walker stops after 250 ms without an intent.
- `InteractionModule` (reach and facing checks), `CarryModule` (pick up, drop, surfaces), `ContainerModule` (generic slot containers).
- Sessions, host, claims, ready checks and the prediction contract below.

Positions are `int32` mm, yaw is `uint16`; no floats in rules. Games add rules by registering modules, never by changing these.

## Multiplayer ([ADR 0006](../../decisions/0006-multiplayer-server-authoritative.md))

- Server-authoritative only; commands apply in arrival order and are logged for replay. No lockstep.
- `hello` carries a stable `player_id` and an optional `resume_token`; `welcome` returns `session_id`, `player_entity_id`, a new `resume_token` and host status. Joins beyond `max_players` get `server_full`.
- The first client to join is host (pause, save, kick, settings); the host runs the same server program as a dedicated server. Host passes to the longest-connected player if the host leaves.
- One player per machine unless the game marks the session shared.
- Only the host can pause; others get `not_host`. Time skips (next day) wait for every player to ready up, with a countdown.
- On disconnect, items whose template says `on_disconnect: drop` fall to the nearest free surface slot or floor spot; `keep` items stay saved under `player_id`. A `drop` item inside a kept container still drops. `reconnect_window_s` delays this so a network blip resumes in place.
- An item has one holder; a slot holds one item; the first command in a tick wins and the other gets `held_by_other` or `slot_taken`. Stations are claimed exclusively unless the template is marked shared.
- Prediction: Unity runs a C# copy of the movement step for the local player, verified against test vectors shared with `MovementModule`. Each snapshot carries `last_seq`; the client resets to the server position and replays unacknowledged moves. Errors under `prediction.snap_mm` blend over `prediction.blend_ms`; larger ones snap. Pickup, drop and use are never predicted.

Configuration values: [engine-config.md](../core/engine-config.md).

## Contents

| File | Info you can find |
|---|---|
| (this README) | `libs/world` ownership, `MovementModule`, and the multiplayer contract |
