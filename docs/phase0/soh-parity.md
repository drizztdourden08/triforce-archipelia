# SoH parity checklist (phase 0)

Source: `X:/archipelia-soh` (read only, branch `main` = SoH 9.3.1 + our commits, GitHub `drizztdourden08/Shipwright`) and
`X:/archipelia` (`packages/lobby-protocol` 1.5.0, `packages/client-kit` 0.5.0, `registry/registry.json`). Docs read:
`docs/archipelia/{REBASE,PORT-PLAN,PORT-FOOTPRINT,TRANSPORT,OPTIONS,AUTOTEST,BUILD,LICENSING}.md`, `tools/apworld/README.md`,
`.github/workflows/release.yml`. Paths below are relative to `soh/soh/Network/Archipelia/` ("NA/") unless stated.
Nothing was built or run. "AP" = Archipelago.

Shape of the SoH integration: everything lives in `NA/` (about 20k lines, 120 files); the rest of the tree has only 19 touched
files and 3 tiny game patches, each marked `// Archipelia`. A prepared AP seed rides on the normal Randomizer quest (no 4th
quest, no new save type).

## 1. Archipelia tab (in-game UI)

- [ ] Menu section "Archipelia" registered right after Network, one page full width (no sidebar): `Gui/ArchipeliaMenu.{h,cpp}`; hooks in `SohGui/SohMenu.cpp` (2 lines), `Menu.cpp/.h`, `MenuTypes.h` (`hideSidebar` flag).
- [ ] Wizard with a stepper: Lobby mode steps 1 Options, 2 Join lobby, 3 Host approval, 4 Ready, 5 Playing; Server mode steps 1 Options, 2 Connect, 3 Playing: `Gui/PageSteps.{h,cpp}`, `Stepper.*`, `PageLayout.h`.
- [ ] Mode switch Lobby / Server (Archipelago) on the page, session follows the client state once joined (earlier steps not clickable): `ArchipeliaMenu.cpp`, `PageSteps.cpp`.
- [ ] Back button beside Join lobby / Connect returns to Options (commit 104ec83).
- [ ] Options step: Randomizer-tab note, Open Randomizer tab button, ignored-settings count with tooltip, YAML path, Import / Export / Copy / Paste / Reset, collapsed YAML preview, Archipelago-only rows by group; locked while connected: `Gui/OptionsPanel.cpp`, `OptionsState.*`, `OptionsWidgets.*`, `OptionsCompoundWidgets.cpp`, `OptionsRow.h`.
- [ ] Join lobby step: Local / LAN / Remote segmented control, Auto / Manual detection, host, port, lobby code, display name, picked-lobby summary, saved-seat "forget": `Gui/LobbyConnectPanel.*`, `LobbyPanel.*`, `SegmentedControl.*`.
- [ ] Host approval / Ready / Playing panels: server info, players with game, own-slot approval state, progress log, read-only options on Playing: `Gui/LobbyPanel.cpp`, `LobbySummary.*`, `LobbyProgressLog.h`.
- [ ] Server (plain Archipelago) panel: address, password, slot name, DeathLink, Instant receive, Limit console to player, Auto connect toggles; Connect / Disconnect: `Gui/ApServerPanel.*`.
- [ ] "Seed ready: create a Randomizer file on File Select" banner and Try again / Use the room's seed again buttons: `ApServerPanel.cpp` (shared seed step), `Archipelago/ApAutoSeed.*`, `ApFileSelect.*`.
- [ ] Three ImGui overlay windows (Console, Hints, Status) toggled from the tab, registered with `AddGuiWindow` from a ShipInit function: `Gui/ApConsoleWindow.*`, `ApHintWindow.*`, `ApStatusOverlay.*`.
- [ ] Console: print-json lines in their colours, word wrap, chat and `!command` input: `ApConsoleWindow.cpp`, ring buffer in `Archipelago/ApClient.cpp`.
- [ ] Hint window: server hint list of our slot, change hint status (priority, avoid, ...) via `UpdateHint`: `ApHintWindow.cpp`.
- [ ] Status overlay: coloured dot plus one line, status kept in memory not in CVars: `ApStatusOverlay.cpp`.
- [ ] Player-facing error texts for every lobby-protocol code and every AP ConnectionRefused reason, one sentence plus what to do: `Gui/ErrorTexts.{h,cpp}`, `GuiText.h`.
- [ ] Persisted UI state in CVars (`gRemote.Archipelia.*`, `gSettings.Archipelia.Lobby.*`, window CVars): `Options/ApCVars.h`, `Lobby/LobbyCVars.h`, `Options/OptionsCVars.h`.
- [ ] No in-game file-select AP menu (4th quest) in SoH: deliberately deferred; the tab plus the normal Randomizer quest replace it.

