# Workflow: Release and CD

## Pipelines

| Workflow | Trigger | Publishes |
|---|---|---|
| `.github/workflows/ci.unity.yml` | PR or push to `master` touching `unity/**` | Verifies Windows x64 and Linux x64 Unity player compilation in parallel |
| `.github/workflows/cd.server.yml` | Push to `master`, `v*` tag, or manual dispatch | `ghcr.io/hatohui/limsim-server` container image (`docker/server.dockerfile`) |
| `.github/workflows/cd.game.yml` | Push to `master` or manual dispatch | Rolling `dev-latest` prerelease (`limsim-windows-x64.zip`, `limsim-linux-x64.tar.gz`, `SHA256SUMS.txt`) for dev testing |
| `.github/workflows/cd.release.yml` | `v*` semver tag or manual dispatch on a tag | Official versioned GitHub Release (`LIMSIM <version>`) with changelog notes from the previous `v*` tag |
| `.github/workflows/reusable.package-game.yml` | Called by `cd.game.yml` and `cd.release.yml` | Builds Windows x64 and Linux x64 playable bundles (Unity player + C++ `server` + `content/` + `play.bat`/`play.sh`) |
| `.github/workflows/cd.cleanup.yml` | PR closed, `cd-server` completed, or manual dispatch | Prunes closed PR artifacts, PR caches, closed PR branches, and old GHCR images (`keep-n-tagged: 5`, `delete-untagged: true`) |

## Required Repository Secrets

Configure GameCI Unity activation secrets in GitHub Settings → Secrets and variables → Actions before running `ci-unity`, `cd-game`, or `cd-release`:

- Personal license: `UNITY_LICENSE` (contents of `Unity_lic.ulf` from `C:\ProgramData\Unity\Unity_lic.ulf`), `UNITY_EMAIL`, and `UNITY_PASSWORD`.
- Pro/Enterprise license: `UNITY_SERIAL`, `UNITY_EMAIL`, and `UNITY_PASSWORD`.

## Cutting an Official Release

1. Confirm `master` CI (`ci-engine`) is green and `dev-latest` works.
2. Push a semantic version tag (`v<major>.<minor>.<patch>`, or `v<major>.<minor>.<patch>-<pre>` for prereleases):
   ```bash
   git tag v0.1.0
   git push origin v0.1.0
   ```
3. `cd-server` publishes `ghcr.io/hatohui/limsim-server:0.1.0` and `cd-release` publishes the versioned GitHub Release.
