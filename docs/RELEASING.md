# Releasing DualBank 2 and DualBank SC Send

How a version goes from this folder to the [OpenMPC catalog](https://open-mpc.github.io/) and its Plugin Manager.
The rules come from [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins) (`docs/CATALOG.md`,
`docs/CATALOG_SPEC.md`, `docs/RELEASING.md`, `docs/POLICY.md` and the pull-request template). Read them again if
something here disagrees: theirs win.

This repo ships two plugins, so each has its own catalog entry, tag and release asset pattern:

| | DualBank 2 | DualBank SC Send |
|---|---|---|
| Folder | the repo root | [DualBank SC Send/](../DualBank%20SC%20Send) |
| Catalog id (never changes) | `dualbank-2` | `dualbank-sc-send` |
| Catalog entry | [catalog/dualbank-2.json](../catalog/dualbank-2.json) | [catalog/dualbank-sc-send.json](../catalog/dualbank-sc-send.json) |
| Tag | `dualbank-2-v<version>`, e.g. `dualbank-2-v0.3.1` | `dualbank-sc-send-v<version>`, e.g. `dualbank-sc-send-v0.1.2` |
| `asset_pattern` | `DualBank-2-*-mpc-armv7.zip` | `DualBank-SC-Send-*-mpc-armv7.zip` |
| `uid` / `.so` name | `DBk2` / `dualbank-2` | `DBsc` / `dualbank-sc-send` |

Repo: [GreasyCratez/DualBank](https://github.com/GreasyCratez/DualBank). Licence: MIT ([LICENSE](../LICENSE));
`release.py` copies it into every zip. The two plugins talk through a shared-memory sidechain bus
(`src/scbus.h`). A change to the bus layout needs a release of both.

## Never change

The `uid`, `.so` name and catalog id of each plugin, the order of the parameters (only add at the end), and the MPC
Sample Knob FX mapping. Versions are `X.Y.Z`: Z for fixes, Y for new parameters or pages, X only if parameter indices
ever change. Each plugin has its own version in its own `plugin.json`.

## Steps

1. **Version.** Set `version` in `plugin.json` (DualBank 2) and/or `DualBank SC Send/plugin.json`, and `info.version`
   in the matching source file. Add a line to the Changes table of the README.
2. **Build and test.** `python tools/build_all.py` must end with host_sim `Result: PASS` for both plugins and
   `0 errors` in both validations. On Linux / WSL, `tools/check_linux.sh` must end with `all Linux checks passed`
   (it includes the end-to-end sidechain test with the two real libraries).
3. **On the MPC (for Verified).** Install the built folders, test them, then add one record per plugin to
   [tested.json](../tested.json). In this two-plugin repo every record needs its `id`:
   `{ "id": "dualbank-2", "version": "0.3.1", "device": "MPC Key 61", "firmware": "3.10.1.12", "date": "2026-12-05" }`.
   `version` must be the release you publish. A test on a 64-bit MPC needs `(Gen2)` in `device`.
   No device test means the plugin lists as Listed (no badge), not Verified. Never record a test that did not happen.
4. **Screenshots.** `docs/screenshots/dualbank-2.png` and `docs/screenshots/dualbank-sc-send.png` are 1280 x 640: the
   main page of each plugin from `docs/skin-preview/` (1280 x 628), with 6 px of the panel edge added at the top and
   bottom. No manufacturer names or logos. Pin the `screenshot` URL of each entry to the new tag of that plugin.
5. **Release files.** `python tools/release.py` checks both catalog entries (also that each `asset_pattern` picks
   only its own zips), then makes `release/dualbank-2/` and `release/dualbank-sc-send/`, each with
   `<Name>-<v>-mpc-armv7.zip` (32-bit MPCs), `<Name>-<v>-mpc-aarch64.zip` (64-bit MPCs), `<Name>-<v>-mpc-sdk.zip` (one
   folder to copy by hand), `SHA256SUMS.txt`, `catalog_check.txt` (must say `OK` two times) and `catalog-pr.md` (the
   pull-request text). `<Name>` is `DualBank-2` or `DualBank-SC-Send`. `python tools/release.py --id dualbank-2` does
   one plugin only. It packs the folders that `build_all.py` built (`build/GreasyCratez - VST - <Name>`). It uses the
   tools of open-mpc, pinned in `OPENMPC_COMMIT`; move the pin to the current `main` of open-mpc before each release.
   No `EXTRA` options are set.
6. **Commit, tag, push.** Commit, then `git tag dualbank-2-v<version>` and/or `git tag dualbank-sc-send-v<version>`,
   and push the branch and the tags.
7. **GitHub releases.** Make one release per tag (not a draft, not a prerelease, unless it is a beta). Attach the
   three zips of that plugin **before** you open its catalog pull request, or the catalog CI finds nothing.
8. **Catalog pull requests.** In your fork of `open-mpc/mpc-vst-plugins`, make a topic branch (not `main`), copy
   `catalog/<id>.json` to `catalog/plugins/<id>.json`, and open the pull request with the `catalog-pr.md` of that id
   as its text. One entry per pull request (two pull requests for a release of both), and nothing outside
   `catalog/plugins/`. Tick the boxes of the template honestly.

## Catalog rules to remember

* `summary`: 350 characters or less, plain ASCII, describes the plugin (no marketing, no credits). "X-style" is
  correct (a plain description of the kind of effect). A manufacturer name in the plugin name, skin art or screenshot is not. Both
  summaries say first that the plugin writes a shared-memory file outside its folder (the sidechain bus in
  `/dev/shm` or `/tmp`).
* Claim only the tests you did: "tested on" needs a `tested.json` record.
* No ROMs, firmware, samples without rights, Akai stock skin files or Steinberg SDK code, in the repo or the zips.
  Keep IP addresses and serial numbers out of the repo.
* Do not set the maintainer-only fields (`tier`, `featured`, `flags_reviewed`, `devices`, `retire`). Never put
  versions or checksums in the entry.