## 2. Lobby client (Archipelia lobby protocol v1)

- [ ] Pure state machine, no sockets/files/clock/threads: phases Idle, Info, Hello, Uploading, Pending, Ready, Started, Failed; message in, new state plus effects out: `Lobby/LobbySession.{h,cpp}`, `LobbySessionInternal.h`, `LobbySessionMessages.cpp`, `LobbySessionUploads.cpp`.
- [ ] Message types and JSON parse/encode of the protocol (hello, welcome, need, upload.begin/chunk, ready, lobby.started, room.status, error, ...): `Lobby/LobbyMessages.{h,cpp}`, `LobbyParse.cpp`.
- [ ] Effect runner on the game thread, io-thread queue, pump from a frame hook; token and code never logged, frames not logged: `Lobby/LobbyClient.{h,cpp}`, `LobbyMode.{h,cpp}`.
- [ ] WebSocket transport: websocketpp + standalone asio + OpenSSL on its own io thread, port 38290, path `/archipelia/lobby`, wss first then ws only when TLS could not be made: `Lobby/LobbyTransport.{h,cpp}` (not wswrap: see TRANSPORT.md).
- [ ] TLS trust: CA bundle plus hostname check, or pinned SHA-256 fingerprint, or trust on first use; a changed or rejected certificate ends the attempt with no fallback (`tls-certificate-rejected`): `LobbyTransport.cpp`, bundled `networking/cacert.pem`.
- [ ] Handshake `hello`: mandatory metadata (client id/name/version/build/platform/homepage/sdk), player displayName, AP version, capabilities `slots.yaml` + `worlds.upload`, worlds[] and slots[] with sha256/size: `LobbySession.cpp`, `LobbyMessages.cpp`.
- [ ] Preflight `lobby.info` (name, AP version, open seats, host approval, held seats) before a fresh join: `Lobby/LobbyProbe.*`, `LobbyBrowser.*`.
- [ ] Join by lobby code (normalized) or by join token from `lobby.browse` (Auto mode joins first joinable lobby): `LobbyMode.cpp`, `LobbyBrowser.cpp`.
- [ ] Browse a server's lobbies (`lobby.browse`, refresh while panel drawn, own short connection, probe timeout, `browse-unsupported` for servers older than 1.5.0): `LobbyBrowser.cpp`, `LobbyProbe.cpp`.
- [ ] LAN discovery: UDP broadcast beacon on port 38291 (mDNS not implemented), one entry per server id: `LobbyBeacon.*`, `LobbyDiscovery.*`.
- [ ] Local list browses `localhost:<LocalPort>`: `LobbyCVars.h` (`LocalPort`).
- [ ] World proof: read `archipelia/oot_soh.apworld.json` builds manifest, pick the build for the client's AP version, sha256 of the apworld, attach the Sigstore bundle as `proof {method: github-attestation}`; no bundle means unlisted: `Lobby/WorldProof.{h,cpp}`.
- [ ] Uploads: answer `need` with chunked `upload.begin/chunk` (262144-byte chunks, base64, sha256 via OpenSSL libcrypto, never whole-file base64), retries, slot changes: `Lobby/LobbyUploads.*`, `LobbySessionUploads.cpp`.
- [ ] Player YAML upload built from the Options state (client needs no YAML parser for the lobby, only to hash bytes): `Options/PlayerYaml.*`.
- [ ] Consent flow for unlisted worlds: show "waiting for the host to allow this world" (`SlotWaitNote`), slot ready only when every own slot is `ok`: `LobbySession.h`.
- [ ] Admission states pending/approved/refused, `ready` sent when open, wait for host start: `LobbySession.cpp`.
- [ ] `lobby.started` hands room address, localAddress (loopback), tls yes/no/auto, password, slot, seed to the AP client exactly like Server mode (`yes`=wss, `no`=ws, `auto`=bare host:port): `LobbyMode.cpp`.
- [ ] Seat persistence and resume: member token saved with address and code, `hello.resume` on next start, delete on `resume-invalid` / `refused`, `resume-replaced` handled, never sent to another address: `Lobby/LobbySeat.*`, `LobbyCVars.h`.
- [ ] Rate limit handling: `rate-limited` with `retryAfter`, close 4429 wait rules: `LobbySession.cpp`, `ErrorTexts.cpp`.
- [ ] Failure mapping (connection-failed, closed-early, connection-lost, bad-frame, upload-failed, forbidden) into `Problem`: `LobbySession.h`.
- [ ] Leave: `leave` deletes the seat and files, closes the AP connection to the room: `LobbyMode.cpp`, `LobbyPanel.cpp`.
- [ ] Protocol conformance test: lobby-protocol fixtures replayed through the same pure functions, with the fake server (`createFakeServer`): `tests/lobby` (standalone CMake, `docs/archipelia/BUILD.md`).

