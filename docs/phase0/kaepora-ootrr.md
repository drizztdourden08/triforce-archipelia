# Phase 0: Kaepora and OotrR, reuse or rewrite

Research only. Clones in `X:/kaeporalia-refs/kaepora` (HEAD aa9052e, 2026-11-30) and
`X:/kaeporalia-refs/ootrr` (HEAD d3fe85e, 2026-11-27, v0.8.5). No game data was downloaded. Nothing was built or run.
Counts below come from reading the files, not from running them.

## 1. Licenses

| Piece | License | Verdict |
|---|---|---|
| Kaepora own code (`generator/`, `patcher/`, `kaepora/`, `remake/*.tsv`, `web/`) | MIT, Devin Alsup 2026 | Usable in a GPL-3.0 fork with the notice kept. |
| Kaepora `shipwright/` (SoH + libultraship files compiled in) | libultraship MIT (kenix3). `soh/` has no license file in the tree. `3drando/LICENSE.md` is MIT (OoT-Randomizer, Amazing Ampharos). `tools/upstream.py` mirrors HarbourMasters/Shipwright. | Provenance of the SoH part is unclear here. Do not copy `shipwright/` files out of Kaepora. If the logic is wanted, take it from the SoH fork the owner already tracks (`X:/archipelia-soh`), where its terms are known. |
| Kaepora build deps | nlohmann_json, spdlog, zstd, astc-encoder, Qt6 (LGPL/GPL) | Not copied. Irrelevant to a source port. |
| OotrR own code | MIT, Mozencaz 2026 | Usable with the notice kept. |
| OotrR `logic/world/` (regions, items, locations, helpers) | MIT, from the Archipelago OoT world (Amazing Ampharos, espeon65536 and others) | Keep `LICENSE-archipelago-oot.txt` with anything taken. |
| OotrR `apworld/oot_remake.apworld` | MIT code, but `catalog.json` (1.5 MB) is built from a game dump: actor hashes, positions, labels, names | Contains game-derived metadata, not assets. Do not commit or ship a catalog built from a dump (project rule: code and patches only). Ship the generator for it, not its output. |

MIT is GPL-3.0 compatible one way. Adapted files need their MIT notice and a credit line in Kaeporalia's NOTICE.
OotrR says most of its code was written with AI assistance. That does not change the license.

## 2. Kaepora

- **Targets**: game v2.0.0 `.nup`, run in the Lichii emulator, not a native port. Mod output is `romfs/` plus
  `exefs/<BuildID>.ips` (build ID `E0F3CCFA...`, IPS32). C++20, Qt6 window, four programs: `kaepora`, `kaepora-seedgen`,
  `kaepora-patch`, `kaepora-reach`. Last activity: today.
- **Logic model**: the SoH (3drando) randomizer compiled in as `shipwright/`, with `generator/remake.cpp` and the
  TSV tables mapping SoH locations and items onto the remake. Regions, access and requirements are SoH's C++
  `location_access/` and `logic.cpp`, changed where the remake differs.
- **Tables** (`remake/*.tsv`, header-first, tab separated):
  - `chests.tsv`: 230 rows (212 remake chests plus SoH-only rows). Columns: SoH location name, actor hash (uint64),
    RomFS placement files, item, shuffled yes/no, note.
  - `items.tsv`: 127 rows, remake item name (`Item_Arrow_Fire`) to SoH item name.
  - `gifts.tsv` 69, `songs.tsv` 12, `loose_items.tsv` 26, `skulltulas.tsv` 100, `shops.tsv` 64, `shop_goods.tsv` 39,
    `stones.tsv` 40, `rewards.tsv` 9, `cows.tsv` 8, `places.tsv` 32, plus hint, text and tracker tables.
  - Ids are the remake's own: actor hashes, event-flow names and event ids (`Event71` in
    `Event/EventFlow/Npc_SkullKid_Child.bfevfl.zs`), item actor names. This is the mapping a port needs.
  - `quest_reads/writes/steps.tsv` (about 3,500 rows) record the game's quest flags read and written by each flow.
    Strong reference for flag names.
- **Settings**: SoH-style names (`seed_settings.h`): Shuffled dungeons (12), Small keys, Boss keys, Ganon's boss key,
  Maps and compasses, Kokiri Forest, Door of Time, Rainbow Bridge, Ganon's trials, Age, Skip, Start with, Hearts,
  Tokens, Shop goods, Shop prices, Gifts (groups), Dungeon rewards, Gold Skulltulas, Songs, Loose items, Kokiri Sword,
  Lens of Truth, All checks reachable, Gossip stones, Hints from characters. Seed code carries version, seed and settings.
  Documented in `RANDOMIZED.md`.
