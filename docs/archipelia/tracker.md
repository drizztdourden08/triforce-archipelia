# Tracker tab

Status: first cut on `feat/tracker-tab`. An in-game Tracker tab beside the game's own Key Items, Threads of Time and Map
pages: every location of the seed, whether it is checked, reachable now (Available) or not yet (Locked), and what is
there for whom. Live: it follows checks and received items as they happen. Works for the local randomizer (an OOTRR seed
made on the Randomizer tab) and for Archipelago or Archipelia multiworld rooms.

## Owner rules for this tab

- **The game's own UI, not a copy of it.** Menu frames, tab bar, fonts, item and location icons, buttons and prompts are
  the game's, read at run time from the owner's own dump (romfs layouts and textures: `vk_game_tex.h`, `vk_imgui.cpp`),
  never shipped, never downloaded. Nothing the game already has is rebuilt.
- **New graphics only where the game has nothing to reuse**, each listed below with the reason.
- **The mockups are a layout reference only** (`C:/Users/drizz/.coord/triforce-tracker-mockups/triforce-tracker-*.png`):
  what goes where (the tab strip with L and R, the filter column, the grouped rows, the header counts, the button
  prompts). Their parchment art, frames, colours and icons are not copied; the look is the game's.

### New graphics we draw (none shipped as files)

| What | Why the game has nothing to reuse |
| --- | --- |
| The Live mark in the header: the UI layer's diamond (`ui::diamond`, as the menu's own markers), breathing with the cursor's pulse | The game has no "live" state indicator |
| A row's access mark: a gold diamond (Available), a dim one (Locked), a check drawn with two lines (Checked) | Kept as plain marks until the game's own are found in its archives; replaced by its icons in cut 2 if its layouts carry them |
| (later, sphere view) a progress ring around a sphere's count | No ring or gauge in the game's menus fits a count of N; not drawn in the first cut (the heading shows "checked / total") |

Everything else (plates, the tab plate behind the chosen tab, separators, the cursor, the guides band and its button
icons, the fonts, the item icons) is the game's.

### Icons

