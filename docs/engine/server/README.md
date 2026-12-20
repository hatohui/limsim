# Server Module Index (`libs/server`)

`src/libs/server/`: the `hatogin_server` library. It runs any game's simulation behind the TCP server, wiring `libs/core`, `libs/world`, `libs/net` and `libs/save`. A game supplies a `GameDefinition` and calls `run_server()` from its own `main()`.

## Contents

| File | Info you can find |
|---|---|
| [server-app.md](server-app.md) | `GameDefinition` hook, `run_server()` composition, `ServerApp` accept loop, per-client broadcaster thread, command dispatch, and cross-module data flow |
