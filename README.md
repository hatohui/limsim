# limsim

**hatogin** is a reusable, game-agnostic engine: a modular C++23 simulation core, a server, a wire protocol and a Unity client package. Anything spatial (positions, rooms, collision, carrying, inventory), networking, saving and the UI/input framework belongs to hatogin; a game only supplies its own rules, content and screens. A new game starts from `games/template/` (see [Quick start for a new game](#quick-start-for-a-new-game)).

**LIMSIM** (`games/limsim/`) is the first game built on hatogin: a laboratory management simulator. The player runs a testing lab: takes customer samples, runs tests, investigates chemical properties, and delivers results, growing from commercial testing into experimental research.

All simulation state and rules live in C++ (`apps/server` over TCP NDJSON, with an `extern "C"` boundary reserved in `src/api/`). Unity acts strictly as a presentation, audio, and input client.

The engine/game split, `games/`, `libs/content`, `libs/world` and the Unity package `com.hatogin.client` are the decided target ([ADR 0005](docs/decisions/0005-engine-game-split-and-configurable-numbers.md)). The code has not moved yet; paths below marked *planned* do not exist until the groundwork phase lands.

## Layout

```text
.github/                    CI/CD workflows and issue/PR templates
docker/                     Server Dockerfile and PostgreSQL init schema
games/                      Planned. One folder per game built on hatogin
  limsim/                   LIMSIM: sim modules, config/game.json, content/ (JSON game definitions)
  template/                 Quick-start sandbox game to copy for a new game
docs/                       Source-of-truth index (architecture, engine, game, guides, ADRs)
src/
  libs/core/                Game-agnostic simulation kernel (clock, SeededRng, ISimModule, commands)
  libs/sim/                 Domain runtime (ContentCatalog, EventBus, WorldState) and game modules; becomes games/limsim/sim
  libs/content/             Planned. Game-agnostic JSON loading, validation and id mapping (moved out of sim)
  libs/world/               Planned. Entities, rooms, colliders, MovementModule, interaction, carry, containers
  libs/save/                Background PersistenceWorker and PostgreSQL StateStore
  libs/net/                 Cross-platform TCP transport and NDJSON wire protocol
  api/                      extern "C" native boundary
  apps/cli/                 Local development harness
  apps/server/              Thin composition root wiring core, sim, net, and save
  tests/                    Cross-library integration tests
tools/taskfiles/            Taskfile definitions for server and Unity workflows
unity/
  Packages/com.hatogin.client/  Planned local package: reusable engine client (replaces Assets/Hatogin/)
  Assets/Hatogin/           Server integration layer (Protocol, Transport, Runtime, Editor .asmdefs); moves into the package
  Assets/Game/              Game presentation layer (Core, Input, isolated Features/*, App .asmdefs)
  Assets/Scenes/            Game scenes (Main.unity)
web/                        Simulator download page deployed to Cloudflare Pages
```

## Quick start for a new game

Planned; follows the quick-start proof phase in [ADR 0005](docs/decisions/0005-engine-game-split-and-configurable-numbers.md).

1. Copy `games/template/` to `games/<game>/`.
2. Write rule modules and register them in the game's `GameDefinition`.
3. Add content JSON under `games/<game>/content/` and overrides under `games/<game>/config/game.json`.
4. Add the Unity package `com.hatogin.client` to a Unity project and list your features in the app's `IClientFeature` list.

You get movement, collision, interaction, carrying, inventory, networking, saving and the Unity client without writing them.

## Quick Start

### Using Task (`Taskfile.yml`)

```bash
task build          # Configure and build C++ engine and server
task test           # Build and run all C++ unit tests
task server         # Start PostgreSQL (Docker) and run apps/server on TCP 7777
task server:reset   # Stop server and reset local PostgreSQL volume
task game           # Open the Unity project
```

Set `HATOGIN_VERBOSE=1` (or `HATOGIN_LOG_LEVEL=debug`) before starting the server to log every outbound state broadcast.

### CMake Presets

```bash
cmake --workflow --preset <preset>
```

| Platform | Presets |
|---|---|
| Windows | `windows-msvc-debug`, `windows-msvc-release`, `windows-mingw-debug`, `windows-mingw-release` |
| Linux | `linux-gcc-debug`, `linux-gcc-release`, `linux-gcc-coverage`, `linux-clang-debug`, `linux-clang-release` |

MSVC presets require a Developer Command Prompt or CLion's Visual Studio toolchain.

### Unity Client

1. Open `unity/` in Unity `6000.6` (URP, Input System only).
2. Run **Hatogin → Setup → Setup Game Scene** (outside Play Mode) if setting up a fresh scene.
3. Start the server (`task server`), press **Play** in Unity, and press **`F3`** to toggle the Dev Mode HUD (live server tick, simulation time, FPS, CPU/GPU/frame timing chart, client/server memory usage and history chart, and input log).

## Contributing

- [AGENTS.md](AGENTS.md) — contributor rules, library boundaries, formatting, and linting.
- [docs/README.md](docs/README.md) — documentation index.
- [docs/guides/cpp-conventions.md](docs/guides/cpp-conventions.md) — C++23 and CMake conventions.
- [docs/guides/unity-conventions.md](docs/guides/unity-conventions.md) — Unity `.asmdef` boundaries and scene hierarchy conventions.
