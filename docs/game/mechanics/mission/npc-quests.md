# NPC Quests

- NPCs display a timed quest bubble overhead for a configurable duration.
- Active bubbles expire automatically when simulation time reaches the duration limit.
- Quest templates, weighted randomization pools, eligibility conditions, durations, objectives, and rewards are data-driven from `games/limsim/content/` and rolled with the seeded RNG in `libs/core`.
- Adding new quest types or conditions must not require hardcoding them into the core simulation loop.