## 3. Archipelago client (room connection and game bridge)

- [ ] apclientpp wrapper (header-only, `AP_NO_SCHEMA`), pumped by `COND_HOOK(OnGameFrameUpdate)` so it runs on title and file select too: `Archipelago/ApClient.{h,cpp}`, `ApClientHandlers.cpp`, `ApClientInitData.cpp`.
- [ ] Connect string forms `host:port`, `ws://`, `wss://`, bare host (tries wss then ws); CA store from `networking/cacert.pem` located across app dirs: `ApClient.cpp`.
- [ ] Slot login `ConnectSlot` with items_handling `0b101`, tags (`DeathLink` when on), game "Ship of Harkinian", version check of `slot_data["apworld_version"]` major.minor = 1.4: `ApClient.cpp`, `ApClientHandlers.cpp`.
- [ ] Connection errors from ConnectionRefused (InvalidSlot, InvalidGame, SlotAlreadyTaken, IncompatibleVersion, InvalidPassword, InvalidItemsHandling) mapped to texts: `ErrorTexts.cpp`.
- [ ] Reconnect: apclientpp reconnects itself, state goes back to Connecting, console says so; resend all collected locations on (re)connect: `ApClientHandlers.cpp`, `ApGameBridgeChecks.cpp`.
- [ ] Snapshot gathering before a seed can be built: slot_data, scouted locations (all missing and checked), item/location name groups of every game, static hints: `ApClientInitData.cpp`, `ApInterfaces.h` (`ApSnapshot`).
- [ ] Data package cache per game under the app data folder (`<game>/<checksum>.json`): `ApDataPackageStore.*`.
- [ ] Item and location id mapping: AP names = SoH names (`Rando::StaticData` item/location tables), compat tables for renamed names, unknown names logged and never indexed, foreign names from the owning game's data package: `Archipelago/ApNames.{h,cpp}`.
- [ ] Receive items: own queue, give when the player is free and `getItemId == GI_NONE`, confirm through `OnItemReceive`, then advance `lastReceivedIndex`; ice traps via pending trap count; unobtainable name falls back to blue rupee: `Archipelago/ApGameBridgeItems.cpp`.
- [ ] Instant-receive mode (no get-item animation, up to 8 items per frame for big start inventories) and animation mode; server (player 0) items always instant: `ApGameBridgeItems.cpp`, `CVAR_AP_INSTANT_RECEIVE`.
- [ ] Item resync: on load and on (re)connect forget the queue and `Sync()` for the full list; index kept in the save so nothing is duplicated or lost across reload/disconnect: `ApGameBridgeItems.cpp`, `ApSave.cpp`.
- [ ] Send location checks on collection (`OnRandoSetCheckStatus` collected/saved), filter on missing locations, remembered by apclientpp when offline, resend all `HasObtained()` on connect: `ApGameBridgeChecks.cpp`.
- [ ] External checks (location collected by another player / `!collect`): set the vanilla flag with the public flag API, fire scene-flag hooks for other scenes, special cases (Ocarina, Iron Boots chest, Forest bow chest, Master Sword, 10 Big Poes): `ApGameBridgeChecks.cpp`.
- [ ] Goal: credits-scene test, `RC_WINCON` check, Ganon boss defeat; idempotent, once per connect (`StatusUpdate GOAL`): `ApGameBridge.cpp`.
- [ ] DeathLink out: edge of `gameOverCtx.state` into death, `Bounce` tag `DeathLink`, 10 s echo window: `ApGameBridge.cpp`, `ApClient.cpp`.
- [ ] DeathLink in: set health to 0 when the player is free, dropped after a while, no echo loop; tag switched live via `ConnectUpdate`: `ApGameBridge.cpp`, `ApClientHandlers.cpp`.
- [ ] Hints out: reading a hint stone/altar/shop slot creates the server hint (`OnRandoHintRevealed`, `OnShopSlotChange` + `IdentifyShopItem`, close-of-message polling for Anju, scrubs, merchants, fishing, HBA): `ApGameBridgeHints.cpp`.
- [ ] Hints in: `_read_hints_<team>_<slot>` notify, hint list for the Hints window, hint points and cost: `ApClient.cpp`, `ApClientHandlers.cpp`.
- [ ] Foreign-location hints (static + gossip) built as `HINT_TYPE_MESSAGE` with the clarity rules, then `CreateStaticHints()`: `Archipelago/ApHints.{h,cpp}`.
- [ ] Foreign-item text ("You found X for Player"), merchant and skulltula texts, shop names, via `OnOpenText` filter hooks; AP names sanitized to glyphs the text box draws: `ApGameBridgeTexts.cpp`, `ApNames.cpp` (`SanitizeName`).
- [ ] Three foreign-item RandomizerGets (progression/useful/junk by AP flags) with item-table entries registered at ShipInit and a self-check at file load; mystery-item model: `Archipelago/ApItems.{h,cpp}`.
- [ ] Seed builder: `slot_data` + scouts into `Rando::Context` (options, dungeons, trials, tricks, excluded locations, placed items, prices, vanilla shop items, ice-trap disguises, deterministic hash icons from room seed), then `SetSpoilerLoaded(true)`: `Archipelago/ApSeedBuilder.{h,cpp}`, `ApSeedBuilderOptions.cpp`, `ApSeedBuilderItems.cpp`.
- [ ] Settings drift guard: reset every option to menu default, force off every `RSK_SHUFFLE_*` the apworld does not know, fail loudly on a new unmapped shuffle: `ApNames.cpp` (`NotRepresentableOptions`, forced-off list).
- [ ] Fixture command `ap_build_fixture <file>` builds a seed without a server; JSON snapshot fixtures: `ApSeedBuilderFixture.cpp`, `tests/archipelia/fixtures/`.
- [ ] Save binding: "archipelia" save section (bound flag, uri, slot, room seed, optional password, lastReceivedIndex, foreign item info keyed by AP location name, foreign hint lists), written with `SaveManager::AddInit/Save/LoadFunction`: `Archipelago/ApSave.{h,cpp}`, `ApSaveFile.cpp`, `ApSaveState.h`.
- [ ] Bind on load when a pending seed hash equals the loaded Randomizer hash; refuse a wrong room or slot on connect ("wrong room", "wrong slot"); non-AP saves load unchanged: `ApSave.cpp`.
- [ ] Auto connect after a bound save loads (CVar `AutoConnect`), post-load work deferred to the first player update: `ApSave.cpp`, `ApGameBridge.cpp`.
- [ ] Data storage key `oot_soh_<key>_<team>_<slot>` (current scene) for trackers: `ApGameBridge.cpp`.
- [ ] Turn off Anchor item sync while connected: `ApGameBridge.cpp` (CVar forced each frame).
- [ ] Notifications for items given/received, with item-class colour codes: `ApGameBridge.cpp` (`Impl::Notify`).

