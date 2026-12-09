# Workflow: Build and Verify C++ Changes

1. **Format**: Run `clang-format -i <changed-files>`.
2. **Build and test**: Run `cmake --workflow --preset <os>-<compiler>-<debug|release>` (e.g., `windows-msvc-debug` locally; `linux-gcc-coverage` for coverage/SonarQube parity).
3. **Static analysis**: Run `run-clang-tidy -p build/<preset>` (clang-tidy 19+) and resolve all diagnostics (warnings are errors).
4. **Check docs**: Confirm `docs/data/server-state.md` and affected `docs/` indexes are current.
