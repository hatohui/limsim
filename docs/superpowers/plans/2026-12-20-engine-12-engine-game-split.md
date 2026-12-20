# ENGINE 12: Engine/Game Split Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make hatogin a reusable engine by moving LIMSIM rules out of `src/`: new `libs/content` and `libs/world`, a `hatogin_server` library with a `GameDefinition` hook, and `games/limsim/` holding the game's sim, content folder and a small server main.

**Architecture:** Pure restructure, no new gameplay. `ContentCatalog` moves from `libs/sim` into `libs/content` and gains typed content ids. `EventBus`, the event-flush module and the shared `World` container move into `libs/world`. Today's `apps/server` code becomes the `hatogin_server` library; its `main` becomes `run_server(const GameDefinition&)`. `libs/sim` becomes `games/limsim/sim`, and `games/limsim/server/main.cpp` calls `run_server` with LIMSIM's definition.

**Tech Stack:** C++23, CMake 3.25+, doctest (`hatogin_add_test`), GitHub Actions, Docker.

**Spec:** Trello card [ENGINE 12](https://trello.com/c/xSnOu78i) and the "Groundwork" phase of the LIMSIM technical foundation plan (Claude Doc); [ADR 0005](../../decisions/0005-engine-game-split-and-configurable-numbers.md).

## Delivery

Two pull requests, one branch each, merged in order:

| PR | Tasks | Concern | State after merge |
|---|---|---|---|
| A: engine libraries | 1–4 | `libs/content`, typed ids, `libs/world`, `hatogin_server` | LIMSIM still builds from `src/libs/sim` and `src/apps/server`. The binary name and paths don't change. |
| B: game move | 5–6 | `games/limsim`, `limsim_server`, build/CI/packaging, docs sweep | No game code left under `src/`. |

Every task ends with a green `cmake --workflow` run and its own commit.

## Global Constraints

- Owner decision (2026-12-20): **pure restructure.** No JSON library in this change. `libs/content` keeps raw JSON strings. Schema validation with field errors lands with nlohmann/json in ENGINE 14.
- Out of scope (other cards): `EntityId`, `Vec2i`/`Vec3i`, yaw and state hash (ENGINE 13); protocol v1 and JSON libraries (ENGINE 14); `com.hatogin.client` Unity package (ENGINE 15); `EngineConfig` and `games/<game>/config/game.json`; `games/template` (ENGINE 18); movement/collision modules (ENGINE 17).
- Engine dependencies point down only: `core <- content <- world <- {save, net, api, hatogin_server}`. By the end of PR B, nothing under `src/` includes anything under `games/`.
- Public headers: `include/hatogin/<target>/` for engine targets, `include/limsim/<target>/` for game targets.
- Namespaces: `hatogin::content`, `hatogin::world`, `hatogin::server`, `limsim::sim`.
- Naming (clang-tidy): classes `CamelCase`; functions, variables, members `lower_case`; private members end in `_`.
- Done when (card): `cmake --workflow --preset <os>-<compiler>-debug` builds and passes all tests, and the Dev HUD still shows tick and time with the server running.

## Design choices not given by the owner (state them in the PR)

- `hatogin_server` lives at `src/libs/server/`, not `src/apps/server/`: AGENTS.md puts reusable code in `libs/`, and `apps/` holds composition roots only.
- Game code lives under a root `games/` folder (not `src/games/`), as README and ADR 0005 lay out. Its headers use `limsim/...`, not `hatogin/...`.
- The event-flush module is engine code (`libs/world`). `hatogin_server` registers it after the game's modules, so a game can't forget it or misorder it.
- The server executable becomes `limsim_server`. Every build, packaging and run script that names `server` is updated. The packaged bundle keeps its `server/` folder but launches `limsim_server`.
- Content files load in sorted path order, so typed ids are the same on every platform.
- During Task 5 only, `src/apps/server` links the game library `limsim_sim`. Task 6, in the same PR, removes this temporary exception to the "src never depends on games" rule.

## Review Focus

1. **Directory iteration order.** `std::filesystem::directory_iterator` order differs by OS and filesystem. Typed ids must not depend on it. Pinned in Task 2 (`ids follow sorted category/id order`).
2. **Event flush ordering.** Game modules must see the tick's events before they are cleared. Pinned in Task 4 (`event flush registers after game modules`).
3. **`HATOGIN_CONTENT_DIR` override.** It must still win over the game's default content directory. Pinned in Task 4 (`content dir env override beats game default`).
4. **Shipped bundle starts the renamed binary.** Nothing unit-tests the packaging scripts. Task 6 adds a grep check that no script still names `apps/server` or bare `server.exe`.
5. **Duplicate content error names the file.** Today the error gives only `category/id`. Pinned in Task 2 (`duplicate entry error names the file path`).

---

## PR A: engine libraries

### Task 1: Move `ContentCatalog` into `libs/content`

Pure move: same behaviour, new target and namespace.

**Files:**
- Create: `src/libs/content/CMakeLists.txt`, `src/libs/content/tests/CMakeLists.txt`, `src/libs/content/tests/.clang-tidy` (copy of `src/libs/sim/tests/.clang-tidy`)
- Move (`git mv`): `src/libs/sim/include/hatogin/sim/content_catalog.hpp` → `src/libs/content/include/hatogin/content/content_catalog.hpp`; `src/libs/sim/src/world/content_catalog.cpp` → `src/libs/content/src/content_catalog.cpp`
- Create: `src/libs/content/tests/content_catalog_test.cpp` (the catalog `TEST_CASE` moved out of `src/libs/sim/tests/sim_test.cpp`)
- Modify: `src/CMakeLists.txt` (add `libs/content` after `libs/core`)
- Modify: `src/libs/sim/CMakeLists.txt` (drop the catalog files; link `content` PUBLIC), `src/libs/sim/include/hatogin/sim/world_state.hpp`, `src/libs/sim/tests/sim_test.cpp`
- Create: `docs/engine/content/README.md`; Modify: `docs/engine/README.md` (add the `content/` row)

**Interfaces:**
- Produces: `hatogin::content::ContentEntry` and `hatogin::content::ContentCatalog`, with members and signatures identical to today's `hatogin::sim` versions. CMake target `content` (STATIC, links `core` PUBLIC).

- [ ] **Step 1: Move the files and the catalog test.** Rename the namespace to `hatogin::content` and fix the includes. Register the test with `hatogin_add_test(tests_content SOURCES content_catalog_test.cpp LIBS content)`.
- [ ] **Step 2: Point `libs/sim` at the new target.** `world_state.hpp` includes `<hatogin/content/content_catalog.hpp>` and holds `content::ContentCatalog catalog;`.
- [ ] **Step 3: Build and run all tests.**
Run: `cmake --workflow --preset windows-msvc-debug`
Expected: all pass. `tests_content` runs the moved case unchanged.
- [ ] **Step 4: Write `docs/engine/content/README.md`.** Cover what it owns (the catalog), what it depends on (`core`), and that field validation arrives with ENGINE 14. Add the row to `docs/engine/README.md`.
- [ ] **Step 5: Commit.**

```bash
git add -A src/libs/content src/libs/sim src/CMakeLists.txt docs/engine
git commit -m "refactor(content): move ContentCatalog into libs/content"
```

### Task 2: Typed content ids and deterministic loading

**Files:**
- Create: `src/libs/content/include/hatogin/content/content_id.hpp`
- Modify: `src/libs/content/include/hatogin/content/content_catalog.hpp`, `src/libs/content/src/content_catalog.cpp`, `src/libs/content/CMakeLists.txt`
- Test: `src/libs/content/tests/content_catalog_test.cpp`
- Modify: `docs/engine/content/README.md` (typed ids, sorted load order, file-path errors)

**Interfaces:**
- Consumes: `ContentCatalog` (Task 1).
- Produces:
  - `struct hatogin::content::ContentId { std::uint32_t value = 0; auto operator<=>(const ContentId&) const = default; [[nodiscard]] constexpr bool valid() const noexcept { return value != 0; } };`. Ids start at 1 and are global across categories, given in registration order.
  - `ContentEntry` gains `ContentId content_id;` as its first member.
  - `ContentCatalog` gains `[[nodiscard]] std::optional<ContentId> id_of(std::string_view category, std::string_view id) const;` and `[[nodiscard]] const ContentEntry* get(ContentId id) const;`.

- [ ] **Step 1: Write the failing tests.**

```cpp
TEST_CASE("ids follow sorted category/id order") {
    // Write b/z.json, a/y.json, b/a.json in that creation order into a temp dir.
    hatogin::content::ContentCatalog catalog;
    std::string error;
    REQUIRE(catalog.load_directory(dir, error));
    CHECK(catalog.id_of("a", "y")->value == 1);
    CHECK(catalog.id_of("b", "a")->value == 2);
    CHECK(catalog.id_of("b", "z")->value == 3);
    CHECK(catalog.get(*catalog.id_of("b", "a"))->id == "a");
    CHECK(!catalog.id_of("b", "missing").has_value());
    CHECK(catalog.get(hatogin::content::ContentId{}) == nullptr);
    CHECK(catalog.get(hatogin::content::ContentId{99}) == nullptr);
}

TEST_CASE("duplicate entry error names the file path") {
    // Register substances/water by hand, then load a dir holding substances/water.json.
    CHECK(!catalog.load_directory(dir, error));
    CHECK(error.find("water.json") != std::string::npos);
}
```

- [ ] **Step 2: Run them and confirm they fail.**
Run: `cmake --workflow --preset windows-msvc-debug`
Expected: compile errors for `id_of` / `get`.
- [ ] **Step 3: Implement it in `content_catalog.cpp`.**
  - `register_entry` gives the next id (`total_count_ + 1`) and records it in a `std::vector<const ContentEntry*>` indexed by `value - 1`. Map nodes are stable, so the pointers stay valid.
  - `load_directory` first collects the `(category, file path)` pairs into a vector, sorts them by category then stem, then registers them.
  - Duplicate and invalid errors append `entry.path().string()`.
- [ ] **Step 4: Build and run all tests.** Expected: all pass.
- [ ] **Step 5: Update the content doc and commit.**

```bash
git add -A src/libs/content docs/engine/content
git commit -m "feat(content): typed content ids and sorted, deterministic loading"
```

### Task 3: `libs/world` with `World`, `EventBus` and the event-flush module

**Files:**
- Create: `src/libs/world/CMakeLists.txt`, `src/libs/world/tests/CMakeLists.txt`, `src/libs/world/tests/.clang-tidy`
- Move (`git mv`): `src/libs/sim/include/hatogin/sim/event_bus.hpp` → `src/libs/world/include/hatogin/world/event_bus.hpp`
- Create: `src/libs/world/include/hatogin/world/world.hpp` (replaces `hatogin/sim/world_state.hpp`)
- Create: `src/libs/world/include/hatogin/world/event_flush_module.hpp`, `src/libs/world/src/event_flush_module.cpp` (the class taken out of `src/libs/sim/src/world/sim_runtime.cpp`)
- Create: `src/libs/world/tests/world_test.cpp`
- Modify: `src/CMakeLists.txt` (add `libs/world` after `libs/content`)
- Modify: `src/libs/sim/include/hatogin/sim/sim_runtime.hpp`, `src/libs/sim/src/world/sim_runtime.cpp`, `src/libs/sim/CMakeLists.txt`, `src/libs/sim/tests/sim_test.cpp`
- Delete: `src/libs/sim/include/hatogin/sim/world_state.hpp`
- Modify: `src/apps/server/src/main.cpp`
- Modify: `docs/engine/world/README.md` (no longer "planned": list what exists now and what ENGINE 17 adds)

**Interfaces:**
- Consumes: `hatogin::content::ContentCatalog` (Task 1).
- Produces:
  - `hatogin::world::DomainEvent`, `hatogin::world::EventBus`: same members as today's `sim` versions.
  - `struct hatogin::world::World { content::ContentCatalog catalog; EventBus events; };`
  - `[[nodiscard]] std::unique_ptr<core::ISimModule> hatogin::world::make_event_flush_module(EventBus& events);`. The module's `name()` returns `"event_flush"`.
  - CMake target `world` (STATIC, links `core content` PUBLIC).
  - `hatogin::sim::register_game_modules(core::Engine&, world::World&)` now registers only LIMSIM modules (none yet).

- [ ] **Step 1: Write the failing test `world_test.cpp`.**

```cpp
TEST_CASE("event flush module clears per-tick events on tick and reset") {
    hatogin::core::Engine engine;
    hatogin::world::World world;
    engine.register_module(hatogin::world::make_event_flush_module(world.events));
    CHECK(engine.module_count() == 1);
    world.events.emit({.source = "player", .type = "moved", .payload = "1,0,0"});
    engine.step_once();
    CHECK(world.events.events().empty());
    world.events.emit({.source = "player", .type = "moved", .payload = "2,0,0"});
    engine.enqueue(hatogin::core::ResetCommand{});
    engine.step_once();
    CHECK(world.events.events().empty());
}
```

- [ ] **Step 2: Run it and confirm it fails.** Run `cmake --workflow --preset windows-msvc-debug`. Expected: the build fails because `hatogin/world/world.hpp` is missing.
- [ ] **Step 3: Create `libs/world`.** Do the moves, add `world.hpp` and `event_flush_module.{hpp,cpp}`, and wire up CMake with `hatogin_add_test(tests_world SOURCES world_test.cpp LIBS world)`.
- [ ] **Step 4: Switch `libs/sim` and the server main to `world::World`.**
  - Delete `world_state.hpp`, and remove `EventFlushModule` from `sim_runtime.cpp`.
  - `sim` links `world` PUBLIC.
  - `sim_test.cpp` keeps one case: `register_game_modules` on a fresh engine leaves `module_count() == 0`.
  - In `main.cpp`, call `register_game_modules(engine, world)`, then `engine.register_module(world::make_event_flush_module(world.events))`.
- [ ] **Step 5: Build and run all tests.** Expected: all pass.
- [ ] **Step 6: Update `docs/engine/world/README.md`.** Drop "planned" from the title, and add a "Now in code" list (`World`, `EventBus`, `make_event_flush_module`). Mark the rest as coming in ENGINE 17.
- [ ] **Step 7: Commit.**

```bash
git add -A src/libs/world src/libs/sim src/apps/server src/CMakeLists.txt docs/engine/world
git commit -m "feat(world): add libs/world with World, EventBus and event flush module"
```

### Task 4: `hatogin_server` library with `GameDefinition`

**Files:**
- Create: `src/libs/server/CMakeLists.txt`, `src/libs/server/tests/CMakeLists.txt`, `src/libs/server/tests/.clang-tidy`
- Move (`git mv`) from `src/apps/server/`: `include/hatogin/server/{process_memory,server_app,server_config}.hpp` and `src/{process_memory,server_app,server_config}.cpp` → `src/libs/server/` (same relative paths)
- Create: `src/libs/server/include/hatogin/server/game_definition.hpp`
- Create: `src/libs/server/include/hatogin/server/run_server.hpp`, `src/libs/server/src/run_server.cpp` (the body of today's `main.cpp`)
- Create: `src/libs/server/tests/server_test.cpp`
- Modify: `src/apps/server/CMakeLists.txt` (executable `server` keeps its name, sources `src/main.cpp` only, links `hatogin_server sim`), `src/apps/server/src/main.cpp`
- Modify: `src/CMakeLists.txt` (add `libs/server` inside `if(HATOGIN_BUILD_NET)`, before `apps/server`)
- Modify: `docs/engine/server/README.md`, `docs/engine/server/server-app.md` (paths, `GameDefinition`, `run_server`)

**Interfaces:**
- Consumes: `world::World`, `world::make_event_flush_module` (Task 3).
- Produces:

```cpp
// game_definition.hpp
struct GameDefinition {
    std::string_view name;
    std::string_view default_content_dir;
    std::function<void(core::Engine&, world::World&)> register_modules;
};
// run_server.hpp
void register_all_modules(const GameDefinition& game, core::Engine& engine, world::World& world);
[[nodiscard]] int run_server(const GameDefinition& game);
// server_config.hpp (changed)
[[nodiscard]] ServerConfig load_server_config(std::string_view default_content_dir);
[[nodiscard]] std::string resolve_content_dir(std::optional<std::string> env_value,
                                              std::string_view default_content_dir);
```

  - `ServerConfig::content_dir` loses its `"content/data"` default.
  - CMake target `hatogin_server` (STATIC, links `core content world net save` PUBLIC, plus `psapi` on WIN32).

- [ ] **Step 1: Write the failing tests in `server_test.cpp`.**

```cpp
TEST_CASE("event flush registers after game modules") {
    // Game hook registers a module that copies world.events.events().size() into a captured int during on_tick.
    hatogin::server::register_all_modules(game, engine, world);
    CHECK(engine.module_count() == 2);
    world.events.emit({.source = "t", .type = "x", .payload = ""});
    engine.step_once();
    CHECK(seen_events == 1);
    CHECK(world.events.events().empty());
}

TEST_CASE("content dir env override beats game default") {
    CHECK(hatogin::server::resolve_content_dir(std::nullopt, "games/limsim/content") == "games/limsim/content");
    CHECK(hatogin::server::resolve_content_dir(std::string{"/data/x"}, "games/limsim/content") == "/data/x");
}
```

- [ ] **Step 2: Run them and confirm they fail.** Run `cmake --workflow --preset windows-msvc-debug`. Expected: the build fails because `hatogin/server/run_server.hpp` is missing.
- [ ] **Step 3: Move the server sources into `src/libs/server` and add the new code.**
  - `run_server` is today's `main()` with two changes. It calls `load_server_config(game.default_content_dir)`, and it replaces the register calls with `register_all_modules(game, engine, world)`.
  - Its startup log line adds `game=<name>`.
  - `register_all_modules` calls `game.register_modules` when it is set, then registers the event flush.
  - Register the test with `hatogin_add_test(tests_server SOURCES server_test.cpp LIBS hatogin_server)`.
- [ ] **Step 4: Make `src/apps/server/src/main.cpp` a thin caller.** It calls `run_server` with `{.name = "limsim", .default_content_dir = "games/limsim/content", .register_modules = hatogin::sim::register_game_modules}`. The binary is still `build/<preset>/src/apps/server/server`, so no script changes in PR A.
- [ ] **Step 5: Build and run all tests.** Expected: all pass.
- [ ] **Step 6: Smoke-test.** Run `task server`. Expected log: `[server] Starting ... game=limsim`, then `Loaded content entries=0 modules=1`, then `Listening on TCP port 7777`.
- [ ] **Step 7: Update the server docs and commit.**

```bash
git add -A src/libs/server src/apps/server src/CMakeLists.txt docs/engine/server
git commit -m "feat(server): extract hatogin_server library with GameDefinition hook"
```

**Open PR A here.** Its body lists the design choices above that apply to Tasks 1–4.

---

## PR B: game move

### Task 5: Move the sim to `games/limsim/sim`

**Files:**
- Move (`git mv`): `src/libs/sim/` → `games/limsim/sim/`. Headers go to `games/limsim/sim/include/limsim/sim/`, the `.gitkeep` domain folders to `games/limsim/sim/src/{business,chemistry,lab,missions,samples}/`, `sim_runtime.cpp` to `games/limsim/sim/src/sim_runtime.cpp`, and the tests to `games/limsim/sim/tests/`.
- Create: `games/CMakeLists.txt`, `games/limsim/CMakeLists.txt`, `games/limsim/content/.gitkeep`
- Modify: `CMakeLists.txt` (root: `add_subdirectory(games)` after `src`; CMake resolves target names at generate time, so order doesn't matter for linking), `src/CMakeLists.txt` (drop `libs/sim`)
- Modify: `src/apps/server/CMakeLists.txt` (link `limsim_sim`), `src/apps/server/src/main.cpp`
- Modify: `src/libs/net/CMakeLists.txt`, `src/libs/save/CMakeLists.txt` (link `core` instead of `core sim`), `src/api/CMakeLists.txt` (`core content world save`)
- Modify: `.github/workflows/{ci.engine,cd.server,cd.game}.yml` (paths filters: `content/**` becomes `games/**`), `sonar-project.properties` (`sonar.sources=src/libs,src/api,games`; add `games/**/tests/**` to the test inclusions and exclusions)
- Modify: `docs/engine/README.md` (`sim/` row), `docs/engine/sim/README.md`, `docs/engine/sim/modules.md`, `docs/patterns/data-driven-content.md` (paths)

**Interfaces:**
- Consumes: `world::World` (Task 3), `GameDefinition` (Task 4).
- Produces:
  - `void limsim::sim::register_modules(hatogin::core::Engine& engine, hatogin::world::World& world);` in `<limsim/sim/sim_runtime.hpp>` (replaces `hatogin::sim::register_game_modules`).
  - CMake target `limsim_sim` (STATIC, links `world` PUBLIC). Test target `tests_limsim_sim`.

- [ ] **Step 1: Move the sim.** Rename the namespace to `limsim::sim`, rename the function to `register_modules`, update the includes, and rename the targets.
- [ ] **Step 2: Point `apps/server` at `limsim_sim`.** This is the temporary exception noted above.
- [ ] **Step 3: Drop the stale `sim` links from `net`, `save` and `api`.** None of their sources include `hatogin/sim/` (checked 2026-12-20).
- [ ] **Step 4: Build and run all tests.**
Run: `cmake --workflow --preset windows-msvc-debug`
Expected: all pass, `tests_limsim_sim` included, and `git grep -n "hatogin/sim/\|libs/sim" -- src games` returns nothing.
- [ ] **Step 5: Update the CI paths filters, Sonar and the sim docs. Then commit.**

```bash
git add -A games src CMakeLists.txt .github/workflows sonar-project.properties docs
git commit -m "refactor: move LIMSIM sim into games/limsim/sim"
```

### Task 6: `limsim_server` executable, scripts and docs sweep

**Files:**
- Move (`git mv`): `src/apps/server/src/main.cpp` → `games/limsim/server/main.cpp`
- Create: `games/limsim/server/CMakeLists.txt`
- Delete: `src/apps/server/`
- Modify: `games/limsim/CMakeLists.txt` (add `server` inside `if(HATOGIN_BUILD_NET)`), `src/CMakeLists.txt` (drop `apps/server`)
- Modify: `docker/server.dockerfile`, `.github/workflows/reusable.package-game.yml`, `.github/actions/package/action.yml`, `tools/taskfiles/server.taskfile.yml`
- Modify: `AGENTS.md`, `README.md`, `docs/architecture/overview.md`, `docs/engine/README.md` (`server/` row)

**Interfaces:**
- Consumes: `hatogin::server::run_server` (Task 4), `limsim::sim::register_modules` (Task 5).
- Produces: executable target `limsim_server` (links `hatogin_server limsim_sim`). Its build output is `build/<preset>/games/limsim/server/limsim_server[.exe]`.

- [ ] **Step 1: Move the main, add the `limsim_server` target, and delete `src/apps/server/`.**
- [ ] **Step 2: Build and run all tests.**
Run: `cmake --workflow --preset windows-msvc-debug`
Expected: all pass. `cmake --build --preset windows-msvc-debug --target help` lists `limsim_server` and no `server`.
- [ ] **Step 3: Update the build, packaging and run scripts.**
  - Dockerfile: add `COPY games ./games`, build `--target limsim_server`, and copy `/src/build/linux-clang-release/games/limsim/server/limsim_server` to `/app/limsim_server` (also the `ENTRYPOINT`).
  - `reusable.package-game.yml`: new `binary_path`s and `--target limsim_server`.
  - `action.yml`: `server\limsim_server.exe` and `server/limsim_server` in the launch, kill and chmod lines.
  - `server.taskfile.yml`: the binary name and the `games/limsim/server` path in the find patterns and in `pkill`.
- [ ] **Step 4: Check that nothing still points at the old paths.**
Run: `git grep -nE "apps/server|libs/sim|hatogin/sim/|content/data|--target server\b|server\.exe|/server/server\b"`
Expected: no hits outside `docs/decisions/` and `docs/superpowers/`.
- [ ] **Step 5: Smoke-test.** Run `task server`. Expected log: `game=limsim`, `modules=1`, `Listening on TCP port 7777`. Open Unity (`task game`) and check that the Dev HUD shows tick and sim time advancing. If Docker is available, run `docker build -f docker/server.dockerfile .`; expected: it succeeds.
- [ ] **Step 6: Update the docs.**
  - AGENTS.md: the dependency graph (`core <- content <- world <- save/net/api/hatogin_server`; `games/<game> -> world, hatogin_server`) and the convention lines that say "planned".
  - README.md: drop "planned" from `libs/content`, `libs/world` and `games/limsim/`; keep it on `games/template/` and the Unity package. Update `apps/server` to `libs/server` + `games/limsim/server`.
  - `docs/architecture/overview.md`: the target table.
  - `docs/engine/README.md`: the `server/` row (`libs/server`).
- [ ] **Step 7: Commit.**

```bash
git add -A games src docker .github tools AGENTS.md README.md docs
git commit -m "refactor: add limsim_server under games/limsim and drop apps/server"
```

**Open PR B.**

- [ ] **Step 8: Update Trello.** Once the owner confirms PR B, add a comment to ENGINE 12 saying field validation moved to ENGINE 14. Add "content field validation with file + field errors" to the ENGINE 14 description.
