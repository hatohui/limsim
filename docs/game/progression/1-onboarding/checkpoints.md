# Stage 1 Checkpoints

| Checkpoint ID | Trigger Event | Unlocks / Transition |
|---|---|---|
| `onboard.joined` | Player joins a new session for the first time | Starts Stage 1 ([1.1-welcome/](1.1-welcome/README.md)) |
| `onboard.moved_and_interacted` | Player moves, clicks an object, and completes a pickup/drop | Advances to first order ([1.2-first-order/](1.2-first-order/README.md)) |
| `onboard.first_order_complete` | Player finishes and submits the first customer order | Marks `tutorial_complete`; transitions to [Stage 2: Early Lab](../2-early-lab/README.md) |
