# C++ Conventions and Style Guide

## Language and Build

- Standard: C++23, CMake 3.25+.
- Build and test with `cmake --workflow --preset <os>-<compiler>-<debug|release>`.
- CI compiles on Linux (Clang 19 Release, GCC Debug/Coverage) and runs SonarQube Cloud quality gates via `linux-gcc-coverage`.

## Architecture and Extensibility

- One-way dependency graph:
  - `core` → (none)
  - `sim` → `core`
  - `save` → `core`, `sim`
  - `net` → `core`, `sim`
  - `api` → `core`, `sim`, `save`
  - `server` → `core`, `sim`, `save`, `net`
- `save` and `net` never include each other.
- `apps/` (`cli`, `server`) are thin composition roots only; reusable protocol/networking belongs in `libs/net` and persistence/serialization belongs in `libs/save`.
- `src/` contains zero rendering, input, audio, or platform SDK code.
- Simulation is deterministic; all randomness goes through the seeded RNG in `libs/core`.
- Native engine consumers only see `src/api/include/hatogin/hatogin.h` (`extern "C"`, C types only).
- Game content (substances, reactions, tests, machines, clients) lives in `games/limsim/content/`, not hardcoded in C++.
- Split code into small, single-responsibility files.

## Layout

- Public headers: `include/hatogin/<target>/`, included as `<hatogin/<target>/...>`.
- Sources: `src/` adjacent to `include/`, with headers listed alongside sources in `CMakeLists.txt`.
- Unit tests: `tests/` next to each library via `hatogin_add_test(<name> SOURCES ... LIBS ...)` (doctest); cross-library tests in `src/tests/`.

## Formatting and Naming

Enforced by `.clang-format` and `.clang-tidy` (warnings as errors):

- Indent: 4 spaces, 100-column limit, left-aligned pointers (`int* p`), attached braces.
- Include order: `<hatogin/...>`, `<doctest/...>`, `<...>`, `"..."`, case-sensitive sorted.
- Naming:
  - Classes, structs, template parameters: `CamelCase`
  - Namespaces, enums, enum constants, functions, variables, parameters, `constexpr` values, members: `lower_case`
  - Private members: trailing underscore (`member_`)
  - Macros: `UPPER_CASE`
- Run `clang-format -i <files>` and `run-clang-tidy -p build/<preset>` (clang-tidy 19+).
- Comment only at the start of a block, function, or class when intent is not obvious from code.
