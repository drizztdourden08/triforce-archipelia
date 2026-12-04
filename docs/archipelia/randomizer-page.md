# The in-game Randomizer page (I-47)

The owner asked for one Randomizer page, like SoH's Randomizer tab (`X:/archipelia-soh/docs/archipelia/OPTIONS.md`),
with every OOTRR setting as its own control, split in sub-tabs; the Archipelia page uses those settings and passes them to
Archipelia.

## Source of truth

- `ootrr settings-dump --compact` (the pinned OOTRR, `ARCHIPELIA_OOTRR_EXE`) prints `schema_version`, `string_prefix`,
  `groups`, `settings`, `presets` and `menu`. Each setting: id, num, label, group, kind (toggle, choice, multi, number,
  list), tip, default, choices, min/max/step/times/max_by, deps, disabled, legacy, unsupported. `menu` is OOTRR's own
  layout: pages (with headings Randomizer and Gameplay, an optional warning) made of sections of setting ids.
- `settings-dump --decode <string>` turns a string into values. There is no encode command: a string is made by running
  `generate <settings.json> check <out>` and reading `"settings"` from the seed file, as the launcher does
  (`launcher/Logic/Randomizer/Randomizer.cs:98-112,283-294`).
- `launcher/Logic/Randomizer/RandoSchema.cs` already holds the value logic in C# (parse, dependency states, held values,
  values OOTRR cannot apply yet, presets, adopt): port it, do not reinvent it.
- The apworld takes `preset` or `settings_string` (`ootrr/options.py`). A preset needs nothing on the host; a settings
  string needs `ootrr.exe` there (the lobby host has it since Archipelia a18596cc).

## Decisions (lead, 2026-12-01)

- A top-level **Randomizer** tab just before Archipelia in the F1 menu (`gpu/vk/vk_menu.cpp`, marked `// Archipelia`),
  shown when `ap::available()`.
- Sub-tabs: a sidebar on the left with a Preset entry first, then OOTRR's menu pages under their headings; the right pane
  shows the chosen page's sections as headers, one control per setting. Up/Down in the sidebar, Right or Confirm enters
  the settings, Left or Back returns (L/R switch main tabs; the triggers are the sections since I-75, see "Controls"). The Debug page is
  hidden; Experimental shows with its warning banner. The focused setting's help shows in the panel at the right (see "The help panel").
- Controls: toggle = switch; choice = cycle (skipping values OOTRR cannot apply yet); number = step (shown "1.5x" with
  `times`); `starting_items` (multi) = a sub-list of switches; `disabled_locations` (list) = a count and a picker fed by
  the apworld's `data/names.json`. Dependencies make a setting Hidden, Held (dimmed at its held value) or Open.
- Values live in `<game>/archipelia/randomizer.json` = `{version, ootrr, values{id: value}}` (the launcher's
  `choices.json` `values` shape; the launcher keeps its own file). `settings.ini` keeps only connection keys; an old
  `settings.ini` preset or string seeds `randomizer.json` once.
