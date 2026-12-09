# Persistence Module Index (`libs/save`)

`src/libs/save/` — background persistence and versioned state storage. Depends on `libs/core` (and `libs/sim`); never includes `libs/net`.

## Contents

| File | Info you can find |
|---|---|
| [persistence-worker.md](persistence-worker.md) | `PersistenceWorker` background thread, dirty/flush flags, `condition_variable` lifecycle, and shutdown flush |
| [state-store.md](state-store.md) | `StateStore` interface, `PgStateStore`, `PgClient`, and versioned schema migration contract |
