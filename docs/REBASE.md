# Taking a new Triforce Project release

Kaeporalia is a fork of the Triforce Project. `main` holds upstream's history joined to ours (the first merge of
v0.9.0 used `--allow-unrelated-histories`, commit 15962f1). A new upstream tag is taken with a **merge**. We never
rebase `main` and never force-push it: it is published, and its history stays.

Run it when upstream tags a release (`v0.9.1`, `v0.10.0`, ...), after the board shows the owner has no test in flight.

## Remotes

| Remote | Use |
|---|---|
| `origin` | `drizztdourden08/kaeporalia` (our `main`) |
| `upstream` | `https://git.triforceproject.com/triforce/source`, fetch only |

Never push to `upstream` or open a PR against it, and never use the archived `NX2navi` repository. Set
`git remote set-url --push upstream DISABLED` once so a slip cannot happen.

## Our footprint

Our folders: `host/archipelia/`, `gpu/vk/archipelia/`, `tools/apworld/`, `docs/archipelia/`, `tests/archipelia/`,
and our additions under `third_party/`. They do not exist upstream, so they should never conflict.

Upstream files we touch, each change marked `// Archipelia` (design: `docs/phase0/mod-vs-fork.md` section 5):
`host/hos_main.c`, `host/oot_gamedata.h`, `gpu/vk/vk_api.h`, `gpu/vk/vk_menu.cpp`, `gpu/vk/vk_menu_i18n.cpp`,
`gpu/vk/vk_menu_keys.h`, `nx2/build.py`, `host/hos_update.c`, `launcher/Logic/Randomizer/Ootrr.cs`,
`setup/pack_tools.ps1` (robocopy's exit codes, `# Archipelia`), `host/save_files.c` and `host/save_files.h`
(`hos_save_files_has_save`, for the save file's binding; `vk_menu.cpp` also carries the save list's room hooks in
`files_open`, `draw_files` and the file select's input), `host/nn_fs.c` (one line in `OpenFile` after
`hos_save_card_wrote`: `hos_archipelia_save_opened(g, want_write)`, each save's seed, I-78) and `host/oot_menu.c`
(in `hos_oot_menu_tick`, after the `hos_archipelia_tick` line: `hos_archipelia_menu_tick(screen)`, the Load list's
marks, I-78), `host/nn_hid.c` (two lines in `npad_states` after `mods_input(&buttons, stick)`:
`hos_archipelia_chest_pad(&buttons)`, the chest tool's A held for game frames, I-81, then `hos_archipelia_pad(&buttons)`,
A refused on a Load list entry of another seed, I-78; and the `!chest` and `!flag` lines in `live_input`, I-81, I-80). In `gpu/vk/vk_api.h` the ids
`HOS_OPT_AP_LOAD_X`..`HOS_OPT_AP_LOAD_COUNT` (604-607); in `gpu/vk/vk_menu.cpp` the `ap_load_marks.h` include, one
line in `menu_option_set`, `ap::load_marks_showing()` beside `ap::notice_showing()` in `showing_now` and
`menu_record_image`, and `ap::load_marks_draw(...)` before the notices in `draw_overlays` and `menu_record_image` (I-78).

Keep this list true. A new touched file is added here in the same commit as the change.

## Steps

1. Fetch: `git fetch upstream` (never `--tags`). Upstream's tags land as `upstream/v0.9.1` and so on, because our own
   releases use plain `v*` tags from `v0.1.0` up and the two numberings overlap. A clone is set up once with
   `git config remote.upstream.tagOpt --no-tags` and
   `git config --add remote.upstream.fetch '+refs/tags/*:refs/tags/upstream/*'`. Never `git push --tags`. Name the new
   tag and the tag we last merged (`git tag --merged main 'upstream/*'`, or the last row of the log below). In the
   commands below, `<new-tag>` and `<old-tag>` are those `upstream/...` names.
2. Start clean: `git switch main`, `git status` shows nothing, then `git switch -c merge-<new-tag> main`.
3. Read what upstream changed in our files before merging:
   `git diff <old-tag> <new-tag> --stat -- <each touched file above>`. Note any file that moved or was split.
4. Merge: `git merge --no-ff <new-tag>`. The message names both tags. Do not use `--allow-unrelated-histories` again.
5. Resolve conflicts (next section), then re-check every marked hunk (the one after).
6. Re-verify (the section after that). When it passes, `git switch main && git merge --ff-only merge-<new-tag>`.
7. Record it (last section). The daily sync pushes `main`; a plain push, never forced.

## Conflicts in touched files

Conflicts happen only in the files listed above. Rule: **keep upstream's new code, put our hook back on top.**

- Take upstream's side of the hunk, then re-apply our marked lines next to the same call in the new code. Never
  keep our old copy of a region upstream rewrote.
- `host/hos_main.c`: our one call `hos_archipelia_tick(...)` in `hos_oot_lift_player` sits beside
  `oot_achievements_tick`. If upstream renamed or moved either, follow it. If the lift function or the `cheats_lock`
  region changed, check that the tick still runs on the game thread under the lock.
- `host/oot_gamedata.h` and the `static` drops in `hos_main.c`: if upstream renamed `oot_singleton`, `oot_gd_int`,
  `oot_gd_set`, `oot_gamedata_bool` or `oot_item_give`, rename our uses; if it changed their meaning, stop and ask the
  lead.
- `gpu/vk/vk_api.h`: our `HOS_OPT_AP_*` ids must not collide with ids upstream added. Renumber ours, never theirs.
  If upstream bumped `MKWVK_API_VERSION`, take theirs.
- `gpu/vk/vk_menu.cpp`: `TAB_ARCHIPELIA` stays before `TAB_COUNT`. Upstream's new tabs go where they put them. The
  tests that count tabs are updated to the new count. `vk_menu_i18n.cpp` and `vk_menu_keys.h`: our tab name is
  added for every language upstream has.
- `gpu/vk/vk_menu.cpp` (save cards): in `draw_files` the `ap_refused`/`ap_grey` lines before the card's art, and after `files_plate` the `ap::save_card_text` line, the `ap::grey_end` line (the refused card in grey shades) and the `ap::save_card_logo` line (the logo, in colour, its right edge on the room text's), all `// Archipelia`; and under the cards the caption shows only a choice's outcome (starting, refused), its card descriptions dropped (`// Archipelia`). Keep them when upstream changes the card.
- `gpu/vk/vk_menu.cpp` (Archipelia page's Back): the line `if (press[5] && !editing && !ap::page_back_taken())` after
  `ap::page_tick(in)` in the `kArchipeliaPage` branch. If upstream moved that branch, keep the `page_back_taken()` test and the
  close (`open_now = false, page = 0`): Back on a page that did not use it closes the menu, as on the tabs.
- `gpu/vk/vk_menu.cpp` (our pages' backdrop): the line `if (page == kRandoPage || page == kArchipeliaPage) ap::backdrop_draw(k);`
  with `else` before `ui::column_bg`, and the `#include "archipelia/ap_backdrop.h"`. Without them the pages draw on the menu's
  narrow column, and over the game's own Options screen its list's slider and caption plate show beside them.
- `gpu/vk/vk_menu.cpp` (our pages' triggers, wheel and stick, `// Archipelia`): in both the `kArchipeliaPage` and the `kRandoPage` branch, the `trig_l`/`trig_r` lines that stop a lone trigger stepping tabs, and the `in.sect_prev`/`sect_next` (PgUp / PgDn or a trigger), `in.wheel`, `in.stick` fills after `ap::Input in{...}`; and Back closing the menu (`open_now = false`) unless the page took it. Without them LT/RT step tabs instead of the pages' sections and the panels cannot scroll.
- `gpu/vk/vk_replay.cpp` (exit): the line `ap::stop()` (`// Archipelia`) in `option_set` under `HOS_OPT_EXITING`, and the `#include "archipelia/ap_service.h"`. It joins the service threads before the exit; without it the joinable service thread ends the game in `libc++abi: terminating`.
- `nx2/build.py`: keep upstream's build steps; re-add our two folders and the third-party deps. The marked hunks: `AP_LIBS`
  (`-lbcrypt -lcrypt32 -lws2_32 -lsecur32`, the socket layer's Winsock and Schannel), `ap_flags` and `ap_deps` (apclientpp,
  nlohmann, miniz, `net/`), and the `vk_miniz.o` C job for `third_party/miniz/miniz.c` beside zstd's, with the four
  `MINIZ_NO_*` defines. `-lwinhttp` in `HOST_LIBS` is upstream's (`vk_mods.cpp`), not ours.
- `host/hos_update.c`: keep our release URL; take upstream's logic around it.
- `launcher/Logic/Randomizer/Ootrr.cs`: take upstream's changes, keep our pin (next sections).

## Re-check every marked hunk

After the merge, `git grep -n "// Archipelia"` lists every hunk we own outside our folders. Check that:

- every listed file is in the touched list above, and every file in the list still has its marks;
- no mark is gone (a lost mark means a lost hook): compare with the list from before the merge
  (`git grep -c "// Archipelia" main -- . ':!host/archipelia' ':!gpu/vk/archipelia'`);
- the footprint is still small: `git diff --stat <new-tag> -- . ':!host/archipelia' ':!gpu/vk/archipelia'
  ':!tools/apworld' ':!docs' ':!tests/archipelia' ':!third_party'` shows only the touched files, a few dozen lines.

## The OOTRR pin

`Ootrr.cs` pins one OOTRR release (file name, size, SHA-256). Upstream pins 0.8.2; we pin an AP-capable build from our
OOTRR fork (see `docs/phase0/ootrando-ootrr.md` section 5). Rules:

- If upstream moved to a new OOTRR, do not just take it: check it still has the AP commands we call (`ap-build`,
  `settings-dump`) and the `protocol` we expect. If it does, move our pin to it; if not, keep ours and note why.
- A changed pin changes the file name, size and SHA-256 together, and the `docs/archipelia` notes that name it.
- The game's lift key (`nx2/oot_patches.py`) is not ours. If upstream changed it, a Kaeporalia update recompiles
  the translation once; say so in the log row.
- `.github/workflows/windows-builder.yml` is deleted in this fork (the Windows release is
  `windows-release.yml`). If upstream changed it, resolve the conflict as "deleted in the fork".
- Re-check `scripts/windows/pins.py` against upstream's `Triforce-Tools-base.zip`: read its `tools/base.list` (the
  central directory and that one file, by HTTP range requests, not the whole zip) and compare the folders and the
  versions of llvm-mingw, Python, the CPM headers and FFmpeg. A change there changes the base for every player.
- Re-pin `scripts/archipelia/upstream_profile.py` (URL, size, SHA-256) to the new upstream release's
  `Triforce-Tools-code.zip`.

## Re-verify

The lead's checker runs these, only on what changed (the touched files and the tests that cover them), never the
whole project; coders never run them:

1. Typecheck and lint on the touched files; the tests that cover them (the tab-count tests, `tests/archipelia/`).
2. Options and apworld: `tools/apworld` still builds the schema against the pinned OOTRR.
3. When the owner's dump is available: one hidden build (about 40 min, 60 GB; run in the background, never
   waited on) and a hidden smoke run: boot to the title with `mods/` loaded, the Archipelia tab present, a
   two-instance host and client room, one item received. No window on the owner's desktop.

Without the dump, the merge stays on its branch and the log row says "not built".

## Record it

- Add a row to the log below in the same merge commit.
- `coord log` the merge on the board: tags, conflicts found, pin kept or moved, what was verified and what was not.
- Move the board item to `done` only when step 6 passed; a build that needs the owner's eyes goes to `review`.

## Log

| Date | From | To | Notes |
|---|---|---|---|
| 2026-11-30 | (none) | v0.9.0 | first merge, `--allow-unrelated-histories`, commit 15962f1; no hooks yet |