- **Seed output**: a `spoilerLog` text plus a JSON plan (`ordered_json`) that the patcher reads. Deterministic per
  seed, settings and version.
- **Patching**: `patcher/` edits BYML placements, BFEVFL event flows, MSBT text, SARC packs, BFRES models, ASTC pictures,
  and writes RomFS files. Round-trip tests exist. There is **no function hook and no Archipelago**.
- **Memory**: read only, for the tracker. Lichii debug server on port 21198. Game data manager at
  `[[main + 0x4C7E180]]`, tables of Bool/Int/Enum/String64 values found by murmur3 name hash. Same slot as OotrR uses.
- **Tests**: `tests/` has `logic_test.py`, `reach.py`, remake table checks against the game files, patch tests.

## 3. OotrR

- **Targets**: the `.nup` (base plus update 131072), installed as a RomFS mod for Hookshot/Longshot or yuzu-family
  emulators (Lichii and others). Python 3.11, Tk GUI, 0.8.5. About 20 layered modules, layer rules enforced by
  `tests/test_layers.py`. AI-written, owner-reviewed, per its README. One commit visible in the shallow clone.
- **Logic model**: JSON world in `logic/world/`: `regions/*.json` (Overworld plus 12 dungeons plus Bosses), `items.json`
  (225), `locations.json` (1,707), `helpers.json`, `origin.json`, and `remake.json` (rules where the remake differs,
  each justified). Rules are strings run by `logic/rules.py` (34 KB). `remake_world.py` maps AP names to remake checks.
  Extras beyond the SoH set: enemy souls, pots, crates, bushes, rocks, trees, beehives, grass, fairies, shops.
- **Tables**: `catalog.json` (version 3) is built from the dump: 1,071 locations keyed `Folder#hash`, 300 items,
  189 groups, 1,497 enemies, 882 extra sources (pots etc.) with position, actor, `Drop__DropActor`, guards. It is generated,
  not committed as source.
- **Options**: about 65 options in `logic/rando_options.py` (labels, help, allowed values, support flags). Seed strings
  `OOTR-` plus base64 zlib JSON of the non-default settings and generator version. Spoiler: `spoiler.json`,
  `checks.json`, readable `spoiler.txt`.
- **Game hooks**: `patching/ap_mailbox.py` adds a `RandoAP_Dispatch` event flow, driven by `Sequence/MainUpdate.module.ainb`.
  The client writes a `RandoAP.Recv.<key>` Bool then `RandoAP.Pending` in game memory. The flow does the item get
  (`Dm_SY_GetInEvent`, chest-actor model) and sets the saved `RandoAP.Got.<key>`. Retries after 8 s, sets aside
  after 5 failed signals. This works inside the game's own data system and needs no code hook. It needs an external
  process writing memory (`tracker/live_memory.py`: GameData slot `0x84C9E180`, host base `0x100000000000`, Hookshot
  main at `0x80020000`, murmur3 name hashes, same layout as Kaepora's `0x4C7E180`).
- **Reading checks**: save-file parsing plus live memory; no hook.

### The apworld (`apworld/oot_remake.apworld`, game "OoT Remake")

- Structure: `oot_remake/__init__.py` (the AP `World`, 230 lines), `archipelago.json` (world version 0.1.0, min AP 0.6.2),
  `catalog.json`, and a `vendor/oot_rando/` copy of the generator (logic, `full_randomizer`, `remake_world`, patch
  adapters, `bridge`). **The AP world runs the app's own solver code vendored inside it.**
- Ids: `stable_id = sha256("OoT Remake|kind|name")` truncated to 52 bits, so adding locations never renumbers
  the others. Locations are in one `Menu` region with a per-location access rule calling the vendored solver.
  This is not a native AP region graph.
- Options are generated at import from `rando_options` (Toggle/Choice/OptionSet), plus `start_inventory_from_pool`.
- Output: one `.aprmk` JSON patch per slot (`format oot-remake-archipelago`, version 1) with placements, remote items,
  precollected items, and game build. The app turns it into the RomFS mod.
- Client: a separate Python websocket client (`archipelago/client.py`, 484 lines): `Connect`, `GetDataPackage`,
  `LocationChecks`, `ReceivedItems`, `Sync`, `StatusUpdate`, `PrintJSON`; items_handling 0b111; TLS first then `ws://`.
  Server order of items is kept and delivery is idempotent through `Got`.
- Soundness: careful (retries, drift test that fails when the committed apworld is stale, determinism and verify tests,
  `tests/test_ap_*`). Weaknesses for our use: (a) the apworld is built from a user's dump, so the committed one has a
  catalog from one build and cannot be rebuilt by us without a dump; (b) the world is a single-region shim over a private
  solver, so it duplicates the logic and AP's own spheres or tracker tools cannot see the real region graph (the README
  admits that external AP trackers need "conservative area-wide" fallbacks); (c) the `vendor` copy needs a sys.path hack
  and refuses to load beside another copy; (d) vendored modules must import without zstandard, evfl and ainb.

