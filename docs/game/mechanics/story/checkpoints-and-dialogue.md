# Checkpoints and Dialogue

- **Checkpoints**: Progression stages advance via deterministic simulation events (`onboard.joined`, `onboard.first_order_complete`, etc.) evaluated in `games/limsim/sim` and persisted in save state.
- **Unlocks**: Completing a checkpoint enables downstream stages, missions, mechanics, or quest pools without hardcoding stage checks into unrelated systems.
- **Dialogue Scripts**: Story beats emit stable line IDs (e.g., `onboard.welcome.01`) referencing `games/limsim/content/` dialogue tables documented in `docs/game/progression/*/scripts.md`; Unity renders the text/UI.
