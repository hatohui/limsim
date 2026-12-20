# Module: `net::protocol`

## Owned Files and Types

- `src/libs/net/include/hatogin/net/protocol.hpp`
- `src/libs/net/src/protocol.cpp`
- Types/Functions: `message_kind`, `ClientMessage`, `parse_client_line()`, `format_state_line()`, `format_pong_line()`, `format_ok_line()`, `format_error_line()`

## Dependencies

- `core::Command`, `core::EngineState`

## Technical Behavior

### Inbound Parsing (`parse_client_line`)
Accepts newline-delimited NDJSON objects (primary client format) and plain-text CLI verbs (manual terminal debugging):

| NDJSON Wire Line | Plain-Text Fallback | Parsed `message_kind` | Mapped `core::Command` |
|---|---|---|---|
| `{"type":"ping"}` | `PING` | `ping` | — |
| `{"type":"get_state"}` | `GET` | `get_state` | — |
| `{"type":"save"}` | `SAVE` | `save_now` | — |
| `{"type":"pause"}` | `PAUSE` | `command` | `SetPausedCommand{.paused = true}` |
| `{"type":"resume"}` | `RESUME` | `command` | `SetPausedCommand{.paused = false}` |
| `{"type":"reset"}` | `RESET` | `command` | `ResetCommand{}` |
| `{"type":"cmd","target":"<mod>","action":"<act>","payload":"<data>"}` | `CMD <mod> <act> [data]` | `command` | `ModuleCommand{.target = <mod>, .action = <act>, .payload = <data>}` |
| Malformed / unknown | Malformed / unknown | `invalid` | — |

### Outbound Formatting (NDJSON)
- `format_state_line(state, server_rss_kb)`: `{"type":"state","tick":<u64>,"sim_time_ms":<u64>,"paused":<bool>,"server_rss_kb":<u64>}\n`
- `format_pong_line()`: `{"type":"pong"}\n`
- `format_ok_line(event)`: `{"type":"ok","event":"<event>"}\n`
- `format_error_line(code)`: `{"type":"error","code":"<code>"}\n`

## What It Affects

| Change | Affects |
|---|---|
| Adding/changing an inbound message type | `server::ServerApp::dispatch_line()` (`libs/server`), `libs/net/tests/protocol_test.cpp`, and Unity transport (`unity/Assets/Hatogin/Transport/TcpServerTransport.cs`) |
| Adding/changing `state` JSON fields | Unity parser (`unity/Assets/Hatogin/Protocol/HatoginProtocolParser.cs`) and [docs/data/server-state.md](../../data/server-state.md) |

## Invariants

- All wire parsing and formatting live in `libs/net`, never inside `libs/server`.
- Uses `std::locale::classic()` for locale-independent decimal formatting.
- Protocol functions are pure and side-effect free.