The rows show the game's own icons, read from the owner's romfs at run time (`trk_icons.cpp`): `UI/Tex/Icon/<name>.bntx.zs`
(zstd with the game's dictionary, a BNTX holding the one picture), unpacked through `ui::game_files`, decoded by
`vk_game_tex.h` as the menu's skin, kept at 128 px at most, in memory only, each read once on a thread of its own the first
time a row asks for it and made an ImGui texture on the menu's thread the frame after.

- **Items**: `trk_icon_names.cpp` names the icon of each OOTRR item, from OOTRR's `data/items.json` (its actor names are the
  game's icon names: `Item_Hookshot`, `Weapon_Shield_Mirror`, `Armor_Child_Mask_Keaton`...). A progressive item shows its
  first step; counted items (`Bombs (10)`, `Rupees (20)`) their family's; a shop's `Buy X` the thing sold; dungeon items the
  game's generic key, boss key, map and compass. Drawn at the left of the item's value plate, for the items of players on our
  game, ours and others' (another game's item is its own, whatever its name; the room tells each player's game).
- **Location kinds**: a Gold Skulltula location shows the game's token icon (`Item_Token_Gold`), a Deku Scrub the scrub's
  seed (`Item_ScrubBusinessSeed`), before the location's name. The folder has nothing for chests, pots or cows.
- **The menu's own**: the folder has no picture of the Spiritual Stones, the medallions, the songs and the hearts; the menus'
  archive does (`UI/Layout2Archive/Common`), and the menu's skin loads them (`vk_game_tex.h` `make_skin`). They are named
  `menu:<texture>` in `trk_icon_names.cpp`: `DataFileImportantIcon_00` to `_08`, `OcarinaMelodyIcon_00` to `_12`,
  `CollectHeartBase_00` (Heart Container), `MapIconCollectHeartPiece_00` (Piece of Heart), `HeartW_00_ASTC4x4` (a recovery heart).
- **None of ours**: an item or a kind neither has a picture for (ice traps, magic jars, silver rupees, other games' items)
  shows its name only. No new art is drawn for them.
- A picture in another format than BC4 or ASTC 4x4 (`vk_game_tex.h` decodes those two) is left out the same way.

## Where it lives: our overlay over the game's panel, not a page of the game's panel

The game's panel (Minus opens it; Key Items, Threads of Time, Map; L and R between them) is the game's own recompiled
screen and its layout archive. A real fourth page in it would need a new screen class and new layout panes inside the guest:
patching game code and data, which no part of the port does today and which would be a workaround on our side.

What the port already supports, without a workaround, is **our page drawn over a game screen as one of its tabs**: the
game's Options screen gets our option tabs that way (host/oot_menu.c tells the renderer each frame that the screen runs,
`HOS_OPT_GAME_OPTIONS`; vk_menu.cpp draws its tabs over the game's header and takes L and R from the game's own tab;
nn_hid.c gives the game no input while ours shows and taps B when Back leaves ours). The panel is already tracked the same
way (host/oot_menu.c `panel_page`: 0 Key Items, 1 Threads of Time, 2 Map, from the screens' vtables).
The names in the header follow the game's: Key Items shows ??? while that page is locked, and other languages have their own.
host/archipelia/ap_panel_names.c reads them twice a second from the panel's frame screen (vtable 0x84c08aa0): +0x30 is the
head of its list of parts (links at part +0x48), the parts Pa_Category_00 to 02 are found by their name (+0x78), and in each the
pane T_Text_00 is found by its name and holds the shown text's pointer 0x18 before its name slot. Every step is checked by name
and text; a miss sends no name. The names reach the renderer as chunks of HOS_OPT_AP_PANEL's value with bit 30 set
(`tracker/trk_panel_names.h`, `panel_name(tab)`; the English names until the host gives any).

So the Tracker is a page of our menu layer, opened from the panel:

1. host/oot_menu.c tells the renderer each frame which panel page runs: `HOS_OPT_AP_PANEL` (608) = page + 1
   (`tracker/trk_panel.h` keeps it, fresh for 250 ms). The Map page is told once the Key Items and Threads screens have
   not run for 3 updates of the panel's frame screen (counted in updates, not time; `map_page`, the mouse's, still waits 200 ms).
   The panel's frame screen (`PANEL_FRAME_VTABLE`) runs every frame on every page and between pages, so the host also says
   each frame it runs (not while the + menu runs): bit 2 of `HOS_OPT_AP_PANEL`'s value, 4 alone or with the page in bits 0-1
   (page + 1; 0 keeps the page as it was; bit 30 stays the name chunks). The fades follow the frame screen, the page follows
   the pages, so a page change (Threads of Time to Map) neither fades our header nor shows the game's names through. **Linux opens the Tracker from Map with R as Windows does**: the game's builds on both run the file's first half
   (`#if !defined(HOS_OOT_MENU_NO_MOUSE)`, Linux through `host/posix/windows.h`; tests/test_oot_menu_linux_half.py: "the
   game's builds, Linux's too, have the first half"), and nothing on the way (vk_menu.cpp, nn_hid.c) is per system. The
   file's second half, which names Key Items and Threads of Time only, is the tests' build (`-DHOS_OOT_MENU_NO_MOUSE`).
2. vk_menu.cpp: while the panel shows, R on the Map page (L on Key Items) opens the Tracker page (`kTrackerPage`), drawn
   over the panel with the panel's page names across the top and Tracker chosen (`trk_draw_tabs.cpp`).
   The header is the pause panel's own, the same on all four pages: its band (`MenuHeader_00`), the four names on the + menu's
   four-tab spacing (x -690, -230, 230, 690), the chosen one on its plate (`MenuHeaderSelect_00..03`, one per position, the
   minus panel's brown), L and R at +-990. A tab change drops the old plate at once and fades the new one in over 150 ms, as the
   game does, also to and from the Tracker, timed from the change itself (`panel_turned`), however late the next frame is drawn. The background is the Key Items page's (`MenuOpenBg_00` mirrored, over the whole
   window: `trk_backdrop.cpp`). The textures are made into the skin at run time from the owner's game files
   (`trk_panel_skin.h`, `panel_band`, `panel_tab_0..3`, `panel_bg`); one missing falls back to the options' banner and column.
   The page's live line starts 280 units down and stays within 1260 of the middle, clear of the band's curls at the sides. L or R on the
   Tracker, or a click on one of the game's names, closes it and the panel steps to the page asked: L the Map, R Key Items, a
   click the page clicked, whichever page is under the Tracker (the page under it is the one it was opened from; opened by
   a click it is any of the three). The renderer says the page it waits for (`HOS_OPT_AP_GOTO` (617) read as an option: the page
   + 1, 0 none; `trk_panel.cpp` `panel_goto`, `panel_leaving`) and keeps the Tracker up, empty, with that page's name already
   chosen, so the pages between are not seen (read by the host, bits 0-1 are the page waited for + 1, bits 2-3 the page running + 1); `host/archipelia/ap_panelstep.c` gives the game the L or R at its own reads of the
   pad (one a page, the next once the page has settled), whether or not the mouse is in the window. After 3 s it closes anyway.
   **Sounds**: the game's page-turn sounds (`HOS_MENU_SOUND_TAB_LEFT` and `TAB_RIGHT`, through `mods_sound`, so a Menu sounds row of
   0 is silent) are asked for where the game does not sound them itself: opening the Tracker (R on Map right, L on Key Items
   left, a click on its name right) and leaving it toward the page already under it (L left, R right, a click left, as the
   Tracker is after the three). When the host steps the game's pages the game sounds each of its own turns, and Back is the
   game's own close: none of ours. The open and close of the menu add no sound of their own (`tick_sound_done`).
   **While the Tracker is shut and the panel runs**, our header is drawn over the game's (`vk_menu.cpp` `draw_panel_header`,
   from `showing_now`/`draw_overlays` and `menu_record_image`, as `draw_game_tab` does for the options): the four names of
   `kTabNames` with the panel's running page chosen (`trk_draw_tabs.cpp` `draw_tabs(c, s, sel)`, called through
   `panel_header_draw`, `trk_panel_draw.cpp`), so "Tracker" is seen as the page after Map. It is drawn on the game's grid
   (`pages_column`, `put_on_grid`), exactly over the game's header in every picture shape, with the game's own fade in two
   parts (`panel_fade`, `fade_of`): our band comes up with the game's, opaque 35 ms after the panel's first frame, and our
   names, L and R come in on it from 30 ms to 230 ms as the game's three do; the chosen plate goes with the band's alpha
   (and its own 150 ms fade on a page change). Out 60 ms after the frame screen's last frame, 150 ms long, both together; only
   while the panel ran within the last 250 ms. These times count once the game has shown a few frames without the panel
   (`panel_frame`): in a hitch nothing changes. Clicks on it are
   the host's (host/oot_menu.c, the panel's tab bar, in layout units: Key Items -920 to -460, Threads of Time -460 to 0, Map 0 to
   460, Tracker 460 to 920, L -1100 to -920, R 920 to 1100, y 880 to 1080): a name steps the panel there (`tab_goal`); the
   Tracker's name is told to the menu (`HOS_OPT_AP_GOTO` set to 1, `panel_open_ask`), which opens the Tracker at once from the page
   that runs, not stepping through the Map. Our band is opaque and 690 units tall, 32 more than the game's, so it covers
   the game's names, its L and R and the whole of its own chosen plate, which hangs a few units under the game's band.
