# Workflow: Release and CD

## Pipelines

| Workflow | Trigger | Publishes |
|---|---|---|
| `.github/workflows/cd.server.yml` | Push to `master`, `v*` tag, or manual dispatch | `ghcr.io/hatohui/limsim-server` container image (`docker/server.dockerfile`) |
| `.github/workflows/cd.game.yml` | `v*` tag or manual dispatch | Playable `limsim-windows-x64.zip` and `limsim-linux-x64.tar.gz` bundles (Unity player + C++ `server` + `content/` + `play.bat`/`play.sh`) + `SHA256SUMS.txt` to GitHub Releases |
| `.github/workflows/cd.cleanup.yml` | PR closed, `cd-server` completed, or manual dispatch | Prunes closed PR artifacts, PR caches, closed PR branches, and old GHCR images (keeps 5 newest tagged images, removes untagged) |

## Required Repository Secrets

Configure one of the following Unity license secrets in GitHub Settings → Secrets and variables → Actions before triggering `cd-game`:

- `UNITY_LICENSE`: Contents of the offline `.ulf` XML license file (raw XML or base64-encoded).
- `UNITY_LICENSE_SERIAL`: Unity Pro/Plus/Enterprise serial key (returned automatically after each build).

## Cutting a Release

1. Confirm `master` CI (`ci-engine`) is green.
2. Tag a semantic version (`v<major>.<minor>.<patch>`, or `v<major>.<minor>.<patch>-<pre>` for prereleases):
   ```bash
   git tag v0.1.0
   git push origin v0.1.0
   ```
3. `cd-server` publishes `ghcr.io/hatohui/limsim-server:0.1.0` and `cd-game` creates the GitHub Release with downloadable Windows and Linux playable bundles and `SHA256SUMS.txt`.
