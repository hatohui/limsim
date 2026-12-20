# Module: `api::c_boundary`

## Owned Files and Types

- `src/api/include/hatogin/hatogin.h`
- Macros/Types: `HATOGIN_API` (`__declspec(dllexport)` on Windows, `visibility("default")` on POSIX), opaque `typedef struct world world`

## Dependencies

- Links `libs/core`, `libs/content`, `libs/world`, `libs/save` internally; public header has zero C++ or STL includes.

## Technical Behavior

- Exposes an `extern "C"` boundary for native consumers (Unity P/Invoke or C test harnesses) to create/destroy a simulation instance, submit commands, step, query snapshots, and trigger save/load.
- Translates internal `std::expected` errors and C++ types into plain C structs and integer error codes before crossing the boundary.

## What It Affects

| Change | Affects |
|---|---|
| Changing exported function signatures or C struct layouts | Binary compatibility with Unity P/Invoke bindings and `src/tests/api_smoke_test.cpp` |

## Invariants

- No C++ types, STL containers, or uncaught exceptions may cross `hatogin.h`.
- Native engine consumers include only `<hatogin/hatogin.h>`.
