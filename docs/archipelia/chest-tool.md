# The chest tool

A hidden test names a chest by its randomizer location name. The game puts Link in front of that chest, facing it, and
presses A. The game's own chest opening then runs, so the randomizer's check is found by the location watch and goes up
to the Archipelago server like a player's (`ap_watch.c`, the `C` line). Nothing fakes the check.

Code: `host/archipelia/ap_chest_tool.c` (the command and the steps), `ap_chest_table.c` (the chests),
`ap_chest_romfs.c` and `ap_chest_byml.c` (where a chest stands, read from the player's own RomFS). The hooks outside our
folder: `host/nn_hid.c` passes `!chest` lines on, and `host/hos_main.c` calls the tick at Link's update and has
`hos_oot_place_link` (Link moved by his character controller and turned through the flight's two hooks).

## Use it from a hidden test

Start the game with `HOS_INPUT_LIVE=<file>`, load a save, and add a line to the file once Link is in play:

    !chest KF Midos Top Left Chest

- `!chest <name>`: the location name, in any case, or the chest's placement id (decimal).
- `!chest <name> @adult` or `@child`: open it as that age instead of the table's age.
- `!chest list`: logs every chest in the table.

A new `!chest` replaces one still under way. Wait for the result line before you send the next. The steps are: switch
age if needed (the Debug tab's age switch), teleport to the chest's map (the Debug tab's teleport), wait for 1.5 s of
play with no event and no load, hold Link 0.4 s in front of the chest, then press A. If nothing opens within 4 s, the tool
tries once more from the other side. While the opening's event plays, it presses A once a second to close the item
message.

## Log lines (triforce_log.txt)

| Line | Meaning |
|---|---|
| `chest-tool: asked for <name>` | the command was taken |
| `chest-tool: <name>: <kind> at x y z, yaw r (<map file>), as the child on <map>` | the chest was found in the RomFS |
| `chest-tool: switching Link to the adult (ask n)` / `teleport to <map> (destination d) (ask n)` | a step was asked for (at most 3 times) |
| `chest-tool: placed at x y z yaw r, facing <name> (front side)` | Link was put in front of the chest |
| `chest-tool: A pressed` | A was sent |
| `chest-tool: <name>: the chest opens` | an event started, or the open flag was set |
| `chest-tool: opened <name> (flag IsTreasureBoxOpen.<id> set)` | **success**: the event is over and the flag is set |
| `chest-tool: refused <name>: <why>` | not started: not in the table, already open, the RomFS could not be read |
| `chest-tool: failed <name>: <why>` | started but did not finish: the age, the teleport, the controller, no opening |
| `chest-tool: dropped <name>: a new ask replaces it` | a later `!chest` came first |

A test reads `opened <name>`, then checks that the server has the location (the client's `A` line, or the room).

## The chests

| Name | Age | Map (teleport) |
|---|---|---|
| KF Midos Top Left Chest | child | Kokiri Forest (0) |
| KF Midos Top Right Chest | child | Kokiri Forest (0) |
| KF Midos Bottom Left Chest | child | Kokiri Forest (0) |
| KF Midos Bottom Right Chest | child | Kokiri Forest (0) |
| KF Kokiri Sword Chest | child | Kokiri Forest (0) |
| Deku Tree Map Chest | child | Inside the Deku Tree (19) |
| GV Chest | adult | Gerudo Valley (15) |
| GC Maze Left Chest | adult | Goron City (11) |

The Mido chests can be opened as either age (`@adult`), so two players can each open different ones.

## Add a chest

1. Find the location in OOTRR's `data/locations.json` (the pinned commit, `ootrr-pin.md`). Take its `name`, `refs[0].hash`
   and `folder`. The map files in `refs[0].files` must be the map the teleport reaches, as `<map>_Dynamic` or
   `<map>_Static`.
2. Take the teleport destination whose map is that map: the index in `oot_destinations` (`host/hos_main.c`).
3. Add a row to `chests[]` in `ap_chest_table.c`: name, hash, folder, destination, age (0 child, 1 adult) and reach (0
   for the default 1 m from the chest's centre; raise it for a big chest).

Only identifiers go in the table. Where the chest stands and which way it faces are read from the player's own RomFS when
the command runs. Never put game files or numbers taken from them in bulk into the repo.

## Limits

- The chest's front is taken as its +Z turned by its Rotate Y (radians; degrees are converted). If that is the wrong
  side, the second try from the other side covers it.
- Chests in grottos, behind switches or that appear only after an event are not in the table: the teleport and the
  position alone do not make them openable.