## 4. Options (how randomizer options are exposed and sent)

- [ ] Rule: game options are not drawn twice; the player YAML takes them from the Randomizer tab, the Archipelia Options page keeps only 15 Archipelago-only rows (`kakariko_gate`, `enable_all_tricks`, price min/max/affordable x3, `complete_mask_quest`, `item_pool`, `ice_trap_count`, `ice_trap_filler_replacement`): `docs/archipelia/OPTIONS.md`, `Options/RandoSettingsMap.*`.
- [ ] Option schema loaded from shipped `data/options.json` (client-kit row format) and `data/options.meta.json` (groups, presets, game, versions), produced by `tools/apworld/export-schema.py` from the pinned apworld: `Options/OptionSchema*.cpp`.
- [ ] Per-row value check ported from the client-kit (`validateOptions`): `Options/OptionCheck.*`, `OptionValues.*`.
- [ ] Player YAML writer byte-identical to client-kit `buildPlayerYaml` (incl. JS number/whitespace/UTF-8 behaviour): `Options/PlayerYaml.*`, `YamlEmit.*`, `JsCompat.*`.
- [ ] Player YAML import (block/flow/quoted scalars, weighted options reduced to top weight, set/list options, YAML 1.1 booleans) writing into the Randomizer tab: `Options/PlayerYamlImport.cpp`, `YamlParse.*`, `YamlFlow.*`, `YamlScalar.*`.
- [ ] Two-way map Randomizer tab <-> apworld values (`ReadFromRandomizer` every frame, `WriteToRandomizer` sets CVars, tricks, refreshes menus, saves); one rule table with both directions so they cannot drift: `Options/RandoSettingsBridge.*`, `Archipelago/ApNames.*`.
- [ ] Coverage report: "N settings left out of the YAML" with the list (ignored, forced off, not representable, lossy mappings documented): `OPTIONS.md`, `OptionsPanel.cpp`.
- [ ] Presets: SoH's own Presets menu applies Randomizer presets; no Archipelia presets on the page: `OPTIONS.md`.
- [ ] Archipelago-only values persisted as JSON in a CVar (`OptionValues`), saved shortly after the last change: `Gui/OptionsState.cpp`.
- [ ] YAML golden tests: `tests/yaml-golden/rando_check.cpp`, scenarios in `tests/yaml-golden/rando/` with `.expected.txt`, ctest `rando-bridge`.
- [ ] Pinned apworld: `tools/apworld/apworld.lock.json` (repo, branch, path, commit, game, worldVersion, minimumApVersion, archipelagoVersions); schema regenerated on a rebase.

