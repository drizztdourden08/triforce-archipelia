# Triforce Archipelia: build design

Status: design for P1 to P4, 2026-11-30. Builds on `docs/phase0/mod-vs-fork.md` section 5 (the agreed shape) and
`docs/phase0/soh-parity.md` (the checklist). OOTRR is used untouched: its mod gives the in-game mailbox, its `ap-build`
builds the seed, its apworld generates. We add the client that OOTRR's Python client is, inside the port: the game-side
half in the host (C, game thread), the network half in the renderer DLL (C++, one service thread), and a menu tab.

Rules for every package: our files live in `host/archipelia/`, `gpu/vk/archipelia/`, `third_party/<lib>/`,
`tests/archipelia/`; every edit to a Triforce file carries `// Archipelia` (or `/* Archipelia */` in C, `# Archipelia`
in Python, `// Archipelia` in C#). One concern per file, about 200 lines at most. Basenames are unique across the
tree (build.py names objects `host_<basename>.o` / `vk_<basename>.o`). Pure-logic files include no `<windows.h>` so
the tests build them with gcc/g++. No game data anywhere. Code from `X:/archipelia-soh` is taken only from
`soh/soh/Network/Archipelia/` and only after `git log --follow --format=%an <file>` shows our commits alone; nothing
from `soh/soh/Network/Archipelago/` (community client, no licence) and nothing from the SoH base.

## 1. File tree

```
host/archipelia/
  oot_gamedata.h        P1  the game-data helpers of hos_main.c, made visible (section 2a)
  ap_wire.h             P1  the line grammar of the host<->renderer channel, header-only C (section 2b)
  ap_gamedata.h         P1  ApGameData: the game-access table the logic uses (real or fake)
  ap_gamedata_oot.c     P1  ApGameData on the real game (oot_gamedata.h, collected-object table)
  ap_link.h/.c          P1  hos_archipelia_tick / hos_archipelia_start; reads and writes the channel bytes
  ap_session.h/.c       P1  one connected seed: seed state, dispatch of down lines, up lines out
  ap_watch.h/.c         P1  location watch list, two-read confirmation, C lines
  ap_deliver.h/.c       P1  the Deliverer (records, retry, set-aside, quiet group, stuck nudge); ap_deliver_busy.c: Busy cut-off, wait note
  ap_deathlink.h/.c     P1  Life to 0 out (Y), kill in (K -> k)
  ap_roomfile.h/.c      P1  the per-save state file
  ap_modswitch.h/.c     P1  apply <game>/archipelia/next-mod.txt before mods are indexed; the seed mod that is on
  ap_bind.h             I-66 a save file's binding to a room, and the rule of which files a room may use (C and C++)
  ap_bindgate.h/.c      I-66 the gate of this run's save file: binds it on first use, refuses a foreign one
  ap_seedopts.h/.c          a setting of the seed mod that is on, from its ootrr/settings.json
  ap_mapcompass.h/.c        a `remove` maps and compasses seed holds none: the flags cleared once a save is loaded
gpu/vk/archipelia/
  ap_channel.h/.cpp     P3  byte queues both ways, line assembly (thread-safe)
  ap_page.h             P3  the menu hand-off (section 2d)
  ap_page.cpp           P3  page state, tick and draw dispatch per screen
  ap_screen_options.cpp P3  wizard: options (mode, server/lobby, slot, password, Randomizer summary and button, DeathLink)
  ap_screen_join.cpp    P3  wizard: lobby browser / join code / host approval / ready
  ap_screen_seed.cpp    P3  wizard: patch pick (Server mode), build progress, restart prompt
  ap_screen_play.cpp    P3  playing: status, console, hints (read only), pause/skip/link buttons
  ap_notice.cpp         P3  received/sent toast, drawn beside the achievement notice
  ap_badge.h/.cpp       I-66 "Connected: <room> as <slot>" at the title and its save list
  ap_saves.h/.cpp       I-66 the save list's side of a room: each file's seed, files refused, the room's header
  ap_text.h/.cpp        P3  page strings (English; keys for vk_menu_i18n later)
  ap_service.h          P2  the service API the menu uses (section 2c)
  ap_service.cpp        P2  the service thread: owns everything below, publishes ApView
  ap_settings.h/.cpp    P2  settings.ini and seats.json read/write
  ap_paths.h/.cpp       P2  <game>/archipelia/{settings.ini,seats.json,patches/,rooms/,next-mod.txt}, ootrr exe
  ap_ootrr.h/.cpp       P2  finds the pinned ootrr (env, else the launcher install); ap_ootrr_pin.h is the pin
  ap_records.h/.cpp     P2  record_key (sha256, 12 hex) and received_entries, ported from OOTRR client.py
  ap_slotdata.h/.cpp    P2  slot_data parse (seed_key, detect, ids, spare, quiet, app) and validation
  ap_detect_extra.h/.cpp I-99 supplementary detect table: flags for locations the world's `detect` lacks (GF Cow, DMC Deku Scrub, the ZR frogs); never overrides the world; the 6 Ice Trap chests have no flag and are left out; I-103 adds the per-cow `HavePlayedEvent.Dm_StaffCredit_00xx` item markers to the world's cow entries (`also`), since OOTRR sets `OOTRR.Check.*` only on the milk-into-bottle branch
  ap_bridge.h/.cpp      P2  APClient events <-> wire lines (S/L/E/D/A/R/K/P/Z/G/N/X out, H/C/W/T/B/M/Y/k/I in)
  ap_client.h/.cpp      P2  APClient wrapper: connect, items, checks, goal, DeathLink tags, hints, data package
  ap_datapackage.h/.cpp P2  data package cache (port of our ApDataPackageStore)
  ap_build.h/.cpp       P2  runs `ootrr ap-build`, captures output, writes next-mod.txt
  ap_seed_settings.h/.cpp   an Archipelago seed's settings beside its mod (patch string decoded by `settings-dump --decode`)
  ap_errors.h/.cpp      P2  error texts (port of our ErrorTexts)
  net/ws_conn.h/.cpp    P2  our own WebSocket client's worker (system CA store, optional SHA-256 pin, TOFU callback)
  net/ws_target.h/.cpp  P2  ws:// and wss:// addresses taken apart (host, port, path, Host header)
  net/win_net.h         P2  the Windows headers of the socket layer (winsock2, wincrypt, SSPI, Schannel)
  net/byte_stream.h     P2  ByteStream: read and write, what TCP and TLS both are to the WebSocket
  net/tcp_socket.h/.cpp P2  Winsock TCP, non-blocking under WSAEventSelect; every wait ends on the abort event
  net/tls_channel.h/.cpp P2 Schannel TLS (SSPI) over TcpSocket, with SNI; net/tls_cert.h/.cpp checks the chain
  net/ws_handshake.h/.cpp P2 the RFC 6455 opening handshake, Sec-WebSocket-Accept, the permessage-deflate offer
  net/ws_frame.h/.cpp   P2  frames out (masked) and in (checked)
  net/ws_session.h/.cpp P2  an open WebSocket: messages, fragments, ping/pong, the close handshake
  net/ws_deflate.h/.cpp P2  permessage-deflate (RFC 7692) with miniz
  net/sha1.h/.cpp       P2  SHA-1, for Sec-WebSocket-Accept alone
  net/wswrap.hpp        P2  wswrap::WS for apclientpp on top of ws_conn (WSWRAP_VERSION 10200)
  net/sha256.h/.cpp     P2  BCrypt SHA-256
  net/base64.h/.cpp     P2  base64 decode/encode
  lobby/lobby_*.h/.cpp  P2  port of our Lobby/* (Session, SessionMessages, SessionUploads, Messages, Parse,
                            Transport, Uploads, Seat, WorldProof, Probe, Browser, Beacon, Discovery, Client, Mode)
                            renamed lobby_<lowercase>.*, plus lobby_files.h/.cpp (file.get / file.chunk / file.done)
  options/opt_*.h/.cpp  P2  port of our Options/* (OptionSchema, OptionCheck, OptionValues, PlayerYaml, YamlEmit,
                            YamlFlow, YamlParse, YamlScalar, JsCompat) renamed opt_<lowercase>.*
third_party/
  apclientpp/apclient.hpp, LICENSE           P4  MIT, commit 7f33a3849887983378258c2fe8fc3887f687c430
  nlohmann/include/nlohmann/json.hpp, LICENSE.MIT  P4  MIT, release v3.11.3 single header
  ARCHIPELIA_NOTICES.txt                     P4  notices for the two above plus credits (OOTRR, Kaepora, SoH lobby code)
tests/
  test_archipelia_host.py, test_archipelia_wire.py, test_archipelia_client.py, test_archipelia_lobby.py  (drivers)
  archipelia/fake_gamedata.h/.c   P1  ApGameData over an in-memory table, a fake clock
  archipelia/host_logic_test.c    P1  watch, deliver, deathlink, roomfile, session
  archipelia/mapcompass_test.c        a `remove` seed's maps and compasses cleared, its setting read beside the mod
  archipelia/seed_settings_test.cpp   the patch's settings string by seed_key, the decoded settings file
  archipelia/wire_test.c, wire_test.cpp   P1  the same vectors through C and C++
  archipelia/client_test.cpp      P2  records, slotdata, bridge (fake APClient events), options/YAML
  archipelia/lobby_test.cpp       P2  lobby session against lobby-protocol fixtures; lobby_files
  archipelia/ap_server_smoke.py   P2  manual: installed ArchipelagoServer.exe (`--server`, or a MultiServer.py) + the client test binary (not in run_all)
```

Edits to Triforce files (each line or block marked `// Archipelia`):

| File | Edit | Pkg |
|---|---|---|
| `host/hos_main.c` | drop `static` on `oot_singleton`, `oot_murmur3`, `oot_gd_int`, `oot_gd_bool`, `oot_gd_set`, `oot_gamedata_bool`; `#include "archipelia/oot_gamedata.h"`; add `int oot_save_loaded(Ctx *c)` (the pouch answers: a save is loaded); in `oot_update_player_cheats` after `oot_achievements_tick(c, now);` add `hos_archipelia_tick(c, now);`; before `hos_mods_init(image);` add `hos_archipelia_start(image);` | P1 |
| `host/oot_menu.c` | in `hos_oot_menu_tick` (each menu screen's update, each frame) add `hos_archipelia_tick(c, hos_now_ns());`: the channel is read at the title, where no Link updates. `ready()` is false until a save is loaded, so the title reports `title` and nothing else reads game data | P1 |
| `gpu/vk/vk_api.h` | `enum { HOS_OPT_AP_UP = 600, HOS_OPT_AP_DOWN = 601, HOS_OPT_AP_ACTIVE = 602 };` (no MKWVK_API_VERSION bump, rule at line 138) | P3 |
| `gpu/vk/vk_replay.cpp` | in `option(id)`: `if (id == HOS_OPT_AP_DOWN) return ap::channel_take_down(); if (id == HOS_OPT_AP_ACTIVE) return ap::channel_active();` | P3 |
| `gpu/vk/vk_menu.cpp` | `menu_option_set`: `if (id == HOS_OPT_AP_UP) { ap::channel_put_up(value); return; }`; tab entry `kArchipeliaTab = 97` and page `kArchipeliaPage = 12`; draw_tabs `entry[TAB_COUNT+3]`, entry after the last regular tab and before Debug; nav (around 9308/9317) and hits (9451/10649) know the entry; page tick/draw hand-off beside `mods_tick` (10619); `ap_notice_draw` beside `draw_ach_notice`; `mods_keyboard` split into `menu_keyboard_draw/menu_keyboard_key` with parameters (Mods keeps its behaviour); `menu_text_wanted()` also true while `ap_page_text_wanted()`; fill `ApMenuHost`; existing tab tests updated | P3 |
| `host/nn_hid.c`, `host/oot_menu.c`, `gpu/vk/vk_api.h`, `gpu/vk/vk_menu.cpp` | the game's Load list in a run: `hos_archipelia_pad(&buttons)` after `mods_input`, `hos_archipelia_menu_tick(screen)`, ids 604-607, the marks' option, showing and draw lines ("Saves in a file", `docs/REBASE.md`) | I-78 |
| `gpu/vk/vk_menu_i18n.cpp`, `vk_menu_keys.h` | tab name "Archipelia"; nothing new in keys unless the tab needs a label key | P3 |
| `gpu/vk/vk_menu.h` | nothing (ap_page.h is the interface) | - |
| `nx2/build.py` | section 3 | P4 |
| `launcher/Logic/Randomizer/Ootrr.cs` | the pin (P4) | P4 |
| `launcher/Logic/Game.cs` | `Play`: env `ARCHIPELIA_OOTRR_EXE=<full path of the pinned ootrr exe>` beside `HOS_LOG_FILE` | P4 |

`host/hos_update.c` (our release feed) is the release item, not in these packages.

## 2. Interfaces

### 2a. Host game I/O (P1)

`host/archipelia/oot_gamedata.h` (P1 writes it first, verbatim):

```c
/* Archipelia: game-data helpers defined in host/hos_main.c */
#pragma once
#include <stdint.h>
#include "../hos.h"
#ifndef OOT_GAMEDATA_SLOT
#define OOT_GAMEDATA_SLOT 0x84c9e180ULL
#define OOT_EVENTMGR_SLOT 0x84c9e090ULL
#endif
uint64_t oot_singleton(Ctx *c, uint64_t slot);            /* 0 when not loaded */
uint32_t oot_murmur3(const char *text);                    /* == OOTRR murmur3_32(name, 0) */
uint64_t oot_gd_bool(Ctx *c, uint64_t mgr, uint32_t hash); /* entry address (24 bytes, value byte at +22), 0 none */
uint64_t oot_gd_int(Ctx *c, uint64_t mgr, uint32_t hash);  /* entry address (0x28 bytes, value u32 at +0x1c), 0 none */
int oot_gd_set(Ctx *c, uint64_t mgr, uint32_t hash, uint32_t value, int is_bool); /* game's setter; 1 called */
int oot_gamedata_bool(Ctx *c, uint32_t hash, int *value);
struct ApGameData;
void ap_gamedata_oot(Ctx *c, struct ApGameData *out);     /* ap_gamedata_oot.c: the real table for this tick */
```

`host/archipelia/ap_gamedata.h`:

```c
#pragma once
#include <stdint.h>
typedef struct ApGameData {
    void *self;
    int (*ready)(void *self);                          /* 1: GameDataMgr loaded and Sequence_IsLoadingBanc false */
    int (*get_bool)(void *self, uint32_t hash);        /* 1, 0, -1 no such flag */
    int (*set_bool)(void *self, uint32_t hash, int v); /* 1 when the game's setter ran */
    int64_t (*get_int)(void *self, uint32_t hash);     /* value, INT64_MIN no such Int */
    int (*set_int)(void *self, uint32_t hash, int32_t v);
    int (*collected)(void *self, uint64_t object_key); /* 1, 0, -1 table unreadable */
    int (*event_playing)(void *self);                  /* EventMgr +104 non-zero */
} ApGameData;
#define AP_HASH_LIFE 0x31ab5580u
#define AP_HASH_LOADING_BANC 0xef2b60c2u
```

`ap_gamedata_oot.c`: collected table at `mgr + 0xc58` (OOTRR's GDM+0xdc0 minus 0x168; unverified): u32 count at +0,
u64 pointer at +8 (as OOTRR's gdm.rs reads it), entries 16 bytes {u64 key, u64 flags}, collected = `flags & 0x100000000`.
Any out-of-range count (> 1<<20) or null pointer returns -1 and logs once. Object keys arrive as decimal u64 strings.

`host/archipelia/ap_link.h`:

```c
#pragma once
#include <stdint.h>
#include "../hos.h"
void hos_archipelia_tick(Ctx *c, int64_t now_ns); /* game thread, every frame: each menu screen's update (host/oot_menu.c: the title and the file select, where Link does not
                                                 update) and Link's update; one at a time, once per 4 ms */
void hos_archipelia_start(const char *image_path); /* before hos_mods_init: ap_modswitch */
```

Tick, in order: `rx_option(HOS_OPT_AP_ACTIVE, 0)` 0 means return at once; read down bytes (`rx_option(HOS_OPT_AP_DOWN,0)`,
stop at 0 or 16384 bytes this tick, lines at most `AP_WIRE_LINE_MAX`, longer lines dropped with an `I` line); dispatch
whole lines to `ap_session`; then, when `ready`, run watch (every 500 ms), deliver, deathlink; then write queued up
bytes with `rx_option_set(HOS_OPT_AP_UP, byte)`. Names the host builds: `OOTRR.AP.Recv.<k>`, `.Got.<k>`, `.Open.<k>`,
`OOTRR.AP.Pending`, `OOTRR.AP.Busy`, `OOTRR.Seed.<seed_key>`, `OOTRR.Goal.<seed_key>`, hashed with `oot_murmur3`.

Logic ported from OOTRR `client.py` (constants in seconds: POLL 1.0 for deliver, RETRY 8, NUDGE 2, TRIES 5, ASIDE 60,
CUT_OFF 120, CONFIRM 10, CRASHES 2):

- **Watch**: each location has flag hashes and object keys; found when any flag is true or any key collected, on two
  reads in a row. A found location goes into `unsent` and up as `C`; `A` removes it. Dropped flags (the client drops
  them before sending `L`): prefixes `HavePlayedGetEvent.`, `IsGet_SmallKey_GerudoFortress.`, `IsGoldSkullDead.`, and
  flags shared by more than one location.
- **Deliver**: when Got turns true, the record's tries reset and `T` goes up. Nothing asked while Pending. A record
  with Recv already set is nudged (Open again) after NUDGE. Otherwise the first record with Got false is asked
  (Recv true, Open true), retried every RETRY; after TRIES it is set aside for ASIDE. Asking a quiet record also asks
  every other quiet record not yet got. Busy set past CUT_OFF (120 s of wall time and 3600 game frames, the ticks the deliverer
  ran: a game at low fps is slow, not stuck): write Got false, Open false, Busy false (that order) on each record whose
  Got is not already true (a taken item is never offered again), `B` up. A record that waits while an event plays or the
  mod still holds a give goes up once as an `I` line saying why. A Recv flag that does not exist goes up as `M` and the record is skipped. `P 1` pauses, `Z`/`G` skip/unskip.
- **Goal**: `OOTRR.Goal.<seed_key>` true goes up as `W` until the roomfile's `goal_due` is cleared by `A 0` (see 2b).
- **DeathLink out**: Life (Int) falling from >0 to 0 sends `Y` once per death. **In**: `K` sets Life to 0 through
  `set_int` when no event plays and not loading; after 30 s without a chance, dropped; answers `k 1|0|2` (2: already 0).
- **Seed state**: `get_bool(Seed)` -1 `nomod`, 0 `unlinked`, 1 `linked`, and 2 `foreign` when the save file is not
  the room's (see "Save files and rooms" below); sent as `H` on every change, a `foreign` one with an `I` line that says
  why. `N keep` sets Got on every known record, then Seed true; `N fresh` sets Seed true. `N` is refused on a `foreign`
  file. Watch, deliver and DeathLink run on `linked` alone.

### Save files and rooms (I-66)

A save file is one of the title's files (`host/save_files.h`: a folder, `user`, `user-2`, `user-3`, with every save and
autosave of one playthrough). The game reads one file's saves at its start, so a file is chosen at the title and another
is another start. As SoH binds a save to a room (its `ApSave.cpp`), a save file is bound to one seed:

- **Where**: `<file folder>/archipelia-bound.txt` (`ap_bind.h`), beside the game's saves, never in them. Text:
  `seed=<seed key>`, `slot=`, `game=`, `room=` (the lobby's name, else the server). A seed that is no seed key is no binding.
- **When**: on the first use with a seed: a save loaded while a room is joined (the session's seed) or while a seed mod
  is on with no room (`ap_link.c`, the mod's seed, four times a second until bound). `S` carries the labels.
- **The rule** (`ap_bind_verdict`, one function for the host and the save list): with no room and no seed mod every file
  is free. Otherwise a file with no save is free (bound, or bound again, on first use); a file bound to the seed is the
  room's; a file bound to another seed is refused; an unbound file with saves (vanilla, or another randomizer) is refused,
  unless its loaded save already carries this seed's own `OOTRR.Seed.<key>` flag, which only a link to this seed sets:
  it was played with this seed before bindings existed, and is bound then.
- **Refused** means: the host reports `H foreign` and never watches, links, delivers to or kills the save, so not one of
  its flags is sent as a check (before, `N keep` could link any save and its old flags all went out). The client also
  drops a `C` that comes while the state is not `linked`. A file with a binding always shows it on its card, joined or not
  (`ap_save_card.cpp`): the Archipelia logo (`ap_logo_draw.cpp`, drawn with vectors) at the card's top right, and at its bottom
  right, taking no line, the room's name (`room=` of the binding: the lobby's name, else the server) with `seed <key>` under it.
  While a room is joined or a seed mod is on, every file that is not the room's (another room's binding, or saves made outside
  any room) is drawn in grey shades (`ap_grey.cpp`: vertex colours to luminance, each picture swapped for a greyscale copy of
  itself), its logo kept whole and in colour with a small red prohibition sign at its left, and cannot be chosen (controller, mouse); the room's own
  file and empty files stay choosable. No line of words is drawn under a card or under the list. The header names the room,
  its game, seed and slot.
- The file's saves are what `hos_save_files_has_save` sees at the start; a file bound in this run counts as having saves
  from then on, so it is never bound again to another seed in the same run.

### Saves in a file (I-78)

A file's binding is not enough: the game's own Load screen (pause menu, autoloads) lists every save of the file, and a
file used across seeds holds saves of earlier seeds. Each save (`save:/slot_00` to `slot_11`) is bound too:

- **Where**: `<file folder>/archipelia-slots.txt` (`ap_slotbind.h`), beside `archipelia-bound.txt`. One line per seeded
  save: `slot_03=<seed key> <room>`. A line with no seed key is skipped. Never inside the save (Commit replaces it whole).
- **Which save is loaded**: `host/nn_fs.c` OpenFile tells `ap_slothook.c` of each `save:` open. A read of
  `slot_NN/progress.sav` is a load of that slot; a save loaded with no such read is a new game (the run's).
- **The rule** (`ap_slotgate.c`, asked by `ap_bindgate_check`; I-79: it is asked even when the file is bound to another
  seed or holds saves made outside any room, and its verdict is the gate's, so a new game or a save of this seed in such a
  file is the room's and the file is bound to the room again; only with no slot gate does the file's binding refuse on
  its own): with no room and no seed mod every save is free. Otherwise a save recorded for this seed is the room's; one recorded for another seed is refused; an
  unrecorded save is refused too, unless the loaded save carries this seed's own `OOTRR.Seed.<key>` flag (linked): it was
  played with this seed before records existed, and is recorded then. Refused is the file's refused: `H foreign`, the `I`
  line names the slot and its seed, nothing is watched, linked or sent, `N` is refused.
- **When written**: each time the game opens a slot to write it (`want_write`), with the seed of the play the gate last
  judged (another seed's play keeps its own seed, so a save never changes seed by being saved again). A write with no
  judged play (at the title) clears the slot's line; a write of a play before its first check (a new game saves at once)
  takes the play's seed when that check comes. The file is written only when a line changes.
- **A new game links by itself** (I-79): `linked_state` in `ap_session.c`: a save that waits to be linked (`unlinked`) and
  is a new game of this play (`ap_slotgate_new_game`, the slot gate's own judgement) is linked as `fresh` at once, with no
  `N`: nothing is held to keep, so every check made in it, those before the link too, is read from its flags and sent. A
  loaded save needing the choice stays `unlinked`; the service toasts "This save needs linking" over the game.
- **The title's save list follows the gate** (I-79): `ap_file_refused` (`ap_slotbind.h`) is the one rule of whether a
  file's own binding refuses it, used by `ap_bindgate.c` and `ap_saves.cpp`. The host's slot gate reads `archipelia-slots.txt`
  through the binding's own folder, so it is on for every file the list shows: no file is greyed for its binding alone (a
  new game in it works; the save loaded decides). The old file rule holds only where the slot gate is off (tests).
- **Told in game** (I-79): when the host reports `H foreign`, the service shows a toast over the game ("This save is not
  this room's: its checks are not sent", `ap_core_events.cpp`), once each time a refused save is loaded, and a red plate (`ap_badge.cpp`, bottom left, as the title's room plate) stands for as long
  as it is played, because the toast comes while the game is still loading and is gone before the play shows (I-94); the tab says to
  load a save made in this room or start a new game, and the `I` line names the save's seed.
- **The game's Load list** (`ap_loadlist.c`, from `hos_archipelia_menu_tick` in `host/oot_menu.c`): in a run (a room
  joined, or a seed's mod on; `ap_link_run_seed`), every entry whose save was not written in the run's seed is drawn
  grey with the logo and its red sign at the entry's top right, and cannot be loaded; an entry of the run's seed gets the
  logo alone (as the save cards, I-71). Outside a run nothing is drawn or blocked.
  - *Which save an entry shows* (`ap_loadorder.h`): the list's entries are a carousel's places, one per save, sorted by
    the save's time, newest at the top; place `p` is the rank from the bottom (top = place n-1). No field of the list
    says the slot (load-trace-46, load-order-46). So when the list opens the host reads each `slot_NN/caption.sav`
    (`ap_osfs_slots_dir`), takes the save's time from it (`ap_caption.h`: six (key hash, value) pairs before the
    picture: year, month, day, hour, minute, second), sorts the saves oldest first (the same second: the lower slot is
    the older). The list pads itself with empty entries (6 places for 2, 4 or 6 saves, e2e25), drawn dark under the
    oldest save, so the saves fill the places from the top and the bottom `places - saves` places are empty (never
    marked; `ap_place_slot`, I-93). If there are more saves than places, or a time is missing, nothing is marked or
    blocked and the log says so.
  - *What it is to the run* (`ap_place_mark`): `ap_slot_verdict` over the slots file (`ap_slotgate_seeds`) and the run's
    seed: this seed's is marked; another seed's, or one with no record, is refused (an unrecorded save of this seed
    cannot be told from the list; it stays refused there).
  - *A New Game after a foreign load* (I-94): going back to the title forgets the slot in play and any slot the game read for
    it (`ap_slotgate_play`), so a second read of the loaded save's file cannot make the next new game that save.
  - *Not loadable* (`ap_loadpad.c`, one line in `host/nn_hid.c` after `mods_input`): a press of A that starts while
    the game's cursor (its focus manager, as `oot_menu.c` reads it) is on a refused entry is taken out of the buttons
    until A is let go, the system menu's cancel sound plays and the log names the slot. The game never starts that load;
    the slot gate above stays the guarantee (a click or touch the game may take is not filtered).
  - *Drawn* (`gpu/vk/archipelia/ap_load_marks.cpp`, `vk_api.h` `HOS_OPT_AP_LOAD_X`..`_COUNT`): each frame the host sends
    each entry's hit box (layout units), mark and the list's alpha; the renderer maps them on the game's grid
    (`menu_grid`) at any window size, clipped under the list's header, and fades them with the list. A box that is not
    the plate's size falls back to the plate measured at 1280 x 720 (x -1086..1095, 375 high). Refused: a flat grey
    over the whole entry, the picture too (ImGui cannot turn the game's own pixels to grey shades); then the logo.
  - The log line `archipelia: the Load list in the run of seed ...` gives each place's slot, mark and box once an
    opening. `HOS_AP_LOAD_TRACE=1` (`ap_loadtrace.c`) still logs the list's changing fields, for later layout questions.

Room file (`ap_roomfile`): `<save dir>/archipelia-<seed_key>.txt` from `hos_save_files_dir(&first)`; when that returns
NULL, `hos_game_path_a("archipelia/rooms/<seed_key>.txt")`. Text, one key per line, written to `.tmp` then renamed:
`version 1`, `unsent <id>,<id>...`, `goal_due 0|1`, `paused 0|1`, `skipped <key>,<key>...`, `crashes <n>`,
`delivering <key>|-`. A `delivering` key found at start counts a crash for that record; CRASHES reached skips it
(`I` line says so).

```c
typedef struct ApRoomFile { int goal_due, paused, crashes; char delivering[13];
    int64_t *unsent; int n_unsent; char (*skipped)[13]; int n_skipped; } ApRoomFile;
int ap_roomfile_load(const char *path, ApRoomFile *out); /* 1 read, 0 none (fresh) */
int ap_roomfile_save(const char *path, const ApRoomFile *in);
void ap_roomfile_free(ApRoomFile *f);
```

Mod switch: `<game>/archipelia/next-mod.txt` holds one folder name (`~Archipelia <seed_key>`). At start, in the
folder `hos_mods_init` indexes, every other folder whose name starts with `~Randomizer` or `~Archipelia` is renamed
with a leading `-`, the named one loses a leading `-` if it has one, and the file is deleted. Renames only, logged.

A seed's build that was cut off keeps the name it is built under, `Archipelia <seed_key>` (no `~`). At every start such a
folder gets a leading `-` (`ap_modswitch_unfinished`). Left on, its files that the room's seed has no version of were loaded:
on 2026-12-12 Jabu-Jabu's mouth led to the Bottom of the Well, as an older seed had it.

Maps and compasses of a `remove` seed (owner, 2026-12-12): `shuffle_mapcompass = remove` means the player has no dungeon
map or compass; only `startwith` gives them. The pinned OOTRR reads `remove` as "removed and their effects are always on"
(its own settings text) and its generated `Sequence/SetPouchAndStatusForGameStart.module.ainb` sets
`DungeonInfo.<dungeon>.IsGetMap` / `.IsGetCompass` of the ten dungeons and `IsGet.Item_Dungeon_Map` / `_Compass` for both
values. We run its release binary and do not fork it, so the rule is ours: the host reads the seed's setting from
`<mods>/<seed folder>/ootrr/settings.json` each time a save is loaded (`ap_seedopts`; the launcher writes it for local
`~Randomizer` seeds, the client writes it for `~Archipelia` seeds from the patch, `ap_seed_settings`, the first time it sees
the mod without one) and, for `remove`, clears those 22 flags four times a second while a save is loaded (`ap_mapcompass`,
called from `ap_link.c` with a room joined or not). A new game and a save made before the fix end alike; no map or compass
is in a `remove` seed's pool, so nothing found is taken. The in-game Randomizer page still shows OOTRR's own text for
`remove` (it comes from `settings-dump`).

### 2b. Host<->renderer channel

Ids (P3 adds to `gpu/vk/vk_api.h`): `HOS_OPT_AP_UP = 600` (host `option_set(600, byte)`, one byte 1..255 of a host
line), `HOS_OPT_AP_DOWN = 601` (host `option(601)` returns the next renderer byte, 0 none),
`HOS_OPT_AP_ACTIVE = 602` (host `option(602)`: 1 while a service session wants the host side running).
`HOS_OPT_AP_OPEN = 603` is a test hook used by hidden runs: `option_set(603, 1)`, or the pipe's `option set archipelia_open 1`, opens Triforce's menu on the Archipelia tab (ap_page_open runs as for a user); `option(603)` is 1 while the menu is open on it. A headless run (HOS_HEADLESS=1) must also set `RX_VK_SHOT_MENU=1`, or the menu is never ticked (vk_replay.cpp, the shot path).

`host/archipelia/ap_wire.h` (P1 writes first, verbatim; header-only, C99 and C++ both):

```c
#pragma once
#include <stddef.h>
#include <string.h>
#define AP_WIRE_VERSION 1
#define AP_WIRE_LINE_MAX 4096   /* bytes including '\n' */
#define AP_WIRE_FIELDS_MAX 8
#define AP_WIRE_SEP '\t'
typedef struct ApWireLine { char kind; int n; const char *field[AP_WIRE_FIELDS_MAX]; } ApWireLine;
/* split in place: line without its '\n'; kind is line[0]; fields follow, each after one '\t'. 0 malformed */
static inline int ap_wire_split(char *line, ApWireLine *out);
/* write kind, fields and '\n' into out; returns bytes written, 0 when too long or a field holds '\t', '\n' or '\0' */
static inline size_t ap_wire_format(char *out, size_t cap, char kind, int n, const char *const *field);
```

Lines, renderer to host (down). Lists inside a field are comma separated.

| Kind | Fields | Meaning |
|---|---|---|
| `S` | seed_key, version[, slot, game, room] | start a session for this seed (host loads its room file, answers `H`); the labels, sent when the slot is known, are kept with the save file's binding |
| `L` | location_id, flags, object_keys | one watched location (empty list fields allowed) |
| `F` | ids (csv) | the checks the game gave at a New Game (the seed patch's settings via ap_start_checks, minus the room's checked); the host takes it once, only after a fresh link, as unsent `C`s |
| `E` | - | end of the watch list; watching starts |
| `O` | location id, flags, keys, spare record keys, quiet, mark flag, item name | our own item at a location checked in the room: given on a spare record when the save has not done it; the mark flag (chests, the extra cows and scrubs) is then set (`ap_owed.h`) |
| `V` | negative id, spare record keys, quiet, item name | an item the server sent itself: the host allots its spare record |
| `D` | record_key, quiet 0/1 | a record to deliver, in received order |
| `A` | ids | locations the server has (0 alone = goal acknowledged) |
| `R` | - | resync: host resends `H`, every unsent `C`, `W` if goal_due |
| `K` | source | DeathLink in |
| `P` | 0/1 | pause delivery |
| `Z` / `G` | record_key | skip / unskip |
| `N` | keep/fresh | link this save to the seed |
| `X` | - | end session; room file saved |

Host to renderer (up):

| Kind | Fields | Meaning |
|---|---|---|
| `H` | version, state | state: `title` (no game data), `nomod`, `unlinked`, `linked`, `foreign` (the save file is not the room's) |
| `C` | location_id | location found |
| `W` | - | goal reached |
| `T` | record_key | record got |
| `B` | record_key | Busy cut-off applied while delivering it |
| `M` | record_key | no Recv flag for it in this mod |
| `Y` | - | Link died |
| `k` | 0/1/2 | DeathLink-in result |
| `I` | text | log line for the console |

Threading: the host side is the game thread only. `ap_channel` keeps two queues under one mutex: down bytes (service
pushes whole lines, game thread pops bytes), up lines (game thread pushes bytes, a `'\n'` completes a line, service
pops lines). `channel_reset()` on session end clears both. A session starts with `S`; the service sends nothing else
until it has seen `H`. The host never blocks; at most 16 KiB down per tick, up is unbounded but small.

```cpp
// gpu/vk/archipelia/ap_channel.h (P3 writes first, verbatim)
#pragma once
#include <string>
namespace ap {
int channel_take_down();                       // game thread: next byte 1..255, 0 none
void channel_put_up(int byte);                 // game thread
int channel_active();                          // game thread: 0/1
void channel_set_active(bool on);              // service thread
void channel_send(const std::string& line);    // service thread: one line without '\n'
bool channel_take_line(std::string& line);     // service thread: next whole host line without '\n'
void channel_reset();                          // service thread
}
```

### 2c. Client side (P2)

```cpp
// gpu/vk/archipelia/ap_service.h (P2 writes first, verbatim)
#pragma once
#include <string>
#include <vector>
namespace ap {
enum class Mode { Lobby, Server };
enum class Stage { Unavailable, Options, Browsing, Joining, Waiting, Ready, Fetching, Building, Restart,
                   Connecting, Linking, Playing, Failed };
struct LobbyRow { std::string name, url, host; int players = 0; bool lan = false; };
struct HintRow { std::string finder, receiver, item, location, entrance; bool found = false; };
struct ApSettings { Mode mode = Mode::Server; std::string server, slot, password, lobby_url, preset, settings_string;
                    bool deathlink = false, auto_connect = true; };
struct ApView {
    Stage stage = Stage::Options; std::string status, error;   // status: one line for the page header
    std::string room, slot, seed_key, game_state;               // game_state: H's state
    int checked = 0, total = 0; bool goal = false, paused = false;
    std::vector<std::string> console, notices;                  // notices: taken by the toast
    std::vector<HintRow> hints; std::vector<LobbyRow> lobbies;
    std::vector<std::string> patches;                           // Server mode .apootrr names
    std::string build_log; bool approval_needed = false;
};
bool available(const std::string& game_folder);   // false without websockets or when no pinned OOTRR is found (env ARCHIPELIA_OOTRR_EXE, else <game>/randomizer/ootrr, ap_ootrr.h)
void start(const std::string& game_folder, const std::string& mods_folder);   // once, from ap_page_boot (a reconnect is pending) or ap_page_open
void stop();                                   // DLL unload
ApView view();                                 // copy under the service mutex
std::vector<std::string> take_notices();
ApSettings settings(); void set_settings(const ApSettings& s);   // saved to settings.ini
void browse(bool on); void join(const std::string& url_or_code); void leave();
void pick_patch(const std::string& name); void connect(); void disconnect();
void build(); void link(bool keep); void say(const std::string& text);
void pause(bool on); void skip(const std::string& record_key, bool on); void deathlink(bool on);
}
```

Commands post to the service thread's queue and return at once. The service thread loop (20 ms): drain commands,
`APClient::poll()`, lobby client poll, `channel_take_line` dispatch through `ap_bridge`, publish `ApView`.

- **AP client** (`ap_client`): apclientpp `APClient(uuid, "OOTRR", uri)`, items_handling `0b101`, tags `DeathLink`
  when on. The game name is the constant `kGameName` in `ap_client.h` (one place) until the owner decides the AP game
  identity. On slot connected: `ap_slotdata` refuses a room whose slot_data has no `detect` ("not an OOTRR Archipelago
  room"); then `S seed_key`, wait `H`; `title` (no save loaded yet, the only time before one is loaded) with the patch known and `mods/~Archipelia <seed_key>` missing leads to Building at once, so no unrelated save has to be loaded to get the mod built; `nomod` (a save is loaded, the mod is not) leads to Building (patch known) or an error; `unlinked` to Linking
  (`link(keep)`); `linked`: `L` for each missing location with flags/keys from detect (after the drop rules), `E`,
  `D` for every received record, `A` for checked. Received items: `received_entries` as OOTRR (location >= 0:
  `record_key(player, location)`; -2: `record_key("start", n)`; -1: n-th `spare[item]`, else a console line).
  `record_key(parts...)` = first 12 hex of sha256 of the parts' decimal/text forms joined by `"\0"`. Quiet = record
  key in slot_data `quiet`. `C` -> LocationChecks; `W` -> StatusUpdate GOAL, then `A 0`; `Y` -> DeathLink bounce;
  DeathLink bounce in -> `K`. Reconnect -> `R`. `I` lines and PrintJSON go to the console (last 200 lines).
- **Lobby** (`lobby/`): our SoH lobby code ported (port 38290, path `/archipelia/lobby`, chunk 262144, beacon UDP
  38291), client id `triforce-archipelia`, game from `kGameName`. The seat uploads the player YAML from
  `options/opt_playeryaml` (`name`, `game`, and under the game `preset`, `settings_string`, `ootrr_plando: {}`). On
  `lobby.started`, our slot's `files[]` entry whose name ends `.apootrr` is fetched by `lobby_files` (`file.get`,
  `file.chunk` base64 at offset, `file.done`), checked against `StartedFile.sha256` and `size`, written to
  `<game>/archipelia/patches/<name>`, then Building, then connect to the room's server with the slot name.
- **Server mode**: the player copies a `.apootrr` into `<game>/archipelia/patches/` (a room on archipelago.gg lists
  it); `patches` lists them; `pick_patch` then `build`.
- **Options**: the randomizer settings are the Randomizer tab's (`gpu/vk/archipelia/rando/`, `randomizer-page.md`); the Archipelia page shows
  one summary line (the preset or Custom, the string's state) and an "Open Randomizer tab" button. The lobby join (`Core::try_join`) waits
  while the string is being made, is refused with OOTRR's words while it refuses, and sends a preset alone when the values equal one,
  else the settings string (`rando::player_options()`). `settings.ini` keys: `mode, server, slot, lobby_url, deathlink,
  reconnect` (password never written). The slot name is a row in both modes and defaults to `Link` (SoH's default); an empty name is refused at the edit and never replaces the default when `settings.ini` is read, so it cannot reach the player YAML. `seats.json`: the lobby seats as our SoH code keeps them.
- **Seed build** (`ap_build`): `CreateProcessW` without a window, the exe from `ootrr_exe()` (env `ARCHIPELIA_OOTRR_EXE`, else the launcher's install under `<game>/randomizer/ootrr/<pin>/` whose stamp matches the pin), args
  `ap-build "<patch>" "<game>/romfs" "<mods folder>" "Archipelia <seed_key>" --host nx2navi` (OOTRR refuses a "~" in the name), stdout/stderr to
  `build_log` and the host log. Exit 0: rename the folder to `~Archipelia <seed_key>` (replacing an old one), write `next-mod.txt`, stage Restart; the page offers Restart (host callback).
  After the restart the service always rejoins (resume.txt is the marker, whatever `auto_connect` is): the saved lobby seat in lobby mode,
  the saved server and slot in server mode (`archipelia: rejoining the saved lobby seat after the restart`). `auto_connect` (the
  Options row "Auto reconnect", **On by default**, as SoH's CVAR_AP_AUTO_CONNECT; `settings.ini` key `reconnect`, an old `auto_connect` key is ignored so its Off, only the old default, reads as On) governs a plain launch: `page_boot` starts the
  service when resume.txt is there or a `~Archipelia <seed_key>` folder is in the mods folder (`active_seed_key`), and `Core::init`
  rejoins when the option is on and a seat (or server and slot) is saved; the log says `reconnecting at game start ...` or
  `not reconnecting at game start: ...`. While a seed is on and no room is connected the Options page shows a "Not connected to the
  multiworld room" line with a Rejoin (lobby) or Connect (server) button, and the service gives one notice line (`Core::warn_offline`).
  Checks made while not connected: the host watch reads a set flag at its first read after the link (`ap_watch_start`), so every
  location the room lacks is reported, and `Core` keeps every check and the goal the game reported for this seed and slot (`ap_reported.h`):
  each time the slot connects, those the server lacks are sent (made while not connected, or written to a dead connection not yet noticed).
  **A lost connection comes back by itself (I-110).** Both links are tried again for as long as it takes: the Archipelago client with its own
  back-off (to 15 s), the lobby session with 1, 2, 4, 8, then 15 s (`OnClosed`, with the seat's token, after `lobby.started` too; a refusal, a
  replaced session, Leave and Cancel end it). Archipelia repeats `lobby.started` (or `room.status` "stopped") to a resumed seat, so the room
  comes back as it does after a stop. Meanwhile nothing says connected: `ApView::link_lost` and `RoomView::reconnecting` drive the plate over
  the game (red, "Connection to the room lost. Trying again", at the title and in play), the Playing and lobby pages and the panels, and one
  notice says the loss and one the return. A lobby that ends for good while its room is stopped returns to Options with the reason.
  Lobby mode rejoins the seat saved in `seats.json` (its address and lobby code, `LobbyPort::saved_seat`), not the Lobby address
  field, which holds an address alone when the code was typed on the tab. With no saved seat that has a code the resume logs
  `archipelia: cannot rejoin the lobby after the restart: ...` and stays on the Options tab.
  A seat whose room is stopped (`room.status` "stopped") is kept: the log says `the lobby room is stopped ...`, the tab says "The room is
  stopped. The host can resume it in Archipelia; you join it by yourself when it runs again.", on resume the lobby sends `room.status`
  "hosting", then `lobby.started` (Archipelia D-205), which joins the room once (no timer: the lobby pushes both). The game keeps reading the lobby port while it is in the room (`lobby_watch_`, `Core::watch_lobby`): a stopped room ends the Archipelago connection and shows the stopped sentence (`RoomView::stopped`: the Waiting page shows "The host resumes the room" with the sentence, the panel says Lobby stopped), and a resume joins once (a repeat `lobby.started` while still in that room is ignored). The Restart button and the Mods page's
  Restart now go through `hos_restart_now` (host/display.c): the window's `WM_APP + 9` when there is one, else (HOS_HEADLESS) the same
  orderly exit and relaunch at once, with the command line and environment kept (`host/hos_relaunch.c`).
- **Transport** (`net/`): our own WebSocket client behind `WsConn` (no WinHTTP). One detached worker thread per
  connection owns the socket and the TLS context; `WsConn::send` queues and wakes it, the destructor sets the abort event,
  which ends the worker's connect, read or wait at once (Cancel never waits for a silent server). Winsock TCP for ws://;
  for wss:// Schannel through SSPI with the host as SNI, then the chain checked against the system store
  (`CertVerifyCertificateChainPolicy`, SSL policy). The certificate decision is the one WinHTTP's attempts made: a
  `pin_sha256` must match (else `tls-certificate-rejected`); else the system store; else the TOFU callback the page
  answers (no callback: "the server's certificate was refused"). A TLS handshake failure never names the certificate,
  so the lobby's ws:// fallback still runs for a plain server. The handshake (RFC 6455) checks Sec-WebSocket-Accept and
  offers `permessage-deflate; client_max_window_bits`; the server's parameters are taken as given. The open line logs
  `archipelia: socket: <address> open in N ms (permessage-deflate on)`, or `(permessage-deflate off: the server
  declined)`. Deflate (RFC 7692, `net/ws_deflate`, miniz): every message the server compresses is inflated, whatever its
  window. miniz deflates with a 15-bit window only, so when the server asks for a smaller client window (Python
  websockets, Archipelago's MultiServer, asks for 12 bits) a message is compressed alone, from a reset stream, only when
  it is no longer than that window; longer ones go plain (RSV1 clear), which the RFC allows. A ping goes out after 10 s of
  silence, and the connection is taken as lost after 25 s (I-110: a server that is gone without closing shows within half a minute).
  `net/wswrap.hpp` defines `_WSWRAP_HPP`, `WSWRAP_VERSION 10200`, `WSWRAP_SEND_EXCEPTIONS`, and `wswrap::WS` with
  the constructor `(uri, onopen, onclose, onmessage(const std::string&), onerror(const std::string&), const
  std::string& cert_store)`, `send(const std::string&)` (throws when not open), `poll()` (runs queued callbacks on the
  caller), `get_ok_connect_interval()`. The constructor throws on a bad URI or immediate failure (apclientpp then tries
  `wss://`).

### 2d. Menu tab (P3)

```cpp
// gpu/vk/archipelia/ap_page.h (P3 writes first, verbatim)
#pragma once
#include <string>
#include "../vk_ui.h"
namespace ap {
struct Kbd { int row = 0, col = 0; bool open = false; };
enum { KEY_NONE = 0, KEY_SPACE = -1, KEY_DELETE = -2, KEY_CLEAR = -3, KEY_ACTION = -4 };
struct MenuHost {
    void (*keyboard_draw)(ui::Ctx& c, Kbd& k, const char* action_label); // the Mods keyboard, last wide key renamed
    int  (*keyboard_key)(Kbd& k, const bool* press, bool mouse, int mx, int my); // a char, or a KEY_* value
    std::string (*take_typed)();     // typed/pasted characters since last call (HOS_OPT_TEXT_CHAR)
    void (*restart)();               // the menu's Restart (save, cache, orderly end, WM_APP+9)
    void (*sound)(int which);        // 0 move, 1 accept, 2 back
    std::string game_folder, mods_folder;
};
struct Input { const bool* press; bool tab_left, tab_right, mouse, moved; int mx, my; }; // press as mods_tick's
void page_set_host(const MenuHost* h);   // once, at menu init
void page_boot();                         // game start (menu_init): starts the service when resume.txt is there
void page_open();                         // tab chosen: starts the service if needed
bool page_tick(const Input& in);          // true when something changed (redraw)
void page_draw(ui::Ctx& c);
bool page_text_wanted();                  // ORed into menu_text_wanted()
void notice_draw(ui::Ctx& c);             // toasts from take_notices()
}
```

Screens. The Ready stage is a status line, not a switch: the lobby session sends `ready` by itself once approved and uploaded (as SoH does). Lobby mode: Options -> Join (LAN list + URL/code) -> Waiting for host approval -> Ready -> Fetching/Building
-> Restart -> Playing. Server mode: Options -> Patch pick -> Building -> Restart -> Connect -> Playing. Linking shows
two buttons (keep progress / fresh). Playing: status line (room, slot, checked/total, game state), console with a
say box, hints list read only (status changes deferred), Pause, Skip on a stuck record, DeathLink toggle. Linux and no
OOTRR exe: one line "not available yet" (as the Mods page). Text fields use `Kbd` and `take_typed`.

## 3. Third-party libraries and build

| Library | Licence | Version | Use |
|---|---|---|---|
| apclientpp | MIT | commit 7f33a3849887983378258c2fe8fc3887f687c430 | AP protocol client, header-only |
| nlohmann/json | MIT | v3.11.3 | JSON for apclientpp, slot_data, lobby messages |
| miniz | MIT | 3.1.2 | the WebSocket's permessage-deflate (`net/ws_deflate.cpp`) |
| Windows Winsock (ws2_32), Schannel (secur32), BCrypt, crypt32 | system | - | sockets, TLS, SHA-256, certificates, LAN beacon |

All three are GPL-3.0 compatible; notices in `third_party/ARCHIPELIA_NOTICES.txt` and shipped with the release. Not used:
wswrap, websocketpp, asio, OpenSSL, WinHTTP, valijson (`AP_NO_SCHEMA`). The headers are vendored as files (code, from their
GitHub repositories at the pinned revisions; P4 checks each file's sha256 into the notices file).

`nx2/build.py` (P4):
- host sources: also `host/archipelia/*.c` (the listdir at line 1964), and the `host_deps` hash (line 2063) covers
  that folder.
- `vk_sources()`: also `os.walk(gpu/vk/archipelia)` `.cpp` files.
- archipelia renderer sources get `-Ithird_party/apclientpp -Ithird_party/nlohmann/include -Ithird_party/miniz
  -Igpu/vk/archipelia/net -DAP_NO_SCHEMA` (C++20 as the rest); `ap_page.cpp`, `ap_screen_*.cpp`, `ap_notice.cpp` join
  `imgui_users`.
- `third_party/miniz/miniz.c` is one more C job of the renderer (as zstd's), with `-DMINIZ_NO_ZLIB_COMPATIBLE_NAMES
  -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS` (the defines `ws_deflate.cpp` sets before its include).
- renderer link (Windows): add `-lbcrypt -lcrypt32 -lws2_32 -lsecur32` (`AP_LIBS`). Linux: the archipelia sources build; `available()` is
  false (net files compile to a stub that reports "not available yet" through `#ifdef _WIN32` inside ws_conn.cpp; ws_target.cpp compiles to nothing there).

## 4. Tests without a dump

Each driver `tests/test_archipelia_*.py` follows `tests/test_achievements.py` (`RUN_ALL_ARGS = ["--cc","gcc","--cxx",
"g++"]`, compiles its fixtures, runs them, exits non-zero on failure).

- **host** (P1): `host_logic_test.c` builds `ap_watch/ap_deliver/ap_deathlink/ap_roomfile/ap_session` with
  `fake_gamedata.c` (hash table of Bools/Ints, a set of collected keys, settable `ready`/`event_playing`, a fake ns
  clock the test advances). Covers: two-read confirmation; each Deliverer rule with exact RETRY/NUDGE/TRIES/ASIDE/
  CUT_OFF timing; quiet group; `M`; pause/skip; goal; DeathLink out once per death and in with the 30 s drop; room file
  round trip and crash counting; `S` -> `H` state for -1/0/1 seed flag; `N keep` order.
- **wire** (P1): the same vectors through `wire_test.c` (gcc) and `wire_test.cpp` (g++): split/format round trip,
  4096 limit, tab/newline refusal, empty fields.
- **client** (P2): `client_test.cpp`: `record_key` against vectors the driver computes with Python's `hashlib` at run
  time (no hand-typed hashes); `received_entries` for -2/-1/>=0 and spare overflow; slot_data parse and the `detect`
  refusal; `ap_bridge` from scripted APClient events to the exact down lines and back; player YAML text.
- **lobby** (P2): `lobby_test.cpp` runs our lobby session against the lobby-protocol JSON fixtures
  (`X:/archipelia/packages/lobby-protocol`, path given by env `ARCHIPELIA_PROTOCOL_DIR`; the driver skips with one line
  when unset) and `lobby_files` (chunks out of order, sha mismatch, size mismatch).
- **manual integration** (P2, checker runs it on request): `ap_server_smoke.py` starts the installed
  `ArchipelagoServer.exe` (`--server <path>`; a `.py` path runs a checkout's `MultiServer.py`; compilers default to the
  llvm-mingw clang, else gcc) on a seed generated from the pinned OOTRR apworld and a dummy second slot, drives the client test
  binary through connect/items/checks/goal; the Archipelia fake server (`createFakeServer`, node) for a full lobby
  run including `file.get` of the `.apootrr`.

Needs the dump later (owner's build, hidden run): the collected table at `mgr+0xc58` and its layout; OOTRR's AP mod
(`ap-build`) loading in Triforce and its mailbox answering; DeathLink-in through the Int setter; the mod switch with
the launcher's `~Randomizer` folders; the tab in the real menu; one full seed end to end.

## 5. Work packages

Shared headers first, verbatim from this doc, as each package's first commit: P1 `host/archipelia/ap_wire.h`,
`oot_gamedata.h`, `ap_gamedata.h`, `ap_link.h`; P2 `gpu/vk/archipelia/ap_service.h`; P3 `ap_channel.h`, `ap_page.h`
and the three ids in `vk_api.h`. Each package may copy the other packages' headers from this doc into its worktree
to compile against; they merge identical.

**P1 host game I/O.** Files: `host/archipelia/*`, `tests/archipelia/{fake_gamedata.*,host_logic_test.c,wire_test.*}`,
`tests/test_archipelia_host.py`, `tests/test_archipelia_wire.py`, the `hos_main.c` edits. May stub: nothing in logic;
`ap_gamedata_oot.c`'s collected table is written as specified and marked unverified in a comment. Acceptance: host and
wire tests pass; `hos_main.c` diff is only the six `static` removals, one include and two calls, all marked; with
`HOS_OPT_AP_ACTIVE` 0 the tick does one option call and returns.

**P2 AP and lobby client.** Files: `gpu/vk/archipelia/` except P3's, `net/`, `lobby/`, `options/`,
`tests/archipelia/{client_test.cpp,lobby_test.cpp,ap_server_smoke.py}`, the two drivers. May stub: `ap_channel` (a
queue in the test), the preset list (`load_presets` finds no exe until P4 pins one, so none are offered). Acceptance:
client and lobby tests pass; ported files' provenance checked and noted in the commit; no file from
`Network/Archipelago/`; `ap_service.h` unchanged from this doc.

**P3 menu tab and vk_api channel.** Files: `ap_channel.*`, `ap_page.*`, `ap_screen_*.cpp`, `ap_notice.cpp`,
`ap_text.*`, the `vk_api.h`, `vk_replay.cpp`, `vk_menu.cpp`, `vk_menu_i18n.cpp` edits. May stub: the service
(`ap_service.h` functions returning a scripted `ApView`, in a file the P3 worktree does not commit). Acceptance: the
tab sits before Debug without shifting `TAB_COUNT`/`TAB_MOTION`; existing menu tests updated and passing; Mods'
keyboard behaves as before; every Triforce edit marked.

**P4 build integration and OOTRR pin.** Files: `nx2/build.py`, `third_party/apclientpp/*`, `third_party/nlohmann/*`,
`third_party/ARCHIPELIA_NOTICES.txt`, `launcher/Logic/Randomizer/Ootrr.cs`, `launcher/Logic/Game.cs`. The pin: the
newest OOTRR release (nightly allowed) whose exe has `ap-build` and `ap-bridge` and accepts `--host nx2navi`; set
`Version`, `Repo` and each `OotrrFile(Name, Size, Sha256)` from the downloaded assets (sha256sum of the file on disk;
never typed from memory or guessed); record the release URL in the commit message.
May stub: nothing. Acceptance: a full build with the archipelia sources present links on Windows and Linux (checker);
the launcher test for the pin passes; `ARCHIPELIA_OOTRR_EXE` set in `Play`.

Merge order: P1, P3, P2, P4 (P4 last turns the sources on in the build; before it the files are not compiled).

## 6. Asks for the Archipelia lead

1. Accept client id `triforce-archipelia` and add a registry client entry (trust `github-attestation`, repo
   `drizztdourden08/triforce-archipelia`, release workflow and refs as we publish them) and a game entry once the owner names
   the AP game (today `OOTRR`, module `oot_remake`/`ootrr` to confirm).
2. Confirm that `room-files.ts` (`OUTPUT_SLOT`, `SKIPPED_OUTPUT`) passes each slot's `.apootrr` through
   `lobby.started.slots[].files`, and that our slot's own file is visible to our seat only (or say how it is scoped).
3. Server-side generation with OOTRR's apworld: it runs `ootrr.exe` for a custom settings string; the lobby host
   needs the pinned OOTRR (version from our `Ootrr.cs`).
4. Accept our release's world proof (`WorldProof`) for this client.
