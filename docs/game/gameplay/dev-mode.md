# Dev Mode

- Diagnostic overlays (live server tick, simulation time, FPS, CPU/GPU/frame timing chart, client/server memory usage and history chart, input event log, state inspection) are gated behind a dev mode toggle (`F3` by default, hidden in normal gameplay, rebindable in the Escape menu).
- Displayed tick and simulation time must match the authoritative values reported by the C++ server (`docs/data/server-state.md`).
- Unity presentation implementation: `unity/Assets/Hatogin/Runtime/HatoginServerClient.cs` and `unity/Assets/Game/Features/DevMode/DevModeHudController.cs` (UI Toolkit `UIDocument`).
