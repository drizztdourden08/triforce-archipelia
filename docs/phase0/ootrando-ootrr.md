# Phase 0: ootrando/ootrr (the OOTRR that Triforce already runs)

Research only. Clone: `X:/kaeporalia-refs/ootrando-ootrr` (shallow, 50 commits; HEAD 98eda77, 2026-11-30; tag v0.8.2 fetched).
No game data downloaded, nothing built or run. Counts come from reading files.

## 1. What it is

- **Rust** workspace (edition 2024, `unsafe_code = forbid`, about 187k lines): crates `game` (file formats: BYML,
  BFEVFL, MSBT, SARC, BFRES, ZS, IPS, RomFS), `logic` (rule engine, search, fill, spoiler), `core` (patch writers,
  settings, `ap/`), `cosmetics`, `mem` (live game memory reader), `os`, `cli` (`ootrr` binary), `web` (WASM build, so the
  whole generator runs in a browser). Plus a Python Archipelago world and client in `archipelago/ootrr/` (1,873 lines).
- Same shape as the Python OotrR in outline (logic + patcher + AP world + memory client) but **a different project**:
  different org, language, license, and name style. No mention of Mozencaz anywhere in README, NOTICE or changelogs.
- **Not a Triforce-only tool.** It targets Longshot, Hookshot, Eden (emulators) and NX2navi/Triforce (`--host`).

## 2. CLI

Dozens of dev verbs (`check-*`, `*-dump`, `flow-*`, `tp-*`, `pack-*`, scans). The ones that matter:

| Verb | Use | Needs the dump |
|---|---|---|
| `settings-dump [--compact] [--presets dir] [--decode <string>]` | settings schema, decode a string | no |
| `generate <settings string, preset or file> <seed> <out.ootrr> [--race] [--spoiler f] [--plando Loc=Item] [--plando-file f]` | place a seed (fractions of a second) | **no** |
| `build <seed.ootrr> <game> <load_dir> <mod_name> [--update ...] [--host eden\|hookshot\|longshot\|nx2navi] [--music ..] [--sfx ..] [--colors ..] [--no-title-logo]` | write the RomFS mod | **yes** (`<game>` is the user's extracted game folder) |
| `ap-export`, `ap-build <x.apootrr> <romfs> <load_dir>`, `ap-bridge`, `ap-flag`, `mem-watch` | Archipelago and live memory | `ap-build` yes |
| `serve [--port --lan --stdio]` | the app UI (local web server) | for build |

- **Settings string**: compact, from `settings/string.rs` (`encode`/`decode`), shown in the app, decodable offline.
- **Presets** (`data/presets`): default, easy, keysanity, full_shuffle, open_world, races.
- **Spoiler**: readable text with a legend for progressive items (SoH/OoTR naming), written by `--spoiler`.
- **Seed file** `.ootrr` is the generate output and the only input of `build` besides the dump. `.apootrr` is a zip since
  0.9.0-nightly.20261129.30 (older tools fail with "unexpected character at byte 0").
- Triforce calls exactly `settings-dump`, `generate` and `build ... --host nx2navi` (`Ootrr.cs`, `Randomizer.cs`), pinned to 0.8.2 with
  SHA-256 per file. `--host nx2navi` already exists in OOTRR, so the output layout fits Triforce's `mods/<name>/romfs`.

## 3. Logic, items, locations

- **Logic is OoTR's own**: `data/logic/World/*.json` (one file per dungeon, plus `LogicHelpers.json`, `settings.json`,
  `shims.json`, `spot_overrides.json`, `vanilla.json`), rules as strings parsed by `rules.rs`, "ported from the design of the
  OoT Randomizer" (NOTICE). The dungeon logic was rebuilt from walkthroughs of the remake for Forest, Fire, Water, Shadow
  and Well (0.8.2).