3. While it shows the game gets no input (the menu's rule). Back (B, a key, the mouse) closes it and the pause menu too:
   the renderer says it was left with Back (`HOS_OPT_AP_PANEL` read as an option: bit 0 the Tracker is open, bit 3 left with Back)
   and nn_hid.c `mods_input` gives the game a B of its own, 80 ms, after the player's was taken out: one still held never hides it. The
   panel gone, the Tracker goes with it.

Input is the game's own, as the host hands it over (nn_hid.c `mods_input`, the Mods screen's path): the buttons the game
would be given after the bindings, so a pad, the keys and the control bridge's `press` (and recordings) all reach the Tracker
alike. The host tells the renderer the presses through `HOS_OPT_MODS_PRESS` (L, R, X, Y, ZL, ZR, the D-pad, A, B) and
gives the game none while the Tracker is open. The L on Key Items or the R on Map that opens it is told the same way and kept
from the game until it is let go, so the game does not turn its page under the Tracker. The renderer reads
`HOS_OPT_AP_PANEL` as bit 0 the Tracker open, the rest the panel's page + 1. Keyboard and mouse keep their own paths in
vk_menu.cpp. A hidden test drives it with `press` (L or R on the panel, then D-pad, X, Y, B). One press opens it and the next
L or R closes it. Headless, `RX_VK_SHOT_MENU=1` draws it into the control bridge's `shot` and the periodic shots; without it
a shot has the game's picture only. The log says `the Tracker opened` and `closed` (with the panel's page), its view and
filter as they change, and the logic export's start, end or failure.

## Data sources

| Need | Archipelago / Archipelia | Local randomizer |
| --- | --- | --- |
| Settings and seed | the room's `.apootrr` patch (`settings`, `seed`): the one picked, else the one in `paths.patches` with the room's seed key (`seed_patch_file`; a reconnect at game start picks none) | `<mods>/~Randomizer <seed>/triforce_rando.json` (`settings`, `seed`) |
| Location list, regions, logic | OOTRR's own world bundle: `ootrr ap-export --settings <s> --out <file> --seed <seed>` (the pinned exe, cached under `<archipelia>/tracker/`) | the same |
| Item at each location, for whom | patch `placements` (own items) and `foreign` (`item`, `player`, `progression`) | `spoiler.txt`, its `Placement of N locations` lines |
| AP location ids | patch `location_ids` (name to id) | none needed |
| Checked | the server's checked set at slot connect plus `on_checked` (the bridge's A lines) | the game's flags: the bundle's `free[].flags/keys` read in the save in play by the local watch (below) |
| Items held | received items (`on_items`, names from the data package) plus our own items of the checked locations: the room never sends those (`kItemsHandling`), `trk_store.h` `held_all` | start items plus the items of the checked locations |

