# Triforce Archipelia and Archipelia: who does what

Started 2026-12-01 by the owner: make the whole thing work and test it, with the two leads (Triforce Archipelia board
`kaeporalia`, Archipelia board `archipelia`) checking each other every 10 minutes. This page is the contract. Each lead
updates its own column and reads the other's.

## The contract

| What | Value |
|---|---|
| Client id in `hello` | `triforce-archipelia` with a Sigstore proof; `triforce-archipelia-unsigned` without one (`gpu/vk/archipelia/lobby/lobby_mode.cpp:19`) |
| Game / module | `OOTRR` / `ootrr` (world 0.4.0, minimum Archipelago 0.6.7) |
| Repo | `drizztdourden08/triforce-archipelia` (GitHub; `origin`) |
| Release assets, like SoH's | `ootrr.apworld`, `ootrr.apworld.json` (builds manifest: minimum Archipelago 0.6.7, builds for 0.6.7 and 0.6.8, the versions it was tested on), `ootrr-ap0.6.7.apworld` and `ootrr-ap0.6.8.apworld` with their `.sigstore.json` bundles, `ootrr.apworld.sigstore.json`, `archipelia.json` + `archipelia.json.sigstore.json`, thumbnail, description |
| Attestation | `actions/attest-build-provenance`, workflow `.github/workflows/release.yml`, ref `refs/tags/v*` (registry `clients/triforce-archipelia.trust`) |
| OOTRR pin | `0.9.0-nightly.20261130.35`, mirrored on our own release `ootrr-0.9.0-nightly.20261130.35`, published 2026-12-01 (docs/archipelia/ootrr-pin.md: file names, sizes, SHA-256) |
| Generation | A preset needs only the apworld. A custom settings string makes the apworld run `ootrr.exe` (host.yaml `ootrr_options.ootrr_exe`), so the host needs the pinned OOTRR |

## Triforce Archipelia (this repo)

- [x] Lobby client: hello, world upload, ready, patch receive, mod build, room connect (hidden e2e 2026-12-01, I-39)
- [x] apworld and builds manifest built locally and put in the game's `archipelia/` (I-40, unsigned)
- [x] Release job: build the apworld on a `v*` tag, attest it and `archipelia.json`, upload the assets above (SoH's
      `tools/apworld/build-apworld.mjs` and release.yml are the model). Written (I-43, job `archipelia-world` in
      release.yml, docs/archipelia/apworld.md). Ran on our first tag `v0.1.0` (2026-12-02): attested assets
      published; no thumbnail (optional in the kit). `v0.1.4` (2026-12-02) is the first full release and is latest:
      the same world assets plus the CI-built `TriforceSetup.exe`, the tools zips and the Linux AppImage. A release
      becomes latest only when every pipeline's files are on it (docs/archipelia/release-ci.md)
- [x] A signed lobby run: the game with a released apworld, the lobby showing it as listed. e2e12 (2026-12-02) passed
      with the v0.1.0 apworld and `allowUnlisted=false`: hello `triforce-archipelia`, trust "verified" ("listed in the
      registry as Triforce Archipelia"), no host approval, generation, title build, rejoin, spoiler match

## Archipelia

- [x] `clients/triforce-archipelia` in the registry (4e04deb5)
- [x] `games` entry for OOTRR (module `ootrr`, client `triforce-archipelia`, release assets above): ae413466, checked
      against this contract 2026-12-01
- [x] Host-side OOTRR for custom settings strings: fetch the pinned OOTRR from our mirror (size and SHA-256 checked), set
      `ootrr_options.ootrr_exe` for generation (a18596cc; registry `hostTools` win32 and linux match docs/archipelia/ootrr-pin.md)
- [x] A current server build to test against (`apps/desktop/dist/server/main.mjs`, a18596cc), run headless with a local
      engine without the auto-install (I-180)
- [ ] The host's UI for an unlisted world: allow unlisted, approve the member, consent to the world (asked 2026-12-02,
      D-203 / I-183)
- [ ] An Archipelia app release with the Triforce work: host-side OOTRR (a18596cc) and the offline switch (18b4539e)
      are on `main` but in no release; the last is v0.3.0 (2026-11-04). Asked 2026-12-02, D-203 / I-183
- [x] An offline switch for the headless server: with `ARCHIPELIA_NETWORK=off` and `ARCHIPELIA_ENGINE_AUTO=0` it still
      fetched `engine-feed.json` (at start) and `registry.json` (at the first hello) in the 2026-12-01 run (D-202, I-181).
      Landed in Archipelia 18b4539e: `ARCHIPELIA_OFFLINE=1` gates feeds, registry, TUF, IP lookup and host tools;
      `ARCHIPELIA_HOST_TOOLS_DIR=<folder of the OOTRR archives>` seeds them (same size and SHA-256 check). Our offline run e2e11 (2026-12-02) passed: no outbound connection, seeded host tool, generation, title build, rejoin, spoiler match

## Hidden test recipe (works today, unsigned)

The lobby server runs headless from the Archipelia checkout with its own user-data folder:
`ARCHIPELIA_ENGINE_DIR=<local engine>` and `ARCHIPELIA_ENGINE_AUTO=0`, so nothing is downloaded. It runs with lobby
option `allowUnlisted=true`, and the host approves the member and consents to the world through the admin API. The
scripts are in `X:/triforce-build/runs/lobby` and `runs/e2e3`.

- Engine: `X:/archipelia/tooling/engine-bundle/dist/ap-0.6.7_py-3.12.14_win32-x64` (read only). Add
  `ARCHIPELIA_TLS_SELF_SIGNED=0`, so the server serves plain ws, which the node admin client can reach.
- The game runs from the test folder `X:/triforce-build/archipelia-test`, never from the owner's
  `X:/triforce-build/archipelia-main`. A game folder allows one instance, and its `archipelia/settings.ini` is the
  owner's (I-46, made by `X:/triforce-build/runs/make_test_folder.ps1`).
