# Simulation Module Index (`libs/sim`)

`src/libs/sim/` — LIMSIM-specific simulation rules and domain state (becomes `games/limsim/sim`). Movement and collision are engine concerns in `libs/world`. Depends strictly on `libs/core` (never on `save`, `net`, or rendering/platform SDKs).

## Contents

| File | Info you can find |
|---|---|
| [modules.md](modules.md) | Domain module breakdown (`player`, `lab`, `samples`, `chemistry`, `business`, `missions`, `story`), tick phase order, and cross-module event impact |