Start items are never counted twice. The bundle's `world.start` is the OOTRR settings' starting items: built into the seed,
added by the search itself (`explore`, as logic.py), and never sent by the server. A room's `start_inventory` is another
list: the apworld refuses OOTRR's own start items there (`__init__.py`, "use the starting items of the OOTRR settings") and
pushes it as precollected, which the server sends as received items (location -2), so it reaches the held items once,
through `on_items`.

The bundle (`format: ootrr-ap-bundle`) is the one OOTRR's apworld itself carries per preset: `world` (items, regions,
exits, locations, compiled rules, goal, start, root), `free` (the shuffled locations, with their detect flags), `fixed`.
It is made by the pinned exe from the settings string, so the tracker uses exactly the logic the seed was generated with.

### Without a room (an Archipelago seed, the room not reachable)

The Tracker lists the Archipelago seed the game runs even when the lobby or the room cannot be reached (`local_open`, the menu
opening the page; `trk_feed.cpp` `open_offline`). The seed is the `~Archipelia <seed key>` folder switched on in the mods
folder (`active_seed_key`, `ap_build.h`); a local `~Randomizer` seed there wins, as before. From it:

| Need | Read from |
| --- | --- |
| Locations, items, settings, seed | the seed's patch `<archipelia>/patches/<seed key>.apootrr` (`seed_patch_file`, the file the room's connect picks: by key), through `read_patch`, then the same logic export as in a room (`trk_offline.cpp` finds the seed and the patch) |
| Checked | the save in play, by the local watch (above): the bundle's detect flags, `set_checked_names`; the room's checked set replaces it when the room connects |
| Items held | `<archipelia>/tracker/runs/<seed key>/received.txt` (`trk_received.cpp`): the names of the items the room sent, in its order, written whole (to `.tmp`, renamed) each time a room's items arrive (`ap_items`). The host keeps only hashed delivery records and the room file only unsent ids, so there is nothing else on disk that names them |

The received file is `received-items 1`, `count N`, then N names. A missing file, a wrong header, a count that is not the
lines', or an empty file reads as no items, never an error. The page says why in its status line (`Store::set_standing`,
kept over every recompute until the list is replaced): "Not connected to the room: showing what this PC knows." With no
`~Archipelia` folder it says "No seed is switched on: make or pick one on the Randomizer tab."; with the folder and no
usable patch it names the seed and the patches folder ("The seed ... is switched on in the mods folder, but its patch (...)
is not in ...", or "cannot be used" when the file is there and is not that seed's patch).

When the room connects, `ap_connected` replaces all of it. If the room's seed is the one already listed
(`Store::begin(..., carry)`), the rows' access, spheres and the held items stay until the recompute and the server's items
list (index 0, which replaces, never adds to, the list) arrive, so there is no empty or unknown list in between and no
doubled item; another seed's list starts clean. The watch is closed (the room's checked set is the truth).

### Local live checks: the local watch

A local seed has no room, so the save in play says what is checked, read the way the room's watch reads it. Once the
seed's world is exported, `trk_watch.cpp` turns the bundle's `free[]` detect flags and keys into the room's own detect list
(`parse_slot_data` with our row indexes for ids, so the same drop rules, then `add_extra_detect`) and sends it down a
channel of its own (`HOS_OPT_AP_TRK_DOWN/UP/ACTIVE`, 609 to 611; the room's channel belongs to the service session). The
host half (`host/archipelia/ap_trkwatch.c`, pumped by `ap_trklink.c` from the tick) reads each location twice a second
with the room watch's own read (`ap_watch_location_now`: a flag set, a counter above zero, or an object key collected) and
sends up `C` (set) and `U` (clear again, another save loaded) once a change reads the same twice; nothing of a room session
(binding, delivery, room file) runs for it. The store gets the whole checked set by name (`set_checked_names`), and the
sweep recomputes. A local seed writes no seed marker into the save, so the watch reads whatever save is in play: a save of
another seed shows that save's flags.

## Availability

`trk_search.cpp` ports the apworld's `logic.py` (`World`, `ev`/`value`, `Search`, `explore`, `Bundle.sweep`; MIT,
OOTRR): reach regions per age from the root, open exits and locations whose compiled rule holds with the items held, time
of day per region. A location is

- **Checked**: in the checked set;
- **Available**: not checked, and `loc_access` holds after a sweep with the items held now. A made check in a region the sweep
  does not reach shows that the player got there anyway (a trick the logic does not count), so the region is entered too, at the one
  age that can have made the check, and what is there or beyond is judged from it (`trk_proven.cpp`);
- **Locked**: not checked and not reachable now;
- **Unknown**: the bundle is not there yet (OOTRR missing, the export failed): shown under All only, the header says why.

