# Mod or companion instead of a fork? (phase 0)

Question: can Archipelago and Archipelia multiworld for the Triforce port ship as a mod plus a companion program on an
**unmodified** Triforce, instead of a source fork? Read only: `X:/triforce-source` (v0.9.0, HEAD 822ee91) and
`X:/kaeporalia-refs/ootrando-ootrr` (OOTRR nightly HEAD 98eda77). Nothing built or run. Inputs: `triforce.md`,
`soh-parity.md`, `ootrando-ootrr.md` in this folder.

**Short answer: yes for the game side of multiworld, no for SoH-style in-game UI.** Checks, item delivery, foreign-item
text, goal, per-save state and resync all work today with no Triforce change: OOTRR's Archipelago mod (RomFS) plus a
companion that reads and writes game data over Triforce's control bridge. What does not work without a Triforce change is
anything drawn inside the game: the Archipelia tab, the console, hints and status overlays, and a server/slot/password
form.

**Owner decision (2026-11-30): Archipelia must be supported properly, so we keep the fork.** Section 5 is the
recommendation under that decision: the smallest set of Triforce source changes for SoH parity (in-game Archipelia tab,
lobby join, plain AP server connect, DeathLink; no TrapLink/DamageLink, no File Select menu), with the game-side work
taken from OOTRR's AP model so no lifted-code hook (and no re-lift) is needed.

## 1. Extension points on an unmodified Triforce

| Point | What it is | When it applies | Use for multiworld |
|---|---|---|---|
| **RomFS mods** `mods/<name>/romfs/` | Files that replace or add to the game's RomFS. Indexed once at start (`host/mods.c` `hos_mods_init`, `mods_scan`, `hos_mods_romfs`; `nn_fs.c` asks per open). Up to 4 levels deep, `-`/`_` prefix = off, `.` = skipped, the name that sorts last wins (`~Randomizer <seed>`, `launcher/Logic/Randomizer/Randomizer.cs` header) | **Runtime**, at next game start. No build | **Main channel.** OOTRR's whole randomizer, including its AP mailbox event flow and foreign-item texts, is RomFS data |
| **exefs patches** `mods/<name>/exefs/*.ips|*.pchtxt` | IPS/IPS32 and IPSwitch (`nx2/code_mods.py` `parse_ips`, `pchtxt_value`, `build_step`) | **Build time only**: applied to the lifter's copy of the code, changes the lift key, full re-translate (~40 min). The game only compares `triforce_code_mods.txt` with the folder at start (`host/mod_code.h` `mod_code_state`) | Weak. Writes only inside .text/.rodata/.data; **code caves refused**, so no new guest code, only rewriting existing instructions. No way to call host code: host calls (`host/hos_hostcall.c` `hos_hostcall`) are named slots handed out at run time, none for mods. Only out-channel would be an SVC such as `OutputDebugString` (`host/hos_svc.c` case 0x27 -> log -> bridge `subscribe log`): a hack, not proposed |
| **Cheats** `mods/<name>/cheats/<buildid>.txt` | Atmosphere-format interpreter, once a frame on the presenting thread (`host/mod_cheats.h`, `host/mod_cheats.c`) | Runtime, no build. Rows in Options > System > Mod cheats (first 96) | None. Heap/data writes only, no code, no IPC, no text. Cannot talk to a client |
| **Control bridge** `HOS_CONTROL` (+ `HOS_CONTROL_MEM`) | NDJSON over a named pipe `\\.\pipe\<name>` (current user, no remote, no TCP) or a Unix socket (`host/control.c`, `control.h`; client `scripts/triforce_ctl.py`) | Runtime. Compiled into **every** build (`hos_main.c` calls `hos_control_start` on every run); listens only when `HOS_CONTROL` is set | **Second channel.** Details below |
| **`triforce_env.txt`** beside the game | `NAME=VALUE` switches read at start (`hos_main.c` `load_hookshot_env`, filter `env_line_allowed`) | Every start | Can turn the bridge on with no launcher change: `HOS_CONTROL=kaeporalia` and `HOS_CONTROL_MEM=rw` pass the filter (HOS_ prefix, no path) on Windows. On Linux `HOS_CONTROL` must be a socket path, which the filter refuses: there the companion must start the game with the variable in its environment |
| Launcher (`launcher/`, `TriforceSetup.exe`) | .NET + WebView2. No plugin system. Mods page lists mods (`ModManager.ReadInfo` reads only name/author/page from `triforce_mod.json`) | n/a | Mods cannot add settings, pages or processes. One precedent: **Kits**, a hard-coded allow-list of GameBanana companion programs started from their own start file (`launcher/Logic/Mods/GameBananaInstaller.cs` `Kits.All`, and the same list in `gpu/vk/vk_mods.cpp` line 67): today only daurosk's Squadala! online co-op. Being listed = a one-line upstream change in two files |
| In-game menu (`gpu/vk/vk_menu.cpp`) | Static row table, `enum MenuTab` | Compiled in | **No extension point.** No external rows, no text input. Only external data it shows: cheat names, `achievements.txt` (fixed names and flag conditions, earned once per game folder: `host/achievements.h`). Neither can carry live AP text |
| `TRIFORCE_OOTRR_EXE` | Launcher swaps the OOTRR binary (`Ootrr.cs`, dev/test) | Launcher | Lets the launcher run a newer OOTRR, but its Randomizer page only calls `settings-dump`/`generate`/`build`; no AP |
| Discord RPC (`host/discord_rpc.c`, `discord_activity.c`) | Output only | | None |

