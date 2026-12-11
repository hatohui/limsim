# 0006: Server-authoritative multiplayer only

Status: accepted (2026-12-11)

## Context

Trello ENGINE 11 described lockstep (every client runs the sim). [0002](0002-unity-purely-visuals.md) and [0003](0003-mvp-tcp-server-transport.md) make the server the only simulation.

## Decision

- **Server-authoritative only.** No lockstep. More players are more clients on the same server.
- **Hosting.** The host runs the same server program as a dedicated server; friends connect to it. Steam networking can plug in behind `ITransport` later.
- **Max players** is a per-game setting (`max_players`; 4 for LIMSIM). Extra joins are rejected with `server_full`.
- **One player per machine** unless a game marks the session shared.
- **Pause.** Only the host can pause. Skipping time (next day) uses a ready-up: it runs when every player is ready.
- **Disconnect.** The character leaves the world. Items marked `drop` (LIMSIM: mission items) fall into the world. Items marked `keep` (LIMSIM: personal items) stay saved under the player's ID for the whole session and the save. A `drop` item inside a kept container still drops. A configurable reconnect grace period (`reconnect_window_s`, default 10, 0 = off) lets a reconnect resume in place before anything drops. A player can rejoin later with the same `player_id`.
- **Prediction.** The Unity client runs a C# copy of the movement step for the local player only, checked against test vectors shared with the C++ `MovementModule`. The client replays unacknowledged moves after each snapshot.
- **Stations.** Exclusive claim by default; a game can mark a station shared.

## Consequences

- Protocol v1 carries session and player ids, per-player `last_seq` and container visibility from the start, so multiplayer needs no breaking change.
- CI must catch drift between the C# and C++ movement code through the shared vectors.
- Details: [world/README.md](../engine/world/README.md).
