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
| Archipelago version | A minimum, never a cap (owner, D-19): a host picks the newest build at or below its engine and refuses only below `minimumAp` or above a declared `maximumAp`. Archipelia ff477196 (I-187); our game declares the lobby's engine version (1859bd9, I-57) |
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
      published; no thumbnail yet (shipped from I-88 on: `archipelia-thumbnail.png`, the same ocarina pixel art as the SoH fork, owner 2026-12-05). `v0.1.4` (2026-12-02) is the first full release and is latest:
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
- [x] A current server build to test against (`apps/desktop/dist/server/main.mjs`, rebuilt at 0476b74e on 2026-12-03
      15:25, 3183492 bytes, with the version-minimum rule, lobby.started on resume (D-206) and room.status stopped on greet (D-207)), run headless with a local engine without the auto-install (I-180)
- [ ] The host's UI for an unlisted world: allow unlisted, approve the member, consent to the world (asked 2026-12-02,
      D-203 / I-183)
- [ ] An Archipelia app release with the Triforce work: host-side OOTRR (a18596cc) and the offline switch (18b4539e)
      are on `main` but in no release; the last is v0.3.0 (2026-11-04). Asked 2026-12-02, D-203 / I-183
- [x] An offline switch for the headless server: with `ARCHIPELIA_NETWORK=off` and `ARCHIPELIA_ENGINE_AUTO=0` it still
      fetched `engine-feed.json` (at start) and `registry.json` (at the first hello) in the 2026-12-01 run (D-202, I-181).
      Landed in Archipelia 18b4539e: `ARCHIPELIA_OFFLINE=1` gates feeds, registry, TUF, IP lookup and host tools;
      `ARCHIPELIA_HOST_TOOLS_DIR=<folder of the OOTRR archives>` seeds them (same size and SHA-256 check). Our offline run e2e11 (2026-12-02) passed: no outbound connection, seeded host tool, generation, title build, rejoin, spoiler match

## For a signed multiworld on the released app (asked by the Archipelia lead 2026-12-02, P-29)

Goal: two or more Triforce clients, signed, in one lobby on a released Archipelia app, playing to the end. Every run so
far (e2e8 to e2e12) had **one** client (slot `Link`), a server built from the Archipelia checkout, and plain ws.

Archipelia's side:

1. [ ] Release the app with the Triforce work (D-203 / I-183). Archipelia's local mode deferred 0.4.0; it waits on the
   Overlord's pass.
2. [x] The host's UI for an unlisted world exists: SessionBuilder "Joining" has the allow-unlisted toggle, seat cards have
   Approve and Refuse, and Review opens "Allow this world?" (P-32).
3. [x] Host-tool log lines landed in 185bc7a9 (our e2e12 ran on an earlier build).
4. [x] Host-tool download from our mirror passed on Archipelia main 914d4bdb: 6153075 bytes, SHA-256 checked, unpacked,
   `ootrr.exe` 14511104 bytes (P-34).
5. [x] One Archipelago generation per lobby, in `<session id>/` (`players/P00.yaml`..., `output/`; `host.yaml` deleted
   after); the tool folder `host-tools/ootrr/<ver>` is shared (P-31). Our apworld runs `ootrr.exe ap-export` once per
   OOTRR slot, one after another inside that generation; it writes only `--out`, a file in Archipelago's cache named by the
   SHA-256 of settings, seed and exe build, so two slots never share a file.
6. [x] TLS: by default port 38290 serves both wss (self-signed P-256 certificate) and ws on `/archipelia/lobby`; the
   fingerprint is only in the server log (P-33). The game trusts the certificate on first use and pins its fingerprint
   for the process (`gpu/vk/archipelia/lobby/lobby_transport.cpp:67`); it falls back to ws only when the handshake fails.
7. [x] A stopped room's resume sends `lobby.started` to its approved members (D-205 / I-195, asked 2026-12-03). Today a
   seat greeted while the room is stopped gets no `lobby.started`, and resume sends only `room.status`, so the game has no
   password or patch to join with. Our side (I-73) shows the stopped room and joins on that `lobby.started`. Archipelia landed it on main at 5be28469.
8. [x] A member greeted while its room is stopped gets `room.status` "stopped" after the welcome (D-207 / I-197, asked
   2026-12-03 after e2e17; on Archipelia main at 0476b74e). Before, only the members connected at the stop heard it, so a
   saved-seat rejoin sat silent. Our side (I-73, 804ad43) keeps reading the lobby in the room and shows the stop.

Our side:

- A hidden two-client run: two test folders, signed v0.1.4 apworld, one lobby, an item sent from one game to the other
  and a check sent back (e2e13; then again on Archipelia's release build).
- B3: the spoiler header says "Preset: Default" when the settings are custom (cosmetic, the apworld's).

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