## 5. Release entry (what the Archipelia app reads)

- [ ] `archipelia.json` release manifest (format 1, game, module, worldVersion, minimumAp, `direct: true`, kit version, builds[] with file/sha256/size/bundle; `playerFile` omitted = Archipelia builds the YAML from options): written by `tools/apworld/build-apworld.mjs`.
- [ ] Builds manifest `oot_soh.apworld.json` plus one `oot_soh-ap<version>.apworld` per Archipelago version and its `.sigstore.json` bundle (same bytes, one attestation covers all): `tools/apworld/build-apworld.mjs`.
- [ ] Reproducible apworld: pinned commit, sparse shallow fetch, `.apignore` matcher port, stored (not deflated) zip, fixed timestamps/modes/line endings; `archipelago.json` written (version 7, compatible_version 7, no maximum_ap_version): `build-apworld.mjs`, `build-apworld.test.mjs`.
- [ ] `archipelia-thumbnail.png` (512x512 from SVG via `tools/apworld/make-thumbnail.mjs`, square, <=1024 px, <=1 MB) and `archipelia-description.md` (UTF-8 <=64 KB, Markdown): `release-assets/`.
- [ ] Attestation of the apworld and of `archipelia.json` with `actions/attest-build-provenance@v3`; bundles copied to the manifest's bundle names: `.github/workflows/release.yml` job `build-apworld`.
- [ ] Registry entry in Archipelia: client `soh-archipelia` (trust method github-attestation, repo, workflow `.github/workflows/release.yml`, refs `refs/tags/v*`, issuer GitHub Actions) and game "Ship of Harkinian" (`module oot_soh`, `release.kind: builds`, manifest and bundle names): `X:/archipelia/registry/registry.json` (change goes through the Archipelia lead).
- [ ] GitHub repo topics `archipelia-world` and `archipelia-direct` (set at the daily sync, not by the build).
- [ ] Release is stable unless the tag contains `-` (then prerelease); Archipelia reads only the newest stable release; release assets = game packages + apworld/* files: `release.yml` job `release`.
- [ ] Game package ships `archipelia/oot_soh.apworld`, `oot_soh.apworld.sigstore.json`, `oot_soh.apworld.json` next to the game and `networking/cacert.pem`; installed by CMake from `build/archipelia-apworld` (missing file only a status line): `NA/Archipelia.cmake`.
- [ ] Local build without a bundle joins as unlisted (works, host must consent): `WorldProof.cpp`.

## 6. CI (GitHub Actions)

- [ ] `release.yml` on tags `v*` and manual dispatch, guarded by `github.repository == 'drizztdourden08/Shipwright'`, never on PRs; build steps copied from upstream `generate-builds.yml`.
- [ ] Jobs: `generate-soh-otr` (asset archive on Linux) -> `build-apworld` (Node 24, attest) -> `build-linux` (AppImage) and `build-windows` (zip, Ninja, vcpkg cache) -> `release` (attest all files, `gh release create --generate-notes --verify-tag`).
- [ ] Build caches (ccache, deps folder, vcpkg) saved only on the default branch.
- [ ] Upstream workflows kept untouched (clang-format, lint-json, whitespace, generate-builds, pr-artifacts, test-builds-on-distros).
- [ ] Dependency lists extended (outside our folder): `CMakeLists.txt` vcpkg list (+`openssl`), `linux-build-deps/{apt,dnf,pacman,zypper}.txt` and `flake.nix`, `.github/macports.yml`, `soh/CMakeLists.txt` (+1 include line), `.gitignore`.
- [ ] Unit test jobs: `node --test tools/apworld/build-apworld.test.mjs`, lobby conformance driver `tests/lobby`, `tests/yaml-golden` (local ctest; not wired into GitHub CI in SoH).
- [ ] Hidden end-to-end harness (not CI): `tools/archipelia-test/e2e.mjs` modes `lobby` (`--lobby-auto`) and `server`, hidden Windows desktop, second game (ChecksFinder), extras check/DeathLink/goal; details in `docs/archipelia/AUTOTEST.md`.

## 7. Rebase routine

- [ ] `docs/archipelia/REBASE.md` equivalent: remotes `origin` (fork), `upstream` (fetch only, push `DISABLED`), `community` (fetch only); branch `main` = latest upstream release tag + our commits; run monthly or on release.
- [ ] Steps: fetch upstream tags; check merge-base equals old tag; `git switch -c rebase-<tag> main`; `git rebase --onto <new> <old>`; update submodules; configure from scratch and build; run lobby client tests then e2e in `--mode lobby --lobby-auto` and `--mode server` (an item must arrive); regenerate options schema and rerun YAML golden test; reset `main` to the result; log row in the REBASE table.
- [ ] Conflicts expected only in files carrying our hooks, listed in a footprint doc (`PORT-FOOTPRINT.md`); keep upstream's change and put the hook back.
- [ ] Our additions in their own folders: `soh/soh/Network/Archipelia`, `tools/archipelia-test`, `tools/apworld`, `tests/archipelia`, `tests/lobby`, `tests/yaml-golden`, `docs/archipelia`, `release-assets`; everything else is a marked patch.
- [ ] Every patch outside our folders carries a `// Archipelia` marker comment so a rebase can find it; footprint check: `git diff --stat <upstream-tag> -- . ':!soh/soh/Network/Archipelia' ':!docs'` shows only owned files.
- [ ] Fork `develop` mirrors upstream; our work only on `main`; daily sync force-pushes with `--force-with-lease`.
- [ ] Prefer hooks and public APIs over patches (SoH ended with 3 small game patches: 3 enum values, a 4-line early return in `Randomizer_Item_Give`, a 4-line accessor `Randomizer_GetQueuedCheck`).

## 8. Other

- [ ] Autotest mode: env var `ARCHIPELIA_AUTOTEST=<config.json>`; no env var means no effect; config/result/command JSON protocol, atomic result writes; stages booting..in-game; direct and human (controller-injected) file-select paths; screenshots/captures; commands check/die/goal/capture/join/quit: `NA/Autotest/*`, `docs/archipelia/AUTOTEST.md`.
- [ ] Third-party notices and licence review (apclientpp, wswrap, websocketpp, asio, OpenSSL, nlohmann, cacert) and the rule that code from unlicensed sources is not copied: `docs/archipelia/LICENSING.md`, `networking/cacert.NOTICE.txt`.
- [ ] No game assets in the repo or releases; no ROM-derived data; custom AP models/textures deferred (mystery-item model reused): `LICENSING.md`, `PORT-PLAN.md` section 3.
- [ ] Build doc with exact commands and times: `docs/archipelia/BUILD.md`.
- [ ] Network decision record (why the lobby does not use wswrap; OpenSSL for sha256/base64; no YAML library): `docs/archipelia/TRANSPORT.md`.
- [ ] Release description written for players ("The Archipelago world is `oot_soh`..."): `release-assets/archipelia-description.md`.
- [ ] Archipelia-side packages the fork follows (they cannot be imported into C++, the C++ side mirrors them and is tested against them): `@drizztdourden08/archipelia-lobby-protocol` 1.5.0 (message types, JSON schemas, codec, version rules, fixtures, `createFakeServer`/`createFakeClient`, `./testing`, `./fixtures/*`), `@drizztdourden08/archipelia-client-kit` 0.5.0 (player YAML builder/emitter, option schema `parseOptionSchema`, `buildApworld`/`buildApworldSet`/index, release manifest, thumbnail/description checks, `archipelia-kit` CLI; GitHub Packages, needs a token).
- [ ] Out of SoH scope on purpose (decide for Kaeporalia): TrapLink/DamageLink, file-select AP menu, custom AP models, mDNS discovery.

## Portable code vs SoH-specific

Portable (engine independent, take as is or with small edits; mostly pure C++ with nlohmann json, OpenSSL, asio, websocketpp):
- Lobby client core: `Lobby/LobbySession*`, `LobbyMessages*`, `LobbyParse`, `LobbyTransport`, `LobbyUploads`, `LobbySeat`, `WorldProof`, `LobbyProbe`, `LobbyBrowser`, `LobbyBeacon`, `LobbyDiscovery`, `LobbyClient`. Only `LobbySeat`/`LobbyCVars` need the settings store swapped.
- Archipelago client core: `ApClient*`, `ApDataPackageStore`, the console ring buffer, hint list, DeathLink bounce logic (not the game-over detection).
- Options stack: `OptionSchema`, `OptionCheck`, `OptionValues`, `PlayerYaml*`, `Yaml*`, `JsCompat`, `data/options*.json`; `RandoSettingsMap` is pure but its rule table is keyed on SoH settings.
- Error texts, `Gui/` widget helpers (ImGui) if the port uses ImGui.
- `tools/apworld/*` (apworld build, release manifest, thumbnail, schema export), `release.yml` skeleton (attestation, release job), `tests/lobby`, `tests/yaml-golden` harness, `tools/archipelia-test` (Node harness, with a new game driver), `docs/archipelia` structure and REBASE routine.
- `Archipelia.cmake` dependency block (pinned asio/websocketpp/wswrap/apclientpp SHAs, OpenSSL, cacert).

SoH-specific (must be redone against the recompiled game):
- `ApSeedBuilder*`, `ApNames` rule tables, `ApItems`, `ApHints`: tied to `Rando::Context`, `RSK_*`, `RandomizerGet`, SoH item/location names and the `oot_soh` apworld 1.4.2.
- `ApGameBridge*`: uses `GameInteractor` hooks (`OnPlayerUpdate`, `OnItemReceive`, `OnRandoSetCheckStatus`, `OnRandoHintRevealed`, `OnOpenText`, `AfterSceneCommands`), `GiveItemEntryWithoutActor`, `Flags_*`, `gSaveContext`, `gPlayState`.
- `ApSave*`: `SaveManager` sections and the Randomizer file/hash binding. `ApFileSelect`, `ApAutoSeed`: File Select screen state.
- `Gui/ArchipeliaMenu` registration and `Menu.cpp` patch (SoH ImGui menu); overlay windows via LUS `AddGuiWindow`.
- `Autotest/*`: reads SoH state, injects controller presses, captures via SoH's renderer.
- The 3 game patches and the `ApItems` custom draw (`Randomizer_DrawMysteryItem`).
