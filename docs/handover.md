# Kaeporalia handover (2026-12-23)

Written for the next lead after the subscription switch (owner decision P-107). Read `CLAUDE.md` first, then
`docs/plan.md`; the board (`coord`, key `b9kc0am`, run it from X:/kaeporalia) is the source of truth for status.

## Where things are

- **Repo:** X:/kaeporalia, GitHub `drizztdourden08/triforce-archipelia` (origin, public). Upstream is the Triforce
  Project (Forgejo, `upstream` remote): never push or open a PR there without the owner.
- **Our code:** `gpu/vk/archipelia` (in-game tabs, AP client, tracker, overlay), `host/archipelia` (delivery, watch,
  room file, owed items), `tools/archipelia` (apworld fetch, packs), `tests/archipelia`, `docs/archipelia`.
- **Last push:** 2026-12-23, main 3f553d5 (sync 1 of 2 that day). semantic-release tagged **v0.7.1**. The four
  push runs (Release, Windows release, Linux AppImage, Game-free source regressions) all passed.
- **Release page:** a tag pushed with GITHUB_TOKEN does not trigger the publish jobs (`RELEASE_TOKEN` is missing,
  owner to-do H-5). Publish by hand: `gh workflow run release.yml --ref vX.Y.Z`, then `windows-release.yml` the same
  way, then `linux-appimage.yml --ref vX.Y.Z -f version=vX.Y.Z`. v0.7.1 was dispatched that way on 2026-12-23. The
  v0.7.0 tag has no release page and none is needed.
- **Sync rule:** 2 syncs a day per lead. Run `coord remote claim` before and `coord remote synced --note` after.

## Building and testing

- **Local test build:** `X:/triforce-build/runs/arch-test-build-NN.ps1`. Copy the last one and change NN. It
  fetches the apworld from a release (`$tag = "v0.6.0"` is hard-set: change it to a tag that has release assets,
  e.g. v0.7.1 once published), then runs `nx2/make_game.py --update X:/triforce-build/archipelia-test --prepare`.
  The output goes to `X:/triforce-build/archipelia-test`. Logs are in `X:/triforce-build/logs/arch-test-build-NN.*`
  (`.exit` reads "exit 0"). Build 100 (from 25a862a) is the latest and compiles. It is not installed anywhere.
- **Never build while a test game runs** from that folder (`tasklist | grep -i triforce`).
- **Offline tests:** `tests/test_archipelia_host.py` and `tests/test_archipelia_client.py` with
  `--cxx X:/triforce-tools/v0.9.0/tools/llvm-mingw/bin/clang++.exe` (put its `bin` on PATH). Capture tests also need
  `--headers X:/triforce-tools/v0.9.0/tools/cpm/vulkanheaders/v1.4.345/include`.
- **CI gate:** "Game-free source regressions" slices upstream code blocks by text (test_mouse_settings,
  test_menu_sound_roles, test_capture_*). Keep our lines outside upstream statements, or the gate fails (I-127).
- **Hidden test games:** the tooling is in `X:/triforce-build/runs/build70` (ctl.mjs, liveA.txt commands) and
  `build73` (boot.sh). A game takes about 12 GB of memory. Check with the other leads (Aurisola runs heavy tests) and
  keep the PC under the owner's 80% limit. Only ever a copy of a save, and never the live room.

## The owner's game

- He plays from `C:/Users/drizz/Desktop/Triforce Archipelia/Triforce` (a full copy) and `.../Archipelia`. Never write
  there while the game runs. Installing a build there or on Chauvette's PC (`\\MACH_SCAR18\Triforce`) needs his go.
- The last seed is over (owner, 2026-12-16: "we're done with the seed").

## Open work (board)

- **I-117 (review):** a check done from the room (/send_location) now gives its own item once, through a reserved
  spare record. Only chest flags and the known cow and scrub flags are set. Merged in 2469499, tests pass, and build
  100 compiles. Not play-tested. Open question: does setting a cow's flag stop the cow from giving its item again?
- **I-99 (blocked):** six chests the game never detects (Spirit First Mirror Left, GTG Heavy Block Fourth, GC Water
  Trial Left, Light Trial three). Likely object ids are guessed in `X:/triforce-build/runs/i99-i103/notes.md` (with
  pictures). Proving them needs a save that reaches the chests.
- **I-103 (blocked):** Epona's Song logged as received but never in the inventory. Cause not found. The suspect is
  the seed mod's Epona give flow. Needs a hidden repro (deliver it to a save copy without it). The cow half is fixed
  (c8e04a8).
- **I-92 (blocked):** GPU device lost after a load or New Game. None seen since 12-06. Notes are in
  `docs/archipelia/notes/i92-findings.md`. Needs a fresh crash log from a play session.
- **Review items I-75 to I-126:** built and waiting for the owner to play them. Move each to done when he accepts it,
  or back to doing.
- **Owner to-dos:** H-5 (create the RELEASE_TOKEN so tags publish by themselves), H-3 and H-4 (try the Randomizer
  tab), H-2 (old torrent).
- **Owner question still open:** pack the game's RomFS loose files into one big file? About 194k files and 47.6 GB
  today. Triforce refuses a packed romfs.bin (`refuse_packed_romfs`), so this would be upstream-sized work.
- **Optional:** an OOTRR upstream fix for the Well check names and rule (I-126) needs the owner's go.

## Rules that bit before

- Coders never run tests, builds or the game. One checker at a time, then one launcher at a time.
- `coord item status` cannot skip stages. Closing an item without a linked test needs `--force "<reason>"`.
- Re-rendering the rules (`node X:/ai-config/ai/ai-config.mjs claude kaeporalia ...`) was refused by the permission
  check. That is the Overlord's call: do not retry it.