- **Tables** (`data/`, 6.6 MB total): `items.json` 289 items (name, remake actor such as `Item_BombBundle_Small`, bundle
  size, confidence); `locations.json` 366 chest-like locations with remake placement hashes and RomFS file lists;
  `flow_locations.json` 105 event-flow checks (NPC gifts, rewards, songs); `shops.json` 64 slots; `skulltulas.json` 21
  pickups; `entrances.json`; plus pots, rocks, scrubs, cows, silver rupees. Pots, crates, grass, beehives, Gold
  Skulltulas and shops are shuffle sources too (post-0.8.2 work).
- **Flag names**: `flags.json`, 26,654 game-data flags (19,838 named), recovered from the dump. These are game-derived
  metadata committed to a public repo. Same hygiene question as OotrR's catalog (see section 8).
- Ids: Archipelago ids are `sha256("OOTRR|kind|name")` truncated to 52 bits (`tables.py`), same idea as the Python OotrR but a
  different game name (`OOTRR`, not `OoT Remake`), so the two apworlds do not interoperate.

## 4. How it patches the game

`build` reads the dump and rewrites in a RomFS mod: BYML placements (chest contents), BFEVFL event flows (NPC gifts,
shops, cutscene skips, dungeon doors), MSBT text, SARC packs (`pack-add`, `pack-kit` add item actors), AINB behaviour
trees (`Sequence/MainUpdate.module.ainb`), RSTBL size table, BFRES/textures (title logo, colours), IPS exefs patches
(`ips.rs`). Output is data only. **The dump is read at build time** because it edits the game's files in place; `generate`
needs none. Quality-of-life, difficulty and story-skip patches are part of the same build.

## 5. Multiworld: already there, in nightlies only

- **Not in v0.8.2** (`git ls-tree v0.8.2` has no `archipelago/`; the dir arrives in the 0.9.0 nightlies, world version
  0.4.0, README says "experimental, first test card passed in Longshot 2026-11-24"). Triforce's pin cannot do it.
- **Items in**: a game-side mailbox (`core/src/ap/mailbox.rs`): an event flow `OOTRR_AP_Dispatch` driven from the main-update
  AINB. The client sets `OOTRR.AP.Pending` and a per-record bool in the game-data table; the flow plays the real item get
  (`Dm_SY_GetInEvent`, `GetPouchContent`) and sets a saved `Got` flag, so delivery is idempotent. Spare "records"
  (3 per progression item, 1 per other) cover server-sent items (`/send`). Rupees are added directly.
- **Checks out**: no code hook. `randomizer/mem` reads the running emulator's memory (Windows and Linux, hard-coded
  GameDataManager addresses `GDM_BSS 0x04e90ce8`, vtables `0x04c58270`... for one build) and diffs flag tables; chests use
  their opened flags, pickups use object keys, NPC/cow/song checks get their own mod-set flag. Each check must show in two
  reads in a row. `ootrr ap-bridge` (stdio, started by the Python client) does the reads and writes.
- **Remote item model**: other players' items appear as an "Archipelago item" (gold ring) with text; never enter the
  inventory. Key/map/compass items stay local unless settings allow Anywhere. No DeathLink, no shared slots.
- **World**: Python `ootrr.apworld`; options come from a preset or a settings string; **generation shells out to
  `ootrr.exe`** (`ap-export`) when settings are custom. The client is a 772-line Python `CommonContext`.
- Known gaps listed by the project: Medigoron, Crater scrub, frog songs and bug game, Gerudo cow not visible as checks.

## 6. Target, license, activity

- **Game version**: 1.1.1 (README and CLI errors; `--update` takes a separate 1.1.1 update or a `.nup`/`.nx` holding both).
  Kaepora and Mozencaz target 2.0.0 per the first phase-0 note: open question, section 8.
- **License**: GPL-3.0-or-later since after 0.4.0 (`LICENSE`, Cargo `license`); `LICENSE-MIT` kept for 0.4.0 and earlier. NOTICE
  credits OoTRandomizer (MIT, 2025, AmazingAmpharos, Testrunner, Zannick, Junglechief87, LLCoolDave, KevinCathcart) for the
  logic engine design and logic data. OruizGl credited for PR #3. Compatible with Kaeporalia's GPL-3.0.
