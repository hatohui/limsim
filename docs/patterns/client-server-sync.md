# Pattern: Authoritative Client-Server Sync

## Intent

Keep `hatogin_server` and each game `main()` thin, `libs/net` reusable, and Unity strictly presentation-only.

## Structure

1. **Protocol in `libs/net`**: All line/packet parsing and snapshot formatting live in `libs/net`, never in `libs/server`.
2. **Thin server root**: `server::run_server()` (`libs/server`) wires `core::Engine`, `net::TcpListener`, and `save::PersistenceWorker` and dispatches parsed messages without embedding game rules.
3. **Sync split**: Push/snapshot frequently changing fields (`Streaming / Snapshot Data`) and serve static metadata on connect/request (`Query-Once / On-Demand Data`) per [server-state.md](../data/server-state.md).
4. **Visual-only client**: Unity sends player input as commands and updates scene transforms/UI solely from authoritative server data.
