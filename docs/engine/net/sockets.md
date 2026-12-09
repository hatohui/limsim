# Module: `net::sockets`

## Owned Files and Types

- `src/libs/net/include/hatogin/net/socket_init.hpp` / `src/socket_init.cpp` — RAII platform socket initialization (Winsock on Windows, no-op on POSIX)
- `src/libs/net/include/hatogin/net/tcp_listener.hpp` / `src/tcp_listener.cpp` — `TcpListener`
- `src/libs/net/include/hatogin/net/tcp_socket.hpp` / `src/tcp_socket.cpp` — `TcpSocket`, `read_status`

## Dependencies

- OS socket APIs only (Winsock2 / POSIX sockets), isolated inside `.cpp` files.

## Technical Behavior

- `SocketInit`: Must be alive for the lifetime of any listener or socket (constructed in `apps/server` `main()`).
- `TcpListener`: Binds and listens on a TCP port; `accept_with_timeout_ms(ms)` returns `std::optional<TcpSocket>` so `ServerApp::run()` can periodically check `running_` and exit cleanly without hanging on blocking `accept()`.
- `TcpSocket`: Provides `set_recv_timeout_ms(ms)`, `read_line(std::string&)` (returning `ok | timeout | closed`), and `send_all(std::string_view)` for full-buffer writes.

## What It Affects

| Change | Affects |
|---|---|
| Timeout behavior (`accept_with_timeout_ms`, `set_recv_timeout_ms`) | Shutdown latency of `ServerApp::stop()` and disconnect detection in `ServerApp::handle_client()` |
| Line framing (`read_line`) | Maximum command size, partial-packet buffering, and newline (`\r\n` vs. `\n`) compatibility with Unity TCP clients |

## Invariants

- `TcpSocket` is move-only and closes its OS handle on destruction.
- Concurrent writes to a single `TcpSocket` are **not** internally synchronized; callers (e.g., `ServerApp`) must serialize `send_all()` externally.
