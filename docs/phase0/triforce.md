# Triforce source survey (phase 0)

Clone: `X:/triforce-source` (full history, `origin` = https://git.triforceproject.com/triforce/source, read-only use).
HEAD `822ee913bc736df842a6a4b1743a2015114e79a4`, "Triforce v0.9.0", 2026-11-30. Only 36 commits (releases are squashed), tags up to
`v0.9.0`. GPL-3.0 (`LICENSE`); no per-file SPDX headers, files carry `(Triforce)` comment attribution and provenance notes
(`host/PROVENANCE.md`, `gpu/PROVENANCE.md`). Internally the project is still called **Hookshot** (oot-recomp; from NotRexed's Hookshot,
itself from mkw-recomp / a64-kit / TOTKPort). Game builds as `Triforce.exe` + `triforce_vk.dll`.

## 1. Layout

| Folder | What | Language |
|---|---|---|
| `nx2/` | Build pipeline: `make_game.py` (driver), `nup.py` (.nup extract), `dump.py`, `lift.py` (AArch64 -> C), `oot_patches.py` (edits to lifted C), `code_mods.py` (.ips/.pchtxt), `build.py` (clang), `version.py`, many `test_*.py` | Python 3 |
| `host/` | The runtime: Horizon OS HLE (`hos_*.c`, `nn_*.c`, `nvdrv.c`, `nvn_native.c`), mods (`mods.c`, `mod_cheats.c/.h`, `mod_code.h`), control bridge (`control.c/.h`), `hos_update.c`, `discord_rpc.c`, OoT-specific hooks (`oot_*.c/.h`, state read in `hos_main.c`, `oot_state_tap.c`), `posix/` (Linux shims) | C |
| `gpu/vk/` | Vulkan 1.3 replay back end (`triforce_vk.dll`), the in-game Options/Insert menu (`vk_menu.cpp`, 11k lines), shaders, `eden/` (SM86 shader recompiler). `gpu/render` = fallback | C++ |
| `launcher/` | **Current** player app (`TriforceSetup.exe` per `launcher/build.ps1`): .NET 10, WebView2 on Windows (Photino on Linux), UI in `launcher/ui/*.html/js/css`, logic in `launcher/Logic`, `launcher/App` (Backend*.cs), tests `launcher/LogicTests` | C#, JS |
| `setup/` | Older Setup: .NET Framework 4.8 WPF (`Setup.cs`, `Shell*.cs`). README/CONTRIBUTING still describe it; launcher is newer | C# |
| `builder/` | Older Hookshot Builder (WPF, Python builder, MSI) | C#/Python |
| `third_party/` | a64-kit (lifter, NSO loader, `a64_rt.c`), imgui, SDL2, zstd, opus, FidelityFX, XeSS, reshade fx, etc. | mixed |
| `tests/` | ~1100 files; many cut functions out of source text and compile with stubs (`tests/run_all.py`). Tests read source: renaming breaks far-away checks | py/c/cpp |
| `scripts/` | `triforce_ctl.py` (control-bridge client), `run-vk.ps1` (muted test run), release/profiling | py/ps1 |
| `docs/` | `design.md`, `development.md` (hundreds of env switches), `workflow.md`, `worklist.md`, `saves.md` | md |
| `AGENTS.md`, `CONTRIBUTING.md` | Rules: no game files anywhere; open PR descriptions with "why"; bump `MKWVK_API_VERSION` when `gpu/vk/vk_api.h` host/renderer structs change; generated `*_spv.h` come from glslang | |

Toolchain: Python 3 (`lz4, numpy, capstone, unicorn 2.1, zstandard`, see `requirements.txt`), **llvm-mingw** on Windows (`HOOKSHOT_MINGW` or `llvm-mingw` folder
in the clone; else emsdk clang + VS C++ tools), clang/lld on Linux; Vulkan/SPIR-V/VMA headers via CPM cache or `HOOKSHOT_*_HEADERS`; FFmpeg libs.
Launcher: dotnet 10 SDK (`launcher/build.ps1` defaults to `D:\src\tools\dotnet\dotnet.exe`). The game is Windows-first, Linux supported.

## 2. Build end to end

- Accepted game: program `0400486024DEC000`, update v131072, build id `e0f3ccfa` (`BUILD_ID` in `nx2/make_game.py`; `E0F3CCFAF50065AE` for cheats). Other versions refused (`--check`).
- Input: `.nup` or `romfs` + `exefs` folders. `python -I nx2/make_game.py --nup X.nup --out <game folder> [--work <w>] [--jobs n] [--language en-US]`.
  `--romfs/--exefs` for unpacked; `--update <folder>` rebuilds from files the game folder keeps (`.triforce_exefs`); `--check` only verifies version.
  `--game <...> --prepare`: no-window mode, prints `progress <0..1> <text>`, `error`, exit 0 when built.
- Stage protocol on stdout (`@@stage`, `@@progress`, `@@plan`, `@@file`, `@@eta`, `@@times`, `@@done <folder>`, `@@error`). Pipeline: extract nup -> unpack NSOs -> image (Eden layout at 0x80000000) -> lift to ~1 GB of C in `<work>/sa/gen` -> clang -O1 (hot -O2, PGO profile) -> `Triforce.exe`
  -> shader preparation (last step; `triforce_prepared.bin`, `triforce_shaders.bin`). Work default `%LOCALAPPDATA%\Triforce\build`; ~60 GB free, ~40 min first build, incremental after (object store, `HOOKSHOT_LIFT_STORE`).
- Headless build: yes, `make_game.py` is a plain CLI (a lock `make_game.lock` stops two builds in a work folder). Hidden build needs no UI at all.
- Output folder: `Triforce.exe`, `triforce_vk.dll`, `image.bin`, `romfs/` (copy of game romfs, a derived artifact: never ship), `mods/`, `triforce_options.ini`, `triforce_log.txt`
  (+ `.1`-`.4` earlier runs), `triforce_cheats.txt`, `triforce_code_mods.txt`, `save-*`/user dir.
- **Headless run + "reached title" detection:** `HOS_HEADLESS=1` (no window, offscreen render), `HOS_AUDIO=0`, `HOS_WINDOW_NOACTIVATE=1`, `scripts/run-vk.ps1`. Best signal is the **control bridge**
  (below): `status.state` in {boot, intro, menu, loading, play, unknown} (guessed from draws per frame) and `wait in_play`; `triforce_ctl.py launch GAME_DIR --headless` then `status`/`wait`.
  Scripted input: `HOS_INPUT_SCRIPT`, `HOS_INPUT_LIVE`; `HOS_ENV_FILE`/`hookshot_env.txt` beside `image.bin` holds `NAME=VALUE` switches. `triforce_log.txt` line 1 is the version; log levels tagged `[error]/[warn]/[trace]`.

## 3. The existing randomizer (OOTRR) wiring

- It is **entirely launcher-side and external**: `launcher/Logic/Randomizer/{Ootrr.cs, Randomizer.cs, RandoSchema.cs}`, `launcher/App/Backend.Randomizer.cs`, `launcher/ui/rando.js`, tests `launcher/LogicTests/Tests.Randomizer.cs`.
- `Ootrr.cs` downloads a **pinned release of the `ootrando/ootrr` command-line program (v0.8.2, ~5 MB, SHA-256 pinned)** into `<launcher home>/randomizer/ootrr/0.8.2/ootrr.exe` and runs it as a subprocess (never through a shell).
  `TRIFORCE_OOTRR_EXE` swaps it (dev/test only). OOTRR is GPL-3.0, native binary (language not visible from this repo); nothing of it is in Triforce's source.
- Commands used (`Randomizer.cs`): `ootrr settings-dump` (-> `RandoSchema`: settings with deps, presets, tabs, "live" flags), `ootrr generate <settings.json> <seed> <seed.ootrr> --spoiler spoiler.txt`
  (settings string lives inside `seed.ootrr`; a `check` dry-run validates), `ootrr build <seed.ootrr> <game>/romfs <mods> <staging> --host nx2navi --music .. --sfx .. --colors ..`.
- Output = a **RomFS mod**: `<game>/mods/Randomizer <seed>/romfs/...` (patched game data: item/location changes are baked into data files) plus `ootrr/seed.ootrr`, `ootrr/spoiler.txt`, settings json (game ignores these). One seed on at a time (others get a `-` prefix). Settings in `randomizer/choices.json`.
- **Items given / checks detected: not by Triforce code.** The host has no randomizer logic; item placement is data replacement in romfs. Triforce's host never inspects check completion, so there is no existing location-check hook; multiworld has to be built on the game-state reading below.
- Caveat in README: a save remembers opened/picked-up flags, so start a fresh file per seed.

## 4. Mods

`host/mods.c` (RomFS part from Skybound, MIT) indexes `<exe dir>/mods` (or `HOS_MODS`) at start: `romfs/` overlay (nn_fs.c asks `hos_mods_romfs`), `exefs/*.ips|*.pchtxt`, `cheats/<buildid>.txt`.
Layouts up to 4 levels deep; `-`/`_` prefix = off, `.` = skipped, later name sorts win.
- **RomFS**: live at next start, no build. Fully usable for Kaeporalia data patches.
- **exefs patches**: applied at *build* by `nx2/code_mods.py` to the lifter's own copy; changes the lift key => full re-translate; refused if outside segments or a code cave; recorded in `triforce_code_mods.txt`.
- **Cheats** (`host/mod_cheats.c/.h`): Atmosphere-format interpreter run once a frame on the presenting thread over the heap/data only (cannot patch code); rows in Options > System > "Mod cheats" (first 96).
- Launcher side: `launcher/Logic/Mods/ModManager.cs`, Mods page.

## 5. In-game Options UI

- Not ImGui for the game menu: a **custom Vulkan-drawn menu in `gpu/vk/vk_menu.cpp`** drawn over the game's own Options screen (layout `SystemOption_00`, vtable `0x84c0f108`; hooked by `host/oot_menu.c` `hos_oot_menu_tick`, tells renderer via `rx_option_set(HOS_OPT_GAME_OPTIONS)`).
- Tabs: `enum MenuTab` (~line 150): `TAB_DISPLAY, TAB_GRAPHICS, TAB_AUDIO, TAB_CONTROLS, TAB_SYSTEM, TAB_DEBUG, TAB_COUNT`, then non-strip page tabs (`TAB_MOTION`, `TAB_PAGE`, `TAB_N64`, `TAB_SIM_TURF`, `TAB_HIDDEN`).
  Rows: `struct Row {tab, name, int* value, lo, hi, step, text-fn, help, hint, restart, ...}` in one static table, built with `MENU_HEADING(...)` and row macros; "page" rows open a sub-page. Adding a tab = new enum before `TAB_COUNT` + rows + draw/hit-test/i18n (`vk_menu_i18n.cpp`, `vk_menu_keys.h`, `vk_menu_hit.h`) and tests that read `vk_menu.cpp` by text (17 of them).
  Text-input rows (server address, slot, password) do not exist as such; closest are the Debug tab's name pages (Game flags / Cutscenes). Likely easier: keep connection UI in the launcher/Archipelia and show status rows in-game; or add a text page.
- Settings persist to `triforce_options.ini` beside the exe (key=value, versioned, `options_version`, `docs/development.md` ~l.772; `ini_merge.h`). Bridge `option_get/option_set` can read/write rows by key.

## 6. Host access to game memory and functions

- Guest = a 512 GB reservation; image at `0x80000000`, heap from 64 GB (`host/hos.h`). Safe reads: `hos_guest_range(addr, n)` (range-checked pointer), `recomp_load64/store64`, `A64_PTR(addr)`; function `a64_lookup(0x8xxxxxxx)` returns the lifted function; call it by saving `Ctx`, setting `c->x[0..]`, `c->x[31]`, calling, restoring (pattern in `hos_main.c`: `oot_pouch_change`, `oot_gd_set`, teleport).
- **Hooks into lifted code**: `nx2/oot_patches.py` rewrites generated C at lift time (string replace of known statements in named functions like `f_802f1380`, `f_831f3200`) to call host functions (`hos_oot_*`). Build-id gated ("supported build only"). A new hook = new patch in `oot_patches.py` + host function => re-lift (long). `host/hos_hostcall.c` makes host-callable guest addresses at runtime.
- **Per-frame / per-update points already present**: `hos_oot_lift_player(Ctx*, actor)` in `hos_main.c` (~l.2430, Link's update; the standard place for game-state reads/writes under `cheats_lock`), `hos_oot_menu_tick`, the presenting thread (cheats), controller read (`nn_hid.c`).
- **Game data model**: `GameDataMgr` singleton at slot `0x84c9e180` (`OOT_GAMEDATA_SLOT`); typed containers (Bool, Int, Float, Enum, String64, UInt) keyed by **u32 name hash**: count at +8, entries +16, `{hash,entry}` table +24 (layout table `state_kind[]` in `host/oot_state_tap.c`; setters `oot_gd_set/oot_gd_lookup/oot_gd_int/oot_gd_bool` in `hos_main.c` l.1324-1470). Names -> flags list in `gpu/vk/debug_names.h` (Debug tab "Game flags"). Known hashes: map `0x1d6189da` (Sequence_CurrentBanc), childhood `0xcea220d3`, life `0x31ab5580`, rupees `0xa77921d7`.
- **Giving items**: pouch manager at `0x84e98e28`; `f_8112d570(manager,&name,0,count,reason=9 "Script",...)` adds, `f_833c4fa0` removes, `f_805b63e0` queries; `oot_pouch_change` in `hos_main.c` ~l.822. Item/pouch names list: `gpu/vk/oot_cheat_items.h` (e.g. `Item_Hookshot`, `Weapon_Sword_Master`). Setting GameData alone does not make the game see an item; use the pouch calls. Event/cutscene manager at `0x84c9e090`.
- **Reading checks**: watch flag changes (bool/int/enum/uint flags by hash) via `host/oot_state_tap.c` (baseline + changed-flags, max 32 per sample) exposed on the bridge as `subscribe events:["oot"]` with `--flags NAME,0xHASH --changes`. Best existing primitive for location-check detection; flag semantics still must be mapped.
- **External control bridge** (`host/control.c`, `control.h`, 2.6k lines, client `scripts/triforce_ctl.py`): `HOS_CONTROL=<name>` -> Windows named pipe `\\.\pipe\<name>` (current user only, no remote), Unix socket on Linux; NDJSON requests. Commands: `status, press, stick, sequence, release, shot, wait, option_get, option_set, saves, teleport, age, subscribe(present,state,log,map,oot), unsubscribe, quit, relaunch, record, play, mem_read, mem_read_many, mem_write, symbols`. Raw guest memory needs `HOS_CONTROL_MEM=ro|rw`. **No TCP.** An Archipelago client could run as an external process over this bridge (low coupling, no re-lift) or be added as a new in-process module calling the same host functions.

## 7. Networking, config, CI, licenses

- Existing network: only `host/hos_update.c` (WinHTTP GET to the release host for the update check, 2.5 s timeouts) and `host/discord_rpc.c` (Discord IPC pipe); launcher downloads (Updater, OOTRR, tools zip) via HttpClient. No sockets/TLS lib in the game for a long-lived WebSocket (Archipelago uses WebSocket/wss): would need WinHTTP WebSocket API (Windows) or be done in the launcher/an external client.
- Config: `triforce_options.ini` (game), `triforce_cheats.txt`, `hookshot_env.txt` / env switches, launcher `choices.json`, `HKCU\Software\Triforce` for mods marks; saves under user dir (`docs/saves.md`, `save_files.c`, `save_pack.c`, lock `save.lock`).
- CI (`.github/workflows`): `source-regressions.yml` (game-free python + native checks, Windows builder), `release.yml` (semantic-release, conventional commits, branches `main`/`next`), `windows-builder.yml`, `linux-appimage.yml`, `vulkan-dlss.yml`. Remote is Forgejo; the .github files mirror to GitHub (`NotRexed/Hookshot` in `package.json`). No game in CI.
- License: GPL-3.0-or-later; third_party carries own licenses; `launcher` is part of the repo (GPL). Skybound loader MIT; a64-kit GPL via suyu.

## 8. Implications for the plan

1. Cheapest integration path with no re-lift: external **Archipelago/Archipelia client process** talking to the game over the existing control bridge (`oot` flag watch + `mem_read/mem_write`), plus a new bridge command (e.g. `give_item`) wrapping `oot_pouch_change`. Native in-process path = new `host/kaepora_*.c` files, called from `hos_oot_lift_player`.
2. Randomizer data is RomFS replacement; Kaeporalia can reuse the OOTRR build output, or generate its own romfs mod. Randomizer logic lives in external OOTRR; Archipelago needs an apworld/world (Mozencaz `oot_remake.apworld`) and location-check mapping to GameData flag hashes.
3. Adding an in-game Archipelia tab means touching `vk_menu.cpp` (huge, text-read tests) and bumping `MKWVK_API_VERSION` if `vk_api.h` changes. Keep additions in new files where possible.
4. Upstream merges: Triforce rebases heavily (v0.9.0 squashed, Hookshot/mkw lineage); keep Kaeporalia code in own folders (`host/kaepora_*`, `launcher/Logic/Kaeporalia/`).

## 9. Open questions

- Is the OOTRR CLI source available (github.com/ootrando/ootrr) for reading settings/flags tables; what is its implementation language and does `build` use romfs file replacement only?
- Mapping location checks to GameData flag hashes: which flags does OOTRR set/expect per location? Not present in Triforce.
- Does the `oot` bridge sample fire when Link is not updating (title, pause, loading)? Per header, samples stop then.
- Whether Triforce's maintainers accept in-tree hooks (we must fork, not PR upstream) and how often a rebase would break `oot_patches.py` anchors.
- Which UI is canonical for `TriforceSetup.exe` today (`launcher/` per build script, `setup/` per README); Kaeporalia should follow `launcher/`.
- `vk_menu.cpp` text-entry capability (for server/slot/password) unverified.
