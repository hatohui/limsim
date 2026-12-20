# LIMSIM Simulation Index (`games/limsim/sim`)

`games/limsim/sim/` (target `limsim_sim`, namespace `limsim::sim`): LIMSIM rule modules, registered through `limsim::sim::register_modules()`. Movement and collision are engine concerns in `libs/world`. Depends on `libs/core` and `libs/world` only (never on `save`, `net`, or rendering/platform SDKs).

## Contents

| File | Info you can find |
|---|---|
| [modules.md](modules.md) | Domain module breakdown (`player`, `lab`, `samples`, `chemistry`, `business`, `missions`, `story`), tick phase order, and cross-module event impact |