**Spheres** (the sphere view): sweep from the start items, collecting the own items at each newly reached location, one
sphere at a time (the playthrough's definition). In multiworld only our own world's items are known, so a location that
needs another player's item gets no sphere and sits under "Needs items from other worlds".

## UI structure

Layout (from the mockups' placement only): the panel's tab strip across the top (L, Key Items, Threads of Time, Map,
Tracker, R), the header line under it at the right (Live dot, "updated Ns ago", Available N, Checked X/Total), the filter
column at the left (Available, Locked, Checked, All; then Group by: Region, Sphere; then the legend), the grouped rows in the middle
(a heading per group with its checked count, then rows: location name, the item's name and its player's name on a value
plate; "-" when the item is not known), the guides band at the bottom (Y Filter, X Group, B Back; L and R tabs).

Input: L and R tabs, Y next filter, X next grouping, **A the layout (List or Cards)**, B back; Up and Down move the cursor,
the right stick and the wheel scroll; the mouse points rows and filters and clicks them; keys as the menu binds the Switch's
buttons. A does nothing else here, and a mouse click (which may arrive as A) never switches the layout: the mouse has the
List and Cards plates in the live line (the left column is full: Filter, Group by and the legend).

### Cards

A second layout of the same sections (owner, 2026-12-12: "a toggle on a button to switch into card mode to view everything,
with the icon/graphics being prominent"). Same filter, grouping and headings (name, checked / total); under a heading the
section's locations are a grid of 3 to 8 cards (5 on a 16:9 screen), each on the value plate (orange for a progression item,
dark for the others, dimmed when checked) with:

- the item's picture, over half the card's height, centred at the top (`trk_picture.cpp`): the game's icon of the item; where
  the game has none (ice traps, magic jars, other games' items) the icon of the location's kind when it
  has one (Gold Skulltula, Deku Scrub); else an emblem drawn with the UI's helpers: a diamond outline with the item's first
  letter, or a question mark when the item is not known. A picture that cannot be read falls through the same way;
- the item's name (a long one smaller), the location's name (up to two lines), the player's name when the item is another player's;
- the status mark in the top right corner on a small dark disc (`mark`, as the rows and the legend).

Text is `kInk` or `kSoft` on a dark plate and `kValueOnInk` on the orange one. Icons are read at 256 px for cards (rows keep
128), only for the cards on screen: 256 KB each, 8 to 16 MB for the ones seen in a session, sharp up to 4K.

Cursor: Up and Down move a grid row, Left and Right a card, crossing from a section's last card to the next section's first;
page jumps, Home, End, the stick (a grid row a tick), the wheel (a grid row a notch) and the pointer work as in the list. The
cursor is the same location in both layouts and after a filter or grouping change, and stays in view; a list that gets
shorter never stays scrolled past its end. The layout is kept while the game runs.

### Legend

Under Group by in the left column (`trk_legend.cpp`), always on screen (owner, 2026-12-12): the three status marks, each with
its meaning in the colour its rows' names have (gold diamond "Can be reached now", dim diamond "Not reachable yet", check
"Already checked"), then the two item plates (orange "Progress item", dark "Other item"). The list draws its marks and name
colours with the same two functions (`mark`, `name_ink`), so the legend cannot differ from the rows.

There is no map view: it was built and taken out (owner, 2026-12-12: no use as it was).

### Hidden items

What lies under a check that is not made yet is hidden (owner, 2026-12-12): no name ("?"), icon, player or progress plate, in the
list and in the cards; a check already made shows its item. They show while L3 (the left stick's click, the host's
`HOS_MODS_HELD_LS`) or I is held, and always with "Always shown" on: the first of the page's options in the left column, above
"On screen" (`trk_items_shown.cpp`; `tracker_always_show_items` in `triforce_options.ini`, off by default).

### Shown names

OOTRR keeps the N64 game's location names, and a few tell of something the remake does not have. `trk_shown_name.cpp` lists
those, and the list, the cards and the sort by name write the corrected one. `Loc::name` stays the room's name everywhere else
(the rule, the data package, the `!hint_location` command). An entry is added only once its chest was walked to in the remake.

| OOTRR's name | Shown | Why |
|---|---|---|
| Bottom of the Well Front Center Bombable Chest | ... Front Center Crawlspace Chest | a hole to crawl through, in the channel Zelda's Lullaby drains; nothing to bomb |
| Bottom of the Well Back Left Bombable Chest | ... Back Left Fake Wall Chest | behind a wall that is not there (Lens of Truth); nothing to bomb |

The rules stay OOTRR's: both still ask for a Bomb Bag there, so the marks (available, locked) of these two can be wrong until
OOTRR changes them.

### Hints (buying one, and what a hint reveals)

Owner request, 2026-12-12: buy a hint with Archipelago's own hint points, and have it reveal that check's item for good, even
while items are hidden.

- **Points.** `Client` reads the slot's hint points and one hint's cost (`get_hint_points`, `get_hint_cost_points`) at connect and
  at each `RoomUpdate`; `trk_wallet.h` holds them with whether the slot is connected (the service writes, the page reads).
- **Buying.** In a room's list the check under the cursor offers a prompt "Buy hint (cost)" on Minus (pad) or H (keys); the
  prompts are not clickable, so there is no mouse path. A first press asks in a note over the prompts ("Buy this hint for N of your M points?"); a
  second press on the same check sends `!hint_location <exact location name>` through the client's Say. B, or moving the cursor, drops
  the question. While the room has not answered no second command is sent (the wait ends on the hint, a refusal, or after 15 s). The
  prompt is not offered, and the note says why when it is the points or the connection, for: a solo seed or no room, not
  connected, not enough points, a check already made or already hinted. The room's refusal (its `CommandResult` reply) shows in the same note.
  The state machine is `trk_buy.h` (pure, tested); the page side is `trk_page_buy.cpp`, the note `trk_draw_buy.cpp`.
- **Reveal.** `HintRow` carries the finder's slot and the location id. The hints on the checks of our own world (finder = our slot)
  mark those locations `Loc::hinted` in the store by location id; `as_shown` shows a hinted check's item and player whatever the
  hide option says, in the list and the cards, with the tag "Hint". Any hint counts, bought or given by the server.
- **Permanent.** The hinted ids are kept in the seed's run folder (`<archipelia>/tracker/runs/<seed_key>/hinted.txt`, next to
  `received.txt`), with the slot's name from the patch; read back when the seed is listed, with or without a room, and only
  for that seed and that slot (`trk_hinted.cpp`). A hint is never taken back, so the file only grows.

### On-screen overlay

A small tracker drawn over the game, bottom left of the HUD (owner, 2026-12-12). Nineteen settings, all off by default, saved in
`triforce_options.ini` and set in the "On screen" list among the options under the legend (R3, which the host passes as `HOS_MODS_PRESS_RS`, or O moves the cursor in; D-pad moves, A toggles,
B or R3 goes back; the mouse clicks the rows; a toggle takes effect at once): `overlay_check_counts`, `overlay_items`,
`overlay_equipment`, `overlay_upgrades`, `overlay_songs`, `overlay_stones_and_medallions`, `overlay_masks_and_trade_items`,
`overlay_dungeons`, `overlay_hearts_and_magic`, and the counters under the item box, aligned right with it wherever the HUD's
Custom placement puts the buttons, a row each from the top down: `overlay_rupees`, `overlay_bombs`, `overlay_bombchus`,
`overlay_arrows`, `overlay_deku_seeds`, `overlay_deku_nuts`, `overlay_deku_sticks`, `overlay_magic_beans`, and two clocks left of the item box,
their top at the box's top, stacked: `overlay_game_clock` (Hyrule's time of day, a sun from 06:00 to 18:00, else a moon) then
`overlay_real_clock` (the PC's local time, a round face), "HH:MM" in 24 hours, in the counters' digits (`trk_ov_clocks.cpp`; one
alone takes the top place). The host reads Hyrule's time (`ap_hudtime.c`: the time object at world + 0x510, its +0x28 the seconds since
midnight, kept under 86400 by the clock's update) and feeds it as minutes through `HOS_OPT_AP_HUD_TIME` (615), -1 when unknown (that
clock is not drawn); the Tracker page lists them as the counters' last line. The blocks stack in
the corner from those turned on alone, and only once their pictures are read: none hangs over an empty place. The white songs
have a thin gold edge once held. Held items show the game's
picture, the others its shape alone in one pale half-clear tone with a dark edge (`trk_shape.cpp`). Drawn only in play with a save loaded, and hidden from the first frame of any pause screen: the + menu, the game's Options
screen, the Save and Load lists and dialogs under the + menu, the minus panel on every page and between pages (its frame
screen runs), our own menu and the Tracker page; also in the title, a loading or with the HUD hidden. It
also goes and comes with the game's own HUD (cutscenes, the Master Sword's time travel, the game's HUD setting at off): after each update of `UIPlayerStatusScreen` the host says whether the
game draws it (`HOS_OPT_AP_HUD_UP` (619), `host/archipelia/ap_hudshown.c`, by the rule of the screen's draw `8379bc90`: its visible
flag +0x1a8 and its state +0x1a6, gone from the first frame of its Out; gone too while the game's event or loading fade covers the picture, and
while the game has taken the hearts away, as on the Game Over screen), and `hud_up` holds that fresh for 150 ms of the game's frames;
`HOS_AP_HUD_TRACE=1` (`ap_hudtrace.c`) logs the judged state and the raw fields at each change. The host says a pause
screen runs each frame (`HOS_OPT_AP_PAUSED` (618), `host/oot_menu.c`): the + menu and the Options by their screen, a list or
dialog by a screen with a focused button that began while the + menu ran or under a second after it (never the HUD);
the renderer holds it fresh for 150 ms of the game's frames (`paused`), as the panel's `gone`, so a hitch neither shows nor hides it. The layout (`trk_ov_layout.cpp`, tested by `tests/test_trk_ov_layout.py`) follows the HUD
position (Middle or Screen edges) and the minimap's place (also Custom, which keeps the shift Screen edges gives it), stacks the blocks upward from the bottom, wraps them
into columns and scales them evenly down if they do not fit; it sits above the room's plate when that shows.

