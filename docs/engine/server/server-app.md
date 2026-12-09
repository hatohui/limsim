# Module: `server::server_app`

## Owned Files and Types

- `src/apps/server/include/hatogin/server/server_app.hpp`
- `src/apps/server/include/hatogin/server/server_config.hpp`
- `src/apps/server/src/server_app.cpp`
- `src/apps/server/src/server_config.cpp`
- `src/apps/server/src/main.cpp`
- Types: `hatogin::server::ServerApp`, `hatogin::server::ServerConfig`

## Dependencies

- `core::Engine`, `net::TcpListener`, `net::TcpSocket`, `net::protocol`, `save::PersistenceWorker`

## Technical Behavior

### Composition (`main.cpp`)
Wires `net::SocketGuard`, optional `save::PgStateStore` + `save::PersistenceWorker` (enabled only when `PGHOST` is explicitly set and `connect()` succeeds; otherwise runs purely in-memory with zero background DB polling), `core::Engine` (on its own thread), and `ServerApp` on the configured TCP port (`HATOGIN_PORT`, default `7777`). Set `HATOGIN_VERBOSE=1` or `HATOGIN_LOG_LEVEL=debug` to log every outbound state broadcast in addition to startup, session connect/disconnect, inbound commands, and periodic broadcast summaries.

### Multi-Client Sessions (`ServerApp::run` / `handle_client`)
1. `run()` listens on `port_`, prunes finished sessions, and spawns a dedicated `ClientSession` thread per accepted `TcpSocket`—allowing multiple concurrent clients (e.g., Unity + CLI inspector).
2. Each session sends an immediate initial `STATE` NDJSON snapshot (`engine_.get_snapshot()`), spawns a `50 ms` broadcaster pushing updates whenever `snapshot.revision != last_revision`, and reads inbound lines with a `100 ms` receive timeout.
3. On `stop()`, sets `running_ = false`, closes `listener_`, and `run()` / `~ServerApp()` join all session threads cleanly.

### Dispatch (`ServerApp::dispatch_line`)
Calls `net::parse_client_line(line)` and routes by `net::message_kind`:
- `ping` → sends `net::format_pong_line()`
- `get_state` → sends `net::format_state_line(engine_.get_state())`
- `save_now` → calls `persistence_->request_flush()` and sends `net::format_ok_line("saved")` when persistence is active, or `net::format_ok_line("in_memory")` otherwise
- `command` → calls `engine_.enqueue(msg.command)` and replies with current `net::format_state_line(engine_.get_state())`
- `invalid` → sends `net::format_error_line("unknown_command")`

## What It Affects

| Event / Change | Affects |
|---|---|
| `broadcaster` revision check (`50 ms` poll) | Pushes state updates (~20 Hz max) to all connected clients on both tick advances and paused state mutations |
| `dispatch_line()` routing | Bridges `libs/net` messages into `libs/core` commands and `libs/save` explicit flushes |
| Concurrent `sessions_` lifecycle | Ensures clean shutdown with zero detached threads |

## Invariants

- `apps/server` stays a thin composition root: no game rules, no raw wire literals, no direct SQL.
- All writes to a client socket are serialized by `send_mutex`.
- Persistence dirty-tracking is owned by `save::PersistenceWorker` via `engine_.state_revision()`, not coupled to connected clients.