### The control bridge in detail (`host/control.c`)

- Commands: `status, press, stick, sequence, release, shot, wait, option_get, option_set, saves, teleport, age, subscribe
  (present, state, log, map, oot), unsubscribe, quit, relaunch, record, play, mem_read, mem_read_many, mem_write`.
  `symbols` answers an error (`cmd_mem`). `status` carries `"protocol":1`.
- **Memory**: `HOS_CONTROL_MEM=ro|rw` (`hos_control_mem_level`). Addresses are **guest addresses** (the 512 GB guest
  window, image at 0x80000000 in Eden's layout, `host/hos.h`). Range-checked against mapped guest memory
  (`mem_region`), never faults. 8 requests in flight (`CTL_MEM`), 1 MB each (`CTL_MEM_CAP`), `mem_read_many` up to 64
  ranges (`CTL_MEM_RANGES`). Served on the **game thread at the controller read** (`mem_service` from
  `hos_control_input`, `nn_hid.c` ~l.1545), so a read is one frame's memory and a write lands between frames.
  Latency: socket tick 4 ms (`CTL_TICK_MS`) + up to one game frame. Every write is logged.
- **OoT samples** (`host/oot_state_tap.c`): `subscribe events:["oot"]` with up to 64 watched flags by name or hash and
  `changes` (a full GameData scan, up to 32 changed Bool/Int/Enum/UInt flags a sample, `more` counts the rest). Taken in
  `hos_oot_lift_player` (Link's update) under `cheats_lock`. **Samples stop when Link is not updated** (title, pause, load).
  Status also gives map, loading, child, life, max life, rupees.
- **Raw writes only.** The bridge cannot call game functions. Triforce's own comment (`hos_main.c` before
  `oot_first_night_fix`) notes that writing a GameData Bool's live byte alone did not reach the save copy ("came back as
  1 at the next load"); its own tools use the game's setter `oot_gd_set` (`f_806a2b20` / `f_80183b70`) and pouch calls
  (`oot_item_give`, `f_8112d570`). None of these is exposed on the bridge.
- **Status upstream**: described as a tool for "a test, a script, a coding agent"; the launcher never sets it
  (`launcher/Logic/Game.cs` `Play` sets only `HOOKSHOT_NO_UPDATE_CHECK`, `HOS_LOG_FILE`). With `rw` the game logs "writes
  can corrupt the game and the runtime (use a throwaway save)". It is in release builds, but as a test feature with no
  stability promise beyond `protocol: 1`.
- Other test hooks seen and rejected: `HOS_INPUT_LIVE` `!cheat <action>` reaches the Cheats page's silent inventory edits
  (`oot_inventory_edit`, `oot_edit_pouch`), but it is a polled file, needs a path (refused in `triforce_env.txt`) and
  is a test switch. Not a design to build on.

## 2. OOTRR's own Archipelago support on Triforce: option (a2)

OOTRR 0.9.0 nightlies (not the 0.8.2 Triforce pins) have experimental AP (`ootrando-ootrr.md` section 5):

- **Items in**: RomFS mailbox. The client sets `OOTRR.AP.Pending` and `OOTRR.AP.Recv.<record>` Bools; the
  `OOTRR_AP_Dispatch` event flow (driven from the main-update AINB) plays the real item get and sets the saved
  `OOTRR.AP.Got.<record>` (`archipelago/ootrr/client.py` `recv`, `got`, `in_give`). Spare records cover server-sent items.
- **Checks out**: `randomizer/mem` (`game.rs`, `gdm.rs`) reads the five GameData tables and the collected-object table
  ("master") and diffs them; a check must show in two reads in a row. `ootrr ap-bridge` (`randomizer/cli/src/ap_bridge.rs`,
  stdio NDJSON, ops `hello`, `read{bools,keys}`, `write{name,value}`, writes allowed only under `OOTRR.AP.` and
  `OOTRR.Seed.`) is what the Python client drives.
- **Seed**: the apworld (Python, game name `OOTRR`) writes an `.apootrr` patch; `ootrr ap-build <x.apootrr> <romfs>
  <load_dir> [--host nx2navi]` writes the RomFS mod from the player's own `<game>/romfs`. Foreign-item get texts are baked
  per location (`randomizer/core/src/ap/item.rs` `texts`, `add_texts`). `slot_data` holds the detection map and spares but
  not the patch, so the client needs the room's `.apootrr` download.
- **Not there**: DeathLink, in-game UI. Tested only on Longshot so far ("first test card passed in Longshot").

**Does the control bridge cover what `mem` needs?**

| `mem` needs | Bridge | Verdict |
|---|---|---|
| Find the process and the guest base (`Game::attach`: process `longshot.exe`, a >= 64 GB arena, main found by a MOD0 scan at 0x80000000) | Not needed: bridge addresses **are** guest addresses, the same `arena + at` scheme `Game::read/write` use. Main can be found with the same MOD0 scan through `mem_read`, or fixed | Covered |
| Read GameDataMgr pointer and vtable (`gdm()`), table headers, hash tables and entries (`table()`), master list (`master()`) | `mem_read_many`; a full snapshot is a few hundred KB to ~2 MB (counts capped at 65536), so 1 to 4 requests | Covered, 1 to 4 frames per poll |
| `set_bool`: one byte write of a Bool entry | `mem_write` (needs `rw`), lands between frames on the game thread: safer than OOTRR's cross-process `WriteProcessMemory`, which races the game | Covered, better |
| Poll rate (OOTRR confirms over two reads, about a second apart) | Served every frame at the controller read | Ample |
| Release-build availability | Compiled in; switched on by `triforce_env.txt` (Windows) or the companion starting the game | Yes, as a test-labelled feature |

So a Triforce backend for `ootrr_mem` is a small new file in OOTRR (a `Reader` whose `read/write` go to the pipe instead
of `ReadProcessMemory`); `gdm.rs` stays as is. No Triforce change. (OOTRR's attach would likely also work straight against
`Triforce.exe` with only the process name changed, but cross-process writes race the game thread; the bridge is the clean path.)

**Game version.** Triforce accepts program `0400486024DEC000`, update **v131072**, build id `e0f3ccfa` (`nx2/make_game.py`
`BUILD_ID`, `launcher/Logic/GameIntake.cs` `SupportedBuildId`, README). OOTRR says "1.1.1" and documents "NCM content
version 131072 for 1.1.1" (`randomizer/core/src/container/mod.rs` l.35). **Same update, so the same game version**; v131072
is 1.1.1 (the 2.0.0 in the Kaepora/Mozencaz notes is a different claim, to be settled separately). OOTRR never names a build
id. The layouts agree: OOTRR's table headers sit at GDM+0x170/0x230/0x2f0/0x3b0/0x8f0 and Triforce's
(`oot_state_tap.c` `state_kind`) at +0x008/0x0c8/0x188/0x248/0x788 (+0x608 for strings), a constant 0x168 apart with the
same strides (0x18/0x28/0x28/0x38/0x28) and value offsets (0x16/0x1c). That fits one object reached by two paths (OOTRR:
the pointer at main+0x04e90ce8 with a vtable check; Triforce: the holder at 0x84c9e180, double dereference), not two
builds. One `mem_read` of main+0x04c58270 against the GDM's vtable in a Triforce run confirms it.

## 3. Each multiworld need by option

(a) = pure companion over the bridge plus an OOTRR-built RomFS mod (a2 is (a) with OOTRR's own AP pieces).
(b) = (a) plus small hooks proposed upstream. (c) = full fork.

| Need | (a)/(a2) today | Small upstreamable change for (b) | (c) |
|---|---|---|---|
| Detect a location check | Yes: OOTRR's detection map (flags + collected keys) read by `mem_read_many`, or `subscribe oot` flag watch/changes (stops while Link is not updated) | Optional: a push `check` event from a flag-set hook | Yes |
| Give an item (own or server-sent) | Yes: OOTRR mailbox (`Recv` + `Pending` written with `mem_write`, RomFS flow plays the get, sets saved `Got`). Live-only byte write is fine because `Got` is set by the game | `gd_set` bridge command through the game's setter (`oot_gd_set`), and `give` through the pouch (`oot_item_give`) for a no-mod path or instant receive | Yes |
| Remote/foreign item and its text | Yes: placeholder item and per-location text baked by `ap-build` | none | Yes (dynamic text too) |
| Text for a received item (sender name), notices | No (only the stock get text) | `notify` bridge command showing a line in the renderer's notice (the achievements notice already exists) | Yes |
| DeathLink out | Yes: life (Int `0x31ab5580`) to 0 or game-over state, from `status`/samples or `mem_read` | none | Yes |
| DeathLink in | Unverified: a raw write of Life may not kill cleanly; a RomFS flow on a mailbox flag (like OOTRR's dispatch) is the in-mod route, unbuilt | `kill`/`damage` bridge command through the game's own damage path | Yes |
| Goal | Yes: OOTRR's `OOTRR.Goal.<seed>` flag | none | Yes |
| Per-save state | Yes: `OOTRR.Seed.<key>` and `Got` flags live in the save; client keeps unsent checks per room (`client.py` room file) | none | Yes (SoH-style save section) |
| Reconnect resync | Yes: client-side (resend all found checks, replay received list against `Got`) | none | Yes |
| In-game UI for server/slot/password | **No.** UI in the companion window or the Archipelia app | A generic "external page" in the Options menu fed by a bridge client (rows, buttons, a text-entry page): medium change in `vk_menu.cpp` (text-read tests), not small | Yes |
| Seed built from an AP slot through OOTRR | Yes: `.apootrr` from the room -> `ootrr ap-build ... --host nx2navi` -> `mods/~...` (needs `<game>/romfs`, game closed, restart) | Launcher Kit entry (or a generic companion hook) so players start it from Triforce | Yes (in-process rebuild still needs a restart: RomFS is read at start) |
| Turn the bridge on | `triforce_env.txt` on Windows; the companion starts the game on Linux | A documented player-facing switch, or the launcher starting the game with it | n/a |

## 4. What each option loses against SoH parity (`soh-parity.md`)

- **(a)/(a2)**: no in-game Archipelia tab (section 1 of the checklist: wizard, options page, lobby panels, server panel),
  no in-game console, hint or status windows, no in-game error texts; all move to the companion window (or the
  Archipelia app). No sender name on received items, no instant-receive mode (every item plays a get), DeathLink-in
  unproven. Options are OOTRR's settings, not SoH's Randomizer tab mapping. The AP game is OOTRR's (`OOTRR`, its id scheme)
  unless we publish our own apworld. Relies on a test-labelled bridge with `HOS_CONTROL_MEM=rw`, which upstream may change
  (pin per Triforce release, check `protocol`). No fork to rebase: only the companion and the OOTRR backend to maintain.
- **(b)**: as (a) until upstream takes hooks; with `gd_set`, `give`, `notify`, `kill` it gains instant receive, sender
  names, notices and clean DeathLink. The in-game tab still needs the bigger "external page" change; until then the UI
  stays outside. Every hook depends on upstream accepting it, which only the owner can ask.
- **(c)**: full SoH parity is reachable (tab, overlays, in-process client with apclientpp and OpenSSL, own save section).
  Costs: a fork of a fast, squashed-release codebase (`vk_menu.cpp` 11k lines with text-reading tests, `oot_patches.py`
  anchors re-lift on every hook change, `MKWVK_API_VERSION` bumps), a 40-minute, 60 GB build per player for every
  Kaeporalia release, and players must use our launcher instead of Triforce's.

## 5. Recommendation: the fork with the smallest Triforce diff

Decided by the owner: fork (c), built the (b) way. Rule for the design: **game-side behaviour comes from OOTRR's AP model
as RomFS data; Triforce gets one host tick, one menu page and a few option ids; everything else lives in our folders.**
No `nx2/oot_patches.py` change, so our work never changes the lift key: a Kaeporalia update recompiles the host and the
renderer, not the 40-minute translation.

**Our folders**: `host/archipelia/` (C: game I/O on the game thread), `gpu/vk/archipelia/` (C++: lobby client, AP client,
options, the page; ported from SoH's portable `NA/` code), `third_party/` additions (asio, websocketpp, apclientpp,
nlohmann json, OpenSSL or Schannel), `docs/archipelia/`, `tools/apworld/`, `tests/archipelia/`.

**Triforce files touched (the whole upstream diff)**, each marked `// Archipelia`:

| File | Change | Size |
|---|---|---|
| `host/hos_main.c` `hos_oot_lift_player` | one call `hos_archipelia_tick(c, actor, now)` beside `oot_achievements_tick` (Link's update, under `cheats_lock`) | 2 lines |
| `host/hos_main.c` | expose `oot_singleton`, `oot_gd_int`, `oot_gd_set`, `oot_gamedata_bool`, `oot_item_give` through a new `host/oot_gamedata.h` (drop `static` or thin wrappers) so our C reads and writes GameData with the game's own setters (saved copy, not the live byte) | ~10 lines |
| `gpu/vk/vk_api.h` | new `HOS_OPT_AP_*` ids: status, a byte stream of lines host->menu (as `HOS_OPT_DEBUG_TEXT`), requests menu->host. Option ids only, so `MKWVK_API_VERSION` stays (their own rule, vk_api.h l.138) | ~10 lines |
| `gpu/vk/vk_menu.cpp` | `TAB_ARCHIPELIA` before `TAB_COUNT` and hand its draw, hit-test and keys to `gpu/vk/archipelia/` the way the Mods screen is handed to `vk_mods.cpp`; reuse the existing on-screen keyboard and typed-text path (`mods_typed`, `HOS_OPT_TEXT_CHAR`, l.2711-2733, 6022) for host, port, slot, password, lobby code. Plus the text-reading tests in `tests/` that count tabs | ~30 lines + test updates |
| `gpu/vk/vk_menu_i18n.cpp`, `vk_menu_keys.h` | the tab's name | a few lines |
| `nx2/build.py` | our two folders and the third-party deps in the renderer and host builds | ~20 lines |
| `host/hos_update.c`, `launcher/Logic/Randomizer/Ootrr.cs` | point the update check at our releases; pin an AP-capable OOTRR (our fork) | small |

**Each SoH-parity need:**

| Need | Where | How |
|---|---|---|
| In-game Archipelia tab (wizard: Options, Join lobby / Connect, Host approval, Ready, Playing; console, hints, status) | Triforce change + ours | `TAB_ARCHIPELIA` hook in `vk_menu.cpp`; the page, panels, console, hint list and status line in `gpu/vk/archipelia/`; error texts ported from SoH `ErrorTexts` |
| Lobby join (Archipelia protocol v1, browse, LAN beacon, seat resume, uploads, world proof) | ours | SoH `Lobby/*` ported to `gpu/vk/archipelia/` (the renderer DLL already does network: WinHTTP in `vk_mods.cpp`); settings store swapped for `triforce_options.ini` keys or our own file |
| Plain AP server connect (address, password, slot, DeathLink toggle, auto connect) | ours | SoH `ApClient*` (apclientpp) on its own io thread |
| Options (player YAML, import/export, Archipelago-only rows) | OOTRR + ours | game options are OOTRR's settings (its `settings-dump` schema, as the launcher's Randomizer page uses); SoH's options stack (`PlayerYaml`, `OptionSchema`, `OptionCheck`) with a rule table keyed on OOTRR settings |
| Seed built from the AP slot | OOTRR | room's `.apootrr` -> `ootrr ap-build --host nx2navi` (subprocess, as `vk_mods.cpp` already runs tar.exe) -> `mods/~Archipelia <room>/romfs` -> restart with the existing Restart now (`host/hos_relaunch.c`). RomFS is indexed once at start (`hos_mods_init`), so a restart replaces SoH's in-process seed build |
| Location check detected | OOTRR data + Triforce change (tick) | `hos_archipelia_tick` reads the flags and collected keys of OOTRR's `slot_data.detect` map in-process (port of `ootrr_mem::gdm`, ~150 lines, or the game's getters); queued to the client |
| Item received (own, server-sent) | OOTRR mailbox + tick | tick sets `OOTRR.AP.Recv.<record>` and `OOTRR.AP.Pending` through `oot_gd_set`; the RomFS dispatch flow plays the get and sets saved `Got`; client advances only on `Got` (idempotent, like SoH's `lastReceivedIndex`). Optional instant mode: `oot_item_give` silently |
| Foreign item and its text | OOTRR | placeholder item and per-location "X for Player" texts baked by `ap-build` (`core/src/ap/item.rs`) |
| Received-from notice | ours | a line on the Archipelia status/notice (menu-side), from the client |
| DeathLink out | tick | edge of Life (Int `0x31ab5580`) to 0 / game-over state -> `Bounce` with 10 s echo window (SoH logic) |
| DeathLink in | tick, else OOTRR-fork flow | Life set to 0 through the game's Int setter when the player is free; if the game does not take it cleanly, a `Kaeporalia_DeathLink` event flow in our OOTRR fork triggered by a mailbox flag. To verify first |
| Goal | OOTRR | `OOTRR.Goal.<seed>` flag read by the tick -> `StatusUpdate GOAL` once per connect |
| Per-save state | OOTRR + ours | `OOTRR.Seed.<key>` and `Got` flags live in the save; room uri, slot, password, unsent checks in a small file beside the save played (`host/save_files.c` folder, as achievements' `earned_file` does); wrong room or slot refused on connect |
| Reconnect resync | ours | SoH logic: resend all checked locations, `Sync` the item list, deliver only records without `Got` |
| Release entry for Archipelia | ours | SoH's `tools/apworld` + `release.yml` skeleton; the apworld is OOTRR's (forked) unless we publish our own game name |

**Companion**: none needed. `ootrr.exe` runs as a subprocess for `ap-build` only. The control bridge stays a test tool.

**Not taken from SoH on purpose**: TrapLink, DamageLink, File Select menu (as the SoH lead scoped).

## 6. Needs the owner

1. **AP game identity**: join OOTRR's `OOTRR` game (its apworld, ids `sha256("OOTRR|kind|name")`) or publish our own
   game name from our OOTRR fork. Joining needs the OOTRR team's agreement; only the owner contacts them.
2. **Upstream proposal (optional)**: whether to offer the few hooks above to the Triforce Project to shrink our rebase.
   Only the owner does that.

## 7. Unverified (first hidden checks, no game window)

- One `mem_read` (or a host log line) in a Triforce run: OOTRR's GDM pointer/vtable (main+0x04e90ce8, main+0x04c58270).
- OOTRR's AP mod (`ap-build --host nx2navi`) loads and its dispatch flow runs on Triforce (tested only on Longshot), and
  Triforce's `oot_patches.py` hooks do not collide with its flows.
- DeathLink-in by the game's Int setter on Life, versus a mailbox flow.
- How the client gets the `.apootrr` in an Archipelia lobby (room download vs a `slot_data` extension in our apworld).
- Whether `vk_menu.cpp`'s text-reading tests accept a new tab without more than count updates.