What the cells show (`trk_ov_cells.cpp`, tested by `tests/test_trk_ov_layout.py`): items in 6 columns (the pouches, the ranged
weapons, the tools, the rest; a weapon shows its own ammunition once held: seeds on the slingshot, arrows on the bow, as the
game's Items page does), equipment in 6 (swords and shields; the green tunic, always held, and the others), upgrades in one
line of 8 (strength, scale, wallet, then the bomb, arrow, seed, stick and nut bags), songs in two lines of 6, the stones and
medallions in one line of 9. A cell of more than one step (upgrades, ocarina, hookshot, giant's knife, magic) writes the step
held, 1 to n, in gold where an amount (white) would go. A song held is drawn in the colour the game's songbook gives it (lifted
a little to read on the picture), not held as its shape. The pieces of heart are the game's
heart with one quarter (`CollectHeartPiece_00`), always, and the number beside it
is every piece found in the seed so far (none while no seed is listed).

Where the values come from: the host (`ap_hudfeed.c`) sends, every 250 ms and only while a setting is on (ids 612 to 616, 615 free:
want, state with bit 0 save loaded and bit 1 HUD hidden, rupees, maps and compasses of ten
dungeons) from the save's own values (CurrentRupee, DungeonInfo.*.IsGetMap and IsGetCompass).
The number of pieces of heart is the store's, by name, since the game keeps none. Item amounts and
held items come from the game's own inventory counts the renderer already keeps. Not readable from the save (no confirmed
hash): small keys, boss keys, bottles and their contents, trade items. These come from the Tracker store's held items by
the logic names (so only while a seed or room feeds the store). The check counts are the store's snapshot counts, taken again
only when its version changes, and left out when no seed is listed. With no room, the seed this PC runs is listed as soon as a
save is in play with a setting on (`seed_ask`), not only once the Tracker page was opened.