## 4. Recommendation per piece

| Piece | Source | Call | Reason |
|---|---|---|---|
| Remake id tables (chest hashes, item names, gifts, songs, shops, skulltulas, stones, cows) | Kaepora `remake/*.tsv` | **Adapt** | Best mapping from SoH locations to remake ids and flows. MIT. Verify against our build; the hashes and flow names are the game's own, so they hold for a native port. |
| Quest flag tables (`quest_reads/writes/steps`) | Kaepora | **Adapt** as reference | Names of flags and steps for the in-game hook layer. |
| Randomizer logic | Kaepora (SoH C++) | **Adapt via the SoH fork** | Use `X:/archipelia-soh` as the base, not Kaepora's `shipwright/` copy (unclear provenance). Take Kaepora's remake deltas (`generator/remake.cpp`) as the diff to apply. |
| Logic data | OotrR `logic/world/*.json`, `remake.json` | **Adapt** | Declarative and MIT. `remake.json` has justified remake differences. Data, not code, so it ports to any language. Check each rule against Kaepora's. |
| Rule engine, planner, Python GUI | OotrR | **Rewrite** | Wrong language for a C++ port and the layering is Python specific. Keep as a test oracle for our solver. |
| Patch writers (BYML, BFEVFL, MSBT, SARC, BFRES) | Kaepora `patcher/` | **Reuse as a reference or a tool** | The Triforce port reads `mods/` RomFS, so Kaepora's mod format could run unchanged on it. Keep only code, never output. Check the Triforce loader's RomFS layout first. |
| Hook layer for giving items and reading flags | OotrR `ap_mailbox`, Kaepora `game_values` | **Rewrite** | Both use external memory writes because they run beside an emulator. In our port, call the game's item-get and flag functions directly, in process. Keep the mailbox flow idea (item get through `Dm_SY_GetInEvent`) as the in-game presentation only if it is still needed. |
| Seed string, spoiler format | Both | **Adapt** | Use OotrR's compact seed string (version plus non-default settings) and a Kaepora-style plan. Keep the SoH spoiler shape the SoH fork uses for parity. |
| AP client | OotrR `client.py` | **Rewrite** in C++ on the SoH fork's client | The SoH integration is the model per project rules. Reuse OotrR's protocol handling choices (retry, set-aside, idempotent delivery, TLS fallback). |
| `oot_remake.apworld` | OotrR | **Not as it stands. Build one apworld, but a new one** | See below. |

### Build on `oot_remake.apworld`?

**No, not as the base. Take its ids and options, not its structure.** Reasons: it ships a solver copy inside the world,
uses one flat region, and cannot be rebuilt without a dump, so it would leave a catalog of game metadata in our repo.
Recommended: write an `oot_remake` (or `kaeporalia`) apworld whose locations, items and regions come from the committed
declarative tables (no catalog from a dump), with real AP regions and entrance rules from OotrR's `logic/world/` data.
Keep OotrR's `stable_id` scheme and game name `OoT Remake` so existing OotrR slots and trackers keep working, and
one apworld per game keeps the players together. Ask the OotrR maintainer for the shared game name before publishing.
Do not open issues or PRs there (project rule).

## 5. Open points for the lead

1. Confirm the Triforce port loads a `mods/` RomFS that matches Kaepora's output. If so, Kaepora's patcher can be a
   build-time tool and the hook layer only handles live state.
2. Both references target game v2.0.0 (build ID `E0F3CCFA...`). Check that this is the version Triforce accepts.
3. Check the SoH license terms for `soh/` before copying anything from Kaepora's `shipwright/`.
