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
  the settings, Left or Back returns (L/R and the triggers switch main tabs, `vk_menu.cpp:10102`). The Debug page is
  hidden; Experimental shows with its warning banner. The focused setting's tip shows in the right pane.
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
| `rando_page_draw.cpp` | drawing |
| `../ap_row_draw.{h,cpp}` | `draw_row` moved out of `ap_page_draw.cpp`, shared by both pages |

Tests: `tests/archipelia/rando_test.cpp` with `tests/archipelia/fixtures/settings-dump.json` (a real dump from the pinned
OOTRR, made locally).

## Pieces

1. Model: schema, menu, values, store, codec, tests (pure).
2. Shared row widget and the page against a stub service.
3. Wiring: service, the `vk_menu.cpp` tab, Archipelia page changes, lobby join, migration (after 1 and 2).