## Known limits of the first cut

- With no room, checks come from the save in play and the foreign items' names are shown without icons (the other players'
  games are not known); a check made while offline whose item is the player's own shows in the held items only once the room
  sends it.
- The local seed's bundle is exported with the seed from `triforce_rando.json`, assumed to be the one it was generated with.
- Local checks read the save in play, whichever seed it was made with (a local seed has no seed marker to bind to).

## Files

```
docs/archipelia/tracker.md              this plan
gpu/vk/archipelia/tracker/
  trk_types.h                           Access, Filter, Group, Loc, Section, Snapshot, now_ms
  trk_store.h / .cpp                    the live store: locations, checked, held items, access; a version per change
  trk_view.h / .cpp                     filter and grouping to sections (pure)
  trk_area.h / .cpp                     a location name to its hint area (OOTR's name prefixes)
  trk_shown_name.h / .cpp               a location name as the page writes it (the N64 names the remake proves wrong)
  trk_world.h / .cpp                    the bundle parsed (port of logic.py World and Bundle)
  trk_rule.h / .cpp, trk_value.cpp      compiled rules evaluated (ev, value), Python-semantics values
  trk_search.h / .cpp                   the reach search (Search, explore)
  trk_sweep.h / .cpp                    held items, access and spheres
  trk_proven.h / .cpp                   the places a made check shows the player entered
  trk_patch.h / .cpp                    an .apootrr patch to locations (Archipelago, Archipelia)
  trk_local.h / .cpp                    a local seed: triforce_rando.json and spoiler.txt
  trk_export.h / .cpp                   runs `ootrr ap-export` once per settings and caches the bundle
  trk_refresh.h / .cpp                  the worker: exports, recomputes access when held items or checks change
  trk_feed.h / .cpp                     what feeds the store (the service's events, the local seed, an Archipelago seed with no room)
  trk_offline.h / .cpp                  the `~Archipelia <seed>` folder switched on and its patch
  trk_received.h / .cpp                 the received items kept in the seed's run folder, read back
  trk_hinted.h / .cpp                   the hinted checks kept in the seed's run folder, per slot
  trk_buy.h / .cpp                      the purchase of a hint: offer, ask, send, refused, done (pure)
  trk_wallet.h / .cpp                   the hint points, the cost, the connection, the room's replies
  trk_page_buy.cpp, trk_draw_buy.cpp    the page's press and the note over the prompts
  trk_panel_draw.cpp                    our header over the game's panel header while the Tracker is shut
  trk_panel_skin.h                      the panel's band, tab plates and background made into the skin
  trk_backdrop.h / .cpp                 the Tracker page's background
  trk_panel.h / .cpp                    the game's pause panel page (HOS_OPT_AP_PANEL)
  trk_panel_names.h / .cpp              the three names the game's panel header shows, as the host read them (panel_name)
  trk_watch.h / .cpp                    the local watch, renderer half: detect list down, checked set up
  trk_icon_names.h / .cpp               an item or a location kind to the game's icon name
  trk_icons.h / .cpp                    the game's icons read from the owner's romfs at run time
  trk_shape.h / .cpp                    a picture's shape alone: an item not held
  trk_items_shown.h / .cpp              the items under the checks: hidden, shown while a button is held, or always
  trk_legend.cpp                        the status marks, the names' colours and the legend
  trk_page.h, trk_page_state.h          the page's interface and its shared state
  trk_page.cpp                          its state and input
  trk_draw.cpp, trk_draw_tabs.cpp,      the page drawn with the game's UI pieces: live line, filter column, prompts;
  trk_draw_rows.cpp                     the header's page strip; the sections and rows with the scrollbar
  trk_draw_cards.cpp                    the cards layout: the grid of cards under each heading
  trk_cards_nav.cpp                     the cursor's Up and Down in the grid
  trk_picture.cpp                       a card's picture: the item's icon, the location kind's, or an emblem
  trk_draw_view.cpp                     the List and Cards plates in the live line (the mouse's switch)
tests/archipelia/tracker_offline_test.cpp, tests/test_archipelia_tracker.py   the seed and patch found, the received file, the store across a room, the panel fade
  trk_options.cpp                       the "On screen" list under the legend: input, mouse, drawing
  trk_ov.h, trk_ov_draw.cpp             the on-screen overlay: its entry and the blocks' placement
  trk_ov_settings.h / .cpp              the seventeen saved settings (categories)
  trk_ov_feed.h / .cpp                  the host's values (ids 612 to 616), fresh within 1.5 s
  trk_ov_layout.h / .cpp                pure layout math: the HUD span, the minimap's frame, the blocks' stacking
  trk_ov_cells.h / .cpp                 the cells of each category and what is held, with amounts
  trk_ov_blocks.h / .cpp                a cell, a group, the check counts drawn; is a block's every picture read
  trk_ov_counters.h / .cpp              the counters under the item box (rupees, bombs, ... beans)
  trk_ov_dungeons.cpp                   the dungeons table (maps, compasses, small keys, boss keys)
gpu/vk/archipelia/ap_core*.cpp          feed the store (slot connected, items, checks, room closed)
gpu/vk/archipelia/lobby/lobby_zip.*     ReadZipEntry (the patch's patch.json)
gpu/vk/vk_ui.h                          kFaceX, kFaceY prompts (the game's X and Y icons)
gpu/vk/vk_api.h, host/oot_menu.c        HOS_OPT_AP_PANEL
host/nn_hid.c                           the Tracker's Back is the game's Back too
gpu/vk/vk_menu.cpp, vk_menu.h,          kTrackerPage: opened from the panel, drawn, its input; menu_tracker_open
gpu/vk/vk_replay.cpp                    HOS_OPT_AP_PANEL read; HOS_OPT_AP_TRK_* (with vk_api.h)
host/archipelia/ap_panel_names.h / .c   the panel header's names read from the game's text panes (ap_loadlist.c's menu tick calls it)
host/archipelia/ap_trkwatch.h / .c      the local watch, host half (pure: no game, no OS)
host/archipelia/ap_trklink.h / .c       its channel and reads on the game thread (ap_link.c's tick calls it)
host/archipelia/ap_watch.h / .c         ap_watch_location_now, the room watch's read, shared
host/archipelia/ap_hudfeed.h / .c         the overlay's values from the save (ids 612 to 616); ap_link.c's tick calls it
host/archipelia/ap_hudshown.h / .c        whether the game's HUD is up (id 619); hos_wide_ui.c's screen hook calls it
host/archipelia/ap_hudtrace.h / .c        its trace (HOS_AP_HUD_TRACE=1)
tests/test_trk_ov_layout.py             the overlay's layout math
```

## First cut and later

First cut (this branch): the plan; the data model and live store; region and sphere grouping; the four filters; live
refresh (the header's updated time, counts); the AP feed (patch, checked, received); the logic port and the sweep; the
page drawn with the game's plates, tab plate, separators, cursor, fonts and guides; the panel hook. Cut 2: local live
checks, the game's icons on rows.

Later:
- **Detail panel** (the sphere mockup's right panel: region, sphere, required items) once the rule's items are listed.
- Hints marked on rows (`ApView::hints`).