- **Activity**: first commit 2026-11-11, 665 commits in 19 days, 297 since v0.8.2 (2026-11-21). About 10 contributors; top
  authors REALAZK 141, Ontico 138, OruizGl 121, Dean Rather 103. Tags v0.2.2 to v0.8.2, with a nightly channel (`0.9.0-nightly.<date>.<run>`)
  and a web build. Very fast, moving daily; the pinned v0.8.2 is 9 days old and already behind on pots, silver rupees, Archipelago.
- **Relation to Mozencaz/OotrR**: no evidence of shared code or ancestry. Independent, parallel, near-identical goal and
  architecture (logic data + RomFS patcher + apworld + memory client + mailbox through the game's own flags). Both lean on OoTR logic.
  Treat them as competitors/siblings; cross-check data (ids, flag names) between them as test oracles.

## 7. Recommendation

**Keep calling the pinned CLI now, and plan to fork it into a vendored copy for phase 2. Do not use a submodule.**

1. **Phase 1 (now)**: keep `Ootrr.cs` as is (pin, SHA-256, `generate`/`build --host nx2navi`). It is the least work and
   already works. Move the pin forward to a release or nightly that has Archipelago once one is tagged (the 0.9.0 line).
2. **Fork** `ootrando/ootrr` to `drizztdourden08/ootrr-kaeporalia` (or vendor under `X:/kaeporalia/ootrr/` as our own
   folder). Reasons: GPL-3.0 both ways; Rust; moves daily so a submodule means constant conflicts; we need changes in
   `core/src/ap/` (mailbox, markers) and `mem/` that upstream may not want; and our SoH-model options must be added to
   its settings. Keep an `upstream` remote and a rebase routine like `docs/REBASE.md`. Never push or PR to upstream (project rule).
3. **What we must add** (not in OOTRR today):
   - **A native check/item channel.** OOTRR reads flags from an emulator process with hard-coded build-specific
     addresses and a polling diff. In Triforce the game state is in-process: replace `mem` with a Triforce-side hook that
     reads game-data flags directly and applies writes, and push events (no two-read polling). Keep OOTRR's data model
     (flag names from `flags.json`, `Pending`/`Got` flags, the `OOTRR_AP_Dispatch` flow) so the same mod works.
   - **A C++ in-process AP client** (the SoH integration is the model), replacing the Python client plus `ap-bridge`. Reuse
     the semantics: retry and set aside, idempotent delivery through `Got`, `/skip`, `/resend`, `/link`, two-read confirm
     where polling remains.
   - **One apworld, one game name and one id scheme.** OOTRR's apworld is a Python shim that shells out to `ootrr.exe`
     for custom settings, so the host needs the binary. Decide whether to join the `OOTRR` game name (with its
     `sha256("OOTRR|kind|name")` ids) or publish our own; a shared name needs the upstream maintainers' ok. Archipelia lobbies need a
     server-side generator that does not shell out.
   - **The remote-item placeholder**: reuse OOTRR's (Archipelago item record, gold ring, spare records for `/send`); add a
     per-item text and the player name through Triforce's text path.
   - **No-dump AP generation**: `generate` needs no dump; `ap-build` does. Keep that split so a lobby host can generate without game files.
4. **Do not** commit `flags.json` or other dump-derived tables as-is without checking they hold names and hashes only,
   no values from game files (see open questions).

## 8. Open questions

1. Is the game version Triforce accepts the same as OOTRR's 1.1.1? (Kaepora/OotrR say 2.0.0.) If not, which patches break?
2. Does the in-process Triforce hook need a stable address for the GameDataManager, or can it call the game's own
   flag functions (recompiled code) directly?
3. Which 0.9.0 nightly (or tag) first has a stable Archipelago, and when does the world leave "experimental"?
4. `data/flags.json`, `pots_scan.json` and `pots_catalog.json` come from a dump: are they names/hashes/positions only?
   (Same concern as OotrR's `catalog.json`; check before copying.)
5. Will the OOTRR team accept a native-hook host mode upstream, or do we carry a fork permanently? Ask the owner before any contact.