- A preset is a starting point (defaults + the preset's values); the page shows "Custom" when values match no preset.
- The settings string is made in the background (debounced) through `generate` in `<archipelia>/rando-work/`; OOTRR's
  refusal is shown. Import by paste (`--decode`, its warnings shown) and Copy.
- Archipelia page: the Preset and Settings string rows go; one summary line (preset or Custom, string state), an
  "Open Randomizer tab" button, and in Server mode Export/Copy player YAML. The lobby join (`lobby/lobby_port.cpp:134`)
  sends `preset` alone when the values match one of the apworld's presets, else `settings_string`. Join waits while the
  string is being made and refuses while OOTRR refuses the settings.
- In-game solo generation is later (not in this item).

## Files (`gpu/vk/archipelia/rando/`, one concern each)

| File | Concern |
|---|---|
| `rando_schema.{h,cpp}` | parse the dump: groups, settings, presets, unsupported values |
| `rando_menu.{h,cpp}` | parse the dump's menu: pages, headings, sections, warnings |
| `rando_values.{h,cpp}` | pure value logic ported from RandoSchema.cs: defaults, with_preset, adopt, clean, state_of, effective, for_ootrr, matching_preset |
| `rando_store.{h,cpp}` | read and write `randomizer.json` atomically |
| `rando_codec.{h,cpp}` | encode through `generate`, decode through `--decode`, cached per values |
| `rando_service.{h,cpp}` | worker thread, view under a mutex, set_value, apply_preset, import_string, player_options() {preset, string, ready, error} |
| `rando_page.{h,cpp}` | input and focus (sidebar or settings) |
| `rando_rows.cpp` | the rows of a page, value texts |
| `rando_layout.h` | the bounds: sidebar, pane, scroll bar (one set, `../ap_layout.h`'s); the backdrop is `../ap_backdrop.{h,cpp}` |
| `rando_page_draw.cpp` | drawing |
| `../ap_row_draw.{h,cpp}` | `draw_row` moved out of `ap_page_draw.cpp`, shared by both pages |

Tests: `tests/archipelia/rando_test.cpp` with `tests/archipelia/fixtures/settings-dump.json` (a real dump from the pinned
OOTRR, made locally).

## Pieces

1. Model: schema, menu, values, store, codec, tests (pure).
2. Shared row widget and the page against a stub service.
3. Wiring: service, the `vk_menu.cpp` tab, Archipelia page changes, lobby join, migration (after 1 and 2).

## What piece 3 built (I-47)

- `rando/rando_service.{h,cpp}`: `Service` implements `view::View`. One worker thread: `settings-dump --compact` once
  (`dump_settings` in `rando_codec`), `randomizer.json` read or first seeded (`seed_from_old` from an old `settings.ini`'s preset or
  string), then the debounced string (about 1 s after the last change, `Codec::encode`). The snapshot is rebuilt under the mutex on
  each change (`rando_snapshot.{h,cpp}`) and `snapshot()` returns a copy. An import's warnings or failure show as the string's Error
  text until the next change. `copy_string` uses `rando_clipboard` (Win32 clipboard; the Archipelia page had no copy to follow).
- `rando/rando_global.{h,cpp}`: the process's one service. `ap::start` starts it (so the lobby join and a reconnect after a restart
  have it) and `ap::stop` ends it; `tab_open` is the menu's opening of the tab. `player_options()` gives `{preset_id,
  settings_string, ready, making, error}`.
- `vk_menu.cpp`: tab id 96 and page 13, just before Archipelia, at every touch point of the Archipelia tab, each line marked
  `// Archipelia`. Back leaves the tab only when `!page_back_taken()`.
- Archipelia page: the Preset and Settings string rows are gone; a summary line and "Open Randomizer tab" (`MenuHost::open_randomizer`).
  `settings.ini` no longer writes `preset` and `settings_string` (read once for the migration). `ap_presets` is removed.
- Lobby join: `Core::join` waits (`join_waiting_`) while `player_options().making`, fails with OOTRR's refusal when it has one, and
  otherwise configures the lobby port with the preset alone or the string, then joins.

Deviations: the page types (`Setting`, `Preset`, `Option`...) moved to `ap::rando::view` because the schema has a `Setting` and a
`Preset` of its own; `lobby_port.cpp` and `opt_ootrr` are unchanged (they take `preset` and `settings_string` from the `ApSettings`
the core hands them at join). The plain Archipelago server path sends no options (it uses a `.apootrr` patch), so nothing changed
there. The Server-mode player YAML export in the decision list does not exist yet and was not added. If the dump cannot be read the
tab stays empty and the join is refused with the reason (logged); there is no retry until the game restarts.

## Layout rules (I-47)

