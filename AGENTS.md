# Agent and contributor guide

Read this before changing code. It applies to humans and AI coding agents.

## Principles

- Clean, extendable, scalable code. Prefer clear library boundaries over convenience.
- The core is engine-agnostic. No rendering, input, audio or platform SDKs (Steam etc.) in `src/`.
- Simulation is deterministic: all randomness goes through the seeded RNG in `libs/core`.

## Library dependencies (one-way only)

```
core  <-  content  <-  world
core  <-  save
core  <-  net
api            ->  core, content, world, save
hatogin_server ->  core, content, world, net, save
games/<game>/sim    ->  core, world
games/<game>/server ->  hatogin_server, games/<game>/sim
```

- `core` must never include anything from another library.
- `content` and `world` must never include `save`, `net` or `server`.
- `save` and `net` must never include each other.
- Nothing under `src/` includes anything under `games/`.
- `apps/cli` and each game's `server/main.cpp` are thin composition roots only. Put reusable networking/protocol code in `libs/net`, persistence/serialization code in `libs/save`, and server hosting in `libs/server`.
- Engines using the native library only see `src/api/include/hatogin/hatogin.h`. No C++ types cross that boundary.
- Unity mirrors this one-way boundary model with `.asmdef` assemblies under `unity/Assets/Hatogin/`, moving to the local package `unity/Packages/com.hatogin.client` (integration layer: `Protocol`, `Transport`, `Runtime`, `Editor`) and `unity/Assets/Game/` (presentation layer: `Core`, `Input`, isolated `Features/*`, `App`); follow `docs/guides/unity-conventions.md`.

## Conventions

- C++23, CMake 3.25+.
- Split code into small, single-responsibility files.
- Public headers live in `include/hatogin/<target>/` (e.g. `src/libs/<lib>/include/hatogin/<lib>/`) and are included as `<hatogin/<target>/...>`. Game headers live in `games/<game>/<target>/include/<game>/<target>/` and are included as `<<game>/<target>/...>`.
- Implementation files live in `src/` next to `include/`, and headers are listed in `CMakeLists.txt` alongside sources.
- Unit tests sit next to each library in `tests/`; cross-library tests go in `src/tests/`.
- Game data belongs in `games/<game>/content/` (LIMSIM: `games/limsim/content/`), not in code.
- hatogin is a reusable, game-agnostic engine. Movement, collision, interaction, carrying and containers live in the engine (`libs/world`), never in a game. Game folders under `games/` hold only rules, content and config. See [ADR 0005](docs/decisions/0005-engine-game-split-and-configurable-numbers.md).
- Simulation positions are whole millimetres (integers). No floats in game rules or anything that changes outcomes.
- No hard-coded gameplay, timing or network numbers. Each has an `EngineConfig` default and is overridable in `games/<game>/config/game.json`.

## Workflow

- Build and test in one command: `cmake --workflow --preset <os>-<compiler>-<debug|release>`, e.g. `windows-msvc-debug` or `linux-gcc-debug`. CI currently runs on Linux only, since the server target is Linux (open: Trello ENGINE 1 asks for Windows CI, undecided). It compiles with Clang 19 (Release) and GCC, and runs the tests once on the GCC build, which also produces coverage for SonarQube. Windows presets are for local work.
- Add a new platform or compiler as a hidden preset in `CMakePresets.json` that inherits `windows` or `linux`, then add debug/release presets on top.
- Add tests with `hatogin_add_test(<name> SOURCES ... LIBS ...)` (doctest).
- Keep changes small and focused; one concern per PR.
- Record notable design choices as a short ADR in `docs/decisions/`.
- Update `docs/` when you change architecture or a library boundary.

## MCP servers

`.mcp.json` configures them. Credentials come from your environment, never from the repo. Use them whenever the task calls for them, before falling back to the shell:

| Server | Use it to | Needs |
|---|---|---|
| `sonarqube` | Read the quality gate and issues of a branch or pull request, and fix what it reports. | Docker, `SONARQUBE_TOKEN` |
| `context7` | Read current documentation of C++, CMake and libraries before relying on an API. | Node; `CONTEXT7_API_KEY` optional |
| `filesystem` | Read, write and search files of the worktree. | Node |
| `jetbrains` | Use CLion: inspections, run configurations, symbols and refactors. | CLion running with its MCP server enabled (port 64342) |
| `trello` | Read and update project tasks on https://trello.com/b/tBav0umF/limsim. | Trello plugin signed in |

When a server is not connected, say so, then continue with the shell.

## Linting

- Formatting follows `.clang-format`; CLion applies it on Reformat Code. CI fails on any unformatted file.
- `.clang-tidy` enables bugprone, cert, core guidelines, modernize, performance and readability checks as errors. Classes/structs and template parameters are `CamelCase`; namespaces, enums, functions, variables and members are `lower_case` (private members end in `_`); macros are `UPPER_CASE`.
- Each `tests/` folder has a `.clang-tidy` that relaxes the checks doctest's macros trip.
- Run locally: `clang-format -i <files>` and `run-clang-tidy -p build/<preset>`. Use clang-tidy 19 or newer: older versions cannot parse `std::expected` from libstdc++.

## Quality gate

CI analyzes every pull request and `main` with SonarQube Cloud, using coverage from the `linux-gcc-coverage` preset. Run it locally with `cmake --workflow --preset linux-gcc-coverage`.

## Hard rules

- **Read first.** Read the current state of the files before changing anything; they may have changed since you last saw them.
- **Keep docs current.** `docs/` is an index database starting at `docs/README.md` (folders first, contents last in every `README.md`); follow `docs/workflows/add-docs-entry.md` and update affected docs/indexes in the same change.
- **Follow coding patterns and workflows.** Consult `docs/patterns/` before implementing and `docs/workflows/` for standard procedures.
- **Keep server state documented.** Whenever a tracked server state field is added, changed, or removed, update `docs/data/server-state.md` in the same change using `- <field> : <meaning>` and place it under Streaming / Snapshot or Query-Once / On-Demand.
- **No guessing.** Ask the owner when a requirement is unknown.
- **No silent changes.** State any design choice the owner did not give, in your reply or PR.
- **No leftovers.** Replace old code instead of commenting it out. Git history explains changes.
- **Comment sparingly.** Comment at the start of a block, function or class only when the code doesn't make it obvious.
- **No filler or parenthetical asides.** Keep code, logs, comments, and docs direct and minimal (e.g., `Connected to PostgreSQL.`, not `Connected to PostgreSQL (starting fresh state)`).
