# The chest tool

A hidden test names a chest by its randomizer location name. The game puts Link in front of that chest, facing it, and
presses A. The game's own chest opening then runs, so the randomizer's check is found by the location watch and goes up
to the Archipelago server like a player's (`ap_watch.c`, the `C` line). Nothing fakes the check.

Code: `host/archipelia/ap_chest_tool.c` (the steps), `ap_chest_ask.c` (the command, and the chest it names found),
`ap_chest_table.c` (the chests), `ap_chest_romfs.c` and `ap_chest_byml.c` (where a chest stands, read from the player's
own RomFS), `ap_chest_stand.c` (where Link stands, and where he is against the chest), `ap_chest_press.c` (A held for a
number of the game's frames). The hooks outside our folder: `host/nn_hid.c` passes `!chest` lines on and adds the tool's
press to each input read (`hos_archipelia_chest_pad`), and `host/hos_main.c` calls the tick at Link's update and has
`hos_oot_place_link` (Link moved by his character controller and turned through the flight's two hooks).

## Use it from a hidden test

Start the game with `HOS_INPUT_LIVE=<file>`, load a save, and add a line to the file once Link is in play:

    !chest KF Midos Top Left Chest

- `!chest <name>`: the location name, in any case, or the chest's placement id (decimal).
- `!chest <name> @adult` or `@child`: open it as that age instead of the table's age.
- `!chest list`: logs every chest in the table.

A new `!chest` replaces one still under way. Wait for the result line before you send the next. The steps are: switch
age if needed (the Debug tab's age switch), teleport to the chest's map (the Debug tab's teleport), wait for 1.5 s and 20
frames of play with no event and no load (a map's entry event can start a few frames in), then hold Link at the chest,
facing it, until the game's A prompt reads `Open` (the GameData String64 the control bridge's status shows as
`prompt`). Then A is held for 6 of the game's frames, as the bridge's `press` with `frames` holds it. No `Open` within 3 s
and 24 frames, or no opening within 3 s after A, and the tool tries the next side: the front, the back, the chest's local
+X, then its -X. While the opening's event plays, it presses A every 1.5 s to close the item message.

Why frames and the prompt (e2e20, the first run): the game played at 2 to 8 frames a second hidden, so a press of 150 ms
by the wall clock (`hos_hid_tap`) often fell between two input reads and was lost, and a press made before the game
offered `Open` did nothing. The tester's A through the control bridge, sent once the prompt read `Open`, opened them.

## Log lines (triforce_log.txt)

| Line | Meaning |
|---|---|
| `chest-tool: asked for <name>` | the command was taken |
| `chest-tool: <name>: <kind> at x y z, rotate rx ry rz, front fx fz (<map file>), as the child on <map>; its flag IsTreasureBoxOpen.<id> is in the game data` | the chest was found in the RomFS; `is NOT in the game data` means the flag has another name |
| `chest-tool: switching Link to the adult (ask n)` / `teleport to <map> (destination d) (ask n)` | a step was asked for (at most 3 times) |
| `chest-tool: placed at x y z yaw r, facing <name> (front)` | Link is held at that side (`front`, `back`, `+X side`, `-X side`) |
| `chest-tool: the game offers Open: A held 6 frames [...]` | the prompt read `Open`; A was sent |
| `chest-tool: no Open prompt in 3 s: the next side [...]` | the game did not offer the chest from that side |
| `chest-tool: no opening after A (n input reads carried it): the next side [...]` | A reached the game n times and nothing opened |
| `chest-tool: an event started while Link was held at the <side>: waiting for it to end` | the hold starts again after it |
| `chest-tool: <name>: the chest opens (an event started after A)` | an event started, or the open flag was set (`its flag was set`) |
| `chest-tool: opened <name> (flag IsTreasureBoxOpen.<id> set) [...]` | **success**: the event is over and the flag is set |
| `chest-tool: refused <name>: <why>` | not started: not in the table, already open, the RomFS could not be read |
| `chest-tool: failed <name>: <why>` | started but did not finish: the age, the teleport, the controller, no opening |
| `chest-tool: dropped <name>: a new ask replaces it` | a later `!chest` came first |

`[...]` on a step's or a result's line, once Link was put: `[<side>: put at x y z yaw r; Link at x y z, d m from the
chest, a deg from its front; prompt "<the A prompt>"]`. Link's place is read when the step ends (when A is sent, or
when the step gives up), so a line shows whether Link stayed where he was put, and which side the game offered `Open` at.
A `failed` line after `the chest opens` says which it was: `IsTreasureBoxOpen.<id> stayed false (it is in the game
data)` means what played was not this chest's opening (the name is right, the chest did not open), `is not in the game
data` means the flag has another name.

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

- The chest's front is taken as its local +Z turned by its whole Rotate (X, then Y, then Z; radians, degrees are
  converted): a Rotate of (pi, y, pi) faces pi - y. The first run read Y alone, and the Kokiri Sword
  chest had Link beside it from both sides. If a run shows `Open` offered at the `+X side` or `-X side`, the reading of
  the chest's front is still wrong: report the `rotate` line.
- Chests in grottos, behind switches or that appear only after an event are not in the table: the teleport and the
  position alone do not make them openable.
