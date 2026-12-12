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
| The Live dot in the header (a filled circle, the game's ink or gold) | The game has no "live" state indicator |
| A progress ring around a sphere's count (sphere view) | No ring or gauge in the game's menus fits a count of N |
| A lock mark and a check mark on a row (until the game's own marks are found in its archives) | Kept as plain glyphs drawn with ImGui lines; replaced by the game's icons in cut 2 if its layouts carry them |

Everything else (plates, the tab plate behind the chosen tab, separators, the cursor, the guides band and its button
icons, the fonts, the item icons) is the game's.

## Where it lives: our overlay over the game's panel, not a page of the game's panel

The game's panel (Minus opens it; Key Items, Threads of Time, Map; L and R between them) is the game's own recompiled
screen and its layout archive. A real fourth page in it would need a new screen class and new layout panes inside the guest:
patching game code and data, which no part of the port does today and which would be a workaround on our side.

What the port already supports, without a workaround, is **our page drawn over a game screen as one of its tabs**: the
game's Options screen gets our option tabs that way (host/oot_menu.c tells the renderer each frame that the screen runs,
`HOS_OPT_GAME_OPTIONS`; vk_menu.cpp draws its tabs over the game's header and takes L and R from the game's own tab;
nn_hid.c gives the game no input while ours shows and taps B when Back leaves ours). The panel is already tracked the same
way (host/oot_menu.c `panel_page`: 0 Key Items, 1 Threads of Time, 2 Map, from the screens' vtables).

So the Tracker is a page of our menu layer, opened from the panel:

1. host/oot_menu.c tells the renderer each frame which panel page shows: `HOS_OPT_GAME_PANEL` = page + 1 (0 none).
2. vk_menu.cpp: while the panel shows, R on the Map page (L on Key Items) opens the Tracker page (`kTrackerPage`), drawn
   over the panel with the panel's tab names across the top and Tracker chosen. L on the Tracker (R wraps to Key Items)
   closes it and hands the panel back on the page next to it.
3. While it shows the game gets no input (the menu's rule); B closes it and the panel is where it was.

To verify in a hidden traced run (`HOS_MENU_TRACE=1`): whether the game wraps R on its Map page to Key Items. If it does,
the R that opens the Tracker must be kept from the game (nn_hid.c, as the Options' Back tap is handled).

## Data sources

| Need | Archipelago / Archipelia | Local randomizer |
| --- | --- | --- |
| Settings and seed | the room's `.apootrr` patch (`settings`, `seed`), `paths.patches / picked patch` | `<mods>/~Randomizer <seed>/triforce_rando.json` (`settings`, `seed`) |
| Location list, regions, logic | OOTRR's own world bundle: `ootrr ap-export --settings <s> --out <file> --seed <seed>` (the pinned exe, cached under `<archipelia>/tracker/`) | the same |
| Item at each location, for whom | patch `placements` (own items) and `foreign` (`item`, `player`, `progression`) | `spoiler.txt`, its `Placement of N locations` lines |
| AP location ids | patch `location_ids` (name to id) | none needed |
| Checked | the server's checked set at slot connect plus `on_checked` (the bridge's A lines) | the game's flags: the bundle's `free[].flags/keys` given to the host watch (cut 2) |
| Items held | received items (`on_items`, names from the data package) | start items plus the items of the checked locations |

The bundle (`format: ootrr-ap-bundle`) is the one OOTRR's apworld itself carries per preset: `world` (items, regions,
exits, locations, compiled rules, goal, start, root), `free` (the shuffled locations, with their detect flags), `fixed`.
It is made by the pinned exe from the settings string, so the tracker uses exactly the logic the seed was generated with.

## Availability

`trk_search.cpp` ports the apworld's `logic.py` (`World`, `ev`/`value`, `Search`, `explore`, `Bundle.sweep`; MIT,
OOTRR): reach regions per age from the root, open exits and locations whose compiled rule holds with the items held, time
of day per region. A location is

- **Checked**: in the checked set;
- **Available**: not checked, and `loc_access` holds after a sweep with the items held now;
- **Locked**: not checked and not reachable now;
- **Unknown**: the bundle is not there yet (OOTRR missing, the export failed): shown under All only, the header says why.

**Spheres** (the sphere view): sweep from the start items, collecting the own items at each newly reached location, one
sphere at a time (the playthrough's definition). In multiworld only our own world's items are known, so a location that
needs another player's item gets no sphere and sits under "Needs items from other worlds".

## UI structure

Layout (from the mockups' placement only): the panel's tab strip across the top (L, Key Items, Threads of Time, Map,
Tracker, R), the header line under it at the right (Live dot, "updated Ns ago", Available N, Checked X/Total), the filter
column at the left (Available, Locked, Checked, All; then Group by: Region, Sphere, Map), the grouped rows in the middle
(a heading per group with its checked count, then rows: location name, the item's name and its player's name on a value
plate; "-" when the item is not known), the guides band at the bottom (Y Filter, X Group, B Back; L and R tabs).

Input: L and R tabs, Y next filter, X next grouping, B back; Up and Down move the cursor, the right stick and the wheel
scroll; the mouse points rows and filters and clicks them; keys as the menu binds the Switch's buttons.

## Files

```
docs/archipelia/tracker.md            this plan
gpu/vk/archipelia/tracker/
  trk_types.h                         Access, Filter, Group, Loc, Section, Snapshot
  trk_store.h / .cpp                  the live store: locations, checked, held items, access; a version per change
  trk_area.h / .cpp                   a location name to its hint area (OOTR's name prefixes)
  trk_world.h / .cpp                  the bundle's world parsed (port of logic.py World)
  trk_eval.h / .cpp                   compiled rules evaluated (ev, value)
  trk_search.h / .cpp                 the reach search (Search, explore) and sweep/spheres
  trk_patch.h / .cpp                  an .apootrr patch to locations (Archipelago, Archipelia)
  trk_spoiler.h / .cpp                a local seed's spoiler.txt and triforce_rando.json
  trk_export.h / .cpp                 runs `ootrr ap-export` once per settings and caches the bundle
  trk_refresh.h / .cpp                recomputes access when held items or checks change (worker side)
  trk_view.h / .cpp                   filter and grouping to sections (pure)
  trk_page.h / .cpp                   the page's state and input
  trk_draw.cpp, trk_draw_rows.cpp     the page's drawing with the game's UI pieces
gpu/vk/archipelia/ap_core_events.cpp  feeds the store (slot connected, items, checks)
host/oot_menu.c, gpu/vk/vk_api.h      HOS_OPT_GAME_PANEL
gpu/vk/vk_menu.cpp                    kTrackerPage: opened from the panel, drawn, its input
```

## First cut and later

First cut (this branch): the plan; the data model and live store; region and sphere grouping; the four filters; live
refresh (the header's updated time, counts); the AP feed (patch, checked, received); the logic port and the sweep; the
page drawn with the game's plates, tab plate, separators, cursor, fonts and guides; the panel hook.

Later:
- **Map view**: the game's own Map page art with pins per area. OOTRR has location pins (`data/pins`); the map texture is
  the game's (its Map page), so no art of ours, but placing pins on it needs the map's projection: cut 2.
- **Item and location icons**: the game's `UI/Tex/Icon/*.bntx.zs` (ASTC) read at run time by a loader beside
  `vk_game_tex.h`; until then rows show names only.
- **Local live checks**: the bundle's detect flags handed to the host watch without a room.
- **Detail panel** (the sphere mockup's right panel: region, sphere, required items) once the rule's items are listed.
- Hints marked on rows (`ApView::hints`).
