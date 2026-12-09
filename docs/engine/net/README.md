# Networking Module Index (`libs/net`)

`src/libs/net/` — cross-platform TCP transport and wire protocol. Depends on `libs/core` (and `libs/sim`); never includes `libs/save`.

## Contents

| File | Info you can find |
|---|---|
| [protocol.md](protocol.md) | `parse_client_line()`, `format_state_line()`, `ClientMessage`, supported verbs, and wire contract impact |
| [sockets.md](sockets.md) | `SocketInit`, `TcpListener`, `TcpSocket`, timeout behavior, and framing rules |