- One set of bounds, `rando_layout.h` `bounds()` (from `ap_layout.cpp` `page_bounds()`), serves the page and the menu's backdrop
  (`ap_backdrop.cpp` `backdrop_draw()`, called from `draw_menu` in `vk_menu.cpp`). The backdrop is the dark column, -1850..1850
  units about the middle, clamped to the window. Over the game's own Options screen it is drawn whole and wider, its opaque middle
  out to 2184 units each side, so the game's list column, its slider (-1832) and its caption plate (to 1850 + 252 bleed + 82 rim)
  never show beside or through our page (I-74). The
  column texture's soft edges (`ui::kColumnOpaque0`) are not opaque, so the content starts after them plus 90 units of padding
  (the boxes' soft rim reaches 82 units past them) on both sides. Inside: the sidebar (20% of the width), a gap, the pane, a
  22-unit scroll bar strip. All in the menu's column, so wide or narrow output, ultrawide menu sides on or off, give the same fit.
- Sidebar captions ("Randomizer", "Gameplay") have their own 84-unit line above their entries. Too tall for the height: the
  sidebar scrolls, keeping the chosen entry whole, and the first entry shown gets its caption.
- Rows ellipsize their labels and values (`fit_text`); the warning grows to its text.
- The pane scrolls with the cursor so the cursor row and its section header are both shown. Scrolled past a header, the header of
  the section holding the first row shown is pinned at the top. A scroll bar (thumb = the share shown) is drawn at the pane's
  right when the list is longer than the view. The page draws no title of its own.

## Controls (I-47)

| Input | Pane | Sidebar |
|---|---|---|
| Up / Down | next line the cursor can rest on; off the last line goes to the first line of the next sidebar page, off the first to the last line of the previous page (the sidebar follows); off the last page's end round to the first page (I-76); a Multi's switches go round | previous / next page (wraps) |
| Left / Right | change the value (Left leaves to the sidebar on a line that steps nothing) | Right enters the pane |
| Prev / next section | PageUp / PageDown, or the left / right trigger: the previous / next sidebar page, at its first line, from the sidebar or the lines, whatever the page holds; no wrapping at the ends (owner, 2026-12-03, I-77) | the previous / next page |
| Right stick | scrolls the help panel when it is taller than its box (I-75); a new line or value scrolls it to its highlighted entry | the same |
| Wheel | over the help: scrolls it; over the lines: scrolls them and leaves the cursor until a key moves it (I-76) | over the help: scrolls it |
| Home / End | the help panel to its top / end (I-76) | the same |
| Confirm, click | acts on the line; a click acts only on the line under the pointer (I-76) | enters the pane; a click on the entry shown enters, on another chooses it |
| Back, right click | the sidebar | closes the menu, as every tab and the Archipelia page (I-76) |
| L / R | main tabs (unchanged); the triggers no longer step tabs on this page | main tabs |

Both pages share one prompt bar (`ap_prompts.h`, I-76): Choose, Change, Previous, Next, Select, Category, Back, Scroll, each
shown only while its input acts (Change on a line that steps, Previous / Next in the pane, Scroll while the help is taller than
its box: "R-stick" on a controller, "Wheel" on the keys). The section prompts carry their icons (`ui::kPrevSect`, `kNextSect`:
PgUp / PgDn on the keys, the ZL / ZR icons on a controller, which the host points at the inputs bound to them, `ZL` / `ZR` caps
without the icon font). `ap::Input` carries `sect_prev` and `sect_next` (PageUp / PageDown or a trigger), `wheel` and `stick`;
`vk_menu.cpp` stops a lone trigger stepping tabs on this page as it does on the Archipelia page. The cursor's moves are
`rando_nav.cpp`, the scrolls `rando_scroll.cpp`.

## The help panel (I-65)

The right third of the page is a detail panel in the Archipelia tab's look (`ap_panel_draw.h` `panel_draw`, reused unedited).
It shows what the line under the cursor means and the choices it has. Choices are not a dropdown: the value is stepped with Left
and Right, so the panel lists every choice with the current one marked (`> `, green) and the mark moves as the value steps. The
rows' pane ends where the shared content column does (`rando_layout.h` `bounds()`: `pane1`, the scroll bar and `panel0..panel1`);
the page fits 1280x720 as before, the rows now using the full height.

- Where the text comes from: nothing is written by hand. OOTRR's `settings-dump --compact` gives each setting a `tip` and each
  choice a `tip` (`Setting::tip`, `Choice::tip` in `rando_schema.h`), the snapshot carries them (`view::Setting::tip`,
  `view::Option::tip`), and `rando_help.cpp` lays them out. A choice with no tip shows its name only, under the setting's tip.
- Per kind: Toggle: the tip, then On and Off, the current one marked. Choice: the tip, then each choice with its tip, the current
  one marked; a choice OOTRR cannot apply yet says so. Number: the tip, then From, To, Step and Now (shown "1.5x" with `times`).
  Multi (starting items): the tip, then each item as `[x]` or `[ ]` with its tip; in the sub-list the item under the cursor is
  marked. List: the tip and the count. A Held setting adds a line saying another setting decides it. A preset or button shows its tip.
- Long text: the panel clips; a long list drops its first lines until the marked choice is whole in view (`help_panel` measures with
  `ui::para`), so the description stays while everything down to the marked choice fits.
- For the Archipelia tab: build a `Panel` (title, then `PanelLine` Text, Heading, Item, Fact) from the option row under the cursor
  the same way, one `Item` per choice with the current one marked, and give it to `panel_draw` in the panel's box; take the
  descriptions from the option's own schema (the apworld's option descriptions), never from strings written in the tab. The
  builder in `rando_help.cpp` (`setting_lines`, `item`, the trim in `help_panel`) is the model.

## Spacing and hover (I-67)

- Spacing comes from the constants in `ap_layout.h` `namespace space` (see tab-design.md 5.6); the sidebar rows and the help panel use them, and the help panel is trimmed with the same `panel_line_height` that draws it.
- The sidebar lights on hover and a left click selects (a click on the current entry enters its settings; a click on it again with settings focus returns focus to the side). Keys and controller are unchanged.
